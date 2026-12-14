#include "httpserver.h"
#include "httplib.h"

#include <nlohmann/json.hpp>
#include <functional>
#include <fstream>
#include <sstream>
#include <string>

using json = nlohmann::json;

// ============================================================
//  Хелперы
// ============================================================

namespace {

void sendJson(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json; charset=utf-8");
}

void sendError(httplib::Response& res, int status, const std::string& message) {
    sendJson(res, status, json{{"error", message}});
}

bool parseBody(const httplib::Request& req, httplib::Response& res, json& out) {
    try {
        out = json::parse(req.body);
        return true;
    } catch (...) {
        sendError(res, 400, "Некорректный JSON в теле запроса");
        return false;
    }
}

std::string readBearerToken(const httplib::Request& req) {
    std::string header = req.get_header_value("Authorization");
    const std::string prefix = "Bearer ";
    if (header.size() > prefix.size() && header.compare(0, prefix.size(), prefix) == 0) {
        return header.substr(prefix.size());
    }
    return {};
}

std::optional<User> requireUser(const httplib::Request& req, httplib::Response& res, AuthService& auth) {
    std::string token = readBearerToken(req);
    if (token.empty()) {
        sendError(res, 401, "Требуется авторизация");
        return std::nullopt;
    }
    auto user = auth.userByToken(token);
    if (!user) {
        sendError(res, 401, "Сессия истекла, войдите заново");
        return std::nullopt;
    }
    return user;
}

std::optional<User> requireAdmin(const httplib::Request& req, httplib::Response& res, AuthService& auth) {
    auto user = requireUser(req, res, auth);
    if (!user) return std::nullopt;
    if (user->role != 1) {
        sendError(res, 403, "Доступно только администратору");
        return std::nullopt;
    }
    return user;
}

void handleSafely(httplib::Response& res, const std::function<void()>& action) {
    try {
        action();
    } catch (const ServiceError& e) {
        sendError(res, 400, e.what());
    } catch (const std::exception& e) {
        sendError(res, 500, std::string("Внутренняя ошибка: ") + e.what());
    }
}

} // namespace

// ============================================================
//  HttpServer
// ============================================================

HttpServer::HttpServer(AuthService& auth, UserService& users, DatasetService& datasets, RouteService& routes, const std::string& webRoot, int port)
    : auth_(auth), users_(users), datasets_(datasets), routes_(routes), webRoot_(webRoot), port_(port) {}

void HttpServer::run() {
    httplib::Server srv;

    /* --- Авторизация --- */
    srv.Post("/api/auth/login", [this](const httplib::Request& req, httplib::Response& res) {
        json body;
        if (!parseBody(req, res, body)) return;
        handleSafely(res, [&] {
            LoginResult r = auth_.login(body.value("login", ""), body.value("password", ""));
            if (!r.success) { sendError(res, 401, r.error); return; }
            json j;
            j["token"] = r.token;
            j["user"]  = r.user;
            sendJson(res, 200, j);
        });
    });

    srv.Post("/api/auth/logout", [this](const httplib::Request& req, httplib::Response& res) {
        std::string token = readBearerToken(req);
        if (!token.empty()) auth_.logout(token);
        sendJson(res, 200, json{{"ok", true}});
    });

    srv.Get("/api/auth/me", [this](const httplib::Request& req, httplib::Response& res) {
        auto user = requireUser(req, res, auth_);
        if (!user) return;
        sendJson(res, 200, json(*user));
    });

    /* --- Пользователи (только админ) --- */
    srv.Get("/api/users", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        handleSafely(res, [&] { sendJson(res, 200, json(users_.getAll())); });
    });

    srv.Post("/api/users", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        json body;
        if (!parseBody(req, res, body)) return;
        handleSafely(res, [&] {
            User u = users_.create(body.value("login", ""), body.value("password", ""), body.value("role", 0));
            sendJson(res, 201, json(u));
        });
    });

    srv.Patch(R"(/api/users/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        json body;
        if (!parseBody(req, res, body)) return;
        int id = std::stoi(req.matches[1].str());
        handleSafely(res, [&] {
            User u = users_.update(id, body.value("login", ""), body.value("password", ""), body.value("role", 0));
            sendJson(res, 200, json(u));
        });
    });

    srv.Delete(R"(/api/users/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        int id = std::stoi(req.matches[1].str());
        handleSafely(res, [&] {
            users_.remove(id);
            sendJson(res, 200, json{{"ok", true}});
        });
    });

    /* --- Датасеты --- */
    srv.Get("/api/datasets", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireUser(req, res, auth_)) return;
        handleSafely(res, [&] { sendJson(res, 200, json(datasets_.getAll())); });
    });

    srv.Post("/api/datasets", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        json body;
        if (!parseBody(req, res, body)) return;
        handleSafely(res, [&] {
            Dataset d = datasets_.create(body.value("name", ""));
            sendJson(res, 201, json(d));
        });
    });

    srv.Get(R"(/api/datasets/(\d+)/route-count)", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireUser(req, res, auth_)) return;
        int id = std::stoi(req.matches[1].str());
        handleSafely(res, [&] { sendJson(res, 200, json{{"count", datasets_.countRoutes(id)}}); });
    });

    srv.Delete(R"(/api/datasets/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        int id = std::stoi(req.matches[1].str());
        handleSafely(res, [&] {
            datasets_.remove(id);
            sendJson(res, 200, json{{"ok", true}});
        });
    });

    /* --- Рейсы --- */
    srv.Get("/api/routes", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireUser(req, res, auth_)) return;
        handleSafely(res, [&] {
            if (!req.has_param("dataset")) { sendError(res, 400, "Параметр 'dataset' обязателен"); return; }
            RouteFilter filter;
            filter.datasetId   = std::stoi(req.get_param_value("dataset"));
            filter.search      = req.get_param_value("search");
            filter.searchField = req.get_param_value("searchField");
            filter.sortField   = req.get_param_value("sort");
            filter.order       = req.get_param_value("order");
            sendJson(res, 200, json(routes_.find(filter)));
        });
    });

    srv.Post("/api/routes", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        json body;
        if (!parseBody(req, res, body)) return;
        handleSafely(res, [&] {
            BusRoute saved = routes_.create(body.get<BusRoute>());
            sendJson(res, 201, json(saved));
        });
    });

    srv.Patch(R"(/api/routes/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        json body;
        if (!parseBody(req, res, body)) return;
        int id = std::stoi(req.matches[1].str());
        handleSafely(res, [&] {
            BusRoute r = body.get<BusRoute>();
            r.id = id;
            BusRoute saved = routes_.update(r);
            sendJson(res, 200, json(saved));
        });
    });

    srv.Delete(R"(/api/routes/(\d+))", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireAdmin(req, res, auth_)) return;
        int id = std::stoi(req.matches[1].str());
        handleSafely(res, [&] {
            routes_.remove(id);
            sendJson(res, 200, json{{"ok", true}});
        });
    });

    // Индивидуальная задача
    srv.Post("/api/routes/filter", [this](const httplib::Request& req, httplib::Response& res) {
        if (!requireUser(req, res, auth_)) return;
        json body;
        if (!parseBody(req, res, body)) return;
        handleSafely(res, [&] {
            int datasetId  = body.value("datasetId", 0);
            long long targetTime = body.value("targetTime", 0LL);
            std::string dest = body.value("destination", "");
            IndividualTaskResult r = routes_.findArrivalsBefore(datasetId, targetTime, dest);
            json j;
            j["targetTime"] = r.targetTime;
            j["threshold"]  = r.threshold;
            j["routes"]     = r.routes;
            sendJson(res, 200, j);
        });
    });

    /* --- Раздача статики --- */
    srv.set_mount_point("/", webRoot_);

    std::printf("Сервер запущен: http://localhost:%d\n", port_);
    std::printf("Статика отдаётся из: %s\n", webRoot_.c_str());
    std::printf("Учётная запись по умолчанию: admin / admin\n");

    srv.listen("0.0.0.0", port_);
}
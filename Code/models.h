#pragma once

#include <string>
#include <nlohmann/json.hpp>

// ---------- Пользователь ----------
// Поля passwordHash и passwordSalt никогда не попадают в JSON —
// сериализуем только безопасные данные.
struct User {
    int         id           = 0;
    std::string login;
    std::string passwordHash;   // SHA256(password + salt), hex-строка
    std::string passwordSalt;   // 32 hex-символа
    int         role         = 0;   // 0 — обычный, 1 — администратор
};

inline void to_json(nlohmann::json& j, const User& u) {
    j = nlohmann::json{
        {"id",    u.id},
        {"login", u.login},
        {"role",  u.role}
        // Хеш и соль — намеренно не сериализуем
    };
}

inline void from_json(const nlohmann::json& j, User& u) {
    u.id    = j.value("id", 0);
    u.login = j.value("login", std::string{});
    u.role  = j.value("role", 0);
}

// ---------- Датасет («файл данных») ----------
struct Dataset {
    int         id        = 0;
    std::string name;
    long long   createdAt = 0;   // ms since epoch
};

inline void to_json(nlohmann::json& j, const Dataset& d) {
    j = nlohmann::json{
        {"id",        d.id},
        {"name",      d.name},
        {"createdAt", d.createdAt}
    };
}

inline void from_json(const nlohmann::json& j, Dataset& d) {
    d.id        = j.value("id", 0);
    d.name      = j.value("name", std::string{});
    d.createdAt = j.value("createdAt", 0LL);
}

// ---------- Рейс автобуса ----------
struct BusRoute {
    int         id            = 0;
    int         datasetId     = 0;
    std::string routeNumber;
    std::string busType;
    std::string destination;
    long long   departureTime = 0;   // ms since epoch
    long long   arrivalTime   = 0;   // ms since epoch
};

inline void to_json(nlohmann::json& j, const BusRoute& r) {
    j = nlohmann::json{
        {"id",            r.id},
        {"datasetId",     r.datasetId},
        {"routeNumber",   r.routeNumber},
        {"busType",       r.busType},
        {"destination",   r.destination},
        {"departureTime", r.departureTime},
        {"arrivalTime",   r.arrivalTime}
    };
}

inline void from_json(const nlohmann::json& j, BusRoute& r) {
    r.id            = j.value("id", 0);
    r.datasetId     = j.value("datasetId", 0);
    r.routeNumber   = j.value("routeNumber", std::string{});
    r.busType       = j.value("busType", std::string{});
    r.destination   = j.value("destination", std::string{});
    r.departureTime = j.value("departureTime", 0LL);
    r.arrivalTime   = j.value("arrivalTime", 0LL);
}
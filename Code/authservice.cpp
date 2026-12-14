#include "authservice.h"
#include "sha256.h"

#include <chrono>
#include <random>
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace {
constexpr const char* kDefaultAdminLogin    = "admin";
constexpr const char* kDefaultAdminPassword = "admin";
constexpr const char* kDefaultDatasetName   = "Стандартное расписание";
constexpr const char* kInitFlagKey          = "initialized";

long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
} // namespace

AuthService::AuthService(UserRepository& users, DatasetRepository& datasets, Database& db)
    : users_(users), datasets_(datasets), db_(db) {}

void AuthService::ensureInitialized() {
    if (db_.hasSetting(kInitFlagKey)) return;

    if (users_.count() == 0) {
        User admin;
        admin.login        = kDefaultAdminLogin;
        admin.passwordSalt = Sha256::generateSalt();
        admin.passwordHash = Sha256::hashWithSalt(kDefaultAdminPassword, admin.passwordSalt);
        admin.role         = 1;
        users_.create(admin);
    }

    if (datasets_.count() == 0) {
        Dataset d;
        d.name      = kDefaultDatasetName;
        d.createdAt = nowMs();
        datasets_.create(d);
    }

    db_.setSetting(kInitFlagKey, "1");
}

LoginResult AuthService::login(const std::string& login, const std::string& password) {
    LoginResult res;
    if (login.empty() || password.empty()) {
        res.error = "Логин и пароль не могут быть пустыми";
        return res;
    }

    auto userOpt = users_.getByLogin(login);
    if (!userOpt) {
        res.error = "Неверный логин или пароль";
        return res;
    }

    const User& u = *userOpt;
    std::string candidate = Sha256::hashWithSalt(password, u.passwordSalt);
    if (candidate != u.passwordHash) {
        res.error = "Неверный логин или пароль";
        return res;
    }

    std::string token = generateToken();
    {
        std::lock_guard<std::mutex> lk(sessionsMtx_);
        sessions_[token] = u.id;
    }

    res.success = true;
    res.token   = token;
    res.user.id    = u.id;
    res.user.login = u.login;
    res.user.role  = u.role;
    return res;
}

void AuthService::logout(const std::string& token) {
    std::lock_guard<std::mutex> lk(sessionsMtx_);
    sessions_.erase(token);
}

int AuthService::userIdByToken(const std::string& token) const {
    std::lock_guard<std::mutex> lk(sessionsMtx_);
    auto it = sessions_.find(token);
    return it == sessions_.end() ? -1 : it->second;
}

std::optional<User> AuthService::userByToken(const std::string& token) {
    int uid = userIdByToken(token);
    if (uid < 0) return std::nullopt;
    return users_.getById(uid);
}

std::string AuthService::generateToken() {
    std::random_device rd;
    std::uniform_int_distribution<int> dist(0, 255);
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (int i = 0; i < 32; ++i) {
        ss << std::setw(2) << dist(rd);
    }
    return ss.str();
}
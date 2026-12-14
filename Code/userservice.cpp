#include "userservice.h"
#include <algorithm>

namespace {
constexpr size_t kMinPasswordLength = 4;
constexpr size_t kMinLoginLength = 3;
} // namespace

void UserService::validateLogin(const std::string& login) {
    if (login.size() < kMinLoginLength) {
        throw ServiceError("Логин должен содержать минимум " + std::to_string(kMinLoginLength) + " символа");
    }
    for (char c : login) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.';
        if (!ok) throw ServiceError("Логин может содержать только латиницу, цифры, '_' и '.'");
    }
}

void UserService::validatePassword(const std::string& password) {
    if (password.size() < kMinPasswordLength) {
        throw ServiceError("Пароль должен содержать минимум " + std::to_string(kMinPasswordLength) + " символа");
    }
}

void UserService::validateRole(int role) {
    if (role != 0 && role != 1) {
        throw ServiceError("Роль должна быть 0 (пользователь) или 1 (админ)");
    }
}

std::vector<User> UserService::getAll() {
    return repo_.getAll();
}

User UserService::create(const std::string& login, const std::string& password, int role) {
    validateLogin(login);
    validatePassword(password);
    validateRole(role);

    if (repo_.getByLogin(login)) {
        throw ServiceError("Пользователь с таким логином уже существует");
    }

    User u;
    u.login        = login;
    u.passwordSalt = Sha256::generateSalt();
    u.passwordHash = Sha256::hashWithSalt(password, u.passwordSalt);
    u.role         = role;

    return repo_.create(u);
}

User UserService::update(int id, const std::string& login, const std::string& newPassword, int role) {
    validateLogin(login);
    validateRole(role);

    auto existing = repo_.getById(id);
    if (!existing) throw ServiceError("Пользователь не найден");

    auto byLogin = repo_.getByLogin(login);
    if (byLogin && byLogin->id != id) throw ServiceError("Логин уже занят другим пользователем");

    User u = *existing;
    u.login = login;
    u.role  = role;

    if (!newPassword.empty()) {
        validatePassword(newPassword);
        u.passwordSalt = Sha256::generateSalt();
        u.passwordHash = Sha256::hashWithSalt(newPassword, u.passwordSalt);
    }

    if (!repo_.update(u)) throw ServiceError("Не удалось сохранить изменения");

    User safe;
    safe.id    = u.id;
    safe.login = u.login;
    safe.role  = u.role;
    return safe;
}

void UserService::remove(int id) {
    auto u = repo_.getById(id);
    if (!u) throw ServiceError("Пользователь не найден");

    if (u->role == 1) {
        auto all = repo_.getAll();
        int adminCount = std::count_if(all.begin(), all.end(), [](const User& x) { return x.role == 1; });
        if (adminCount <= 1) throw ServiceError("Нельзя удалить последнего администратора");
    }

    if (!repo_.remove(id)) throw ServiceError("Не удалось удалить пользователя");
}
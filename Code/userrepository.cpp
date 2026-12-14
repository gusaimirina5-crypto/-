#include "userrepository.h"
#include <sqlite3.h>
#include <stdexcept>

namespace {
User readUser(sqlite3_stmt* stmt) {
    User u;
    u.id = sqlite3_column_int(stmt, 0);
    auto text = [&](int col) -> std::string {
        const unsigned char* t = sqlite3_column_text(stmt, col);
        return t ? reinterpret_cast<const char*>(t) : std::string{};
    };
    u.login        = text(1);
    u.passwordHash = text(2);
    u.passwordSalt = text(3);
    u.role         = sqlite3_column_int(stmt, 4);
    return u;
}
const char* kSelectAll = "SELECT id, login, password_hash, password_salt, role FROM users";
} // namespace

std::vector<User> UserRepository::getAll() {
    std::lock_guard<std::mutex> lk(db_.mutex());
    std::vector<User> out;
    sqlite3_stmt* stmt = nullptr;
    std::string sql = std::string(kSelectAll) + " ORDER BY id ASC";
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return out;

    while (sqlite3_step(stmt) == SQLITE_ROW) out.push_back(readUser(stmt));
    sqlite3_finalize(stmt);
    return out;
}

std::optional<User> UserRepository::getById(int id) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    std::string sql = std::string(kSelectAll) + " WHERE id = ?";
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;

    sqlite3_bind_int(stmt, 1, id);
    std::optional<User> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) result = readUser(stmt);
    sqlite3_finalize(stmt);
    return result;
}

std::optional<User> UserRepository::getByLogin(const std::string& login) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    std::string sql = std::string(kSelectAll) + " WHERE login = ?";
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;

    sqlite3_bind_text(stmt, 1, login.c_str(), -1, SQLITE_TRANSIENT);
    std::optional<User> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) result = readUser(stmt);
    sqlite3_finalize(stmt);
    return result;
}

int UserRepository::count() {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), "SELECT COUNT(*) FROM users", -1, &stmt, nullptr) != SQLITE_OK) return 0;

    int n = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) n = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return n;
}

User UserRepository::create(const User& user) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO users(login, password_hash, password_salt, role) VALUES(?, ?, ?, ?)";
    if (sqlite3_prepare_v2(db_.raw(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error("prepare INSERT users failed");

    sqlite3_bind_text(stmt, 1, user.login.c_str(),        -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, user.passwordHash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, user.passwordSalt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int (stmt, 4, user.role);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Не удалось создать пользователя (возможно, логин занят)");
    }
    sqlite3_finalize(stmt);

    User out = user;
    out.id = static_cast<int>(sqlite3_last_insert_rowid(db_.raw()));
    return out;
}

bool UserRepository::update(const User& user) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE users SET login = ?, password_hash = ?, password_salt = ?, role = ? WHERE id = ?";
    if (sqlite3_prepare_v2(db_.raw(), sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, user.login.c_str(),        -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, user.passwordHash.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, user.passwordSalt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int (stmt, 4, user.role);
    sqlite3_bind_int (stmt, 5, user.id);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool UserRepository::remove(int id) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), "DELETE FROM users WHERE id = ?", -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_int(stmt, 1, id);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}
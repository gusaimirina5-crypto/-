#pragma once

#include "models.h"
#include "database.h"
#include <vector>
#include <optional>
#include <string>

// Работа с таблицей users. Все методы потокобезопасны (берут мьютекс БД).
class UserRepository {
public:
    explicit UserRepository(Database& db) : db_(db) {}

    std::vector<User> getAll();
    std::optional<User> getById(int id);
    std::optional<User> getByLogin(const std::string& login);
    int count();
    User create(const User& user);
    bool update(const User& user);
    bool remove(int id);

private:
    Database& db_;
};
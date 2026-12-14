#pragma once

#include "models.h"
#include "userrepository.h"
#include "datasetrepository.h"
#include "database.h"
#include <optional>
#include <string>
#include <unordered_map>
#include <mutex>

struct LoginResult {
    bool        success = false;
    std::string token;
    User        user;
    std::string error;
};

class AuthService {
public:
    AuthService(UserRepository& users, DatasetRepository& datasets, Database& db);

    void ensureInitialized();
    LoginResult login(const std::string& login, const std::string& password);
    void logout(const std::string& token);
    int userIdByToken(const std::string& token) const;
    std::optional<User> userByToken(const std::string& token);

private:
    UserRepository&    users_;
    DatasetRepository& datasets_;
    Database&          db_;

    mutable std::mutex                   sessionsMtx_;
    std::unordered_map<std::string, int> sessions_;

    static std::string generateToken();
};
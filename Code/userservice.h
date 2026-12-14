#pragma once

#include "models.h"
#include "userrepository.h"
#include "sha256.h"
#include <vector>
#include <optional>
#include <string>
#include <stdexcept>

class ServiceError : public std::runtime_error {
public:
    explicit ServiceError(const std::string& msg) : std::runtime_error(msg) {}
};

class UserService {
public:
    explicit UserService(UserRepository& repo) : repo_(repo) {}

    std::vector<User> getAll();
    User create(const std::string& login, const std::string& password, int role);
    User update(int id, const std::string& login, const std::string& newPassword, int role);
    void remove(int id);

private:
    UserRepository& repo_;
    void validateLogin(const std::string& login);
    void validatePassword(const std::string& password);
    void validateRole(int role);
};
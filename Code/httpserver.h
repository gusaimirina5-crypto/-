#pragma once

#include "authservice.h"
#include "userservice.h"
#include "datasetservice.h"
#include "routeservice.h"
#include <string>

// HTTP-фасад приложения.
// Знает про REST API, про токены, про роли — и ничего не знает про SQL.
class HttpServer {
public:
    HttpServer(AuthService&    auth,
               UserService&    users,
               DatasetService& datasets,
               RouteService&   routes,
               const std::string& webRoot,
               int port);

    // Блокирующий вызов: запускает сервер и не возвращается до остановки.
    void run();

private:
    AuthService&    auth_;
    UserService&    users_;
    DatasetService& datasets_;
    RouteService&   routes_;
    std::string     webRoot_;
    int             port_;
};
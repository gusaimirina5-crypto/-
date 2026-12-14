#include "database.h"
#include "userrepository.h"
#include "datasetrepository.h"
#include "routerepository.h"
#include "authservice.h"
#include "userservice.h"
#include "datasetservice.h"
#include "routeservice.h"
#include "httpserver.h"

#include <cstdlib>
#include <iostream>

int main(int argc, char** argv) {
    const char* envPort = std::getenv("PORT");
    const char* envWeb  = std::getenv("WEB_ROOT");
    const char* envDb   = std::getenv("DB_PATH");

    int         port    = envPort ? std::atoi(envPort) : 8080;
    std::string webRoot = envWeb  ? envWeb  : "web";
    std::string dbPath  = envDb   ? envDb   : "schedule.db";

    try {
        // 1. База данных
        Database db(dbPath);

        // 2. Репозитории
        UserRepository    userRepo(db);
        DatasetRepository datasetRepo(db);
        RouteRepository   routeRepo(db);

        // 3. Сервисы
        AuthService    authService(userRepo, datasetRepo, db);
        UserService    userService(userRepo);
        DatasetService datasetService(datasetRepo, routeRepo);
        RouteService   routeService(routeRepo, datasetRepo);

        // 4. Первичная инициализация (создаёт админа и датасет при первом запуске)
        authService.ensureInitialized();

        // 5. HTTP-сервер
        HttpServer server(authService, userService, datasetService, routeService, webRoot, port);
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "Фатальная ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
#pragma once

#include <string>
#include <mutex>
#include <sqlite3.h>

// Обёртка над SQLite: открытие, миграции (создание таблиц), чтение/запись настроек.
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&)            = delete;
    Database& operator=(const Database&) = delete;

    // Прямой доступ к соединению и мьютексу (нужен репозиториям).
    sqlite3* raw() { return db_; }
    std::mutex& mutex() { return mtx_; }

    // Настройки (таблица settings: key → value).
    bool        hasSetting(const std::string& key);
    std::string getSetting(const std::string& key);
    void        setSetting(const std::string& key, const std::string& value);

private:
    sqlite3*    db_ = nullptr;
    std::mutex  mtx_;

    // Создаёт все таблицы, если их ещё нет.
    void migrate();
};
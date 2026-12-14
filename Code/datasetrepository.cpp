#include "datasetrepository.h"
#include <sqlite3.h>
#include <stdexcept>

namespace {
Dataset readDataset(sqlite3_stmt* stmt) {
    Dataset d;
    d.id = sqlite3_column_int(stmt, 0);
    const unsigned char* name = sqlite3_column_text(stmt, 1);
    d.name = name ? reinterpret_cast<const char*>(name) : "";
    d.createdAt = sqlite3_column_int64(stmt, 2);
    return d;
}
const char* kSelectAll = "SELECT id, name, created_at FROM datasets";
} // namespace

std::vector<Dataset> DatasetRepository::getAll() {
    std::lock_guard<std::mutex> lk(db_.mutex());
    std::vector<Dataset> out;
    sqlite3_stmt* stmt = nullptr;
    std::string sql = std::string(kSelectAll) + " ORDER BY created_at DESC";
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return out;

    while (sqlite3_step(stmt) == SQLITE_ROW) out.push_back(readDataset(stmt));
    sqlite3_finalize(stmt);
    return out;
}

std::optional<Dataset> DatasetRepository::getById(int id) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    std::string sql = std::string(kSelectAll) + " WHERE id = ?";
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;

    sqlite3_bind_int(stmt, 1, id);
    std::optional<Dataset> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) result = readDataset(stmt);
    sqlite3_finalize(stmt);
    return result;
}

int DatasetRepository::count() {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), "SELECT COUNT(*) FROM datasets", -1, &stmt, nullptr) != SQLITE_OK) return 0;

    int n = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) n = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return n;
}

Dataset DatasetRepository::create(const Dataset& d) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO datasets(name, created_at) VALUES(?, ?)";
    if (sqlite3_prepare_v2(db_.raw(), sql, -1, &stmt, nullptr) != SQLITE_OK)
        throw std::runtime_error("prepare INSERT datasets failed");

    sqlite3_bind_text (stmt, 1, d.name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, d.createdAt);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Не удалось создать датасет");
    }
    sqlite3_finalize(stmt);

    Dataset out = d;
    out.id = static_cast<int>(sqlite3_last_insert_rowid(db_.raw()));
    return out;
}

bool DatasetRepository::remove(int id) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    // ON DELETE CASCADE автоматически удалит связанные рейсы
    if (sqlite3_prepare_v2(db_.raw(), "DELETE FROM datasets WHERE id = ?", -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_int(stmt, 1, id);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}
#include "routerepository.h"
#include <sqlite3.h>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace {
constexpr long long kTwelveHoursMs = 12LL * 60 * 60 * 1000;

BusRoute readRoute(sqlite3_stmt* stmt) {
    BusRoute r;
    r.id = sqlite3_column_int(stmt, 0);
    auto text = [&](int col) -> std::string {
        const unsigned char* t = sqlite3_column_text(stmt, col);
        return t ? reinterpret_cast<const char*>(t) : std::string{};
    };
    r.datasetId     = sqlite3_column_int  (stmt, 1);
    r.routeNumber   = text(2);
    r.busType       = text(3);
    r.destination   = text(4);
    r.departureTime = sqlite3_column_int64(stmt, 5);
    r.arrivalTime   = sqlite3_column_int64(stmt, 6);
    return r;
}

const char* kSelectAll = "SELECT id, dataset_id, route_number, bus_type, destination, departure_time, arrival_time FROM routes";

std::string whitelistSortColumn(const std::string& field) {
    static const std::unordered_map<std::string, std::string> map = {
        {"routeNumber",   "route_number"},
        {"busType",       "bus_type"},
        {"destination",   "destination"},
        {"departureTime", "departure_time"},
        {"arrivalTime",   "arrival_time"}
    };
    auto it = map.find(field);
    return it == map.end() ? "arrival_time" : it->second;
}

std::string whitelistOrder(const std::string& order) {
    return (order == "DESC") ? "DESC" : "ASC";
}

bool isTextColumn(const std::string& field) {
    static const std::unordered_set<std::string> cols = {"routeNumber", "busType", "destination"};
    return cols.count(field) > 0;
}

std::string whitelistSearchColumn(const std::string& field) {
    static const std::unordered_map<std::string, std::string> map = {
        {"routeNumber", "route_number"},
        {"busType",     "bus_type"},
        {"destination", "destination"}
    };
    auto it = map.find(field);
    return it == map.end() ? "" : it->second;
}
} // namespace

std::vector<BusRoute> RouteRepository::findFiltered(int datasetId, const std::string& search, const std::string& searchField, const std::string& sortField, const std::string& order) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    std::vector<BusRoute> out;
    std::string sql = std::string(kSelectAll) + " WHERE dataset_id = ?";

    bool searchAll = searchField.empty() || searchField == "all";
    std::string oneCol = whitelistSearchColumn(searchField);

    if (!search.empty()) {
        if (searchAll || oneCol.empty()) {
            sql += " AND (route_number LIKE ? ESCAPE '\\' OR bus_type LIKE ? ESCAPE '\\' OR destination LIKE ? ESCAPE '\\')";
        } else {
            sql += " AND " + oneCol + " LIKE ? ESCAPE '\\'";
        }
    }
    sql += " ORDER BY " + whitelistSortColumn(sortField) + " " + whitelistOrder(order);

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return out;

    sqlite3_bind_int(stmt, 1, datasetId);

    if (!search.empty()) {
        std::string pattern = "%";
        for (char c : search) {
            if (c == '%' || c == '_' || c == '\\') pattern += '\\';
            pattern += c;
        }
        pattern += "%";

        if (searchAll || oneCol.empty()) {
            sqlite3_bind_text(stmt, 2, pattern.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, pattern.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, pattern.c_str(), -1, SQLITE_TRANSIENT);
        } else {
            sqlite3_bind_text(stmt, 2, pattern.c_str(), -1, SQLITE_TRANSIENT);
        }
    }
    while (sqlite3_step(stmt) == SQLITE_ROW) out.push_back(readRoute(stmt));
    sqlite3_finalize(stmt);
    return out;
}

std::optional<BusRoute> RouteRepository::getById(int id) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    std::string sql = std::string(kSelectAll) + " WHERE id = ?";
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;

    sqlite3_bind_int(stmt, 1, id);
    std::optional<BusRoute> result;
    if (sqlite3_step(stmt) == SQLITE_ROW) result = readRoute(stmt);
    sqlite3_finalize(stmt);
    return result;
}

int RouteRepository::countByDataset(int datasetId) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), "SELECT COUNT(*) FROM routes WHERE dataset_id = ?", -1, &stmt, nullptr) != SQLITE_OK) return 0;

    sqlite3_bind_int(stmt, 1, datasetId);
    int n = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) n = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return n;
}

BusRoute RouteRepository::create(const BusRoute& r) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO routes(dataset_id, route_number, bus_type, destination, departure_time, arrival_time) VALUES(?, ?, ?, ?, ?, ?)";
    if (sqlite3_prepare_v2(db_.raw(), sql, -1, &stmt, nullptr) != SQLITE_OK) throw std::runtime_error("prepare INSERT routes failed");

    sqlite3_bind_int  (stmt, 1, r.datasetId);
    sqlite3_bind_text (stmt, 2, r.routeNumber.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text (stmt, 3, r.busType.c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text (stmt, 4, r.destination.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 5, r.departureTime);
    sqlite3_bind_int64(stmt, 6, r.arrivalTime);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        throw std::runtime_error("Не удалось добавить рейс");
    }
    sqlite3_finalize(stmt);

    BusRoute out = r;
    out.id = static_cast<int>(sqlite3_last_insert_rowid(db_.raw()));
    return out;
}

bool RouteRepository::update(const BusRoute& r) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE routes SET route_number = ?, bus_type = ?, destination = ?, departure_time = ?, arrival_time = ? WHERE id = ?";
    if (sqlite3_prepare_v2(db_.raw(), sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text (stmt, 1, r.routeNumber.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text (stmt, 2, r.busType.c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text (stmt, 3, r.destination.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 4, r.departureTime);
    sqlite3_bind_int64(stmt, 5, r.arrivalTime);
    sqlite3_bind_int  (stmt, 6, r.id);

    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

bool RouteRepository::remove(int id) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), "DELETE FROM routes WHERE id = ?", -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_int(stmt, 1, id);
    bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return ok;
}

// Индивидуальная задача (вариант 3)
std::vector<BusRoute> RouteRepository::findArrivalsBefore(int datasetId, long long targetTime, const std::string& destination) {
    std::lock_guard<std::mutex> lk(db_.mutex());
    std::vector<BusRoute> out;

    long long threshold = targetTime - kTwelveHoursMs;
    std::string sql = std::string(kSelectAll) + " WHERE dataset_id = ? AND arrival_time <= ?";

    bool filterByDest = !destination.empty();
    if (filterByDest) sql += " AND destination = ?";
    sql += " ORDER BY arrival_time ASC";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db_.raw(), sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return out;

    sqlite3_bind_int  (stmt, 1, datasetId);
    sqlite3_bind_int64(stmt, 2, threshold);
    if (filterByDest) sqlite3_bind_text(stmt, 3, destination.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) out.push_back(readRoute(stmt));
    sqlite3_finalize(stmt);
    return out;
}
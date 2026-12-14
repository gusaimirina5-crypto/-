#pragma once

#include "models.h"
#include "database.h"
#include <vector>
#include <optional>
#include <string>

class RouteRepository {
public:
    explicit RouteRepository(Database& db) : db_(db) {}

    std::vector<BusRoute> findFiltered(int datasetId,
                                       const std::string& search,
                                       const std::string& searchField,
                                       const std::string& sortField,
                                       const std::string& order);

    std::optional<BusRoute> getById(int id);
    int countByDataset(int datasetId);
    BusRoute create(const BusRoute& r);
    bool     update(const BusRoute& r);
    bool     remove(int id);

    // Индивидуальная задача (вариант 3)
    std::vector<BusRoute> findArrivalsBefore(int datasetId, long long targetTime, const std::string& destination);

private:
    Database& db_;
};
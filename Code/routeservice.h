#pragma once

#include "models.h"
#include "routerepository.h"
#include "datasetrepository.h"
#include <vector>
#include <string>

struct RouteFilter {
    int         datasetId   = 0;
    std::string search;
    std::string searchField;
    std::string sortField;
    std::string order;
};

struct IndividualTaskResult {
    long long             targetTime  = 0;
    long long             threshold   = 0;
    std::vector<BusRoute> routes;
};

class RouteService {
public:
    RouteService(RouteRepository& routes, DatasetRepository& datasets)
        : routes_(routes), datasets_(datasets) {}

    std::vector<BusRoute> find(const RouteFilter& filter);
    BusRoute create(const BusRoute& r);
    BusRoute update(const BusRoute& r);
    void     remove(int id);

    IndividualTaskResult findArrivalsBefore(int datasetId, long long targetTime, const std::string& destination);

private:
    RouteRepository&   routes_;
    DatasetRepository& datasets_;
    void validate(const BusRoute& r);
};
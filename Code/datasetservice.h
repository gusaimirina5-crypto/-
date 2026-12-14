#pragma once

#include "models.h"
#include "datasetrepository.h"
#include "routerepository.h"
#include <vector>
#include <optional>
#include <string>

class DatasetService {
public:
    DatasetService(DatasetRepository& datasets, RouteRepository& routes)
        : datasets_(datasets), routes_(routes) {}

    std::vector<Dataset> getAll();
    Dataset create(const std::string& name);
    int countRoutes(int datasetId);
    void remove(int id);

private:
    DatasetRepository& datasets_;
    RouteRepository&   routes_;
};
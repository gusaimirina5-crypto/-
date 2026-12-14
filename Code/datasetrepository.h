#pragma once

#include "models.h"
#include "database.h"
#include <vector>
#include <optional>
#include <string>

class DatasetRepository {
public:
    explicit DatasetRepository(Database& db) : db_(db) {}

    std::vector<Dataset> getAll();
    std::optional<Dataset> getById(int id);
    int count();
    Dataset create(const Dataset& d);
    bool remove(int id);

private:
    Database& db_;
};
#include "datasetservice.h"
#include "userservice.h"
#include <chrono>

namespace {
constexpr size_t kMinNameLength = 3;
long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
} // namespace

std::vector<Dataset> DatasetService::getAll() {
    return datasets_.getAll();
}

Dataset DatasetService::create(const std::string& name) {
    if (name.size() < kMinNameLength) {
        throw ServiceError("Имя датасета должно содержать минимум " + std::to_string(kMinNameLength) + " символа");
    }
    Dataset d;
    d.name      = name;
    d.createdAt = nowMs();
    return datasets_.create(d);
}

int DatasetService::countRoutes(int datasetId) {
    return routes_.countByDataset(datasetId);
}

void DatasetService::remove(int id) {
    if (!datasets_.getById(id)) throw ServiceError("Датасет не найден");
    if (!datasets_.remove(id)) throw ServiceError("Не удалось удалить датасет");
}
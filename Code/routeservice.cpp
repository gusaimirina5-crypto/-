#include "routeservice.h"
#include "userservice.h"

namespace {
constexpr long long kTwelveHoursMs = 12LL * 60 * 60 * 1000;
} // namespace

void RouteService::validate(const BusRoute& r) {
    if (r.routeNumber.empty()) throw ServiceError("Номер рейса не может быть пустым");
    if (r.busType.empty()) throw ServiceError("Тип автобуса не может быть пустым");
    if (r.destination.empty()) throw ServiceError("Пункт назначения не может быть пустым");
    if (r.arrivalTime <= r.departureTime) throw ServiceError("Время прибытия должно быть позже времени отправления");
}

std::vector<BusRoute> RouteService::find(const RouteFilter& filter) {
    if (!datasets_.getById(filter.datasetId)) throw ServiceError("Датасет не найден");
    return routes_.findFiltered(filter.datasetId, filter.search, filter.searchField, filter.sortField, filter.order);
}

BusRoute RouteService::create(const BusRoute& r) {
    validate(r);
    if (!datasets_.getById(r.datasetId)) throw ServiceError("Датасет не найден");
    return routes_.create(r);
}

BusRoute RouteService::update(const BusRoute& r) {
    validate(r);
    if (!routes_.getById(r.id)) throw ServiceError("Рейс не найден");
    if (!routes_.update(r)) throw ServiceError("Не удалось сохранить рейс");
    return r;
}

void RouteService::remove(int id) {
    if (!routes_.getById(id)) throw ServiceError("Рейс не найден");
    if (!routes_.remove(id)) throw ServiceError("Не удалось удалить рейс");
}

IndividualTaskResult RouteService::findArrivalsBefore(int datasetId, long long targetTime, const std::string& destination) {
    if (!datasets_.getById(datasetId)) throw ServiceError("Датасет не найден");
    if (targetTime <= 0) throw ServiceError("Некорректное целевое время");

    IndividualTaskResult out;
    out.targetTime = targetTime;
    out.threshold  = targetTime - kTwelveHoursMs;
    out.routes     = routes_.findArrivalsBefore(datasetId, targetTime, destination);
    return out;
}
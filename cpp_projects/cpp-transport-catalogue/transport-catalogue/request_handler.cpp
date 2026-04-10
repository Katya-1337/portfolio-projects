#include "request_handler.h"
#include <sstream>

/*
 * Здесь можно было бы разместить код обработчика запросов к базе, содержащего логику, которую не
 * хотелось бы помещать ни в transport_catalogue, ни в json reader.
 *
 * Если вы затрудняетесь выбрать, что можно было бы поместить в этот файл,
 * можете оставить его пустым.
 */

std::optional<BusInfo> RequestHandler::GetBusStat(const std::string_view& bus_name) const {
    auto bus_ptr = db_.FindBus(bus_name);
    if (bus_ptr != nullptr) {
        return db_.GetBusInfo(bus_name);
    }
    return std::nullopt;
}

std::optional<std::unordered_set<BusPtr>> RequestHandler::GetBusesByStop(const std::string_view& stop_name) const {
    auto stop_ptr = db_.FindStop(stop_name);
    if (!stop_ptr) {
        return std::nullopt;
    }
    const auto& buses = db_.GetStopInfo(stop_name);
    return std::unordered_set<BusPtr>(buses.begin(), buses.end());
}

std::string RequestHandler::RenderMapToString(const MapRenderer& renderer) const {
    std::ostringstream oss;
    renderer.RenderMap(oss, buses_);
    return oss.str();
}

std::optional<RouteResult> RequestHandler::GetRoute(std::string_view from_stop, std::string_view to_stop) const {
    if (!router_) return std::nullopt;
    return router_->GetRoute(from_stop, to_stop);
}
#include "transport_catalogue.h"
#include <unordered_set>

namespace transport_catalogue {

    void TransportCatalogue::AddStop(Stop stop) {
        stops.push_back(std::move(stop));
        const Stop* stop_ptr = &stops.back();
        stopname_to_stop[std::string_view(stop_ptr->name)] = stop_ptr;
    }

    const Stop* TransportCatalogue::FindStop(std::string_view stop_name) const {
        auto it = stopname_to_stop.find(stop_name);
        return (it != stopname_to_stop.end()) ? it->second : nullptr;
    }

    void TransportCatalogue::AddBus(Bus bus) {
        buses.push_back(std::move(bus));
        const Bus* bus_ptr = &buses.back();
        busname_to_bus[std::string_view(bus_ptr->name)] = bus_ptr;
        for (auto stop_ptr : bus_ptr->stops) {
            stop_to_buses[std::string_view(stop_ptr->name)].insert(bus_ptr);
        }
    }

    const Bus* TransportCatalogue::FindBus(std::string_view bus_name) const {
        auto it = busname_to_bus.find(bus_name);
        return (it != busname_to_bus.end()) ? it->second : nullptr;
    }

    BusInfo TransportCatalogue::GetBusInfo(std::string_view bus_name) const {
        const Bus* bus = FindBus(bus_name);
        if (bus == nullptr) {
            return { 0, 0, 0.0, 0.0 };
        }

        size_t stops_count = bus->stops.size();
        std::unordered_set<const Stop*> unique_stops_set(bus->stops.begin(), bus->stops.end());
        size_t unique_stops = unique_stops_set.size();

        double road_distance = 0.0;
        double geographic_distance = 0.0;

        for (size_t i = 0; i < stops_count - 1; ++i) {
            road_distance += GetDistance(bus->stops[i]->name, bus->stops[i + 1]->name);

            geographic_distance += geo::ComputeDistance(bus->stops[i]->coordinates, bus->stops[i + 1]->coordinates);
        }

        double curvature = (geographic_distance > 0) ? road_distance / geographic_distance : 0.0;

        return { stops_count, unique_stops, road_distance, curvature };
    }

    const std::unordered_set<BusPtr>& TransportCatalogue::GetStopInfo(std::string_view stop_name) const {
        auto it = stop_to_buses.find(stop_name);
        if (it != stop_to_buses.end()) {
            return it->second;
        }
        static const std::unordered_set<BusPtr> empty_set;
        return empty_set;
    }

    void TransportCatalogue::SetDistance(std::string_view from_stop, std::string_view to_stop, double distance) {
        const Stop* from_ptr = FindStop(from_stop);
        const Stop* to_ptr = FindStop(to_stop);

        if (from_ptr && to_ptr) {
            stop_to_stop_distance[{from_ptr, to_ptr}] = distance;
        }
    }

    double TransportCatalogue::GetDistance(std::string_view from_stop, std::string_view to_stop) const {
        const Stop* from_ptr = FindStop(from_stop);
        const Stop* to_ptr = FindStop(to_stop);

        if (!from_ptr || !to_ptr) {
            return 0.0;
        }

        auto it = stop_to_stop_distance.find({ from_ptr, to_ptr });
        if (it != stop_to_stop_distance.end()) {
            return it->second;
        }

        it = stop_to_stop_distance.find({ to_ptr, from_ptr });
        if (it != stop_to_stop_distance.end()) {
            return it->second;
        }

        return 0.0;
    }

} // namespace transport_catalogue
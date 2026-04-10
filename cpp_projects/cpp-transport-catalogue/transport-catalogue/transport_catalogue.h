#pragma once
#include "geo.h"
#include "domain.h"
#include <deque>
#include <unordered_map>
#include <string_view>
#include <set>
#include <unordered_set>
#include <functional>

using BusPtr = const Bus*;

namespace transport_catalogue {
    class TransportCatalogue {
    public:
        void AddStop(Stop stop);
        const Stop* FindStop(std::string_view stop_name) const;
        void AddBus(Bus bus);
        const Bus* FindBus(std::string_view bus_name) const;
        BusInfo GetBusInfo(std::string_view bus_name) const;
        const std::unordered_set<BusPtr>& GetStopInfo(std::string_view stop_name) const;
        void SetDistance(std::string_view from_stop, std::string_view to_stop, double distance);
        double GetDistance(std::string_view from_stop, std::string_view to_stop) const;

    private:
        std::deque<Stop> stops;
        std::deque<Bus> buses;
        std::unordered_map<std::string_view, const Stop*> stopname_to_stop;
        std::unordered_map<std::string_view, const Bus*> busname_to_bus;
        std::unordered_map<std::string_view, std::unordered_set<BusPtr>> stop_to_buses;
        std::unordered_map<std::pair<const Stop*, const Stop*>, double, PairHash> stop_to_stop_distance;
    };

} // namespace transport_catalogue
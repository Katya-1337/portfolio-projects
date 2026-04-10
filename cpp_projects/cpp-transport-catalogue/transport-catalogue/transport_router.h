#pragma once

#include "transport_catalogue.h"
#include "graph.h"
#include "router.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct RoutingSettings {
    double bus_wait_time = 0.0;
    double bus_velocity = 0.0;
};

struct RouteItem {
    enum class Type { Wait, Bus };
    Type type;
    std::string name;
    double time = 0.0;
    int span_count = 0;
};

struct RouteResult {
    double total_time = 0.0;
    std::vector<RouteItem> items;
};

class TransportRouter {
public:
    TransportRouter(const transport_catalogue::TransportCatalogue& catalogue,
                    const RoutingSettings& settings,
                    const std::vector<const Bus*>& buses);

    std::optional<RouteResult> GetRoute(std::string_view from_stop, std::string_view to_stop) const;

private:
    void BuildGraph();
    double RoadTimeMins(double distance_m) const;

    const transport_catalogue::TransportCatalogue& catalogue_;
    RoutingSettings settings_;
    std::vector<const Bus*> buses_;

    std::vector<std::string> stop_names_;
    std::unordered_map<std::string_view, size_t> stop_name_to_index_;

    graph::DirectedWeightedGraph<double> graph_;
    std::unique_ptr<graph::Router<double>> router_;

    size_t GetWaitVertex(size_t stop_idx) const { return stop_idx * 2; }
    size_t GetBoardVertex(size_t stop_idx) const { return stop_idx * 2 + 1; }

    struct BusEdgeInfo {
        const Bus* bus = nullptr;
        size_t from_stop_idx = 0;
        size_t to_stop_idx = 0;
        double time_min = 0.0;
    };
    std::vector<BusEdgeInfo> bus_edges_;
    size_t num_wait_edges_ = 0;
};

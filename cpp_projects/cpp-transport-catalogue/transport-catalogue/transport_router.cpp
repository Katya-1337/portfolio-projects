#include "transport_router.h"
#include <algorithm>
#include <set>

TransportRouter::TransportRouter(const transport_catalogue::TransportCatalogue& catalogue,
                                 const RoutingSettings& settings,
                                 const std::vector<const Bus*>& buses)
    : catalogue_(catalogue)
    , settings_(settings)
    , buses_(buses)
{
    BuildGraph();
}

double TransportRouter::RoadTimeMins(double distance_m) const {
    if (settings_.bus_velocity <= 0.0) return 0.0;
    return distance_m * 60.0 / (settings_.bus_velocity * 1000.0);
}

void TransportRouter::BuildGraph() {
    std::set<std::string> unique_names;
    for (const Bus* bus : buses_) {
        for (const Stop* stop : bus->stops) {
            unique_names.insert(stop->name);
        }
    }
    stop_names_.assign(unique_names.begin(), unique_names.end());
    stop_name_to_index_.clear();
    for (size_t i = 0; i < stop_names_.size(); ++i) {
        stop_name_to_index_[stop_names_[i]] = i;
    }

    const size_t n = stop_names_.size();
    graph_ = graph::DirectedWeightedGraph<double>(n * 2);

    for (size_t i = 0; i < n; ++i) {
        graph_.AddEdge({ GetWaitVertex(i), GetBoardVertex(i), settings_.bus_wait_time });
    }
    num_wait_edges_ = n;

    for (const Bus* bus : buses_) {
        const auto& stops = bus->stops;
        for (size_t from_idx = 0; from_idx < stops.size(); ++from_idx) {
            const Stop* from_stop = stops[from_idx];
            auto it_from = stop_name_to_index_.find(from_stop->name);
            if (it_from == stop_name_to_index_.end()) continue;
            size_t from_vertex_idx = it_from->second;

            double accumulated_time = 0.0;
            for (size_t to_idx = from_idx + 1; to_idx < stops.size(); ++to_idx) {
                const Stop* to_stop = stops[to_idx];
                accumulated_time += RoadTimeMins(catalogue_.GetDistance(stops[to_idx - 1]->name, to_stop->name));

                auto it_to = stop_name_to_index_.find(to_stop->name);
                if (it_to == stop_name_to_index_.end()) continue;
                size_t to_vertex_idx = it_to->second;

                graph::Edge<double> edge{ GetBoardVertex(from_vertex_idx), GetWaitVertex(to_vertex_idx), accumulated_time };
                graph_.AddEdge(edge);
                bus_edges_.push_back({ bus, from_idx, to_idx, accumulated_time });
            }
        }
    }

    router_ = std::make_unique<graph::Router<double>>(graph_);
}

std::optional<RouteResult> TransportRouter::GetRoute(std::string_view from_stop, std::string_view to_stop) const {
    auto it_from = stop_name_to_index_.find(from_stop);
    auto it_to = stop_name_to_index_.find(to_stop);
    if (it_from == stop_name_to_index_.end() || it_to == stop_name_to_index_.end()) {
        return std::nullopt;
    }
    size_t from_idx = it_from->second;
    size_t to_idx = it_to->second;
    if (from_idx == to_idx) {
        RouteResult r;
        r.total_time = 0.0;
        return r;
    }

    graph::VertexId from_vertex = GetWaitVertex(from_idx);
    graph::VertexId to_vertex = GetWaitVertex(to_idx);
    std::optional<graph::Router<double>::RouteInfo> route_info = router_->BuildRoute(from_vertex, to_vertex);
    if (!route_info) {
        return std::nullopt;
    }

    RouteResult result;
    result.total_time = route_info->weight;

    for (graph::EdgeId edge_id : route_info->edges) {
        if (edge_id < num_wait_edges_) {
            result.items.push_back({
                RouteItem::Type::Wait,
                stop_names_[edge_id],
                settings_.bus_wait_time,
                0
            });
        } else {
            const BusEdgeInfo& info = bus_edges_[edge_id - num_wait_edges_];
            result.items.push_back({
                RouteItem::Type::Bus,
                info.bus->name,
                info.time_min,
                static_cast<int>(info.to_stop_idx - info.from_stop_idx)
            });
        }
    }
    return result;
}

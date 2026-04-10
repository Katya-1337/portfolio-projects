#include "json_reader.h"
#include "domain.h"
#include "map_renderer.h"
#include <algorithm>
#include <sstream>

namespace json_reader {
    
    namespace {

        // Парсит цвет из JSON узла
        // Цвет может быть строкой, массивом [r,g,b] или массивом [r,g,b,opacity]
        Color ParseColor(const json::Node& color_node) {
            if (color_node.IsString()) {
                return color_node.AsString();
            }
            else if (color_node.IsArray()) {
                const auto& color_array = color_node.AsArray();
                if (color_array.size() == 3) {
                    // RGB формат: [r, g, b]
                    // Используем AsDouble() так как числа могут быть int или double
                    int r = color_array[0].AsInt();
                    int g = color_array[1].AsInt();
                    int b = color_array[2].AsInt();
                    std::ostringstream oss;
                    oss << "rgb(" << r << "," << g << "," << b << ")";
                    return oss.str();
                }
                else if (color_array.size() == 4) {
                    // RGBA формат: [r, g, b, opacity]
                    // Используем AsDouble() так как числа могут быть int или double
                    int r = static_cast<int>(color_array[0].AsDouble());
                    int g = static_cast<int>(color_array[1].AsDouble());
                    int b = static_cast<int>(color_array[2].AsDouble());
                    double opacity = color_array[3].AsDouble();
                    std::ostringstream oss;
                    oss << "rgba(" << r << "," << g << "," << b << "," << opacity << ")";
                    return oss.str();
                }
            }
            // По умолчанию возвращаем черный цвет
            return "black";
        }

        // Загружает остановку из JSON (без расстояний)
        std::vector<DistanceInfo> LoadStop(const json::Dict& stop_dict, transport_catalogue::TransportCatalogue& catalogue) {
            std::string name = stop_dict.at("name").AsString();
            double latitude = stop_dict.at("latitude").AsDouble();
            double longitude = stop_dict.at("longitude").AsDouble();

            Stop stop;
            stop.name = name;
            stop.coordinates = { latitude, longitude };
            catalogue.AddStop(std::move(stop));

            // Сохраняем расстояния для последующей установки
            std::vector<DistanceInfo> distances;
            auto it = stop_dict.find("road_distances");
            if (it != stop_dict.end()) {
                for (const auto& [neighbor_name, distance_node] : it->second.AsMap()) {
                    distances.push_back({ name, neighbor_name, distance_node.AsDouble() });
                }
            }
            return distances;
        }

        // Загружает автобусный маршрут из JSON
        // Возвращает указатель на добавленный автобус или nullptr, если не удалось добавить
        const Bus* LoadBus(const json::Dict& bus_dict, transport_catalogue::TransportCatalogue& catalogue) {
            Bus bus;
            bus.name = bus_dict.at("name").AsString();
            const auto& stops_array = bus_dict.at("stops").AsArray();
            bus.is_roundtrip = bus_dict.at("is_roundtrip").AsBool();
            bool is_roundtrip = bus.is_roundtrip;

            // Добавляем остановки по именам (они уже должны быть загружены)
            for (const auto& stop_node : stops_array) {
                const Stop* stop_ptr = catalogue.FindStop(stop_node.AsString());
                if (!stop_ptr) {
                    return nullptr; // Пропускаем маршрут, если остановка не найдена
                }
                bus.stops.push_back(stop_ptr);
            }

            // Для кольцевого маршрута добавляем первую остановку в конец, если её там нет
            if (is_roundtrip && !bus.stops.empty() && bus.stops.back()->name != bus.stops.front()->name) {
                bus.stops.push_back(bus.stops.front());
            }

            // Для некольцевого маршрута добавляем обратный путь
            if (!is_roundtrip && bus.stops.size() > 1) {
                for (int i = static_cast<int>(bus.stops.size()) - 2; i >= 0; --i) {
                    bus.stops.push_back(bus.stops[i]);
                }
            }

            // Сохраняем имя в строку перед move, так как string_view будет невалидным после move
            std::string bus_name_str = bus.name;
            catalogue.AddBus(std::move(bus));

            // Возвращаем указатель на добавленный автобус
            return catalogue.FindBus(bus_name_str);
        }
    }

    std::vector<const Bus*> JSONReader::LoadData(const json::Node& root) {
        const auto& root_dict = root.AsMap();
        auto it = root_dict.find("base_requests");
        if (it == root_dict.end()) {
            return {};
        }

        const auto& base_requests = it->second.AsArray();

        // Сначала загружаем все остановки и устанавливаем расстояния
        LoadStops(base_requests);

        // Затем загружаем автобусы (они зависят от остановок)
        return LoadBuses(base_requests);
    }

    void JSONReader::LoadStops(const json::Array& base_requests) {
        std::vector<DistanceInfo> all_distances;

        // Загружаем все остановки
        for (const auto& request : base_requests) {
            const auto& request_dict = request.AsMap();
            if (request_dict.at("type").AsString() == "Stop") {
                auto distances = LoadStop(request_dict, catalogue_);
                all_distances.insert(all_distances.end(), distances.begin(), distances.end());
            }
        }

        // Устанавливаем все расстояния между остановками
        for (const auto& dist : all_distances) {
            catalogue_.SetDistance(dist.from, dist.to, dist.distance);
        }
    }

    std::vector<const Bus*> JSONReader::LoadBuses(const json::Array& base_requests) {
        std::vector<const Bus*> buses;

        for (const auto& request : base_requests) {
            const auto& request_dict = request.AsMap();
            if (request_dict.at("type").AsString() == "Bus") {
                const Bus* bus_ptr = LoadBus(request_dict, catalogue_);
                if (bus_ptr != nullptr) {
                    buses.push_back(bus_ptr);
                }
            }
        }

        return buses;
    }

    json::Array JSONReader::ProcessRequests(const json::Node& root, const RequestHandler& handler, const MapRenderer& renderer) {
        const auto& root_dict = root.AsMap();
        auto it = root_dict.find("stat_requests");
        if (it == root_dict.end()) {
            return json::Array();
        }

        const auto& stat_requests = it->second.AsArray();
        json::Builder builder;
        builder.StartArray();

        for (const auto& request : stat_requests) {
            const auto& request_dict = request.AsMap();
            std::string type = request_dict.at("type").AsString();
            builder.StartDict();

            if (type == "Bus") {
                ProcessBusRequest(request_dict, handler, builder);
            }
            else if (type == "Stop") {
                ProcessStopRequest(request_dict, handler, builder);
            }
            else if (type == "Map") {
                ProcessMapRequest(request_dict, handler, renderer, builder);
            }
            else if (type == "Route") {
                ProcessRouteRequest(request_dict, handler, builder);
            }
            builder.EndDict();
        }

        builder.EndArray();
        return builder.Build().AsArray();
    }

    void JSONReader::ProcessBusRequest(const json::Dict& request_dict, const RequestHandler& handler, json::Builder& builder) {
        builder.Key("request_id").Value(request_dict.at("id").AsInt());

        std::string name = request_dict.at("name").AsString();
        auto bus_info = handler.GetBusStat(name);
        if (bus_info.has_value()) {
            builder.Key("curvature").Value(bus_info->curvature);
            builder.Key("route_length").Value(static_cast<int>(bus_info->route_length));
            builder.Key("stop_count").Value(static_cast<int>(bus_info->stops_count));
            builder.Key("unique_stop_count").Value(static_cast<int>(bus_info->unique_stops));
        }
        else {
            builder.Key("error_message").Value(std::string("not found"));
        }
    }

    void JSONReader::ProcessStopRequest(const json::Dict& request_dict, const RequestHandler& handler, json::Builder& builder) {
        builder.Key("request_id").Value(request_dict.at("id").AsInt());

        std::string name = request_dict.at("name").AsString();
        auto buses_opt = handler.GetBusesByStop(name);
        if (buses_opt.has_value()) {
            std::vector<std::string> bus_names;
            for (const auto& bus_ptr : buses_opt.value()) {
                bus_names.push_back(bus_ptr->name);
            }
            std::sort(bus_names.begin(), bus_names.end());

            builder.Key("buses").StartArray();
            for (const auto& bus_name : bus_names) {
                builder.Value(bus_name);
            }
            builder.EndArray();
        }
        else {
            builder.Key("error_message").Value(std::string("not found"));
        }
    }

    void JSONReader::ProcessMapRequest(const json::Dict& request_dict, const RequestHandler& handler, const MapRenderer& renderer, json::Builder& builder) {
        builder.Key("request_id").Value(request_dict.at("id").AsInt());

        std::string map_svg = handler.RenderMapToString(renderer);
        builder.Key("map").Value(map_svg);
    }

    RenderSettings JSONReader::ParseRenderSettings(const json::Node& root) {
        RenderSettings settings;
        const auto& root_dict = root.AsMap();
        auto it = root_dict.find("render_settings");
        if (it == root_dict.end()) {
            return settings; // Возвращаем настройки по умолчанию
        }

        const auto& render_dict = it->second.AsMap();

        // Парсим основные параметры
        if (render_dict.find("width") != render_dict.end()) {
            settings.width = render_dict.at("width").AsDouble();
        }
        if (render_dict.find("height") != render_dict.end()) {
            settings.height = render_dict.at("height").AsDouble();
        }
        if (render_dict.find("padding") != render_dict.end()) {
            settings.padding = render_dict.at("padding").AsDouble();
        }
        if (render_dict.find("line_width") != render_dict.end()) {
            settings.line_width = render_dict.at("line_width").AsDouble();
        }
        if (render_dict.find("stop_radius") != render_dict.end()) {
            settings.stop_radius = render_dict.at("stop_radius").AsDouble();
        }
        if (render_dict.find("bus_label_font_size") != render_dict.end()) {
            settings.bus_label_font_size = render_dict.at("bus_label_font_size").AsInt();
        }
        if (render_dict.find("stop_label_font_size") != render_dict.end()) {
            settings.stop_label_font_size = render_dict.at("stop_label_font_size").AsInt();
        }
        if (render_dict.find("underlayer_width") != render_dict.end()) {
            settings.underlayer_width = render_dict.at("underlayer_width").AsDouble();
        }

        // Парсим смещения
        if (render_dict.find("bus_label_offset") != render_dict.end()) {
            const auto& offset_array = render_dict.at("bus_label_offset").AsArray();
            settings.bus_label_offset.clear();
            for (const auto& offset_node : offset_array) {
                settings.bus_label_offset.push_back(offset_node.AsDouble());
            }
        }
        if (render_dict.find("stop_label_offset") != render_dict.end()) {
            const auto& offset_array = render_dict.at("stop_label_offset").AsArray();
            settings.stop_label_offset.clear();
            for (const auto& offset_node : offset_array) {
                settings.stop_label_offset.push_back(offset_node.AsDouble());
            }
        }

        // Парсим цвет подложки
        if (render_dict.find("underlayer_color") != render_dict.end()) {
            settings.underlayer_color = ParseColor(render_dict.at("underlayer_color"));
        }

        // Парсим цветовую палитру
        if (render_dict.find("color_palette") != render_dict.end()) {
            const auto& palette_array = render_dict.at("color_palette").AsArray();
            settings.color_palette.clear();
            for (const auto& color_node : palette_array) {
                settings.color_palette.push_back(ParseColor(color_node));
            }
        }

        return settings;
    }

    RoutingSettings JSONReader::ParseRoutingSettings(const json::Node& root) {
        RoutingSettings settings;
        const auto& root_dict = root.AsMap();
        auto it = root_dict.find("routing_settings");
        if (it == root_dict.end()) return settings;

        const auto& routing_dict = it->second.AsMap();
        if (routing_dict.find("bus_wait_time") != routing_dict.end()) {
            settings.bus_wait_time = static_cast<double>(routing_dict.at("bus_wait_time").AsInt());
        }
        if (routing_dict.find("bus_velocity") != routing_dict.end()) {
            settings.bus_velocity = routing_dict.at("bus_velocity").AsDouble();
        }
        return settings;
    }

    void JSONReader::ProcessRouteRequest(const json::Dict& request_dict, const RequestHandler& handler, json::Builder& builder) {
        builder.Key("request_id").Value(request_dict.at("id").AsInt());

        std::string from_name = request_dict.at("from").AsString();
        std::string to_name = request_dict.at("to").AsString();
        auto route_opt = handler.GetRoute(from_name, to_name);

        if (!route_opt) {
            builder.Key("error_message").Value(std::string("not found"));
            return;
        }

        const RouteResult& route = *route_opt;
        builder.Key("total_time").Value(route.total_time);
        builder.Key("items").StartArray();
        for (const RouteItem& item : route.items) {
            builder.StartDict();
            if (item.type == RouteItem::Type::Wait) {
                builder.Key("type").Value(std::string("Wait"));
                builder.Key("stop_name").Value(item.name);
                builder.Key("time").Value(item.time);
            } else {
                builder.Key("type").Value(std::string("Bus"));
                builder.Key("bus").Value(item.name);
                builder.Key("span_count").Value(item.span_count);
                builder.Key("time").Value(item.time);
            }
            builder.EndDict();
        }
        builder.EndArray();
    }

} // namespace json_reader
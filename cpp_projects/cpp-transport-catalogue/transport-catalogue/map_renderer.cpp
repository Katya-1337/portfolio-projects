#include "map_renderer.h"
#include <algorithm>
#include <unordered_set>

/*
 * В этом файле вы можете разместить код, отвечающий за визуализацию карты маршрутов в формате SVG.
 * Визуализация маршртутов вам понадобится во второй части итогового проекта.
 * Пока можете оставить файл пустым.
 */

auto SortBuses = [](const Bus* lhs, const Bus* rhs) { return lhs->name < rhs->name; };
auto SortStops = [](const Stop* lhs, const Stop* rhs) { return lhs->name < rhs->name; };

void MapRenderer::RenderMap(std::ostream& out, const std::vector<const Bus*>& buses) const {
    svg::Document doc;
    std::unordered_set<const Stop*> unique_stops;
    
    // Собираем все координаты для создания единого проектора
    std::vector<geo::Coordinates> all_coords;
    for (const Bus* bus : buses) {
        for (const Stop* stop : bus->stops) {
            all_coords.push_back(stop->coordinates);
        }
    }
    
    // Создаем единый проектор для всех координат
    const SphereProjector projector{
        all_coords.begin(), all_coords.end(),
        settings_.width, settings_.height, settings_.padding
    };
    
    // Сортируем маршруты лексикографически по названию
    std::vector<const Bus*> sorted_buses = buses;
    std::sort(sorted_buses.begin(), sorted_buses.end(), SortBuses);
    
    std::unordered_map<const Bus*, Color> bus_color_map = BuildColorMap(sorted_buses);

    for (auto* bus : sorted_buses) {
        if (bus->stops.empty()) {
            continue;
        }
        
        Color bus_color = bus_color_map.at(bus);
        svg::Polyline bus_polyline;
    
        for (const Stop* stop : bus->stops) {
            svg::Point screen_coord = projector(stop->coordinates);
            bus_polyline.AddPoint(screen_coord);
            unique_stops.insert(stop);
        }

        AddBusRoute(doc, bus_polyline, bus_color);
    }

    std::vector<const Stop*> stops_vector(unique_stops.begin(), unique_stops.end());

    // Отрисовываем названия маршрутов
    RenderBusNames(doc, sorted_buses, bus_color_map, projector);

    // Отрисовываем остановки
    std::sort(stops_vector.begin(), stops_vector.end(), SortStops);
    for (const Stop* stop : stops_vector) {
        AddStop(doc, projector, stop);
    }

    for (const Stop* stop : stops_vector) {
        svg::Text background;
        CreateBothStopNameAndBackground(background, stop, projector);
        AddBackground(doc, background);

        svg::Text label;
        CreateBothStopNameAndBackground(label, stop, projector);
        AddStopName(doc, label);
    }

    doc.Render(out);
}

void MapRenderer::RenderBusNames(svg::Document& doc, std::vector<const Bus*>& sorted_buses, std::unordered_map<const Bus*, Color>& bus_color_map, const SphereProjector& projector) const {
    for (auto* bus : sorted_buses) {
        if (bus->stops.empty()) {
            continue;
        }

        Color bus_color = bus_color_map.at(bus);
        bool is_roundtrip = bus->is_roundtrip;
        std::string bus_name = bus->name;

        auto first_stop = bus->stops.front();
        const Stop* last_stop = bus->stops[(bus->stops.size() - 1) / 2];
        svg::Point screen_coord_first_stop = projector(first_stop->coordinates);

        svg::Text bg_first;
        CreateBothBusNameAndBackground(bg_first, screen_coord_first_stop, bus_name);
        AddBackground(doc, bg_first);

        svg::Text txt_first;
        CreateBothBusNameAndBackground(txt_first, screen_coord_first_stop, bus_name);
        AddRouteName(doc, txt_first, bus_color); 

        // Для некольцевого маршрута добавляем название на конечной остановке
        if (!is_roundtrip && first_stop != last_stop) {
            svg::Point screen_coord_last_stop = projector(last_stop->coordinates);

            svg::Text bg_last;
            CreateBothBusNameAndBackground(bg_last, screen_coord_last_stop, bus_name);
            AddBackground(doc, bg_last);

            svg::Text text_last;
            CreateBothBusNameAndBackground(text_last, screen_coord_last_stop, bus_name);
            AddRouteName(doc, text_last, bus_color); 
        } 
    }
}

void MapRenderer::CreateBothStopNameAndBackground(svg::Text& text, const Stop* stop, const SphereProjector& projector) const {
    svg::Point new_coord = projector(stop->coordinates);
    text
        .SetPosition(new_coord)
        .SetOffset(svg::Point(settings_.stop_label_offset[0], settings_.stop_label_offset[1]))
        .SetFontSize(settings_.stop_label_font_size)
        .SetFontFamily("Verdana")
        .SetData(stop->name);
}

void MapRenderer::CreateBothBusNameAndBackground(svg::Text& text, svg::Point& screen_coord, std::string& bus_name) const {
    text
        .SetPosition(screen_coord)
        .SetOffset(svg::Point(settings_.bus_label_offset[0], settings_.bus_label_offset[1]))
        .SetFontSize(settings_.bus_label_font_size)
        .SetFontFamily("Verdana")
        .SetFontWeight("bold")
        .SetData(bus_name);
}

void MapRenderer::AddStop(svg::Document& doc, const SphereProjector& projector, const Stop* stop) const {
    svg::Circle circle;

    svg::Point new_coord = projector(stop->coordinates);

    doc.Add(circle
        .SetCenter(new_coord)
        .SetRadius(settings_.stop_radius)
        .SetFillColor("white"));
}

void MapRenderer::AddStopName(svg::Document& doc, svg::Text& stop_name) const {
    doc.Add(stop_name
        .SetFillColor("black"));
}

void MapRenderer::AddRouteName(svg::Document& doc, svg::Text& route_name, Color& bus_color) const {
    doc.Add(route_name
        .SetFillColor(bus_color));
}

void MapRenderer::AddBackground(svg::Document& doc, svg::Text& background) const {
    doc.Add(background
        .SetFillColor(settings_.underlayer_color)
        .SetStrokeColor(settings_.underlayer_color)
        .SetStrokeWidth(settings_.underlayer_width)
        .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
        .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND));
}

void MapRenderer::AddBusRoute(svg::Document& doc, svg::Polyline& bus_polyline, Color& bus_color) const {
    doc.Add(bus_polyline
        .SetFillColor(svg::NoneColor)
        .SetStrokeColor(bus_color)
        .SetStrokeWidth(settings_.line_width)
        .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
        .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND));
}

std::unordered_map<const Bus*, Color> MapRenderer::BuildColorMap(std::vector<const Bus*> buses) const {
    std::unordered_map<const Bus*, Color> color_map;
    
    if (settings_.color_palette.empty()) {
        return color_map;
    }
    
    std::sort(buses.begin(), buses.end(), SortBuses);
    size_t color_idx = 0;
    for (auto bus: buses) {
        if (bus->stops.empty()) {
            continue;
        }
        Color color = settings_.color_palette[color_idx % settings_.color_palette.size()];
        color_map[bus] = color;
        ++color_idx;
    }
    return color_map;
}

svg::Polyline MapRenderer::CreatePolyline(const Bus* bus, const SphereProjector& projector) const {
    svg::Polyline polyline;
    
    for (const Stop* stop : bus->stops) {
        svg::Point screen_coord = projector(stop->coordinates);
        polyline.AddPoint(screen_coord);
    }
    
    return polyline;
}

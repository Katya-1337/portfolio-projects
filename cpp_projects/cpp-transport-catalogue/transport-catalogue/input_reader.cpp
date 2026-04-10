#include "input_reader.h"

#include <algorithm>
#include <cassert>
#include <iterator>
#include <iostream>

namespace input_reader {

/**
 * Парсит строку вида "10.123,  -30.1837" и возвращает пару координат (широта, долгота)
 */
geo::Coordinates ParseCoordinates(std::string_view str) {
    static const double nan = std::nan("");

    auto not_space = str.find_first_not_of(' ');
    auto comma = str.find(',');

    if (comma == str.npos) {
        return {nan, nan};
    }

    auto not_space2 = str.find_first_not_of(' ', comma + 1);

    double lat = std::stod(std::string(str.substr(not_space, comma - not_space)));
    double lng = std::stod(std::string(str.substr(not_space2)));

    return {lat, lng};
}

/**
 * Удаляет пробелы в начале и конце строки
 */
std::string_view Trim(std::string_view string) {
    const auto start = string.find_first_not_of(' ');
    if (start == string.npos) {
        return {};
    }
    return string.substr(start, string.find_last_not_of(' ') + 1 - start);
}

/**
 * Разбивает строку string на n строк, с помощью указанного символа-разделителя delim
 */
std::vector<std::string_view> Split(std::string_view string, char delim) {
    std::vector<std::string_view> result;

    size_t pos = 0;
    while ((pos = string.find_first_not_of(' ', pos)) < string.length()) {
        auto delim_pos = string.find(delim, pos);
        if (delim_pos == string.npos) {
            delim_pos = string.size();
        }
        if (auto substr = Trim(string.substr(pos, delim_pos - pos)); !substr.empty()) {
            result.push_back(substr);
        }
        pos = delim_pos + 1;
    }

    return result;
}

/**
 * Парсит расстояния до соседних остановок из строки вида "3900m to Marushkino, 2000m to Rasskazovka"
 */
std::unordered_map<std::string, int> ParseDistances(std::string_view distances_str) {
    std::unordered_map<std::string, int> distances;
    
    if (distances_str.empty()) {
        return distances;
    }
    
    auto parts = Split(distances_str, ',');
    for (const auto& part : parts) {
        auto trimmed_part = Trim(part);
        if (trimmed_part.empty()) continue;
        
        // Ищем "m to "
        auto m_pos = trimmed_part.find("m to ");
        if (m_pos == std::string_view::npos) continue;
        
        // Извлекаем расстояние
        auto distance_str = Trim(trimmed_part.substr(0, m_pos));
        int distance = std::stoi(std::string(distance_str));
        
        // Извлекаем название остановки
        auto stop_name = Trim(trimmed_part.substr(m_pos + 5));
        if (!stop_name.empty()) {
            distances[std::string(stop_name)] = distance;
        }
    }
    
    return distances;
}

/**
 * Парсит маршрут.
 * Для кольцевого маршрута (A>B>C>A) возвращает массив названий остановок [A,B,C,A]
 * Для некольцевого маршрута (A-B-C-D) возвращает массив названий остановок [A,B,C,D,C,B,A]
 */
std::vector<std::string_view> ParseRoute(std::string_view route) {
    if (route.find('>') != route.npos) {
        return Split(route, '>');
    }

    auto stops = Split(route, '-');
    std::vector<std::string_view> results(stops.begin(), stops.end());
    results.insert(results.end(), std::next(stops.rbegin()), stops.rend());

    return results;
}

input_reader::CommandDescription ParseCommandDescription(std::string_view line) {
    auto colon_pos = line.find(':');
    if (colon_pos == line.npos) {
        return {};
    }

    auto space_pos = line.find(' ');
    if (space_pos >= colon_pos) {
        return {};
    }

    return {std::string(line.substr(0, space_pos)),
            std::string(line.substr(space_pos + 1, colon_pos - space_pos - 1)),
            std::string(line.substr(colon_pos + 1))};
}

void InputReader::ParseLine(std::string_view line) {
    auto command_description = ParseCommandDescription(line);
    if (command_description) {
        commands_.push_back(std::move(command_description));
    }
}

void InputReader::ApplyCommands(transport_catalogue::TransportCatalogue& catalogue) const {
    // Обрабатываем остановки
    for (const auto& command : commands_) {
        if (command.command == "Stop") {
            std::string name = std::string(Trim(command.id));
            std::string description = std::string(Trim(command.description));
            
            // Разделяем координаты и расстояния
            auto comma_pos = description.find(',');
            std::string coordinates_str = (comma_pos == std::string::npos) ? description : description.substr(0, comma_pos);
            
            // Добавляем остановку
            geo::Coordinates coords = ParseCoordinates(coordinates_str);
            transport_catalogue::Stop stop{name, coords};
            catalogue.AddStop(std::move(stop));
            
            // Добавляем расстояния, если есть
            if (comma_pos != std::string::npos) {
                std::string distances_str = description.substr(comma_pos + 1);
                auto distances = ParseDistances(distances_str);
                for (const auto& [stop_name, distance] : distances) {
                    catalogue.SetDistance(name, stop_name, distance);
                }
            }
        }
    }
    
    for (const auto& command : commands_) {
        if (command.command == "Bus") {
            std::string name = command.id;
            std::vector<std::string_view> stop_names = ParseRoute(command.description);
            
            transport_catalogue::Bus bus;
            bus.name = name;
            for (auto stop_name : stop_names) {
                const transport_catalogue::Stop* stop_ptr = catalogue.FindStop(stop_name);
                if (stop_ptr) {
                    bus.stops.push_back(stop_ptr);
                }
            }
            catalogue.AddBus(std::move(bus));
        }
    }
}

void InputReader::ReadBaseRequests(std::istream& input, transport_catalogue::TransportCatalogue& catalogue) {
    int base_request_count;
    input >> base_request_count >> std::ws;

    InputReader reader;
    for (int i = 0; i < base_request_count; ++i) {
        std::string line;
        std::getline(input, line);
        reader.ParseLine(line);
    }
    reader.ApplyCommands(catalogue);
}

} // namespace input_reader
#pragma once
#include <string>
#include <vector>

#include "geo.h"

/*
 * В этом файле вы можете разместить классы/структуры, которые являются частью предметной области (domain)
 * вашего приложения и не зависят от транспортного справочника. Например, Автобусные маршруты и Остановки.
 *
 * Их можно было бы разместить и в transport_catalogue.h, однако вынесение их в отдельный
 * заголовочный файл может оказаться полезным, когда дело дойдёт до визуализации карты маршрутов:
 * визуализатор карты (map_renderer) можно будет сделать независящим от транспортного справочника.
 *
 * Если структура вашего приложения не позволяет так сделать, просто оставьте этот файл пустым.
 *
 */

struct Stop {
    std::string name;
    geo::Coordinates coordinates;
};

struct PairHash {
    std::size_t operator()(const std::pair<const Stop*, const Stop*>& pair) const {
        std::hash<const void*> hasher;
        auto hash1 = hasher(pair.first);
        auto hash2 = hasher(pair.second);

        return hash1 ^ hash2;
    }
};

struct Bus {
    std::string name;
    std::vector<const Stop*> stops;
    bool is_roundtrip;
};

struct BusInfo {
    size_t stops_count;
    size_t unique_stops;
    double route_length;
    double curvature;
};
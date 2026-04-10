#pragma once
#include "transport_catalogue.h"
#include "map_renderer.h"
#include "transport_router.h"
#include <optional>
#include <unordered_set>
#include <vector>

using TransportCatalogue = transport_catalogue::TransportCatalogue;

/*
 * Здесь можно было бы разместить код обработчика запросов к базе, содержащего логику, которую не
 * хотелось бы помещать ни в transport_catalogue, ни в json reader.
 *
 * В качестве источника для идей предлагаем взглянуть на нашу версию обработчика запросов.
 * Вы можете реализовать обработку запросов способом, который удобнее вам.
 *
 * Если вы затрудняетесь выбрать, что можно было бы поместить в этот файл,
 * можете оставить его пустым.
 */

// Класс RequestHandler играет роль Фасада, упрощающего взаимодействие JSON reader-а
// с другими подсистемами приложения.
// См. паттерн проектирования Фасад: https://ru.wikipedia.org/wiki/Фасад_(шаблон_проектирования)

class RequestHandler {
public:
    // MapRenderer понадобится в следующей части итогового проекта
    RequestHandler(const TransportCatalogue& db, const std::vector<const Bus*>& buses = {},
                   const TransportRouter* router = nullptr)
        : db_(db), buses_(buses), router_(router) {}

    // Возвращает информацию о маршруте (запрос Bus)
    std::optional<BusInfo> GetBusStat(const std::string_view& bus_name) const;

    // Возвращает маршруты, проходящие через остановку
    std::optional<std::unordered_set<BusPtr>> GetBusesByStop(const std::string_view& stop_name) const;

    std::string RenderMapToString(const MapRenderer& renderer) const;

    // Возвращает маршрут между двумя остановками (запрос Route)
    std::optional<RouteResult> GetRoute(std::string_view from_stop, std::string_view to_stop) const;

private:
    // RequestHandler использует агрегацию объектов "Транспортный Справочник" и "Визуализатор Карты"
    const TransportCatalogue& db_;
    std::vector<const Bus*> buses_; // Список всех автобусов, собранный при загрузке
    const TransportRouter* router_ = nullptr;
};

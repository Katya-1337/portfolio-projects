#pragma once
#include "json.h"
#include "json_builder.h"
#include "transport_catalogue.h"
#include "request_handler.h"
#include "map_renderer.h"
#include "transport_router.h"
#include <iostream>
#include <vector>

/*
 * Здесь можно разместить код наполнения транспортного справочника данными из JSON,
 * а также код обработки запросов к базе и формирование массива ответов в формате JSON
 */

namespace json_reader {

    // Структура для хранения информации о расстояниях между остановками
    struct DistanceInfo {
        std::string from;
        std::string to;
        double distance;
    };

    class JSONReader {
    public:
        explicit JSONReader(transport_catalogue::TransportCatalogue& catalogue)
            : catalogue_(catalogue) {}

        // Загружает данные из JSON в транспортный справочник
        // Возвращает список всех загруженных автобусов
        std::vector<const Bus*> LoadData(const json::Node& root);

        // Обрабатывает запросы и возвращает JSON-массив ответов
        json::Array ProcessRequests(const json::Node& root, const RequestHandler& handler, const MapRenderer& renderer);

        // Парсит настройки рендеринга из JSON
        RenderSettings ParseRenderSettings(const json::Node& root);

        // Парсит настройки маршрутизации из JSON (routing_settings)
        RoutingSettings ParseRoutingSettings(const json::Node& root);

    private:
        // Загружает все остановки из массива base_requests и устанавливает расстояния между ними
        void LoadStops(const json::Array& base_requests);

        // Загружает все автобусы из массива base_requests
        // Возвращает список указателей на загруженные автобусы
        std::vector<const Bus*> LoadBuses(const json::Array& base_requests);

        void ProcessBusRequest(const json::Dict& request_dict, const RequestHandler& handler, json::Builder& builder);

        void ProcessStopRequest(const json::Dict& request_dict, const RequestHandler& handler, json::Builder& builder);

        void ProcessMapRequest(const json::Dict& request_dict, const RequestHandler& handler, const MapRenderer& renderer, json::Builder& builder);

        void ProcessRouteRequest(const json::Dict& request_dict, const RequestHandler& handler, json::Builder& builder);

        transport_catalogue::TransportCatalogue& catalogue_;
    };

} // namespace json_reader
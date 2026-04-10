#include "json.h"
#include "json_reader.h"
#include "transport_catalogue.h"
#include "request_handler.h"
#include "map_renderer.h"
#include "transport_router.h"
#include <iostream>

using namespace std;

    /*
     * Примерная структура программы:
     *
     * Считать JSON из stdin
     * Построить на его основе JSON базу данных транспортного справочника
     * Выполнить запросы к справочнику, находящиеся в массива "stat_requests", построив JSON-массив
     * с ответами Вывести в stdout ответы в виде JSON
     */
     
int main() {
    // Считать JSON из stdin
    json::Document doc = json::Load(cin);
    
    // Построить на его основе базу данных транспортного справочника
    transport_catalogue::TransportCatalogue catalogue;
    json_reader::JSONReader reader(catalogue);
    
    std::vector<const Bus*> buses = reader.LoadData(doc.GetRoot());
    
    // Парсим настройки рендеринга и маршрутизации
    RenderSettings render_settings = reader.ParseRenderSettings(doc.GetRoot());
    RoutingSettings routing_settings = reader.ParseRoutingSettings(doc.GetRoot());
    
    // Маршрутизатор (граф + поиск кратчайшего пути)
    TransportRouter router(catalogue, routing_settings, buses);
    
    // Создать обработчик запросов
    RequestHandler handler(catalogue, buses, &router);
    
    // Создать визуализатор карты с настройками из JSON
    MapRenderer renderer(render_settings);
    
    // Выполнить запросы к справочнику, находящиеся в массиве "stat_requests"
    json::Array responses = reader.ProcessRequests(doc.GetRoot(), handler, renderer);
    
    // Вывести в stdout ответы в виде JSON
    json::Print(json::Document(responses), cout);
    
    return 0;
}
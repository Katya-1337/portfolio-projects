#include "stat_reader.h"
#include <iostream>
#include <iomanip>

using namespace std;


namespace stat_reader {
void ParseAndPrintStat(const transport_catalogue::TransportCatalogue& transport_catalogue, string_view request, ostream& output) {
    auto space_pos = request.find(' ');
    string_view request_type = request.substr(0, space_pos);
    string_view name = request.substr(space_pos + 1);
    
    if (request_type == "Bus") {
        const transport_catalogue::Bus* bus = transport_catalogue.FindBus(name);
        if (!bus) {
            output << "Bus " << name << ": not found" << endl;
            return;
        }
        auto info = transport_catalogue.GetBusInfo(name);
        output << "Bus " << name << ": " << info.stops_count << " stops on route, " << info.unique_stops << " unique stops, " << setprecision(6) << info.route_length << " route length, " << setprecision(6) << info.curvature << " curvature" << endl;
              
    } else if (request_type == "Stop") {
        const transport_catalogue::Stop* stop = transport_catalogue.FindStop(name);
        if (!stop) {
            output << "Stop " << name << ": not found" << endl;
            return;
        }
        auto buses = transport_catalogue.GetStopInfo(name);
        if (buses.empty()) {
            output << "Stop " << name << ": no buses" << endl;
        } else {
            output << "Stop " << name << ": buses";
            for (auto bus : buses) {
                output << " " << bus;
            }
            output << endl;
        }
    } else {
        output << "Unknown request type: " << request_type << endl;
    }
}

void ProcessStatRequests(istream& input, ostream& output, const transport_catalogue::TransportCatalogue& catalogue) {
    int stat_request_count;
    input >> stat_request_count >> ws;
    
    for (int i = 0; i < stat_request_count; ++i) {
        string line;
        getline(input, line);
        ParseAndPrintStat(catalogue, line, output);
    }
}

} // namespace stat_reader
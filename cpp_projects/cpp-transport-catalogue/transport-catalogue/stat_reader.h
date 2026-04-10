#pragma once
#include "transport_catalogue.h"
#include <iosfwd>
#include <string_view>
#include <istream>

namespace stat_reader {

void ParseAndPrintStat(const transport_catalogue::TransportCatalogue& tansport_catalogue, std::string_view request, std::ostream& output);

void ProcessStatRequests(std::istream& input, std::ostream& output, const transport_catalogue::TransportCatalogue& catalogue);

} // namespace stat_reader
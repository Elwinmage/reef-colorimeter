// Small helpers of the page relayed by Home Assistant (see page_request in
// reef_colorimeter.h): no dependency, tested on the host.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace colorcore {

// "/api/calibration?test=red-sea-nitrate" cut into its path and query
struct RelayPath {
  std::string url;
  std::string query;
  // Value of a parameter, percent-decoded; "" when it is not there
  std::string param(const std::string &name) const;
};

RelayPath parse_path(const std::string &path);

std::string base64(const uint8_t *data, size_t len);

}  // namespace colorcore

// Firmware version comparison, shared by the OTA client and the host tests.
#pragma once

#include <string>

namespace colorcore {

// "1.2.3" or "v1.2.3" -> true; "0.0.0-dev", "1.2.3-4-gabc", "abc1234" -> false
bool is_release(const std::string &v);
// <0, 0, >0 like strcmp; only meaningful between releases
int compare_versions(const std::string &a, const std::string &b);

}  // namespace colorcore

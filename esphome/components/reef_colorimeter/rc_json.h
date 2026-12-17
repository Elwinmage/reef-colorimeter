// ArduinoJson, with the build options of ESPHome when built by ESPHome
#pragma once

#if __has_include("esphome/components/json/json_util.h")
#include "esphome/components/json/json_util.h"
#else
#include <ArduinoJson.h>
#endif

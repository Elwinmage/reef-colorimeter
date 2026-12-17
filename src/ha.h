// Home Assistant: a measurement is recorded with the water_test action of the
// reeftank integration, through the REST API and a long-lived access token.
#pragma once

#include <Arduino.h>

namespace ha {

bool configured();  // URL, token and aquarium set
// reeftank.water_test(aquarium, parameter, value). Returns the HTTP status.
int send_water_test(const String &parameter, float value, String &error);
// Checks the URL and the token (GET /api/). Returns the HTTP status.
int check(String &message);

}  // namespace ha

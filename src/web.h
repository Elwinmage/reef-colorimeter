// Web page and JSON API (port 80). With an admin password set, every
// request needs HTTP basic authentication (user "admin").
#pragma once

namespace web {

void begin();
void loop();
// A measurement asked by the button or by a wake-up, run from loop()
void request_measure();

}  // namespace web

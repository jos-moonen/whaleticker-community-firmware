#pragma once
#include <ESP8266WebServer.h>
#include "settings_page_gzip.h"

// Keep the coin picker in the application image so an OTA update also replaces it.
inline void registerSettingsPage(ESP8266WebServer& server)
{
    const auto serve = [&server]() {
        server.sendHeader(F("Access-Control-Allow-Origin"), F("*"));
        server.sendHeader(F("Content-Encoding"), F("gzip"));
        server.sendHeader(F("Cache-Control"), F("no-store"));
        if (server.method() == HTTP_HEAD) {
            server.setContentLength(sizeof(settingsPageGzip));
            server.send(200, F("text/html; charset=utf-8"), "");
            return;
        }
        server.send_P(200, PSTR("text/html; charset=utf-8"),
            reinterpret_cast<PGM_P>(settingsPageGzip), sizeof(settingsPageGzip));
    };
    server.on("/", serve);
    server.on("/settings.html", serve);
}

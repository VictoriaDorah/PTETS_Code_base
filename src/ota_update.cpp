#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include "../include/ota_update.h"
#include "../include/pwm_control.h"

#if __has_include("../include/secrets.h")
#include "../include/secrets.h"
#else
#warning "include/secrets.h not found - using secrets_example.h defaults. Copy and edit it before deploying."
#include "../include/secrets_example.h"
#endif

static WebServer server(80);
static bool uploadAuthorized = false;

static const char UPLOAD_PAGE[] =
    "<!doctype html><html><head><meta name='viewport' content='width=device-width'>"
    "<title>PTETS firmware update</title></head><body style='font-family:sans-serif'>"
    "<h2>PTETS firmware update</h2>"
    "<p>Heaters switch off as soon as the upload starts. The board reboots when done.</p>"
    "<form method='POST' action='/update' enctype='multipart/form-data'>"
    "<input type='file' name='firmware' accept='.bin'> "
    "<input type='submit' value='Flash'></form></body></html>";

static void heatersOffForUpdate() {
    setHeaterDuty(0);   // PWM 0% + relay to "load off"
}

static void setupWebUpdater() {
    server.on("/", HTTP_GET, []() {
        if (!server.authenticate(OTA_USER, OTA_PASSWORD)) return server.requestAuthentication();
        server.send(200, "text/html", UPLOAD_PAGE);
    });

    server.on("/update", HTTP_POST,
        // Runs after the upload finishes
        []() {
            if (!uploadAuthorized) return server.requestAuthentication();
            bool ok = !Update.hasError();
            server.sendHeader("Connection", "close");
            server.send(200, "text/plain", ok ? "Update OK, rebooting..." : "Update FAILED, see serial log");
            if (ok) {
                delay(500);
                ESP.restart();
            }
        },
        // Runs for each chunk of the uploaded file
        []() {
            HTTPUpload& up = server.upload();
            if (up.status == UPLOAD_FILE_START) {
                uploadAuthorized = server.authenticate(OTA_USER, OTA_PASSWORD);
                if (!uploadAuthorized) return;
                heatersOffForUpdate();
                Serial.printf("OTA(web): receiving %s\n", up.filename.c_str());
                if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
            } else if (!uploadAuthorized) {
                return;
            } else if (up.status == UPLOAD_FILE_WRITE) {
                if (Update.write(up.buf, up.currentSize) != up.currentSize) Update.printError(Serial);
            } else if (up.status == UPLOAD_FILE_END) {
                if (Update.end(true)) Serial.printf("OTA(web): %u bytes written\n", (unsigned)up.totalSize);
                else Update.printError(Serial);
            } else if (up.status == UPLOAD_FILE_ABORTED) {
                Update.abort();
                Serial.println("OTA(web): upload aborted");
            }
        });

    server.begin();
}

static void setupArduinoOTA() {
    ArduinoOTA.setHostname("ptets");
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.onStart([]() {
        heatersOffForUpdate();
        Serial.println("OTA(IDE): start");
    });
    ArduinoOTA.onEnd([]() { Serial.println("OTA(IDE): done, rebooting"); });
    ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA(IDE): error %u\n", e); });
    ArduinoOTA.begin();
}

void initializeOTA() {
    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(OTA_AP_SSID, OTA_AP_PASSWORD)) {
        Serial.println("OTA: failed to start Wi-Fi AP");
        return;
    }
    // Lower TX power: the AP only needs to reach a phone next to the board,
    // and full-power TX bursts (~300 mA spikes) make brownouts more likely.
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    Serial.printf("OTA: AP \"%s\" up, browse to http://%s\n",
                  OTA_AP_SSID, WiFi.softAPIP().toString().c_str());
    setupWebUpdater();
    setupArduinoOTA();
}

void handleOTA() {
    ArduinoOTA.handle();
    server.handleClient();
}

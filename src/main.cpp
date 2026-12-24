#include <Arduino.h>

#include "ble_scanner.h"
#include "log_manager.h"
#include "storage.h"
#include "web_server.h"
#include "wifi_manager.h"

void setup() {
    Serial.begin(115200);
    delay(1000);

    initializeStorage();
    initializeWifiAccessPoint();
    initializeLogManager();
    initializeBleScanner();
    initializeWebServer();

    Serial.println("Web server started.");
}

void loop() {
    handleWebServerClient();
}

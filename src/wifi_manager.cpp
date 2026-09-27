#include "wifi_manager.h"

#include <Arduino.h>
#include <WiFi.h>

#include "config.h"
#include "secrets.h"

void initializeWifiAccessPoint() {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_PASSWORD);

    Serial.println();
    Serial.println("=== Sentinel32 ===");
    Serial.print("AP IP: ");
    Serial.println(WiFi.softAPIP());
}

std::vector<WifiNetwork> scanWifiNetworks() {
    std::vector<WifiNetwork> networks;
    const int networkCount = WiFi.scanNetworks();
    networks.reserve(networkCount > 0 ? networkCount : 0);

    for (int index = 0; index < networkCount; ++index) {
        WifiNetwork network;
        network.ssid = WiFi.SSID(index);
        network.bssid = WiFi.BSSIDstr(index);
        network.rssi = WiFi.RSSI(index);
        network.channel = WiFi.channel(index);
        network.security = WiFi.encryptionType(index) == WIFI_AUTH_OPEN
            ? "Open"
            : "Secured";
        network.status = "Unknown";
        networks.push_back(network);
    }

    WiFi.scanDelete();
    return networks;
}
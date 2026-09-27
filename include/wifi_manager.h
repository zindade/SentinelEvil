#pragma once

#include <Arduino.h>
#include <vector>

struct WifiNetwork {
    String ssid;
    String bssid;
    int rssi;
    int channel;
    String security;
    String status;
};

void initializeWifiAccessPoint();
std::vector<WifiNetwork> scanWifiNetworks();
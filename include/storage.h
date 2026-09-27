#pragma once

#include <Arduino.h>

struct TrustedNetwork {
    String ssid;
    String bssid;
};

void initializeStorage();
TrustedNetwork loadTrustedNetwork();
void saveTrustedNetwork(const String& ssid, const String& bssid);
void clearTrustedNetwork();
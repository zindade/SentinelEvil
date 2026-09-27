#include "storage.h"

#include <Preferences.h>

namespace {
Preferences preferences;
}

void initializeStorage() {
    preferences.begin("sentinel32", false);
}

TrustedNetwork loadTrustedNetwork() {
    TrustedNetwork network;
    network.ssid = preferences.getString("ssid", "");
    network.bssid = preferences.getString("bssid", "");
    return network;
}

void saveTrustedNetwork(const String& ssid, const String& bssid) {
    String savedSSID = ssid;
    String savedBSSID = bssid;
    savedSSID.trim();
    savedBSSID.trim();

    preferences.putString("ssid", savedSSID);
    preferences.putString("bssid", savedBSSID);
}

void clearTrustedNetwork() {
    preferences.remove("ssid");
    preferences.remove("bssid");
}
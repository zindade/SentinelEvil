#pragma once

#include <Arduino.h>
#include <vector>

#include "wifi_manager.h"

struct SecurityResult {
    int riskScore;
    String status;
    String reason;
    int unknownNetworks;
};

SecurityResult analyzeSecurity(
    const std::vector<WifiNetwork>& networks,
    const String& trustedSSID,
    const String& trustedBSSID);
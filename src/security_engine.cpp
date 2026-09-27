#include "security_engine.h"

#include "config.h"

SecurityResult analyzeSecurity(
    const std::vector<WifiNetwork>& networks,
    const String& trustedSSID,
    const String& trustedBSSID) {
    SecurityResult result{0, "NOT SCANNED", "", 0};
    bool trustedFound = false;
    bool suspiciousBSSID = false;

    for (const WifiNetwork& network : networks) {
        if (network.ssid == trustedSSID) {
            if (network.bssid.equalsIgnoreCase(trustedBSSID)) {
                trustedFound = true;
            } else {
                suspiciousBSSID = true;
                result.riskScore += SUSPICIOUS_BSSID_RISK;
                result.reason = "Trusted SSID found with different BSSID";
            }
        } else {
            ++result.unknownNetworks;
        }
    }

    if (suspiciousBSSID) {
        result.status = "SUSPICIOUS";
    } else if (trustedFound) {
        result.status = "NORMAL";
    } else {
        result.status = "TRUSTED NETWORK NOT FOUND";
        result.riskScore += TRUSTED_NETWORK_NOT_FOUND_RISK;
        result.reason = "Trusted network not found";
    }

    if (result.riskScore > MAX_RISK_SCORE) {
        result.riskScore = MAX_RISK_SCORE;
    }

    return result;
}
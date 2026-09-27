#include "web_server.h"

#include <WebServer.h>

#include "ble_scanner.h"
#include "config.h"
#include "security_engine.h"
#include "storage.h"
#include "wifi_manager.h"

namespace {
struct DashboardState {
    TrustedNetwork trustedNetwork;
    SecurityResult security{0, "NOT SCANNED", "", 0};
    String lastAlert = "No alerts yet";
    std::vector<WifiNetwork> wifiNetworks;
    std::vector<BleDevice> bleDevices;
    bool wifiScanCompleted = false;
    bool bleScanCompleted = false;
};

WebServer server(WEB_SERVER_PORT);
DashboardState dashboard;

String htmlHeader() {
    return R"rawliteral(

<!DOCTYPE html>

<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Sentinel32</title>

<style>

body {
    font-family: Arial;
    background: #0f172a;
    color: white;
    margin: 0;
    padding: 20px;
}

.container {
    max-width: 900px;
    margin: auto;
}

.card {
    background: #1e293b;
    padding: 20px;
    margin-bottom: 20px;
    border-radius: 12px;
}

h1 {
    color: #38bdf8;
}

button {
    padding: 12px 18px;
    margin: 5px;
    border: none;
    border-radius: 8px;
    cursor: pointer;
    font-size: 16px;
}

input {
    padding: 10px;
    margin: 5px;
    width: 90%;
    border-radius: 6px;
    border: none;
}

.normal {
    color: #22c55e;
}

.warning {
    color: #eab308;
}

.danger {
    color: #ef4444;
}

table {
    width: 100%;
    border-collapse: collapse;
}

td, th {
    padding: 8px;
    border-bottom: 1px solid #475569;
}

</style>

</head>

<body>

<div class="container">

<h1>Sentinel32</h1>

<p>ESP32 Wireless Security Monitor</p>

)rawliteral";
}

String wifiResultsHtml() {
    String results = "<table>";
    results +=
        "<tr>"
        "<th>SSID</th>"
        "<th>BSSID</th>"
        "<th>RSSI</th>"
        "<th>Channel</th>"
        "<th>Status</th>"
        "</tr>";

    for (const WifiNetwork& network : dashboard.wifiNetworks) {
        results += "<tr>";
        results += "<td>" + network.ssid + "</td>";
        results += "<td>" + network.bssid + "</td>";
        results += "<td>" + String(network.rssi) + " dBm</td>";
        results += "<td>" + String(network.channel) + "</td>";
        results += "<td>" + network.status + "</td>";
        results += "</tr>";
    }

    results += "</table>";
    return results;
}

String bleResultsHtml() {
    String results = "<table>";
    results +=
        "<tr>"
        "<th>MAC</th>"
        "<th>RSSI</th>"
        "<th>Last Seen</th>"
        "</tr>";

    for (const BleDevice& device : dashboard.bleDevices) {
        results += "<tr>";
        results += "<td>" + device.address + "</td>";
        results += "<td>" + String(device.rssi) + " dBm</td>";
        results += "<td>" + String(device.lastSeen) + " sec uptime</td>";
        results += "</tr>";
    }

    results += "</table>";
    return results;
}

void handleRoot() {
    String page = htmlHeader();
    page += "<div class='card'>";
    page += "<h2>Security Status</h2>";

    if (dashboard.security.status == "NORMAL") {
        page += "<h2 class='normal'>NORMAL</h2>";
    } else if (dashboard.security.status == "SUSPICIOUS") {
        page += "<h2 class='danger'>SUSPICIOUS</h2>";
    } else {
        page += "<h2 class='warning'>";
        page += dashboard.security.status;
        page += "</h2>";
    }

    page += "<p><strong>Risk:</strong> ";
    page += String(dashboard.security.riskScore);
    page += " / 100</p>";
    page += "<p><strong>Wi-Fi Networks:</strong> ";
    page += String(dashboard.wifiNetworks.size());
    page += "</p>";
    page += "<p><strong>Unknown:</strong> ";
    page += String(dashboard.security.unknownNetworks);
    page += "</p>";
    page += "</div>";

    page += "<div class='card'>";
    page += "<h2>Trusted Network</h2>";
    page += "<form action='/save' method='POST'>";
    page += "<label>SSID</label><br>";
    page += "<input name='ssid' value='";
    page += dashboard.trustedNetwork.ssid;
    page += "'>";
    page += "<br><br>";
    page += "<label>BSSID</label><br>";
    page += "<input name='bssid' value='";
    page += dashboard.trustedNetwork.bssid;
    page += "'>";
    page += "<br><br>";
    page += "<button type='submit'>Save Network</button>";
    page += "</form>";
    page += "</div>";

    page += "<div class='card'>";
    page += "<h2>Actions</h2>";
    page += "<a href='/scanwifi'><button>Scan Wi-Fi</button></a>";
    page += "<a href='/scanble'><button>Scan BLE</button></a>";
    page += "</div>";

    page += "<div class='card'>";
    page += "<h2>Recent Alert</h2>";
    page += "<p>";
    page += dashboard.lastAlert;
    page += "</p>";
    page += "</div>";

    if (dashboard.wifiScanCompleted) {
        page += "<div class='card'>";
        page += "<h2>Wi-Fi Networks</h2>";
        page += wifiResultsHtml();
        page += "</div>";
    }

    if (dashboard.bleScanCompleted) {
        page += "<div class='card'>";
        page += "<h2>BLE Devices</h2>";
        page += bleResultsHtml();
        page += "</div>";
    }

    page += "</div></body></html>";
    server.send(200, "text/html", page);
}

void handleSave() {
    if (server.hasArg("ssid") && server.hasArg("bssid")) {
        dashboard.trustedNetwork.ssid = server.arg("ssid");
        dashboard.trustedNetwork.bssid = server.arg("bssid");
        dashboard.trustedNetwork.ssid.trim();
        dashboard.trustedNetwork.bssid.trim();

        saveTrustedNetwork(
            dashboard.trustedNetwork.ssid,
            dashboard.trustedNetwork.bssid);
        dashboard.lastAlert = "Trusted network configuration updated.";
    }

    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
}

void handleWiFiScan() {
    dashboard.wifiNetworks = scanWifiNetworks();

    for (WifiNetwork& network : dashboard.wifiNetworks) {
        if (network.ssid == dashboard.trustedNetwork.ssid) {
            network.status = network.bssid.equalsIgnoreCase(
                dashboard.trustedNetwork.bssid)
                ? "TRUSTED"
                : "UNKNOWN BSSID";
        }
    }

    dashboard.security = analyzeSecurity(
        dashboard.wifiNetworks,
        dashboard.trustedNetwork.ssid,
        dashboard.trustedNetwork.bssid);
    dashboard.wifiScanCompleted = true;

    if (dashboard.security.status == "SUSPICIOUS") {
        dashboard.lastAlert = dashboard.security.reason;
    }

    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
}

void handleBLEScan() {
    dashboard.bleDevices = scanBleDevices();
    dashboard.bleScanCompleted = true;

    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "");
}
}

void initializeWebServer() {
    dashboard.trustedNetwork = loadTrustedNetwork();

    server.on("/", handleRoot);
    server.on("/save", HTTP_POST, handleSave);
    server.on("/scanwifi", handleWiFiScan);
    server.on("/scanble", handleBLEScan);
    server.onNotFound([]() {
        Serial.print("404: ");
        Serial.println(server.uri());
        server.send(404, "text/plain", "Not Found");
    });

    server.begin();
}

void handleWebServerClient() {
    server.handleClient();
}
#include "web_server.h"

#include <WebServer.h>

#include "ble_scanner.h"
#include "config.h"
#include "device_manager.h"
#include "log_manager.h"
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
const String currentUser = "LOCAL";

String htmlEscape(const String& input) {
    String output;
    output.reserve(input.length() + 16);
    for (size_t i = 0; i < input.length(); ++i) {
        switch (input[i]) {
            case '&': output += "&amp;"; break;
            case '<': output += "&lt;"; break;
            case '>': output += "&gt;"; break;
            case '"': output += "&quot;"; break;
            case '\'': output += "&#39;"; break;
            default: output += input[i]; break;
        }
    }
    return output;
}

String jsonEscape(const String& input) {
    String output;
    for (size_t i = 0; i < input.length(); ++i) {
        const char c = input[i];
        if (c == '"' || c == '\\') output += '\\';
        if (static_cast<uint8_t>(c) < 0x20) continue;
        output += c;
    }
    return output;
}

String pageStart(const String& title, bool authenticated) {
    String page = "<!doctype html><html><head><meta name='viewport' content='width=device-width,initial-scale=1'>";
    page += "<meta name='theme-color' content='#07111f'>";
    page += "<title>Sentinel32 - " + htmlEscape(title) + "</title><style>";
    page += "*{box-sizing:border-box}body{font-family:system-ui,-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;background:#07111f;color:#e5edf7;margin:0;padding:20px 16px 40px}.container{width:100%;max-width:880px;margin:0 auto}";
    page += ".topbar{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:4px 2px 18px}.brand{margin:0;color:#e7f6ff;font-size:20px;letter-spacing:1.6px}.tagline{margin:3px 0 0;color:#8596aa;font-size:12px}.local-tag,.nav a{border:1px solid #21354d;background:#0d1b2c;color:#a8c0d8;border-radius:999px;padding:8px 11px;font-size:11px;text-decoration:none;white-space:nowrap}";
    page += ".nav{display:flex;gap:8px;overflow-x:auto;padding:2px 0 12px;scrollbar-width:none}.nav a{font-size:12px}.nav a:focus-visible,button:focus-visible,a:focus-visible,input:focus-visible{outline:3px solid #6ee7d8;outline-offset:3px}";
    page += ".card{background:linear-gradient(145deg,#102033,#0c1929);border:1px solid #1e344c;padding:18px;margin:12px 0;border-radius:18px;box-shadow:0 12px 28px #0002}h1,h2,h3,p{margin-top:0}h2{font-size:20px;line-height:1.2;margin-bottom:8px;color:#edf7ff}.card p{color:#9eafc2;line-height:1.55}.hero{padding:22px;border-radius:22px;background:radial-gradient(circle at 90% 0,#15445a 0,transparent 42%),linear-gradient(140deg,#10253a,#0c1726);border:1px solid #24445a;margin:8px 0 16px}.eyebrow{font-size:10px;letter-spacing:1.7px;color:#6ee7d8;font-weight:700;margin-bottom:9px}.hero h2{font-size:27px;margin:0 0 8px}.hero p{margin:0 0 18px;color:#a8b8c8;font-size:14px}";
    page += ".scan-btn{display:flex;align-items:center;justify-content:space-between;gap:12px;width:100%;min-height:56px;padding:14px 16px;border:0;border-radius:14px;background:#58e0cb;color:#06201f;font-size:15px;font-weight:750;box-shadow:0 8px 20px #2dd4bf33;cursor:pointer}.scan-btn:active{transform:translateY(1px)}.scan-btn:disabled{opacity:.72}.scan-hint{font-size:11px;font-weight:600;opacity:.72}.scan-state{min-height:18px;margin:10px 2px 0!important;font-size:12px!important;color:#6ee7d8!important}";
    page += ".summary-row{display:flex;gap:8px;flex-wrap:wrap;margin:15px 0}.summary-chip{display:inline-flex;align-items:center;gap:6px;padding:8px 10px;border:1px solid #233b53;border-radius:12px;background:#0b1725;color:#b9c9d9;font-size:12px}.summary-chip strong{color:#f4f9ff;font-size:14px}.device-list{display:grid;grid-template-columns:1fr;gap:10px}.device-card{min-width:0;padding:15px;border-radius:15px;border:1px solid #223950;background:#0b1725}.device-head{display:flex;justify-content:space-between;align-items:flex-start;gap:10px}.device-name{min-width:0;overflow-wrap:anywhere;margin:0;color:#f2f7fc;font-size:15px;font-weight:700}.device-sub{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;color:#90a4b9;font-size:11px;margin:5px 0 0;overflow-wrap:anywhere}";
    page += ".status-pill{display:inline-block;flex:0 0 auto;padding:5px 8px;border-radius:999px;background:#1a2938;color:#adbdcc;font-size:10px;font-weight:750;letter-spacing:.3px}.status-good{background:#123a35;color:#7ce6c8}.status-warn{background:#42331c;color:#ffd27b}.status-alert{background:#48252d;color:#ff9aa7}.device-stats{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:7px;margin-top:14px}.stat{min-width:0;padding:9px;border-radius:11px;background:#101f30}.stat-label{display:block;color:#758ba1;font-size:9px;text-transform:uppercase;letter-spacing:.7px;margin-bottom:4px}.stat-value{display:block;color:#dce8f3;font-size:12px;font-weight:650;overflow-wrap:anywhere}.signal-line{display:flex;align-items:center;gap:8px;margin-top:12px}.signal-track{height:5px;flex:1;background:#213146;border-radius:9px;overflow:hidden}.signal-fill{display:block;height:100%;border-radius:9px;background:linear-gradient(90deg,#35cdb9,#8ce8bf)}.signal-label{min-width:58px;text-align:right;font-size:11px;color:#a9bacb}";
    page += ".empty-state{text-align:center;padding:26px 15px;border:1px dashed #294158;border-radius:15px;color:#a3b4c6}.empty-mark{display:grid;place-items:center;width:42px;height:42px;margin:0 auto 10px;border-radius:14px;background:#12263a;color:#67dfd0;font-size:21px}.empty-state strong{display:block;color:#e1ebf5;margin-bottom:5px}.empty-state p{margin:0;font-size:13px}.section-title{display:flex;justify-content:space-between;align-items:center;gap:10px;margin:3px 2px 12px}.section-title h2{margin:0}.section-note{color:#8599ad;font-size:11px}.table-wrap{overflow-x:auto}table{width:100%;border-collapse:collapse;overflow-wrap:anywhere}td,th{padding:8px;border-bottom:1px solid #294158;text-align:left}a{color:#75dccc}input{padding:12px;margin:6px 0;width:min(95%,420px);border:1px solid #294158;border-radius:10px;background:#0b1725;color:#eef6fc}button{font:inherit}";
    page += ".normal{color:#22c55e}.warning{color:#eab308}.danger{color:#ef4444}@media(min-width:640px){body{padding:28px 24px 48px}.device-list{grid-template-columns:repeat(2,minmax(0,1fr))}.hero{padding:28px}.hero h2{font-size:31px}}@media(max-width:380px){body{padding:14px 11px 30px}.local-tag{font-size:9px;padding:7px 8px}.hero{padding:18px}.hero h2{font-size:24px}.device-card{padding:12px}.device-stats{gap:5px}.stat{padding:8px}.stat-value{font-size:11px}}@media(prefers-reduced-motion:reduce){*,*:before,*:after{scroll-behavior:auto!important;transition:none!important}}</style></head><body><main class='container'>";
    page += "<header class='topbar'><div><h1 class='brand'>SENTINEL32</h1><p class='tagline'>Wireless security monitor</p></div><span class='local-tag'>ESP32 · LOCAL</span></header>";
    if (authenticated) {
        page += "<nav class='nav' aria-label='Main navigation'><a href='/siem'>SIEM</a><a href='/siem/logs'>Logs</a><a href='/siem/devices'>Devices</a>";
        page += "<a href='/siem/sessions'>Sessions</a><a href='/wifi'>Wi-Fi</a><a href='/ble'>Bluetooth</a><a href='/siem/settings'>Settings</a>";
        page += "</nav>";
    }
    return page;
}

void sendPage(const String& title, const String& body) {
    String page = pageStart(title, true);
    page += body + "</main></body></html>";
    server.send(200, "text/html; charset=utf-8", page);
}

String wifiResultsHtml() {
    String results = "<div class='device-list'>";
    for (const WifiNetwork& network : dashboard.wifiNetworks) {
        int signal = (network.rssi + 100) * 100 / 70;
        if (signal < 0) signal = 0;
        if (signal > 100) signal = 100;
        String statusClass = "status-pill";
        if (network.status == "TRUSTED") statusClass += " status-good";
        else if (network.status == "UNKNOWN BSSID") statusClass += " status-alert";
        else if (network.status == "Unknown") statusClass += " status-warn";

        results += "<article class='device-card'><div class='device-head'><div><h3 class='device-name'>";
        results += network.ssid.isEmpty() ? "Hidden network" : htmlEscape(network.ssid);
        results += "</h3><p class='device-sub'>" + htmlEscape(network.bssid) + "</p></div><span class='";
        results += statusClass + "'>" + htmlEscape(network.status) + "</span></div>";
        results += "<div class='device-stats'><div class='stat'><span class='stat-label'>Channel</span><span class='stat-value'>";
        results += String(network.channel) + "</span></div><div class='stat'><span class='stat-label'>Security</span><span class='stat-value'>";
        results += htmlEscape(network.security) + "</span></div><div class='stat'><span class='stat-label'>Signal</span><span class='stat-value'>";
        results += String(network.rssi) + " dBm</span></div></div><div class='signal-line'><div class='signal-track' role='progressbar' aria-label='Signal strength' aria-valuemin='0' aria-valuemax='100' aria-valuenow='";
        results += String(signal) + "'><span class='signal-fill' style='width:" + String(signal) + "%'></span></div><span class='signal-label'>";
        results += String(signal) + "% signal</span></div></article>";
    }
    return results + "</div>";
}

String bleResultsHtml() {
    String results = "<div class='device-list'>";
    for (const BleDevice& device : dashboard.bleDevices) {
        int signal = (device.rssi + 100) * 100 / 70;
        if (signal < 0) signal = 0;
        if (signal > 100) signal = 100;
        results += "<article class='device-card'><div class='device-head'><div><h3 class='device-name'>BLE device</h3><p class='device-sub'>";
        results += htmlEscape(device.address) + "</p></div><span class='status-pill status-good'>SEEN</span></div>";
        results += "<div class='device-stats'><div class='stat'><span class='stat-label'>RSSI</span><span class='stat-value'>";
        results += String(device.rssi) + " dBm</span></div><div class='stat'><span class='stat-label'>Signal</span><span class='stat-value'>";
        results += String(signal) + "%</span></div><div class='stat'><span class='stat-label'>Last seen</span><span class='stat-value'>";
        results += String(device.lastSeen) + " sec</span></div></div><div class='signal-line'><div class='signal-track' role='progressbar' aria-label='Signal strength' aria-valuemin='0' aria-valuemax='100' aria-valuenow='";
        results += String(signal) + "'><span class='signal-fill' style='width:" + String(signal) + "%'></span></div><span class='signal-label'>Signal</span></div></article>";
    }
    return results + "</div>";
}

void handleSiemDashboard() {
    String body = "<section class='card'><h2>Mini SIEM Dashboard</h2><table>";
    body += "<tr><th>Indicator</th><th>Value</th></tr><tr><td>Connected devices</td><td>";
    body += String(connectedDeviceCount()) + "</td></tr><tr><td>Web authentication</td><td>Disabled</td></tr>";
    body += "<tr><td>Security alerts</td><td>" + String(securityAlertCount()) + "</td></tr>";
    body += "<tr><td>Uptime</td><td>" + String(millis() / 3600000UL) + "h " + String((millis() / 60000UL) % 60) + "min</td></tr></table></section>";
    body += "<section class='card'><h2>Wi-Fi security status</h2><p>" + htmlEscape(dashboard.security.status) + " — risk ";
    body += String(dashboard.security.riskScore) + "/100</p><p>" + htmlEscape(dashboard.lastAlert) + "</p>";
    body += "<p><a href='/wifi'>Open Wi-Fi scanner</a> · <a href='/ble'>Open Bluetooth scanner</a></p></section>";
    if (dashboard.wifiScanCompleted) body += "<section class='card'><h2>Latest Wi-Fi scan</h2>" + wifiResultsHtml() + "</section>";
    sendPage("Dashboard", body);
}

void handlePublicHome() {
    String page = pageStart("Wireless Scanner", false);
    page += "<section class='hero'><div class='eyebrow'>SENTINEL32 · LOCAL MONITORING</div><h2>Wireless overview</h2>";
    page += "<p>Scan nearby networks and Bluetooth devices from your phone.</p><div class='summary-row'>";
    page += "<span class='summary-chip'>Wi-Fi <strong>" + String(dashboard.wifiNetworks.size()) + "</strong></span>";
    page += "<span class='summary-chip'>BLE <strong>" + String(dashboard.bleDevices.size()) + "</strong></span></div></section>";
    page += "<a class='card' style='display:block;text-decoration:none' href='/wifi'><div class='eyebrow'>2.4 GHZ RADIO</div><h2>Wi-Fi scanner</h2><p>View SSID, signal, channel and security details.</p></a>";
    page += "<a class='card' style='display:block;text-decoration:none' href='/ble'><div class='eyebrow'>BLUETOOTH LOW ENERGY</div><h2>Bluetooth scanner</h2><p>Find nearby BLE advertisements and compare signal strength.</p></a>";
    page += "<a class='card' style='display:block;text-decoration:none' href='/siem'><div class='eyebrow'>EVENTS AND STATUS</div><h2>Mini SIEM</h2><p>Open the local security dashboard.</p></a></main></body></html>";
    server.send(200, "text/html; charset=utf-8", page);
}

void handlePublicWifiPage() {
    String page = pageStart("Wi-Fi Scanner", false);
    page += "<section class='hero'><div class='eyebrow'>2.4 GHZ · NETWORK DISCOVERY</div><h2>Wi-Fi scanner</h2>";
    page += "<p>Nearby access points, signal levels and trusted network status.</p>";
    page += "<form action='/scanwifi' method='POST' onsubmit=\"const b=this.querySelector('button');b.disabled=true;b.querySelector('.scan-label').textContent='Scanning…';document.getElementById('scan-state').textContent='Searching for nearby Wi-Fi networks';\">";
    page += "<button class='scan-btn' type='submit'><span class='scan-label'>Scan nearby Wi-Fi</span><span class='scan-hint'>START SCAN →</span></button></form>";
    page += "<p id='scan-state' class='scan-state' aria-live='polite'></p></section>";
    if (!dashboard.wifiScanCompleted) {
        page += "<section class='card empty-state'><span class='empty-mark'>⌁</span><strong>Ready to scan</strong><p>Press the button to discover nearby networks.</p></section>";
    } else {
        page += "<div class='section-title'><h2>Nearby networks</h2><span class='section-note'>Latest scan</span></div><div class='summary-row'>";
        page += "<span class='summary-chip'><strong>" + String(dashboard.wifiNetworks.size()) + "</strong> networks</span>";
        page += "<span class='summary-chip'>Status <strong>" + htmlEscape(dashboard.security.status) + "</strong></span></div>";
        if (dashboard.wifiNetworks.empty()) page += "<section class='card empty-state'><strong>No networks found</strong><p>Try scanning again from a different location.</p></section>";
        else page += wifiResultsHtml();
    }
    page += "<nav class='nav' aria-label='Scanner navigation'><a href='/'>Home</a><a href='/ble'>Bluetooth scanner</a><a href='/siem'>Mini SIEM</a></nav></main></body></html>";
    server.send(200, "text/html; charset=utf-8", page);
}

void handlePublicBlePage() {
    String page = pageStart("Bluetooth Scanner", false);
    page += "<section class='hero'><div class='eyebrow'>BLUETOOTH LOW ENERGY · DISCOVERY</div><h2>Bluetooth scanner</h2>";
    page += "<p>Listen for nearby BLE devices and review their signal strength.</p>";
    page += "<form action='/scanble' method='POST' onsubmit=\"const b=this.querySelector('button');b.disabled=true;b.querySelector('.scan-label').textContent='Scanning…';document.getElementById('scan-state').textContent='Scanning for 5 seconds';\">";
    page += "<button class='scan-btn' type='submit'><span class='scan-label'>Scan for BLE devices</span><span class='scan-hint'>5 SEC →</span></button></form>";
    page += "<p id='scan-state' class='scan-state' aria-live='polite'></p></section>";
    if (!dashboard.bleScanCompleted) {
        page += "<section class='card empty-state'><span class='empty-mark'>⌁</span><strong>Ready to scan</strong><p>Press the button to discover nearby BLE advertisements.</p></section>";
    } else {
        page += "<div class='section-title'><h2>Nearby BLE devices</h2><span class='section-note'>Latest scan</span></div><div class='summary-row'>";
        page += "<span class='summary-chip'><strong>" + String(dashboard.bleDevices.size()) + "</strong> devices</span></div>";
        if (dashboard.bleDevices.empty()) page += "<section class='card empty-state'><strong>No BLE devices found</strong><p>Try again with nearby Bluetooth devices active.</p></section>";
        else page += bleResultsHtml();
    }
    page += "<nav class='nav' aria-label='Scanner navigation'><a href='/'>Home</a><a href='/wifi'>Wi-Fi scanner</a><a href='/siem'>Mini SIEM</a></nav></main></body></html>";
    server.send(200, "text/html; charset=utf-8", page);
}

void handleSave() {
    String ssid = server.arg("ssid");
    String bssid = server.arg("bssid");
    ssid.trim(); bssid.trim();
    if (ssid.length() > 32 || (bssid.length() != 0 && bssid.length() != 17)) {
        server.send(400, "text/plain", "Invalid SSID or BSSID length");
        return;
    }
    if (bssid.length() == 17) {
        for (size_t i = 0; i < bssid.length(); ++i) {
            if ((i + 1) % 3 == 0) {
                if (bssid[i] != ':' && bssid[i] != '-') { server.send(400, "text/plain", "Invalid BSSID"); return; }
            } else if (!isxdigit(bssid[i])) { server.send(400, "text/plain", "Invalid BSSID"); return; }
        }
    }
    dashboard.trustedNetwork = {ssid, bssid};
    saveTrustedNetwork(ssid, bssid);
    dashboard.lastAlert = "Trusted network configuration updated.";
    addSecurityLog("TRUSTED_NETWORK_UPDATED", currentUser, "INFO");
    server.sendHeader("Location", "/siem/settings"); server.send(303, "text/plain", "Saved");
}

void handleWiFiScan() {
    dashboard.wifiNetworks = scanWifiNetworks();
    for (WifiNetwork& network : dashboard.wifiNetworks) {
        if (network.ssid == dashboard.trustedNetwork.ssid) {
            network.status = network.bssid.equalsIgnoreCase(dashboard.trustedNetwork.bssid) ? "TRUSTED" : "UNKNOWN BSSID";
        }
    }
    dashboard.security = analyzeSecurity(dashboard.wifiNetworks, dashboard.trustedNetwork.ssid, dashboard.trustedNetwork.bssid);
    dashboard.wifiScanCompleted = true;
    if (dashboard.security.status == "SUSPICIOUS") {
        dashboard.lastAlert = dashboard.security.reason;
        addSecurityLog("WIFI_BSSID_MISMATCH", currentUser, "HIGH");
    } else {
        addSecurityLog("WIFI_SCAN_COMPLETED", currentUser, "INFO");
    }
    server.sendHeader("Location", "/wifi"); server.send(303, "text/plain", "Scanned");
}

void handleBLEScan() {
    dashboard.bleDevices = scanBleDevices();
    dashboard.bleScanCompleted = true;
    addSecurityLog("BLE_SCAN_COMPLETED", currentUser, "INFO");
    server.sendHeader("Location", "/ble"); server.send(303, "text/plain", "Scanned");
}

void handleLogs() {
    if (server.arg("format") == "json") {
        String json = "[";
        for (uint8_t i = 0; i < securityLogCount(); ++i) {
            const SecurityLogEntry entry = getSecurityLog(i);
            if (i) json += ",";
            json += "{\"uptime_seconds\":" + String(entry.uptimeSeconds) + ",\"event\":\"" + jsonEscape(entry.event);
            json += "\",\"username\":\"" + jsonEscape(entry.username) + "\",\"severity\":\"" + jsonEscape(entry.severity) + "\"}";
        }
        json += "]";
        server.send(200, "application/json", json);
        return;
    }
    if (server.arg("format") == "csv") {
        String csv = "uptime_seconds,event,username,severity\n";
        for (uint8_t i = 0; i < securityLogCount(); ++i) {
            const SecurityLogEntry entry = getSecurityLog(i);
            csv += String(entry.uptimeSeconds) + "," + entry.event + "," + entry.username + "," + entry.severity + "\n";
        }
        server.sendHeader("Content-Disposition", "attachment; filename=sentinel32-logs.csv");
        server.send(200, "text/csv", csv);
        return;
    }
    String body = "<section class='card'><h2>Security logs</h2><p><a href='/siem/logs?format=json'>Export JSON</a> · <a href='/siem/logs?format=csv'>Export CSV</a></p><table>";
    body += "<tr><th>Uptime</th><th>Event</th><th>User</th><th>Severity</th></tr>";
    for (uint8_t i = 0; i < securityLogCount(); ++i) {
        const SecurityLogEntry entry = getSecurityLog(i);
        body += "<tr><td>" + String(entry.uptimeSeconds) + " sec</td><td>" + htmlEscape(entry.event) + "</td><td>";
        body += htmlEscape(entry.username) + "</td><td>" + htmlEscape(entry.severity) + "</td></tr>";
    }
    sendPage("Security Logs", body + "</table></section>");
}

void handleDevices() {
    String body = "<section class='card'><h2>Connected devices</h2><p>Devices connected to this ESP32 access point: ";
    body += String(connectedDeviceCount()) + "</p><p>The current firmware exposes the count only; it does not enumerate station addresses.</p></section>";
    sendPage("Devices", body);
}

void handleSessions() {
    String body = "<section class='card'><h2>Web sessions</h2><p>Web authentication is disabled, so the firmware does not create login sessions.</p></section>";
    sendPage("Sessions", body);
}

void handleSettings() {
    String body = "<section class='card'><h2>Access</h2><p>Web authentication is disabled. Access is limited only by the ESP32 Wi-Fi network password.</p></section>";
    body += "<section class='card'><h2>Trusted Wi-Fi baseline</h2><form action='/siem/settings' method='POST'>";
    body += "<label>SSID</label><br><input name='ssid' maxlength='32' value='" + htmlEscape(dashboard.trustedNetwork.ssid) + "'><br>";
    body += "<label>BSSID</label><br><input name='bssid' maxlength='17' value='" + htmlEscape(dashboard.trustedNetwork.bssid) + "'><br><button>Save network</button></form></section>";
    sendPage("Settings", body);
}

}

void initializeWebServer() {
    dashboard.trustedNetwork = loadTrustedNetwork();
    server.on("/", HTTP_GET, handlePublicHome);
    server.on("/siem", HTTP_GET, handleSiemDashboard);
    server.on("/siem/settings", HTTP_POST, handleSave);
    server.on("/scanwifi", HTTP_POST, handleWiFiScan);
    server.on("/scanble", HTTP_POST, handleBLEScan);
    server.on("/wifi", HTTP_GET, handlePublicWifiPage);
    server.on("/ble", HTTP_GET, handlePublicBlePage);
    server.on("/siem/devices", HTTP_GET, handleDevices);
    server.on("/siem/sessions", HTTP_GET, handleSessions);
    server.on("/siem/logs", HTTP_GET, handleLogs);
    server.on("/siem/settings", HTTP_GET, handleSettings);
    server.onNotFound([]() { server.send(404, "text/plain", "Not Found"); });
    server.begin();
}

void handleWebServerClient() {
    server.handleClient();
}

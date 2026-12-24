#include "log_manager.h"

#include <LittleFS.h>

namespace {
constexpr uint8_t MAX_LOGS = 48;
SecurityLogEntry entries[MAX_LOGS];
uint8_t count = 0;
uint8_t next = 0;
uint8_t alerts = 0;
bool fileSystemReady = false;

String safeField(const String& input) {
    String output;
    for (size_t i = 0; i < input.length(); ++i) {
        const char c = input[i];
        if (c != ',' && c != '\n' && c != '\r') output += c;
    }
    return output;
}

void storeInMemory(const SecurityLogEntry& entry) {
    entries[next] = entry;
    next = (next + 1) % MAX_LOGS;
    if (count < MAX_LOGS) ++count;
    if (entry.severity == "HIGH" || entry.severity == "CRITICAL") ++alerts;
}
}

void initializeLogManager() {
    count = 0;
    next = 0;
    alerts = 0;
    fileSystemReady = LittleFS.begin(false);
    if (fileSystemReady && LittleFS.exists("/security.csv")) {
        File file = LittleFS.open("/security.csv", "r");
        while (file && file.available()) {
            String line = file.readStringUntil('\n');
            int first = line.indexOf(',');
            int second = line.indexOf(',', first + 1);
            int third = line.indexOf(',', second + 1);
            if (first < 1 || second < 0 || third < 0) continue;
            SecurityLogEntry entry;
            entry.uptimeSeconds = strtoul(line.substring(0, first).c_str(), nullptr, 10);
            entry.event = line.substring(first + 1, second);
            entry.username = line.substring(second + 1, third);
            entry.severity = line.substring(third + 1);
            entry.severity.trim();
            storeInMemory(entry);
        }
        if (file) file.close();
    }
    addSecurityLog("SYSTEM_STARTED", "SYSTEM", "INFO");
}

void addSecurityLog(const String& event, const String& username, const String& severity) {
    SecurityLogEntry entry = {millis() / 1000, safeField(event.substring(0, 40)), safeField(username.substring(0, 32)), severity};
    storeInMemory(entry);
    if (!fileSystemReady) return;

    File file = LittleFS.open("/security.csv", "a");
    if (!file) return;
    if (file.size() > 16384) {
        file.close();
        LittleFS.remove("/security.csv");
        file = LittleFS.open("/security.csv", "w");
    }
    if (file) {
        file.printf("%lu,%s,%s,%s\n", static_cast<unsigned long>(entry.uptimeSeconds),
                    entry.event.c_str(), entry.username.c_str(), entry.severity.c_str());
        file.close();
    }
}

uint8_t securityLogCount() { return count; }

SecurityLogEntry getSecurityLog(uint8_t index) {
    if (index >= count) return {0, "", "", ""};
    const uint8_t start = count == MAX_LOGS ? next : 0;
    return entries[(start + index) % MAX_LOGS];
}

uint8_t securityAlertCount() { return alerts; }

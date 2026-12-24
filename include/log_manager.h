#pragma once

#include <Arduino.h>

struct SecurityLogEntry {
    uint32_t uptimeSeconds;
    String event;
    String username;
    String severity;
};

void initializeLogManager();
void addSecurityLog(const String& event, const String& username, const String& severity);
uint8_t securityLogCount();
SecurityLogEntry getSecurityLog(uint8_t index);
uint8_t securityAlertCount();


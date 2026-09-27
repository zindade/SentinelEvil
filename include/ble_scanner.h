#pragma once

#include <Arduino.h>
#include <vector>

struct BleDevice {
    String address;
    int rssi;
    unsigned long lastSeen;
};

void initializeBleScanner();
std::vector<BleDevice> scanBleDevices();
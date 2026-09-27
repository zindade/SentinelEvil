#include "ble_scanner.h"

#include <NimBLEDevice.h>

#include "config.h"

void initializeBleScanner() {
    NimBLEDevice::init("Sentinel32");
}

std::vector<BleDevice> scanBleDevices() {
    std::vector<BleDevice> devices;
    NimBLEScan* scanner = NimBLEDevice::getScan();
    scanner->setActiveScan(true);

    NimBLEScanResults results = scanner->getResults(BLE_SCAN_DURATION_MS);
    devices.reserve(results.getCount());

    for (int index = 0; index < results.getCount(); ++index) {
        const NimBLEAdvertisedDevice* device = results.getDevice(index);
        BleDevice result;
        result.address = device->getAddress().toString().c_str();
        result.rssi = device->getRSSI();
        result.lastSeen = millis() / 1000;
        devices.push_back(result);
    }

    scanner->clearResults();
    return devices;
}
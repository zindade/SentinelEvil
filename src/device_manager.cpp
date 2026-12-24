#include "device_manager.h"

#include <WiFi.h>

uint8_t connectedDeviceCount() {
    return WiFi.softAPgetStationNum();
}

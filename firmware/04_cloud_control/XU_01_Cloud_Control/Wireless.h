#pragma once

#include "WiFi.h"
#include <BLEDevice.h>

extern bool WIFI_Connection;
extern uint8_t WIFI_NUM;
extern uint8_t BLE_NUM;
extern bool Scan_finish;

// 厂家原有的无线测试
int wifi_scan_number();
int ble_scan_number();
void Wireless_Test2();

// 哥哥一号机 V0.2 网络功能
void GPT_NetworkBegin();
void GPT_NetworkLoop();
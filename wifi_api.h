#pragma once
#include <Arduino.h>
#include <WiFi.h>


const int WIFI_TIMEOUT_MS = 30000;     // 30 seconds
const int WIFI_RETRY_DELAY_MS = 500;   // 500ms between attempts
const int MAX_WIFI_RETRIES = 60;       // Maximum retry attempts


struct WiFiStatus {
  bool connected;
  String ipAddress;
  int signalStrength; // RSSI in dBm
  String macAddress;
  unsigned long connectionTime;
  
  WiFiStatus() : connected(false), ipAddress(""), signalStrength(0), macAddress(""), connectionTime(0) {}
};

// Function declarations
bool connectToWiFi(const char* ssid, const char* password);
bool connectToWiFiWithTimeout(const char* ssid, const char* password, int timeoutMs);
void disconnectWiFi();
WiFiStatus getWiFiStatus();
void printWiFiInfo();
bool isWiFiConnected();
void monitorWiFiConnection();
bool waitForWiFiConnection(int timeoutMs = WIFI_TIMEOUT_MS);
void setupWiFiEventHandlers();
void printWiFiStatusCode(wl_status_t status);
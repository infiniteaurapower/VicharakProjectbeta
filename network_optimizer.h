#pragma once
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WiFi.h>

// HIGH-PERFORMANCE NETWORK OPTIMIZATION CONSTANTS
const int TCP_RECEIVE_BUFFER_SIZE = 65536;       // 64KB TCP receive buffer (doubled)
const int TCP_SEND_BUFFER_SIZE = 32768;          // 32KB TCP send buffer
const int HTTP_RECEIVE_TIMEOUT = 15000;          // 15 seconds for HTTP receives
const int HTTP_CONNECTION_TIMEOUT = 45000;       // 45 seconds for connection (more time for large buffers)
const int MAX_HTTP_REDIRECTS = 5;                // Maximum redirects allowed
const int HTTP_COLLECTION_TIMEOUT = 1000;        // 1 second timeout for data collection

// AGGRESSIVE WiFi optimization settings
const bool DISABLE_WIFI_SLEEP = true;
const bool USE_40MHZ_BANDWIDTH = true;
const bool DISABLE_POWER_SAVING = true;
const bool USE_HIGH_PERFORMANCE_MODE = true;     // NEW: Enable high-performance mode

/**
 * Network Optimizer - HIGH-PERFORMANCE Network Optimizations
 * Responsibilities:
 * - Aggressive WiFi performance optimization
 * - High-throughput TCP/HTTP client configuration
 * - Connection management with large buffer support
 * - Network settings validation for maximum speed
 * - CPU frequency coordination for network operations
 */
class NetworkOptimizer {
public:
    // HIGH-PERFORMANCE WiFi optimization methods
    static bool optimizeWiFiForMaxSpeed();           // NEW: Maximum speed optimizations
    static bool optimizeWiFiForSpeed();
    static bool configureWiFiPowerSettings();
    static bool setWiFiBandwidth();
    static bool enableHighPerformanceMode();          // NEW: Enable aggressive performance mode
    static void printWiFiOptimizationStatus();
    
    // HIGH-THROUGHPUT HTTP client configuration
    static bool configureHTTPClient(HTTPClient& https, const String& url);
    static bool configureHighThroughputTCPClient(WiFiClientSecure* client);  // NEW: High throughput TCP
    static bool configureTCPClient(WiFiClientSecure* client);                // Legacy compatibility
    static void setHighPerformanceHeaders(HTTPClient& https);                // NEW: High performance headers
    static void setOptimizedHeaders(HTTPClient& https);                      // Legacy compatibility
    static void setClientTimeouts(WiFiClientSecure* client);
    static void configureClientBuffers(WiFiClientSecure* client);            // NEW: Configure TCP buffers
    
    // Connection validation
    static bool validateURL(const String& url);
    static bool isNetworkOptimal();
    static void printNetworkDiagnostics();
    
    // Factory methods
    static WiFiClientSecure* createOptimizedClient();
    static void cleanupClient(WiFiClientSecure* client);
};

// Network status structure
struct NetworkStatus {
    bool wifiOptimized;
    bool tcpOptimized;
    int signalStrength;
    String optimizationReport;
    
    NetworkStatus() : wifiOptimized(false), tcpOptimized(false), 
                     signalStrength(0), optimizationReport("") {}
};

// Function declarations for C-style access (if needed)
bool initializeNetworkOptimizations();
NetworkStatus getNetworkOptimizationStatus();
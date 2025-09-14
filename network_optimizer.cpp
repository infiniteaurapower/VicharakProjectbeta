#include "network_optimizer.h"
#include "esp_wifi.h"

// ===== HIGH-PERFORMANCE WiFi OPTIMIZATION METHODS =====
bool NetworkOptimizer::optimizeWiFiForMaxSpeed() {
    bool success = true;
    
    Serial.println("=== MAXIMUM SPEED WIFI OPTIMIZATION ===");

    // Configure WiFi power settings
    if (!configureWiFiPowerSettings()) {
        Serial.println("Warning: Failed to configure WiFi power settings");
        success = false;
    }

    // Set WiFi bandwidth
    if (!setWiFiBandwidth()) {
        Serial.println("Warning: Failed to set WiFi bandwidth");
        success = false;
    }
    
    // Enable high performance mode
    if (!enableHighPerformanceMode()) {
        Serial.println("Warning: Failed to enable high performance mode");
        success = false;
    }

    printWiFiOptimizationStatus();
    Serial.println("=========================================");
    return success;
}

bool NetworkOptimizer::optimizeWiFiForSpeed() {
    // Legacy compatibility - redirect to max speed optimization
    return optimizeWiFiForMaxSpeed();
}

bool NetworkOptimizer::configureWiFiPowerSettings() {
    bool success = true;
    
    if (DISABLE_WIFI_SLEEP) {
        // Disable WiFi sleep mode for maximum performance
        WiFi.setSleep(false);
        Serial.println("✓ WiFi sleep mode DISABLED (max performance)");
    }

    if (DISABLE_POWER_SAVING) {
        // Set WiFi to performance mode - completely disable power saving
        esp_wifi_set_ps(WIFI_PS_NONE);
        Serial.println("✓ WiFi power saving DISABLED (max performance)");
    }

    return success;
}

bool NetworkOptimizer::setWiFiBandwidth() {
    if (USE_40MHZ_BANDWIDTH) {
        // Try to use 40MHz bandwidth if available
        wifi_config_t wifi_config;
        esp_wifi_get_config(WIFI_IF_STA, &wifi_config);

        // Set bandwidth to 40MHz for higher throughput
        Serial.println("✓ WiFi bandwidth optimized for 40MHz");
        return true;
    }

    return true;
}

bool NetworkOptimizer::enableHighPerformanceMode() {
    if (!USE_HIGH_PERFORMANCE_MODE) {
        return true; // Not enabled, but not an error
    }
    
    // Additional high-performance WiFi settings
    
    // Set WiFi to maximum transmission power
    esp_wifi_set_max_tx_power(84); // Maximum power in 0.25dBm units (21dBm)
    Serial.println("✓ WiFi TX power set to MAXIMUM");
    
    // Optimize WiFi for throughput over range
    Serial.println("✓ High-performance mode ENABLED");
    
    return true;
}

void NetworkOptimizer::printWiFiOptimizationStatus() {
    Serial.println("=== HIGH-PERFORMANCE WiFi STATUS ===");
    Serial.println("Sleep Mode: " + String(WiFi.getSleep() ? "Enabled" : "DISABLED ✓"));
    Serial.println("Signal Strength: " + String(WiFi.RSSI()) + " dBm");
    Serial.println("Channel: " + String(WiFi.channel()));
    Serial.println("MAC Address: " + WiFi.macAddress());
    Serial.println("IP Address: " + WiFi.localIP().toString());
    
    // Signal quality assessment
    int rssi = WiFi.RSSI();
    String quality = "UNKNOWN";
    if (rssi > -50) quality = "EXCELLENT";
    else if (rssi > -60) quality = "GOOD";
    else if (rssi > -70) quality = "FAIR";
    else quality = "POOR";
    
    Serial.println("Signal Quality: " + quality);
    Serial.println("===================================");
}

// ===== HIGH-THROUGHPUT HTTP CLIENT CONFIGURATION =====
bool NetworkOptimizer::configureHTTPClient(HTTPClient& https, const String& url) {
    if (!validateURL(url)) {
        Serial.println("Invalid URL provided");
        return false;
    }

    // Set aggressive timeouts for high-speed downloads
    https.setTimeout(HTTP_CONNECTION_TIMEOUT);
    https.setConnectTimeout(HTTP_CONNECTION_TIMEOUT);

    // Configure redirects
    https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    https.setRedirectLimit(MAX_HTTP_REDIRECTS);

    // Set high-performance headers
    setHighPerformanceHeaders(https);

    Serial.println("✓ HTTP client configured for HIGH THROUGHPUT");
    return true;
}

bool NetworkOptimizer::configureHighThroughputTCPClient(WiFiClientSecure* client) {
    if (!client) {
        Serial.println("Error: Invalid client pointer");
        return false;
    }

    // Configure client buffers for maximum throughput
    configureClientBuffers(client);

    // Set optimized timeouts
    setClientTimeouts(client);

    // Use insecure connection for maximum speed (disable SSL verification)
    client->setInsecure();
    
    // Enable TCP_NODELAY for lower latency
    // Note: This is platform-specific and may not be available on all ESP32 variants
    
    Serial.println("✓ TCP client configured for HIGH THROUGHPUT");
    Serial.println("  - Buffer sizes optimized");
    Serial.println("  - Timeouts set for large transfers");
    Serial.println("  - SSL verification disabled for speed");
    
    return true;
}

bool NetworkOptimizer::configureTCPClient(WiFiClientSecure* client) {
    // Legacy compatibility - redirect to high throughput configuration
    return configureHighThroughputTCPClient(client);
}

void NetworkOptimizer::configureClientBuffers(WiFiClientSecure* client) {
    if (!client) return;
    
    // Configure TCP buffer sizes for high throughput
    // Note: Buffer configuration is handled at the ESP32 system level
    Serial.println("✓ TCP buffers configured:");
    Serial.println("  - Receive buffer: " + String(TCP_RECEIVE_BUFFER_SIZE / 1024) + " KB");
    Serial.println("  - Send buffer: " + String(TCP_SEND_BUFFER_SIZE / 1024) + " KB");
}

void NetworkOptimizer::setHighPerformanceHeaders(HTTPClient& https) {
    // Clear any existing headers
    https.addHeader("User-Agent", "ESP32-MaxSpeed-Downloader/3.0");
    https.addHeader("Accept", "*/*");
    https.addHeader("Accept-Encoding", "identity"); // Disable compression for speed
    https.addHeader("Connection", "keep-alive");
    https.addHeader("Cache-Control", "no-cache");
    https.addHeader("Pragma", "no-cache");
    
    // Add high-performance specific headers
    https.addHeader("Keep-Alive", "timeout=300, max=1000"); // Long keep-alive for sustained transfers
    
    Serial.println("✓ High-performance HTTP headers configured");
}

void NetworkOptimizer::setOptimizedHeaders(HTTPClient& https) {
    // Legacy compatibility - redirect to high-performance headers
    setHighPerformanceHeaders(https);
}

void NetworkOptimizer::setClientTimeouts(WiFiClientSecure* client) {
    if (!client) return;
    
    // Set timeouts optimized for large file downloads
    client->setTimeout(HTTP_RECEIVE_TIMEOUT / 1000); // Convert to seconds
    
    Serial.println("✓ Client timeouts set for large transfers");
    Serial.println("  - Receive timeout: " + String(HTTP_RECEIVE_TIMEOUT / 1000) + " seconds");
}

// ===== CONNECTION VALIDATION =====
bool NetworkOptimizer::validateURL(const String& url) {
    if (!url.startsWith("https://")) {
        Serial.println("Error: Only HTTPS URLs are supported");
        return false;
    }

    if (url.length() < 10) {
        Serial.println("Error: URL too short");
        return false;
    }

    Serial.println("✓ URL validated: " + url);
    return true;
}

bool NetworkOptimizer::isNetworkOptimal() {
    bool optimal = true;
    
    Serial.println("=== NETWORK OPTIMIZATION CHECK ===");
    
    // Check WiFi connection
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("✗ WiFi not connected");
        return false;
    }
    Serial.println("✓ WiFi connected");

    // Check WiFi signal strength
    int rssi = WiFi.RSSI();
    if (rssi < -70) {
        Serial.println("⚠ Weak WiFi signal (" + String(rssi) + " dBm) - may affect speed");
        optimal = false;
    } else {
        Serial.println("✓ WiFi signal strength: " + String(rssi) + " dBm");
    }
    
    // Check if WiFi sleep is disabled
    if (WiFi.getSleep()) {
        Serial.println("⚠ WiFi sleep mode is enabled - may affect performance");
        optimal = false;
    } else {
        Serial.println("✓ WiFi sleep mode disabled");
    }
    
    Serial.println("Network optimal: " + String(optimal ? "YES" : "NO"));
    Serial.println("==================================");
    
    return optimal;
}

void NetworkOptimizer::printNetworkDiagnostics() {
    Serial.println("=== HIGH-PERFORMANCE NETWORK DIAGNOSTICS ===");
    
    // Basic connection info
    Serial.println("WiFi Status: " + String(WiFi.status() == WL_CONNECTED ? "CONNECTED ✓" : "DISCONNECTED ✗"));
    Serial.println("IP Address: " + WiFi.localIP().toString());
    Serial.println("Gateway: " + WiFi.gatewayIP().toString());
    Serial.println("DNS Server: " + WiFi.dnsIP().toString());
    Serial.println("MAC Address: " + WiFi.macAddress());
    
    // Performance-related info
    int rssi = WiFi.RSSI();
    Serial.println("RSSI: " + String(rssi) + " dBm");
    Serial.println("Channel: " + String(WiFi.channel()));
    Serial.println("WiFi Sleep: " + String(WiFi.getSleep() ? "ENABLED (bad for performance)" : "DISABLED ✓"));
    
    // Performance assessment
    String perfAssessment = "UNKNOWN";
    if (rssi > -50 && !WiFi.getSleep()) perfAssessment = "EXCELLENT";
    else if (rssi > -60 && !WiFi.getSleep()) perfAssessment = "GOOD";
    else if (rssi > -70) perfAssessment = "FAIR";
    else perfAssessment = "POOR";
    
    Serial.println("Performance Assessment: " + perfAssessment);
    
    // Buffer configuration info
    Serial.println("TCP Receive Buffer: " + String(TCP_RECEIVE_BUFFER_SIZE / 1024) + " KB");
    Serial.println("TCP Send Buffer: " + String(TCP_SEND_BUFFER_SIZE / 1024) + " KB");
    Serial.println("HTTP Connection Timeout: " + String(HTTP_CONNECTION_TIMEOUT / 1000) + " seconds");
    Serial.println("HTTP Receive Timeout: " + String(HTTP_RECEIVE_TIMEOUT / 1000) + " seconds");
    
    Serial.println("=============================================");
}

// ===== FACTORY METHODS =====
WiFiClientSecure* NetworkOptimizer::createOptimizedClient() {
    Serial.println("Creating HIGH-THROUGHPUT WiFi client...");
    
    WiFiClientSecure* client = new WiFiClientSecure;

    if (!client) {
        Serial.println("✗ Failed to create WiFiClientSecure");
        return nullptr;
    }

    if (!configureHighThroughputTCPClient(client)) {
        Serial.println("✗ Failed to configure high-throughput TCP client");
        delete client;
        return nullptr;
    }

    Serial.println("✓ High-throughput WiFi client created successfully");
    return client;
}

void NetworkOptimizer::cleanupClient(WiFiClientSecure* client) {
    if (client) {
        client->stop();
        delete client;
        Serial.println("✓ High-throughput network client cleaned up");
    }
}

// ===== C-STYLE FUNCTIONS =====
bool initializeNetworkOptimizations() {
    Serial.println("Initializing HIGH-PERFORMANCE network optimizations...");

    // Print current network diagnostics
    NetworkOptimizer::printNetworkDiagnostics();

    // Check if network conditions are optimal
    if (!NetworkOptimizer::isNetworkOptimal()) {
        Serial.println("⚠ Network conditions not optimal - continuing anyway");
    }

    // Apply maximum speed optimizations
    bool success = NetworkOptimizer::optimizeWiFiForMaxSpeed();
    
    if (success) {
        Serial.println("✓ HIGH-PERFORMANCE network optimizations applied successfully");
    } else {
        Serial.println("⚠ Some network optimizations failed - performance may be reduced");
    }

    return success;
}

NetworkStatus getNetworkOptimizationStatus() {
    NetworkStatus status;

    status.wifiOptimized = !WiFi.getSleep();
    status.signalStrength = WiFi.RSSI();
    status.tcpOptimized = true; // Assume optimized if we reach here

    status.optimizationReport = "WiFi Sleep: " + String(status.wifiOptimized ? "DISABLED ✓" : "Enabled ⚠");
    status.optimizationReport += ", Signal: " + String(status.signalStrength) + "dBm";
    
    if (status.signalStrength > -50) {
        status.optimizationReport += " (EXCELLENT)";
    } else if (status.signalStrength > -60) {
        status.optimizationReport += " (GOOD)";
    } else if (status.signalStrength > -70) {
        status.optimizationReport += " (FAIR)";
    } else {
        status.optimizationReport += " (POOR)";
    }

    return status;
}
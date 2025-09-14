#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPIFFS.h>
#include "network_optimizer.h"
#include "buffer_manager.h"
#include "performance_monitor.h"

// Download engine constants
const int MAX_DOWNLOAD_RETRIES = 3;
const int RETRY_DELAY_MS = 1000;
const size_t MIN_CHUNK_SIZE = 512;      // Minimum chunk size for download
const size_t MAX_CHUNK_SIZE = 65536;    // Maximum chunk size (64KB)

// Download result structure (enhanced)
struct DownloadResult {
    bool success;
    size_t totalBytes;
    unsigned long downloadTimeMs;
    String errorMessage;
    float averageSpeedKBps;
    float peakSpeedKBps;
    bool targetAchieved;
    
    // Enhanced timing results
    float pureTransferSpeedKBps;  // Speed excluding connection overhead
    float transferEfficiencyPercent;
    unsigned long connectionSetupMs;
    unsigned long transferOnlyMs;
    
    DownloadResult() : success(false), totalBytes(0), downloadTimeMs(0), 
                      errorMessage(""), averageSpeedKBps(0), peakSpeedKBps(0),
                      targetAchieved(false), pureTransferSpeedKBps(0),
                      transferEfficiencyPercent(0), connectionSetupMs(0),
                      transferOnlyMs(0) {}
};

/**
 * Download Engine - Core download orchestration
 * Responsibilities:
 * - High-level download coordination
 * - Module integration (network, buffer, performance)
 * - Error handling and recovery
 * - Download strategy optimization
 */
class DownloadEngine {
private:
    NetworkOptimizer networkOpt;
    BufferManager* bufferManager;
    PerformanceMonitor* perfMonitor;
    
    String currentUrl;
    String currentFilename;
    bool engineInitialized;
    
    // Internal helper methods
    bool validateDownloadRequest(const String& url, const String& filename);
    bool prepareDownload();
    void cleanupDownload();
    
public:
    DownloadEngine();
    ~DownloadEngine();
    
    // Engine management
    bool initialize();
    void shutdown();
    bool isInitialized() const { return engineInitialized; }
    
    // Main download method (simplified interface)
    DownloadResult downloadToSPIFFS(const String& url, const String& filename);
    
    // Advanced download methods
    DownloadResult downloadWithRetry(const String& url, const String& filename, int maxRetries = MAX_DOWNLOAD_RETRIES);
    DownloadResult downloadWithCustomBuffers(const String& url, const String& filename, size_t downloadBufferSize, size_t writeBufferSize);
    
    // Configuration methods
    void setBufferSizes(size_t downloadSize, size_t writeSize);
    void enablePerformanceMonitoring(bool enable);
    void setRetryConfiguration(int maxRetries, int delayMs);
    
    // Status and diagnostics
    String getLastError() const;
    PerformanceResults getLastPerformanceResults() const;
    void printSystemDiagnostics() const;
    void printDownloadConfiguration() const;
};

/**
 * HTTP Download Handler - Handles the actual HTTP download process
 * Responsibilities:
 * - HTTP request execution
 * - Data streaming and chunking
 * - Network error handling
 * - Download loop management
 */
class HTTPDownloadHandler {
private:
    HTTPClient* httpsClient;
    WiFiClientSecure* secureClient;
    BufferManager* bufferManager;
    PerformanceMonitor* perfMonitor;
    
    bool setupHTTPSConnection(const String& url);
    void cleanupHTTPSConnection();
    
public:
    HTTPDownloadHandler(BufferManager* bufMgr, PerformanceMonitor* perfMon);
    ~HTTPDownloadHandler();
    
    // Core download methods
    DownloadResult executeDownload(const String& url);
    bool downloadChunk(uint8_t* buffer, size_t bufferSize, size_t& bytesRead);
    
    // Status methods
    int getContentLength() const;
    bool isConnected() const;
    String getLastHTTPError() const;
};

/**
 * File Writer - Handles SPIFFS file writing operations
 * Responsibilities:
 * - File creation and management
 * - Buffered writing operations
 * - SPIFFS error handling
 * - Write optimization
 */
class FileWriter {
private:
    File currentFile;
    BufferManager* bufferManager;
    String currentFilename;
    size_t totalBytesWritten;
    size_t writeBufferPos;
    bool fileOpen;
    
    bool flushWriteBuffer();
    
public:
    FileWriter(BufferManager* bufMgr);
    ~FileWriter();
    
    // File operations
    bool openFile(const String& filename);
    bool writeData(const uint8_t* data, size_t dataSize);
    bool writeChunk(const uint8_t* data, size_t chunkSize);
    bool closeFile();
    
    // Status methods
    size_t getTotalBytesWritten() const { return totalBytesWritten; }
    bool isFileOpen() const { return fileOpen; }
    String getCurrentFilename() const { return currentFilename; }
    
    // Utility methods
    bool validateFileSpace(size_t requiredBytes);
    void printWriteStatistics() const;
};

// Factory functions for easy creation
DownloadEngine* createDownloadEngine();
void destroyDownloadEngine(DownloadEngine* engine);
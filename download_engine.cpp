#include "download_engine.h"
#include "spiffs_api.h"

// ===== DOWNLOAD ENGINE IMPLEMENTATION =====

DownloadEngine::DownloadEngine() 
    : bufferManager(nullptr), perfMonitor(nullptr), 
      currentUrl(""), currentFilename(""), engineInitialized(false) {
}

DownloadEngine::~DownloadEngine() {
    shutdown();
}

bool DownloadEngine::initialize() {
    Serial.println("Initializing HIGH-PERFORMANCE Download Engine...");
    
    // Initialize network optimizations with maximum speed settings
    if (!initializeNetworkOptimizations()) {
        Serial.println("Warning: Network optimizations failed");
    }
    
    // Create high-performance buffer manager
    bufferManager = new BufferManager();
    if (!bufferManager || !bufferManager->allocateHighPerformanceBuffers()) {
        Serial.println("Error: Failed to initialize high-performance buffer manager");
        
        // Fallback to smart scaling buffers
        Serial.println("Trying fallback to smart scaling buffers...");
        if (!bufferManager || !bufferManager->allocateSmartScalingBuffers()) {
            Serial.println("Error: Even smart scaling buffers failed");
            return false;
        }
    }
    
    // Create performance monitor
    perfMonitor = new PerformanceMonitor();
    if (!perfMonitor) {
        Serial.println("Error: Failed to create performance monitor");
        return false;
    }
    
    engineInitialized = true;
    
    Serial.println("✓ HIGH-PERFORMANCE Download Engine initialized successfully");
    bufferManager->printMemoryStatus();
    
    return true;
}

void DownloadEngine::shutdown() {
    if (bufferManager) {
        delete bufferManager;
        bufferManager = nullptr;
    }
    
    if (perfMonitor) {
        delete perfMonitor;
        perfMonitor = nullptr;
    }
    
    engineInitialized = false;
    Serial.println("Download Engine shutdown complete");
}

bool DownloadEngine::validateDownloadRequest(const String& url, const String& filename) {
    if (!NetworkOptimizer::validateURL(url)) {
        Serial.println("Invalid URL provided");
        return false;
    }
    
    if (filename.isEmpty()) {
        Serial.println("Invalid filename provided");
        return false;
    }
    
    return true;
}

DownloadResult DownloadEngine::downloadToSPIFFS(const String& url, const String& filename) {
    DownloadResult result;
    
    if (!engineInitialized) {
        if (!initialize()) {
            result.errorMessage = "Failed to initialize download engine";
            return result;
        }
    }
    
    if (!validateDownloadRequest(url, filename)) {
        result.errorMessage = "Invalid download request";
        return result;
    }
    
    currentUrl = url;
    currentFilename = filename;
    
    // Start performance monitoring
    perfMonitor->startMonitoring();
    
    // Create HTTP handler
    HTTPDownloadHandler httpHandler(bufferManager, perfMonitor);
    
    // Create file writer
    FileWriter fileWriter(bufferManager);
    
    // Open file for writing
    if (!fileWriter.openFile(filename)) {
        result.errorMessage = "Failed to open file for writing: " + filename;
        perfMonitor->stopMonitoring();
        return result;
    }
    
    // Execute download
    result = httpHandler.executeDownload(url);
    
    if (result.success) {
        // Write any remaining data and close file
        fileWriter.closeFile();
        
        // Get performance results
        perfMonitor->stopMonitoring();
        result.averageSpeedKBps = perfMonitor->getAverageSpeed();
        result.peakSpeedKBps = perfMonitor->getPeakSpeed();
        result.targetAchieved = perfMonitor->hasAchievedTarget();
        
        // Populate enhanced timing results
        DetailedTiming timing = perfMonitor->getDetailedTiming();
        result.pureTransferSpeedKBps = timing.getPureTransferSpeedKBps(result.totalBytes);
        result.transferEfficiencyPercent = timing.getEfficiencyPercent();
        result.connectionSetupMs = timing.connectionSetupMs;
        result.transferOnlyMs = timing.transferOnlyMs;
        
        // Print enhanced results with separate timing analysis
        perfMonitor->printEnhancedResults(result.totalBytes);
    } else {
        // Clean up on error
        fileWriter.closeFile();
        if (SPIFFS.exists(filename)) {
            SPIFFS.remove(filename);
            Serial.println("Removed incomplete file");
        }
        perfMonitor->stopMonitoring();
    }
    
    return result;
}

DownloadResult DownloadEngine::downloadWithRetry(const String& url, const String& filename, int maxRetries) {
    DownloadResult result;
    
    for (int attempt = 1; attempt <= maxRetries; attempt++) {
        Serial.println("Download attempt " + String(attempt) + "/" + String(maxRetries));
        
        result = downloadToSPIFFS(url, filename);
        
        if (result.success) {
            Serial.println("Download successful on attempt " + String(attempt));
            break;
        } else {
            Serial.println("Attempt " + String(attempt) + " failed: " + result.errorMessage);
            
            if (attempt < maxRetries) {
                Serial.println("Retrying in " + String(RETRY_DELAY_MS) + "ms...");
                delay(RETRY_DELAY_MS);
            }
        }
    }
    
    return result;
}

// ===== HTTP DOWNLOAD HANDLER IMPLEMENTATION =====

HTTPDownloadHandler::HTTPDownloadHandler(BufferManager* bufMgr, PerformanceMonitor* perfMon) 
    : httpsClient(nullptr), secureClient(nullptr), bufferManager(bufMgr), perfMonitor(perfMon) {
}

HTTPDownloadHandler::~HTTPDownloadHandler() {
    cleanupHTTPSConnection();
}

bool HTTPDownloadHandler::setupHTTPSConnection(const String& url) {
    // Create optimized WiFi client
    secureClient = NetworkOptimizer::createOptimizedClient();
    if (!secureClient) {
        return false;
    }
    
    // Create HTTP client
    httpsClient = new HTTPClient();
    if (!httpsClient) {
        NetworkOptimizer::cleanupClient(secureClient);
        secureClient = nullptr;
        return false;
    }
    
    // Begin HTTPS connection
    if (!httpsClient->begin(*secureClient, url)) {
        cleanupHTTPSConnection();
        return false;
    }
    
    // Apply network optimizations
    NetworkOptimizer::configureHTTPClient(*httpsClient, url);
    
    return true;
}

void HTTPDownloadHandler::cleanupHTTPSConnection() {
    if (httpsClient) {
        httpsClient->end();
        delete httpsClient;
        httpsClient = nullptr;
    }
    
    if (secureClient) {
        NetworkOptimizer::cleanupClient(secureClient);
        secureClient = nullptr;
    }
}

DownloadResult HTTPDownloadHandler::executeDownload(const String& url) {
    DownloadResult result;
    
    // Start enhanced timing
    perfMonitor->startConnectionTimer();
    
    if (!setupHTTPSConnection(url)) {
        result.errorMessage = "Failed to setup HTTPS connection";
        return result;
    }
    
    // Perform GET request
    int httpCode = httpsClient->GET();
    
    if (httpCode <= 0) {
        result.errorMessage = "HTTP request failed: " + httpsClient->errorToString(httpCode);
        cleanupHTTPSConnection();
        return result;
    }
    
    if (httpCode != HTTP_CODE_OK) {
        result.errorMessage = "HTTP error code: " + String(httpCode);
        cleanupHTTPSConnection();
        return result;
    }
    
    // Get content length
    int contentLength = httpsClient->getSize();
    Serial.println("Content length: " + String(contentLength) + " bytes");
    
    // Download loop with high-performance buffer handling
    WiFiClient* stream = httpsClient->getStreamPtr();
    uint8_t* buffer = bufferManager->getActiveDownloadBuffer();
    size_t bufferSize = bufferManager->getDownloadBufferSize();
    
    size_t totalBytesRead = 0;
    unsigned long startTime = millis();
    bool firstChunk = true;
    
    Serial.println("Starting HIGH-SPEED download loop...");
    Serial.println("Buffer size: " + String(bufferSize / 1024) + " KB");
    Serial.println("Double buffering: " + String(bufferManager->isDoubleBufferingEnabled() ? "ENABLED" : "DISABLED"));
    
    while (httpsClient->connected() && (contentLength == -1 || totalBytesRead < contentLength)) {
        size_t bytesRead = 0;
        
        if (downloadChunk(buffer, bufferSize, bytesRead)) {
            if (bytesRead > 0) {
                // Mark first byte for enhanced timing
                if (firstChunk) {
                    perfMonitor->markFirstByte();
                    firstChunk = false;
                }
                
                totalBytesRead += bytesRead;
                perfMonitor->updateProgress(totalBytesRead);
                
                // If double buffering is enabled, we could implement
                // simultaneous write operations here in the future
                
            } else {
                delay(1); // Small delay if no data, but keep it minimal for speed
            }
        } else {
            result.errorMessage = "Failed to download chunk";
            break;
        }
        
        // Check for timeout
        if (millis() - startTime > HTTP_CONNECTION_TIMEOUT) {
            result.errorMessage = "Download timeout";
            break;
        }
    }
    
    result.totalBytes = totalBytesRead;
    result.downloadTimeMs = millis() - startTime;
    
    // Stop enhanced timing
    perfMonitor->stopEnhancedMonitoring();
    
    // Check if download was complete
    if (result.errorMessage.isEmpty()) {
        if (contentLength > 0 && totalBytesRead != contentLength) {
            result.errorMessage = "Incomplete download: " + String(totalBytesRead) + "/" + String(contentLength) + " bytes";
        } else {
            result.success = true;
            Serial.println("Download completed successfully");
        }
    }
    
    cleanupHTTPSConnection();
    return result;
}

bool HTTPDownloadHandler::downloadChunk(uint8_t* buffer, size_t bufferSize, size_t& bytesRead) {
    if (!httpsClient || !secureClient) {
        return false;
    }
    
    WiFiClient* stream = httpsClient->getStreamPtr();
    size_t available = stream->available();
    
    if (available > 0) {
        size_t toRead = min(available, bufferSize);
        bytesRead = stream->readBytes(buffer, toRead);
        return true;
    }
    
    bytesRead = 0;
    return true;
}

int HTTPDownloadHandler::getContentLength() const {
    if (httpsClient) {
        return httpsClient->getSize();
    }
    return -1;
}

bool HTTPDownloadHandler::isConnected() const {
    return httpsClient && httpsClient->connected();
}

String HTTPDownloadHandler::getLastHTTPError() const {
    if (httpsClient) {
        return httpsClient->errorToString(httpsClient->GET());
    }
    return "No HTTP client available";
}

// ===== FILE WRITER IMPLEMENTATION =====

FileWriter::FileWriter(BufferManager* bufMgr) 
    : bufferManager(bufMgr), currentFilename(""), totalBytesWritten(0), 
      writeBufferPos(0), fileOpen(false) {
}

FileWriter::~FileWriter() {
    closeFile();
}

bool FileWriter::openFile(const String& filename) {
    if (fileOpen) {
        closeFile();
    }
    
    // Check SPIFFS space
    if (!validateFileSpace(0)) { // We'll validate actual size during download
        return false;
    }
    
    currentFile = SPIFFS.open(filename, FILE_WRITE);
    if (!currentFile) {
        Serial.println("Failed to open file: " + filename);
        return false;
    }
    
    currentFilename = filename;
    totalBytesWritten = 0;
    writeBufferPos = 0;
    fileOpen = true;
    
    Serial.println("File opened for writing: " + filename);
    return true;
}

bool FileWriter::writeData(const uint8_t* data, size_t dataSize) {
    if (!fileOpen || !currentFile) {
        return false;
    }
    
    size_t bytesWritten = currentFile.write(data, dataSize);
    
    if (bytesWritten != dataSize) {
        Serial.println("File write error: wrote " + String(bytesWritten) + " of " + String(dataSize) + " bytes");
        return false;
    }
    
    totalBytesWritten += bytesWritten;
    return true;
}

bool FileWriter::writeChunk(const uint8_t* data, size_t chunkSize) {
    return writeData(data, chunkSize);
}

bool FileWriter::closeFile() {
    if (fileOpen && currentFile) {
        flushWriteBuffer();
        currentFile.close();
        fileOpen = false;
        
        Serial.println("File closed: " + currentFilename + " (" + String(totalBytesWritten) + " bytes written)");
        return true;
    }
    return false;
}

bool FileWriter::flushWriteBuffer() {
    // Simple implementation - just flush the file
    if (fileOpen && currentFile) {
        currentFile.flush();
        return true;
    }
    return false;
}

bool FileWriter::validateFileSpace(size_t requiredBytes) {
    size_t totalBytes, usedBytes;
    if (!getSPIFFSInfo(totalBytes, usedBytes)) {
        Serial.println("Failed to get SPIFFS info");
        return false;
    }
    
    size_t availableBytes = totalBytes - usedBytes;
    
    if (requiredBytes > 0 && requiredBytes > availableBytes) {
        Serial.println("Insufficient SPIFFS space: need " + String(requiredBytes) + ", have " + String(availableBytes));
        return false;
    }
    
    return true;
}

void FileWriter::printWriteStatistics() const {
    Serial.println("=== FILE WRITE STATISTICS ===");
    Serial.println("File: " + currentFilename);
    Serial.println("Bytes written: " + String(totalBytesWritten));
    Serial.println("Status: " + String(fileOpen ? "OPEN" : "CLOSED"));
    Serial.println("==============================");
}

// ===== FACTORY FUNCTIONS =====

DownloadEngine* createDownloadEngine() {
    DownloadEngine* engine = new DownloadEngine();
    if (engine && engine->initialize()) {
        return engine;
    }
    
    if (engine) {
        delete engine;
    }
    return nullptr;
}

void destroyDownloadEngine(DownloadEngine* engine) {
    if (engine) {
        engine->shutdown();
        delete engine;
    }
}
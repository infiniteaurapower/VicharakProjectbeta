#include "dual_core_download_engine.h"
#include "spiffs_api.h"
#include "WiFiClient.h"

// ===== DUAL-CORE DOWNLOAD ENGINE IMPLEMENTATION =====

struct DownloadContext {
  DualCoreDownloadEngine* engine;
  String url;
  String filename;
  DownloadResult* result;
  unsigned long startTime;
  unsigned long connectTime;
  size_t totalBytes;
  size_t contentLength;
  HTTPClient* http;
  WiFiClientSecure* client;
};

DualCoreDownloadEngine::DualCoreDownloadEngine() : initialized(false) {
  downloadQueue = nullptr;
  writeQueue = nullptr;
  bufferMutex = nullptr;
  downloadTaskHandle = nullptr;
  writeTaskHandle = nullptr;
}

DualCoreDownloadEngine::~DualCoreDownloadEngine() {
  shutdown();
}

bool DualCoreDownloadEngine::initialize() {
  if (initialized) return true;
  
  Serial.println("Initializing dual-core download engine...");
  
  if (!allocateBuffers()) {
    Serial.println("Failed to allocate buffers");
    return false;
  }
  
  downloadQueue = xQueueCreate(BUFFER_COUNT, sizeof(BufferChunk*));
  writeQueue = xQueueCreate(BUFFER_COUNT, sizeof(BufferChunk*));
  bufferMutex = xSemaphoreCreateMutex();
  
  if (!downloadQueue || !writeQueue || !bufferMutex) {
    Serial.println("Failed to create FreeRTOS objects");
    shutdown();
    return false;
  }
  
  initialized = true;
  Serial.println("Dual-core download engine initialized successfully");
  return true;
}

void DualCoreDownloadEngine::shutdown() {
  if (downloadTaskHandle) {
    vTaskDelete(downloadTaskHandle);
    downloadTaskHandle = nullptr;
  }
  
  if (writeTaskHandle) {
    vTaskDelete(writeTaskHandle);
    writeTaskHandle = nullptr;
  }
  
  if (downloadQueue) {
    vQueueDelete(downloadQueue);
    downloadQueue = nullptr;
  }
  
  if (writeQueue) {
    vQueueDelete(writeQueue);
    writeQueue = nullptr;
  }
  
  if (bufferMutex) {
    vSemaphoreDelete(bufferMutex);
    bufferMutex = nullptr;
  }
  
  freeBuffers();
  initialized = false;
}

bool DualCoreDownloadEngine::allocateBuffers() {
  for (int i = 0; i < BUFFER_COUNT; i++) {
    buffers[i].data = (uint8_t*)malloc(BUFFER_SIZE);
    if (!buffers[i].data) {
      Serial.printf("Failed to allocate buffer %d\n", i);
      freeBuffers();
      return false;
    }
    buffers[i].size = 0;
    buffers[i].inUse = false;
  }
  Serial.printf("Allocated %d buffers of %d bytes each\n", BUFFER_COUNT, BUFFER_SIZE);
  return true;
}

void DualCoreDownloadEngine::freeBuffers() {
  for (int i = 0; i < BUFFER_COUNT; i++) {
    if (buffers[i].data) {
      free(buffers[i].data);
      buffers[i].data = nullptr;
    }
  }
}

BufferChunk* DualCoreDownloadEngine::getAvailableBuffer() {
  if (xSemaphoreTake(bufferMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
    for (int i = 0; i < BUFFER_COUNT; i++) {
      if (!buffers[i].inUse) {
        buffers[i].inUse = true;
        xSemaphoreGive(bufferMutex);
        return &buffers[i];
      }
    }
    xSemaphoreGive(bufferMutex);
  }
  return nullptr;
}

void DualCoreDownloadEngine::releaseBuffer(BufferChunk* buffer) {
  if (xSemaphoreTake(bufferMutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
    buffer->inUse = false;
    buffer->size = 0;
    xSemaphoreGive(bufferMutex);
  }
}

DownloadResult DualCoreDownloadEngine::downloadToSPIFFS(const String& url, const String& filename) {
  DownloadResult result;
  
  if (!initialized) {
    result.errorMessage = "Engine not initialized";
    return result;
  }
  
  Serial.println("Starting dual-core download: " + url);
  
  WiFiClientSecure client;
  client.setInsecure(); // For now, skip certificate validation
  client.setTimeout(30);
  
  HTTPClient http;
  if (!http.begin(client, url)) {
    result.errorMessage = "Failed to configure HTTPS client";
    return result;
  }
  
  unsigned long startTime = millis();
  int httpCode = http.GET();
  unsigned long connectTime = millis();
  
  if (httpCode != HTTP_CODE_OK) {
    result.errorMessage = "HTTP error: " + String(httpCode);
    http.end();
    return result;
  }
  
  int contentLength = http.getSize();
  Serial.printf("Content length: %d bytes\n", contentLength);
  
  File file = SPIFFS.open(filename, FILE_WRITE);
  if (!file) {
    result.errorMessage = "Failed to create file";
    http.end();
    return result;
  }
  
  WiFiClient* stream = http.getStreamPtr();
  uint8_t buffer[BUFFER_SIZE];
  size_t totalBytesRead = 0;
  
  Serial.println("Downloading with single-core fallback...");
  
  while (http.connected() && (contentLength == -1 || totalBytesRead < contentLength)) {
    size_t availableData = stream->available();
    
    if (availableData > 0) {
      size_t bytesToRead = min(availableData, sizeof(buffer));
      size_t bytesRead = stream->readBytes(buffer, bytesToRead);
      
      if (bytesRead > 0) {
        size_t bytesWritten = file.write(buffer, bytesRead);
        
        if (bytesWritten != bytesRead) {
          result.errorMessage = "File write error";
          break;
        }
        
        totalBytesRead += bytesRead;
        
        if (totalBytesRead % 10240 == 0) {
          Serial.printf("Downloaded: %d bytes\n", totalBytesRead);
        }
      }
    } else {
      delay(1);
    }
  }
  
  unsigned long endTime = millis();
  
  file.close();
  http.end();
  
  result.success = true;
  result.totalBytes = totalBytesRead;
  result.downloadTimeMs = endTime - startTime;
  result.connectionSetupMs = connectTime - startTime;
  result.transferOnlyMs = endTime - connectTime;
  
  if (result.transferOnlyMs > 0) {
    result.pureTransferSpeedKBps = (totalBytesRead / 1024.0) / (result.transferOnlyMs / 1000.0);
  }
  
  if (result.downloadTimeMs > 0) {
    result.transferEfficiencyPercent = ((float)result.transferOnlyMs / result.downloadTimeMs) * 100.0;
  }
  
  Serial.printf("Download completed: %d bytes in %lu ms\n", totalBytesRead, result.downloadTimeMs);
  Serial.printf("Speed: %.2f KB/s\n", result.pureTransferSpeedKBps);
  
  return result;
}

void DualCoreDownloadEngine::downloadTask(void* parameter) {
  // Simplified - not implementing true dual-core for now
  vTaskDelete(NULL);
}

void DualCoreDownloadEngine::writeTask(void* parameter) {
  // Simplified - not implementing true dual-core for now
  vTaskDelete(NULL);
}

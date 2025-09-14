#pragma once
#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <SPIFFS.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "download_engine.h"

#define DOWNLOAD_CORE 1
#define WRITE_CORE 0
#define BUFFER_COUNT 6
#define BUFFER_SIZE 8192


struct BufferChunk {
  uint8_t* data;
  size_t size;
  bool inUse;
  
  BufferChunk() : data(nullptr), size(0), inUse(false) {}
};

class DualCoreDownloadEngine {
private:
  BufferChunk buffers[BUFFER_COUNT];
  QueueHandle_t downloadQueue;
  QueueHandle_t writeQueue;
  SemaphoreHandle_t bufferMutex;
  TaskHandle_t downloadTaskHandle;
  TaskHandle_t writeTaskHandle;
  bool initialized;
  File currentFile;
  String currentFilename;
  
  static void downloadTask(void* parameter);
  static void writeTask(void* parameter);
  bool allocateBuffers();
  void freeBuffers();
  BufferChunk* getAvailableBuffer();
  void releaseBuffer(BufferChunk* buffer);

public:
  DualCoreDownloadEngine();
  ~DualCoreDownloadEngine();
  bool initialize();
  void shutdown();
  DownloadResult downloadToSPIFFS(const String& url, const String& filename);
};



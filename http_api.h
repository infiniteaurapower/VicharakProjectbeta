#pragma once
#include <Arduino.h>
#include "download_engine.h"

#define HTTP_TIMEOUT 30000
#define DOWNLOAD_BUFFER_SIZE 8192
#define MAX_REDIRECTS 3


DownloadResult downloadFileToSPIFFS(const String& url, const String& filename);
bool validateHttpsUrl(const String& url);
void printDownloadProgress(size_t current, size_t total);
String httpGet(const String& url);
bool initializeHighSpeedDownload();
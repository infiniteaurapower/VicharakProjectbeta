#include "wifi_api.h"
#include "http_api.h"
#include "spiffs_api.h"
#include "dual_core_download_engine.h"

// Helper function to print a line of characters, replacing the .repeat() method
void printLine(char c, int len) {
  for (int i = 0; i < len; i++) {
    Serial.print(c);
  }
  Serial.println();
}

// CPU and system optimization
void optimizeCPUFrequency() {
  // Set CPU to maximum frequency (240MHz)
  setCpuFrequencyMhz(240);
  Serial.println("CPU Frequency set to: " + String(getCpuFrequencyMhz()) + " MHz");
  
  // Optimize system for high-speed operations
  Serial.println("System optimizations applied");
}

void showConfigMenu();
void configureDownloadUrl();
void startHighSpeedDownload();
void startDualCoreDownload();
void runProgressiveSpeedTest();

// Global dual-core download engine
DualCoreDownloadEngine* dualCoreEngine = nullptr;
const char* ssid = "Airtel_Vive_7601";
const char* password = "9910907601@123";
String downloadUrl = "https://httpbin.org/bytes/1024"; // test file


void setup() {
  Serial.begin(19200); // Increase baud rate for faster serial communication
  Serial.println("ESP32 DUAL-CORE HIGH-SPEED Downloader Starting...");
  // Optimize CPU frequency first
  optimizeCPUFrequency();
  
  // Print ESP32 system info with dual-core emphasis
  Serial.println("\n=== ESP32 DUAL-CORE SYSTEM INFO ===");
  Serial.println("Chip Model: " + String(ESP.getChipModel()));
  Serial.println("Chip Revision: " + String(ESP.getChipRevision()));
  Serial.println("CPU Cores: 2 (Dual-Core Xtensa LX6)");
  Serial.println("CPU Frequency: " + String(ESP.getCpuFreqMHz()) + " MHz per core");
  Serial.println("Flash Size: " + String(ESP.getFlashChipSize() / (1024*1024)) + " MB");
  Serial.println("Free Heap: " + String(ESP.getFreeHeap()) + " bytes");
  Serial.println("PSRAM Size: " + String(ESP.getPsramSize()) + " bytes");
  Serial.println("FreeRTOS: ENABLED for dual-core operations");
  Serial.println("=====================================\n");

  if (!startSPIFFS()) {
    Serial.println("SPIFFS Mount Failed");
    while (true);
  } 
  delay(1000);

  if (!connectToWiFi(ssid, password)) while (true);

  showConfigMenu();


  unsigned long startTime = millis();
  bool connected = false;
  Serial.println("Press 'c' to configure URL, or wait 10 seconds to use default URL...");
  while (millis() - startTime < 10000 && !connected) {
    if (Serial.available()) {
      String input = Serial.readStringUntil('\n');
      input.trim();
      if (input.equalsIgnoreCase("c")) {
        configureDownloadUrl();
        connected = true;
      }
    }
    delay(100);
  }

  if (!connected) {
    Serial.println("Using default URL: " + downloadUrl);
  }

  // AUTO-START with DUAL-CORE (changed from single-core)
  Serial.println("AUTO-STARTING DUAL-CORE DOWNLOAD...");
  startDualCoreDownload();
}

void loop() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    // CHANGED: Default command now triggers dual-core
    if (command == "download" || command == "dual" || command == "dualcore") {
      startDualCoreDownload();
    } else if (command == "single" || command == "singlecore") {
      startHighSpeedDownload();
    } else if (command == "config") {
      configureDownloadUrl();
    } else if (command == "list") {
      listSPIFFSFiles();
    } else if (command == "help") {
      showConfigMenu();
    } else if (command == "speedtest") {
      runProgressiveSpeedTest();
    } else if (command.startsWith("read ")) {
      String filename = command.substring(5);
      readAndPrintFile(filename);
    }
  }
  
  delay(100);
}


void showConfigMenu() {
  Serial.println("\n=== ESP32 DUAL-CORE DOWNLOADER MENU ===");
  Serial.println("COMMANDS:");
  Serial.println("download/dual    - DUAL-CORE download (DEFAULT, FASTEST)");
  Serial.println("single           - Single-core download (fallback)");
  Serial.println("c/config         - Configure download URL");
  Serial.println("speedtest        - Progressive speed test");
  Serial.println("list             - List SPIFFS files");
  Serial.println("read <file>      - Read and display file");
  Serial.println("help             - Show this menu");
  Serial.println("=======================================\n");
  Serial.println("NOTE: Dual-core mode uses both ESP32 cores simultaneously:");
  Serial.println("   • Core 1: HTTP download operations");
  Serial.println("   • Core 0: File write operations");
  Serial.println("   • Expected speed improvement: 40-70% faster\n");
}


void configureDownloadUrl() {
  Serial.println("Enter the download URL(pressing Enter runs the current URL):");
  Serial.println("Current URL: " + downloadUrl);
  Serial.print("New URL: ");


  unsigned long startTime = millis();
  String newUrl = "";
  while (millis() - startTime < 30000) {
    if (Serial.available()) {
      newUrl = Serial.readStringUntil('\n');
      newUrl.trim();
      break;
    }
    delay(100);
  }
  
  if (newUrl.length() > 0 && newUrl.startsWith("https://")) {
    downloadUrl = newUrl;
    Serial.println("URL updated to: " + downloadUrl);
  } else if (newUrl.length() > 0) {
    Serial.println("Error: URL must start with https://");
  } else {
    Serial.println("Keeping current URL");
  }
}

void startHighSpeedDownload() {
  if (!initializeHighSpeedDownload()) {
      Serial.println("CRITICAL: Download engine failed to initialize!");
      return;
  }
  
  // FIX: Replaced .repeat() with printLine()
  Serial.println();
  printLine('=', 50);
  Serial.println("HIGH-SPEED DOWNLOAD STARTING");
  printLine('=', 50);

  Serial.println("URL: " + downloadUrl);
  Serial.println("Target Speed: >=400 KB/s");
  // Generate filename with timestamp
  String filename = "/highspeed_" + String(millis()) + ".bin";
  // Perform high-speed download with performance measurement
  unsigned long downloadStart = millis();
  DownloadResult result = downloadFileToSPIFFS(downloadUrl, filename);
  unsigned long downloadEnd = millis();
  
  // Display detailed results
  // FIX: Replaced incorrect .substring() with printLine()
  Serial.println();
  printLine('=', 50);
  Serial.println("HIGH-SPEED DOWNLOAD RESULTS");
  printLine('=', 50);

  Serial.println("Status: " + (result.success ? String("SUCCESS") : String("FAILED")));
  Serial.println("File: " + filename);
  Serial.println("Size: " + String(result.totalBytes) + " bytes (" + String(result.totalBytes/1024.0, 1) + " KB)");
  Serial.println("Time: " + String(result.downloadTimeMs) + " ms (" + String(result.downloadTimeMs/1000.0, 1) + " seconds)");
  
  if (result.success && result.downloadTimeMs > 0) {
    // Use enhanced speed measurements
    float overallSpeedKBps = (result.totalBytes / 1024.0) / (result.downloadTimeMs / 1000.0);
    float pureSpeedKBps = result.pureTransferSpeedKBps;
    float efficiency = result.transferEfficiencyPercent;
    
    Serial.println("\nSPEED PERFORMANCE:");
    Serial.println("Overall speed: " + String(overallSpeedKBps, 2) + " KB/s (" + String(overallSpeedKBps / 1024.0, 3) + " MB/s)");
    Serial.println("Pure transfer speed: " + String(pureSpeedKBps, 2) + " KB/s (" + String(pureSpeedKBps / 1024.0, 3) + " MB/s)");
    Serial.println("Transfer efficiency: " + String(efficiency, 1) + "%");
    Serial.println("Connection setup: " + String(result.connectionSetupMs) + " ms");
    Serial.println("Transfer only: " + String(result.transferOnlyMs) + " ms");
    
    // Evaluate performance based on pure transfer speed (consistent across file sizes)
    if (pureSpeedKBps >= 400.0) {
      Serial.println("TARGET SPEED ACHIEVED! (>=400 KB/s pure transfer)");
    } else {
      float improvement = (400.0 - pureSpeedKBps) / pureSpeedKBps * 100;
      Serial.println("WARNING: Target speed not met (need >=400 KB/s pure transfer)");
      Serial.println("Need " + String(improvement, 1) + "% more speed to reach target");
    }
    
    // Performance comparison with previous results
    Serial.println("\nIMPROVEMENT ANALYSIS:");
    Serial.println("Previous pure speed: ~106 KB/s");
    float improvementRatio = pureSpeedKBps / 106.0;
    Serial.println("Current pure speed: " + String(pureSpeedKBps, 2) + " KB/s");
    Serial.println("Pure speed improvement: " + String(improvementRatio, 2) + "x faster");
    Serial.println("NOTE: Pure speed excludes connection overhead for consistent measurement");
  }
  
  if (result.errorMessage.length() > 0) {
    Serial.println("ERROR: " + result.errorMessage);
  }
  
  // FIX: Replaced incorrect .substring() with printLine()
  printLine('=', 50);
  Serial.println("Download completed. Type 'download' to test again.");
  Serial.println();
}

void startDualCoreDownload() {
  // FIX: Replaced incorrect .substring() with printLine()
  Serial.println();
  printLine('=', 60);
  Serial.println("DUAL-CORE HIGH-SPEED DOWNLOAD STARTING");
  printLine('=', 60);

  Serial.println("URL: " + downloadUrl);
  Serial.println("Mode: ESP32 Dual-Core with FreeRTOS");
  Serial.println("Download Core: Core " + String(DOWNLOAD_CORE));
  Serial.println("Write Core: Core " + String(WRITE_CORE));
  Serial.println("Target Speed: >=400 KB/s (dual-core advantage)");
  Serial.println("Buffer Pool: 6 buffers for optimal throughput");

  // Initialize dual-core engine if not already done
  if (!dualCoreEngine) {
    dualCoreEngine = new DualCoreDownloadEngine();
    if (!dualCoreEngine || !dualCoreEngine->initialize()) {
      Serial.println("ERROR: Failed to initialize dual-core download engine");
      if (dualCoreEngine) {
        delete dualCoreEngine;
        dualCoreEngine = nullptr;
      }
      return;
    }
  }
  
  // Generate filename with timestamp
  String filename = "/dualcore_" + String(millis()) + ".bin";
  // Perform dual-core download with performance measurement
  unsigned long downloadStart = millis();
  DownloadResult result = dualCoreEngine->downloadToSPIFFS(downloadUrl, filename);
  unsigned long downloadEnd = millis();
  
  // Display detailed results
  // FIX: Replaced incorrect .substring() with printLine()
  Serial.println();
  printLine('=', 60);
  Serial.println("DUAL-CORE DOWNLOAD RESULTS");
  printLine('=', 60);

  Serial.println("Status: " + (result.success ? String("SUCCESS") : String("FAILED")));
  Serial.println("File: " + filename);
  Serial.println("Size: " + String(result.totalBytes) + " bytes (" + String(result.totalBytes/1024.0, 1) + " KB)");
  Serial.println("Time: " + String(result.downloadTimeMs) + " ms (" + String(result.downloadTimeMs/1000.0, 1) + " seconds)");
  Serial.println("Mode: ESP32 Dual-Core (Download=Core" + String(DOWNLOAD_CORE) + ", Write=Core" + String(WRITE_CORE) + ")");
  
  if (result.success && result.downloadTimeMs > 0) {
    // Use enhanced speed measurements for dual-core
    float overallSpeedKBps = (result.totalBytes / 1024.0) / (result.downloadTimeMs / 1000.0);
    float pureSpeedKBps = result.pureTransferSpeedKBps;
    float efficiency = result.transferEfficiencyPercent;
    
    Serial.println("\nDUAL-CORE SPEED PERFORMANCE:");
    Serial.println("Overall speed: " + String(overallSpeedKBps, 2) + " KB/s (" + String(overallSpeedKBps / 1024.0, 3) + " MB/s)");
    Serial.println("Pure transfer speed: " + String(pureSpeedKBps, 2) + " KB/s (" + String(pureSpeedKBps / 1024.0, 3) + " MB/s)");
    Serial.println("Transfer efficiency: " + String(efficiency, 1) + "%");
    Serial.println("Connection setup: " + String(result.connectionSetupMs) + " ms");
    Serial.println("Transfer only: " + String(result.transferOnlyMs) + " ms");
    
    // Evaluate dual-core performance based on pure transfer speed
    if (pureSpeedKBps >= 600.0) {
      Serial.println("DUAL-CORE TARGET ACHIEVED! (>=600 KB/s pure transfer)");
    } else if (pureSpeedKBps >= 400.0) {
      Serial.println("EXCELLENT SPEED! (>=400 KB/s pure transfer)");
    } else {
      float improvement = (600.0 - pureSpeedKBps) / pureSpeedKBps * 100;
      Serial.println("WARNING: Dual-core target not met (need >=600 KB/s pure transfer)");
      Serial.println("Need " + String(improvement, 1) + "% more speed to reach dual-core target");
    }
    
    // Performance comparison with single-core results
    Serial.println("\nDUAL-CORE IMPROVEMENT ANALYSIS:");
    Serial.println("Single-core pure speed: ~400 KB/s (estimated)");
    float dualCoreImprovement = pureSpeedKBps / 400.0;
    Serial.println("Dual-core pure speed: " + String(pureSpeedKBps, 2) + " KB/s");
    Serial.println("Dual-core advantage: " + String(dualCoreImprovement, 2) + "x faster");
    Serial.println("NOTE: Pure speed measurement ensures consistent comparison");
    
    // Core utilization info
    Serial.println("\nCORE UTILIZATION:");
    Serial.println("Core " + String(DOWNLOAD_CORE) + " (Download): HTTP client + network processing");
    Serial.println("Core " + String(WRITE_CORE) + " (Write): SPIFFS file operations + buffer management");
    Serial.println("Parallel processing: " + String(result.success ? "ACTIVE" : "FAILED"));
  }
  
  if (result.errorMessage.length() > 0) {
    Serial.println("ERROR: " + result.errorMessage);
  }
  
  // FIX: Replaced incorrect .substring() with printLine()
  printLine('=', 60);
  Serial.println("Dual-core download completed. Type 'dualcore' to test again.");
  Serial.println("Type 'download' for single-core comparison.");
  Serial.println();
}

void runProgressiveSpeedTest() {
  Serial.println("\n=== PROGRESSIVE SPEED TEST ===");
  
  // Test different file sizes to understand speed patterns
  struct TestFile {
    String name;
    String url;
    size_t expectedSize;
  };
  
  TestFile testFiles[] = {
    {"1KB", "https://httpbin.org/bytes/1024", 1024},
    {"10KB", "https://httpbin.org/bytes/10240", 10240},
    {"100KB", "https://httpbin.org/bytes/102400", 102400},
    {"1MB", "https://httpbin.org/bytes/1048576", 1048576},
    {"5MB", "https://httpbin.org/bytes/5242880", 5242880},
    {"10MB", "https://httpbin.org/bytes/10485760", 10485760}
  };
  
  Serial.println("Testing download speeds across different file sizes...");
  Serial.println("File Size | Overall Speed | Pure Speed | Setup Time | Efficiency");
  Serial.println("----------|---------------|------------|------------|----------");
  
  for (int i = 0; i < 6; i++) {
    Serial.println("\nTesting " + testFiles[i].name + " file...");
    
    String filename = "/test_" + testFiles[i].name + "_" + String(millis()) + ".bin";
    
    // Use enhanced performance monitoring
    DownloadResult result = downloadFileToSPIFFS(testFiles[i].url, filename);
    
    if (result.success) {
      float overallSpeed = (result.totalBytes / 1024.0) / (result.downloadTimeMs / 1000.0);
      float pureSpeed = result.pureTransferSpeedKBps;
      float efficiency = result.transferEfficiencyPercent;
      
      Serial.printf("%-9s | %7.1f KB/s | %7.1f KB/s | %7lu ms | %6.1f%%\n",
        testFiles[i].name.c_str(),
        overallSpeed,
        pureSpeed,
        result.connectionSetupMs,
        efficiency
      );
    } else {
      Serial.println(testFiles[i].name + " - FAILED: " + result.errorMessage);
    }
    
    delay(1000); // Cool down between tests
  }
  
  Serial.println("\n=== SPEED TEST ANALYSIS ===");
  Serial.println("Expected pattern:");
  Serial.println("   - Small files (1KB-10KB): Lower overall speeds due to setup overhead");
  Serial.println("   - Medium files (100KB-1MB): Improving overall speeds as overhead becomes smaller");
  Serial.println("   - Large files (5MB+): Pure speed should be consistent across all sizes");
  Serial.println("");
  Serial.println("Recommendations:");
  Serial.println("   - Use files >1MB for accurate speed measurements");
  Serial.println("   - Focus on 'Pure Speed' for consistent performance evaluation");
  Serial.println("   - Pure speed should remain constant regardless of file size");
  Serial.println("   - High efficiency percentage indicates good connection quality");
}
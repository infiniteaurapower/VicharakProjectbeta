#pragma once
#include <Arduino.h>

// Enhanced timing structure for accurate speed measurement
struct DetailedTiming {
    unsigned long connectionSetupMs;
    unsigned long firstByteMs;  // Time to first data byte
    unsigned long transferOnlyMs;  // Pure transfer time
    unsigned long totalTimeMs;
    
    DetailedTiming() : connectionSetupMs(0), firstByteMs(0), transferOnlyMs(0), totalTimeMs(0) {}
    
    // Calculate pure transfer speed (excluding overhead)
    float getPureTransferSpeedKBps(size_t bytes) const {
        if (transferOnlyMs == 0) return 0.0;
        return (bytes / 1024.0) * 1000.0 / transferOnlyMs;
    }
    
    // Calculate overall speed (including overhead)
    float getOverallSpeedKBps(size_t bytes) const {
        if (totalTimeMs == 0) return 0.0;
        return (bytes / 1024.0) * 1000.0 / totalTimeMs;
    }
    
    // Get efficiency percentage (transfer time vs total time)
    float getEfficiencyPercent() const {
        if (totalTimeMs == 0) return 0.0;
        return (transferOnlyMs * 100.0) / totalTimeMs;
    }
};

// Performance monitoring constants
const int SPEED_UPDATE_INTERVAL_MS = 1000;     // Update speed every 1 second
const int PROGRESS_UPDATE_INTERVAL_MS = 2000;  // Update progress every 2 seconds
const int PERFORMANCE_HISTORY_SIZE = 10;       // Keep last 10 speed measurements
const float TARGET_SPEED_KBPS = 400.0;         // Target speed in KB/s

/**
 * Performance Monitor - Handles all performance tracking and reporting
 * Responsibilities:
 * - Download speed calculation
 * - Progress tracking and reporting
 * - Performance metrics collection
 * - Timing measurements
 * - Results analysis and reporting
 */
class PerformanceMonitor {
private:
    unsigned long startTime;
    unsigned long lastUpdateTime;
    unsigned long lastSpeedUpdateTime;
    size_t totalBytes;
    size_t lastByteCount;
    float currentSpeedKBps;
    float averageSpeedKBps;
    float speedHistory[PERFORMANCE_HISTORY_SIZE];
    int historyIndex;
    bool isActive;
    
    // Enhanced timing variables
    unsigned long connectionStartTime;
    unsigned long firstByteTime;
    unsigned long transferStartTime;
    bool firstByteReceived;
    DetailedTiming detailedTiming;
    
public:
    PerformanceMonitor();
    ~PerformanceMonitor();
    
    // Monitoring control
    void startMonitoring();
    void stopMonitoring();
    void resetMonitoring();
    bool isMonitoringActive() const { return isActive; }
    
    // Enhanced timing control
    void startConnectionTimer();
    void markFirstByte();
    void stopEnhancedMonitoring();
    DetailedTiming getDetailedTiming() const { return detailedTiming; }
    
    // Progress tracking
    void updateProgress(size_t bytesTransferred);
    void updateProgress(size_t current, size_t total);
    void printProgress() const;
    void printProgress(size_t current, size_t total) const;
    
    // Speed calculation
    void calculateCurrentSpeed(size_t newBytes);
    void updateSpeedHistory();
    float getCurrentSpeed() const { return currentSpeedKBps; }
    float getAverageSpeed() const { return averageSpeedKBps; }
    float getPeakSpeed() const;
    
    // Timing methods
    unsigned long getElapsedTime() const;
    unsigned long getElapsedTimeMs() const { return getElapsedTime(); }
    float getElapsedTimeSeconds() const;
    
    // Results and reporting
    void printDetailedResults(size_t totalBytesTransferred) const;
    void printEnhancedResults(size_t totalBytesTransferred) const;
    void printSpeedSummary() const;
    void printPerformanceAnalysis() const;
    bool hasAchievedTarget() const;
    
    // Utility methods
    void printSpeedInAllUnits(float speedKBps) const;
    String getPerformanceRating(float speedKBps) const;
    String getSpeedAnalysisReport() const;
    
    // Static utility methods
    static float convertBytesToKB(size_t bytes);
    static float convertBytesToMB(size_t bytes);
    static float calculateSpeedKBps(size_t bytes, unsigned long timeMs);
    static String formatSpeed(float speedKBps);
    static String formatTime(unsigned long timeMs);
    static String formatBytes(size_t bytes);
};

// Performance results structure
struct PerformanceResults {
    bool success;
    size_t totalBytes;
    unsigned long totalTimeMs;
    float averageSpeedKBps;
    float peakSpeedKBps;
    bool targetAchieved;
    String performanceRating;
    String analysisReport;
    
    PerformanceResults() : success(false), totalBytes(0), totalTimeMs(0),
                          averageSpeedKBps(0), peakSpeedKBps(0), targetAchieved(false),
                          performanceRating(""), analysisReport("") {}
};

// Function declarations for C-style access
PerformanceResults analyzePerformance(size_t bytes, unsigned long timeMs);
void printPerformanceReport(const PerformanceResults& results);
#pragma once
#include <Arduino.h>

// HIGH-PERFORMANCE BUFFER SIZE CONSTANTS (Smart Scaling)
const size_t SMALL_DOWNLOAD_BUFFER_SIZE = 32768;     // 32KB (minimum for high speed)
const size_t DEFAULT_DOWNLOAD_BUFFER_SIZE = 65536;   // 64KB (standard high speed)
const size_t LARGE_DOWNLOAD_BUFFER_SIZE = 131072;    // 128KB (maximum performance)
const size_t XLARGE_DOWNLOAD_BUFFER_SIZE = 262144;   // 256KB (if enough RAM)

const size_t SMALL_WRITE_BUFFER_SIZE = 16384;        // 16KB (minimum for high speed)
const size_t DEFAULT_WRITE_BUFFER_SIZE = 32768;      // 32KB (standard high speed)
const size_t LARGE_WRITE_BUFFER_SIZE = 65536;        // 64KB (maximum performance)

// DOUBLE BUFFERING CONSTANTS
const size_t DOUBLE_BUFFER_COUNT = 2;                // Two buffers for ping-pong

// Memory management constants (more aggressive)
const size_t MIN_FREE_HEAP_REQUIRED = 80000;         // 80KB minimum free heap for high performance
const float HEAP_SAFETY_MARGIN = 0.15;               // 15% safety margin (more aggressive)

/**
 * Buffer Manager - HIGH-PERFORMANCE with Smart Scaling & Double Buffering
 * Responsibilities:
 * - Smart buffer size calculation based on available RAM
 * - Double buffering for simultaneous download/write operations
 * - Memory allocation and deallocation
 * - High-performance memory management
 * - Buffer pool management with ping-pong buffers
 */
class BufferManager {
private:
    // Double buffering system
    uint8_t* downloadBuffers[DOUBLE_BUFFER_COUNT];
    uint8_t* writeBuffers[DOUBLE_BUFFER_COUNT];
    size_t downloadBufferSize;
    size_t writeBufferSize;
    int activeDownloadBuffer;
    int activeWriteBuffer;
    bool buffersAllocated;
    bool doubleBufferingEnabled;
    
public:
    BufferManager();
    ~BufferManager();
    
    // High-performance buffer allocation methods
    bool allocateBuffers();
    bool allocateSmartScalingBuffers();  // NEW: Smart scaling based on RAM
    bool allocateHighPerformanceBuffers(); // NEW: Maximum performance buffers
    bool allocateBuffers(size_t downloadSize, size_t writeSize);
    bool enableDoubleBuffering();  // NEW: Enable double buffering
    void deallocateBuffers();
    
    // Enhanced buffer access methods
    uint8_t* getActiveDownloadBuffer() const { return downloadBuffers[activeDownloadBuffer]; }
    uint8_t* getActiveWriteBuffer() const { return writeBuffers[activeWriteBuffer]; }
    uint8_t* getDownloadBuffer(int index = -1) const; // NEW: Get specific buffer - for legacy compatibility
    uint8_t* getWriteBuffer(int index = -1) const;    // NEW: Get specific buffer - for legacy compatibility
    size_t getDownloadBufferSize() const { return downloadBufferSize; }
    size_t getWriteBufferSize() const { return writeBufferSize; }
    
    // Double buffering control
    void swapDownloadBuffers(); // NEW: Swap active download buffer
    void swapWriteBuffers();    // NEW: Swap active write buffer
    bool isDoubleBufferingEnabled() const { return doubleBufferingEnabled; }
    
    // Memory management
    bool hasEnoughMemory(size_t requiredBytes) const;
    size_t calculateOptimalBufferSize() const;
    void printMemoryStatus() const;
    bool isMemorySafe() const;
    
    // Buffer operations
    void clearBuffers();
    bool validateBuffers() const;
    
    // Enhanced static utility methods
    static size_t getAvailableHeap();
    static size_t getSmartDownloadBufferSize();     // NEW: Smart scaling algorithm
    static size_t getSmartWriteBufferSize();        // NEW: Smart scaling algorithm
    static size_t getOptimalDownloadBufferSize();   // Legacy compatibility
    static size_t getOptimalWriteBufferSize();      // Legacy compatibility
    static bool checkMemoryHealth();
    static bool canEnableDoubleBuffering();         // NEW: Check if enough RAM for double buffering
    static void printMemoryDiagnostics();
    static void printHighPerformanceSettings();     // NEW: Show performance settings
};

// Memory status structure
struct MemoryStatus {
    size_t totalHeap;
    size_t freeHeap;
    size_t minFreeHeap;
    size_t maxAllocatable;
    bool memoryHealthy;
    String statusMessage;
    
    MemoryStatus() : totalHeap(0), freeHeap(0), minFreeHeap(0), 
                    maxAllocatable(0), memoryHealthy(false), statusMessage("") {}
};

// Function declarations for C-style access
MemoryStatus getMemoryStatus();
bool initializeMemoryManager();
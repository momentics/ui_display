/**
 * Platform-Specific Memory Utilities Header
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides memory utility functions tailored to the specific capabilities
 * and constraints of each target platform (F072 vs F303). The implementations take advantage
 * of the F303's FPU when available while maintaining compatibility with the integer-only
 * F072. These utilities include specialized allocation strategies, memory validation,
 * and platform-specific optimizations that are crucial for efficient operation in
 * resource-constrained embedded environments.
 * 
 * Functions in this module include:
 * - Platform-aware memory allocation with constraint checking
 * - Memory buffer optimization based on platform capabilities
 * - Platform-specific memory operations (copy, set, compare)
 * - Memory integrity validation routines
 * - Memory usage statistics and monitoring
 */

#ifndef _MEMORY_UTILS_H_
#define _MEMORY_UTILS_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

// Define platform-specific constants based on compiler flags
#ifdef NANOVNA_F303
    // F303 (Cortex-M4 with FPU) characteristics
    #define PLATFORM_AVAILABLE_RAM 40960   // Example: 40KB of RAM
    #define PLATFORM_HAS_FPU 1
    #define PLATFORM_MAX_BUFFER_SIZE 8192  // Larger buffers possible on F303
#else
    // F072 (Cortex-M0, no FPU) characteristics
    #define PLATFORM_AVAILABLE_RAM 8192    // Example: 8KB of RAM
    #define PLATFORM_HAS_FPU 0
    #define PLATFORM_MAX_BUFFER_SIZE 1024  // Smaller buffers needed on F072
#endif

/**
 * Buffer types for optimization decisions
 */
typedef enum {
    BUFFER_TYPE_TILE_RENDER = 0,   // Buffer for rendering tiles
    BUFFER_TYPE_FRAME_BUFFER,      // Buffer for frame display
    BUFFER_TYPE_TRANSFER,          // Buffer for data transfer operations
    BUFFER_TYPE_WORKSPACE          // Buffer for temporary workspace operations
} BufferType;

/**
 * Allocation types for constraint checking
 */
typedef enum {
    ALLOCATION_TYPE_RENDER_CONTEXT = 0,  // Context allocation
    ALLOCATION_TYPE_RENDER_BUFFER,       // Buffer allocation for rendering
    ALLOCATION_TYPE_TEMPORARY,           // Temporary allocation
    ALLOCATION_TYPE_PERMANENT            // Permanent allocation
} AllocationType;

/**
 * Structure to hold platform-specific memory information
 */
typedef struct {
    uint32_t total_ram;         // Total RAM available on the platform
    uint32_t used_ram;          // Currently used RAM
    uint32_t peak_used_ram;     // Peak usage of RAM since initialization
    uint32_t available_ram;     // Currently available RAM
    uint32_t platform_reserved; // RAM reserved for platform-specific operations
    uint8_t percent_used;       // Percentage of RAM currently used (0-100)
} PlatformMemoryInfo;

/**
 * Structure for memory usage statistics
 */
typedef struct {
    uint32_t total_ram;
    uint32_t used_ram;
    uint32_t available_ram;
    uint32_t peak_used_ram;
    uint8_t percent_used;       // Current usage percentage (0-100)
} MemoryUsageStats;

/**
 * Memory pool structure for platform-specific memory management
 */
typedef struct MemoryPool {
    void *buffer;               // Pointer to the memory pool buffer
    uint32_t block_size;        // Size of each block in the pool
    uint32_t total_blocks;      // Total number of blocks in the pool
    uint32_t free_blocks;       // Number of currently free blocks
    void **free_list;           // List of free blocks for fast allocation
    volatile bool locked;       // Lock flag for atomic operations
} MemoryPool;

/**
 * Initialize platform-specific memory management system.
 * Sets up memory tracking and platform-specific allocation strategies.
 * 
 * @return true on success, false on failure
 */
bool platform_memory_init(void);

/**
 * Get platform-specific memory information.
 * Provides detailed information about memory usage and availability for the current platform.
 * 
 * @param[out] info Structure to populate with memory information
 * @return true on success, false on failure
 */
bool get_platform_memory_info(PlatformMemoryInfo *info);

/**
 * Allocate memory using platform-specific strategies.
 * Takes into account platform constraints and capabilities for optimal allocation.
 * 
 * @param size Requested size in bytes
 * @return Pointer to allocated memory or NULL on failure
 */
void* platform_malloc(uint32_t size);

/**
 * Free memory allocated with platform_malloc.
 * 
 * @param ptr Pointer to memory to free
 * @param size Size of memory being freed
 */
void platform_free(void *ptr, uint32_t size);

/**
 * Allocate memory aligned to a specific boundary.
 * This is important for DMA operations and efficient memory access on the platform.
 * 
 * @param size Size of memory to allocate
 * @param alignment Required alignment in bytes (must be power of 2)
 * @return Aligned memory pointer or NULL on failure
 */
void* platform_aligned_malloc(uint32_t size, uint8_t alignment);

/**
 * Free memory allocated with platform_aligned_malloc.
 * 
 * @param ptr Pointer to the aligned memory to free
 * @param size Original size that was allocated
 * @param alignment Original alignment that was requested
 */
void platform_aligned_free(void *ptr, uint32_t size, uint8_t alignment);

/**
 * Get the appropriate memory pool for a given allocation size.
 * Returns the most suitable memory pool for the requested size based on platform capabilities.
 * 
 * @param size Requested allocation size
 * @return Pointer to appropriate memory pool or NULL if no suitable pool
 */
MemoryPool* get_memory_pool_for_size(uint32_t size);

/**
 * Calculate the optimal buffer size based on platform capabilities.
 * Adjusts the requested size to an optimal value for the current platform's constraints.
 * 
 * @param requested_size Requested buffer size
 * @param buffer_type Type of buffer being allocated
 * @return Optimized buffer size for this platform
 */
uint32_t calculate_optimal_buffer_size(uint32_t requested_size, BufferType buffer_type);

/**
 * Platform-optimized memory copy function.
 * Uses the most efficient memory copy method for the current platform.
 * 
 * @param dest Destination buffer
 * @param src Source buffer
 * @param size Number of bytes to copy
 */
void platform_memcpy(void *dest, const void *src, size_t size);

/**
 * Platform-optimized memory set function.
 * Uses the most efficient memory set method for the current platform.
 * 
 * @param dest Destination buffer
 * @param value Value to set each byte to
 * @param size Number of bytes to set
 */
void platform_memset(void *dest, int value, size_t size);

/**
 * Platform-optimized memory comparison function.
 * Uses the most efficient memory comparison method for the current platform.
 * 
 * @param ptr1 First buffer to compare
 * @param ptr2 Second buffer to compare
 * @param size Number of bytes to compare
 * @return 0 if buffers are equal, non-zero otherwise
 */
int platform_memcmp(const void *ptr1, const void *ptr2, size_t size);

/**
 * Check platform-specific memory constraints.
 * Verifies that the requested allocation fits within platform-specific constraints
 * and resource availability.
 * 
 * @param size Requested size in bytes
 * @param allocation_type Type of allocation being requested
 * @return true if allocation is within platform constraints, false otherwise
 */
bool check_platform_memory_constraints(uint32_t size, AllocationType allocation_type);

/**
 * Get memory usage statistics specific to this platform.
 * Provides information about memory consumption in relation to platform capabilities.
 * 
 * @param[out] usage Structure to populate with usage statistics
 * @return true on success, false on failure
 */
bool get_platform_memory_usage(MemoryUsageStats *usage);

/**
 * Optimize memory layout based on platform capabilities.
 * Reorganizes memory usage for maximum efficiency on the current platform.
 */
void optimize_platform_memory_layout(void);

/**
 * Validate memory integrity on this platform.
 * Performs platform-specific checks for memory corruption or other issues.
 * 
 * @return true if memory appears valid, false if corruption detected
 */
bool validate_platform_memory_integrity(void);

/**
 * Platform-specific memory barrier.
 * Ensures memory operations are completed in the proper order,
 * important for systems with caches or write buffers.
 */
void platform_memory_barrier(void);

/**
 * Get the amount of memory available for allocation on this platform.
 * 
 * @return Available memory in bytes
 */
uint32_t get_available_platform_memory(void);

/**
 * Estimate memory fragmentation specific to this platform.
 * Reports how fragmented the available memory is, which affects allocation success.
 * 
 * @param[out] fragmentation_ratio Float value from 0.0 to 1.0 indicating fragmentation level
 * @return true on success, false on failure
 */
bool estimate_platform_fragmentation(float *fragmentation_ratio);

/**
 * Trigger garbage collection if supported on this platform.
 * For systems without automatic GC, this might compact memory pools.
 * 
 * @return true if operation completed, false if not supported
 */
bool platform_trigger_gc(void);

/**
 * Calculate memory requirements for a rendering operation.
 * Provides estimates of memory needed for various rendering tasks based on platform.
 * 
 * @param width Width of the rendering area in pixels
 * @param height Height of the rendering area in pixels
 * @param pixel_size Size of each pixel in bytes
 * @return Estimated memory requirements in bytes
 */
static inline uint32_t calculate_render_memory_requirements(uint16_t width, uint16_t height, uint8_t pixel_size) {
    return (uint32_t)width * height * pixel_size;
}

/**
 * Determine if memory is available for a rendering operation.
 * Checks if the system has enough memory for a given rendering task.
 * 
 * @param width Width of the rendering area in pixels
 * @param height Height of the rendering area in pixels
 * @param pixel_size Size of each pixel in bytes
 * @return true if sufficient memory is available, false otherwise
 */
static inline bool is_memory_available_for_rendering(uint16_t width, uint16_t height, uint8_t pixel_size) {
    uint32_t required_memory = calculate_render_memory_requirements(width, height, pixel_size);
    return (required_memory <= get_available_platform_memory());
}

#endif // _MEMORY_UTILS_H_
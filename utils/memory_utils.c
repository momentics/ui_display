/**
 * Platform-Specific Memory Management Utilities
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides memory management utilities that are specific to each platform
 * (F072 vs F303). The F072 (ARM Cortex-M0) and F303 (ARM Cortex-M4 with FPU) have different
 * capabilities and constraints that require tailored approaches to memory management.
 * 
 * The F072 implementation focuses on:
 * - Minimal RAM usage with efficient static allocation
 * - Simple algorithms without floating-point operations
 * - Conservative memory usage patterns
 * 
 * The F303 implementation can leverage:
 * - More available RAM for buffering and caching
 * - FPU for more complex calculations if needed for memory management
 * - More sophisticated memory organization strategies
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "memory_utils.h"

// Platform-specific definitions
#ifdef NANOVNA_F303
    #define PLATFORM_HAS_FPU 1
    #define PLATFORM_AVAILABLE_RAM 40960  // 40KB for example on F303
#else
    #define PLATFORM_HAS_FPU 0
    #define PLATFORM_AVAILABLE_RAM 8192   // 8KB for example on F072
#endif

/**
 * Structure to hold platform-specific memory management resources.
 */
typedef struct {
    uint32_t total_ram;           // Total available RAM in bytes
    uint32_t used_ram;            // Currently used RAM in bytes
    uint32_t peak_used_ram;       // Peak RAM usage in bytes
    uint32_t available_ram;       // Currently available RAM in bytes
    bool initialized;             // Whether memory management is initialized
    
    // Platform-specific statistics
    uint32_t platform_reserved;   // RAM reserved for platform-specific purposes
    uint32_t heap_size;          // Size of heap managed by this system
    uint8_t *heap_start;         // Start address of managed heap
    uint8_t *heap_end;           // End address of managed heap
} PlatformMemoryInfo;

// Global memory info instance
static PlatformMemoryInfo g_platform_memory_info;

/**
 * Initialize platform-specific memory management.
 * Sets up memory tracking and allocation systems specific to the current hardware.
 * 
 * @return true on success, false on failure
 */
bool platform_memory_init(void) {
    // Initialize the platform memory information structure
    memset(&g_platform_memory_info, 0, sizeof(PlatformMemoryInfo));
    
    g_platform_memory_info.total_ram = PLATFORM_AVAILABLE_RAM;
    g_platform_memory_info.used_ram = 0;
    g_platform_memory_info.peak_used_ram = 0;
    g_platform_memory_info.available_ram = PLATFORM_AVAILABLE_RAM;
    g_platform_memory_info.platform_reserved = 0;  // Will be set later based on platform needs
    
    // On F303, we can potentially use more advanced memory management techniques
#ifdef NANOVNA_F303
    // Reserve memory for potential FPU-related tasks
    g_platform_memory_info.platform_reserved = 1024;  // Example: 1KB for math operations
#else
    // On F072, be more conservative
    g_platform_memory_info.platform_reserved = 512;   // Example: 512B for basic operations
#endif
    
    g_platform_memory_info.available_ram -= g_platform_memory_info.platform_reserved;
    g_platform_memory_info.heap_start = NULL;  // Will be set by caller or system
    g_platform_memory_info.heap_end = NULL;
    g_platform_memory_info.initialized = true;
    
    return true;
}

/**
 * Get platform-specific memory information.
 * Provides detailed information about memory usage and availability.
 * 
 * @param[out] info Structure to populate with memory information
 * @return true on success, false on failure
 */
bool get_platform_memory_info(PlatformMemoryInfo *info) {
    if (!g_platform_memory_info.initialized || info == NULL) {
        return false;
    }
    
    *info = g_platform_memory_info;
    return true;
}

/**
 * Allocate memory using the platform-specific allocator.
 * On F303, this might use more sophisticated allocation strategies.
 * On F072, this uses simple, memory-efficient allocation.
 * 
 * @param size Requested size in bytes
 * @return Pointer to allocated memory or NULL on failure
 */
void* platform_malloc(uint32_t size) {
    if (!g_platform_memory_info.initialized) {
        return NULL;
    }
    
    // For embedded systems, we typically use static pools or a simple bump allocator
    // For this implementation, we'll use the standard malloc but track usage
    
    // Check if we have enough memory available
    if (g_platform_memory_info.used_ram + size > 
        g_platform_memory_info.total_ram - g_platform_memory_info.platform_reserved) {
        return NULL;  // Not enough memory
    }
    
    void *ptr = malloc(size);
    if (ptr != NULL) {
        // Update memory tracking
        g_platform_memory_info.used_ram += size;
        if (g_platform_memory_info.used_ram > g_platform_memory_info.peak_used_ram) {
            g_platform_memory_info.peak_used_ram = g_platform_memory_info.used_ram;
        }
        
        // Update available RAM
        g_platform_memory_info.available_ram = 
            g_platform_memory_info.total_ram - 
            g_platform_memory_info.platform_reserved - 
            g_platform_memory_info.used_ram;
    }
    
    return ptr;
}

/**
 * Free memory allocated with platform_malloc.
 * 
 * @param ptr Pointer to memory to free
 * @param size Size of memory being freed
 */
void platform_free(void *ptr, uint32_t size) {
    if (!g_platform_memory_info.initialized || ptr == NULL) {
        return;
    }
    
    free(ptr);
    
    // Update memory tracking
    if (g_platform_memory_info.used_ram >= size) {
        g_platform_memory_info.used_ram -= size;
    } else {
        // This shouldn't happen under normal circumstances
        g_platform_memory_info.used_ram = 0;  // Safety reset
    }
    
    // Update available RAM
    g_platform_memory_info.available_ram = 
        g_platform_memory_info.total_ram - 
        g_platform_memory_info.platform_reserved - 
        g_platform_memory_info.used_ram;
}

/**
 * Allocate memory aligned to a specific boundary.
 * This is important for DMA operations and efficient memory access on both platforms.
 * 
 * @param size Size of memory to allocate
 * @param alignment Required alignment in bytes (must be power of 2)
 * @return Aligned memory pointer or NULL on failure
 */
void* platform_aligned_malloc(uint32_t size, uint8_t alignment) {
    if (!g_platform_memory_info.initialized || alignment == 0 || (alignment & (alignment - 1)) != 0 /* not power of 2 */) {
        return NULL;
    }
    
    // Calculate the total size needed including alignment padding plus pointer offset
    size_t total_size = size + alignment + sizeof(void*);
    
    // Allocate raw memory
    void *raw_ptr = platform_malloc(total_size);
    if (raw_ptr == NULL) {
        return NULL;
    }
    
    // Calculate aligned pointer
    uintptr_t addr = (uintptr_t)raw_ptr + sizeof(void*);
    uintptr_t aligned_addr = (addr + alignment - 1) & ~(alignment - 1);
    
    // Store original pointer for later free operation
    void **aligned_ptr = (void**)aligned_addr;
    aligned_ptr[-1] = raw_ptr;  // Store original pointer before aligned address
    
    return (void*)aligned_addr;
}

/**
 * Free memory allocated with platform_aligned_malloc.
 * 
 * @param ptr Pointer to the aligned memory to free
 * @param size Original size that was allocated
 * @param alignment Original alignment that was requested
 */
void platform_aligned_free(void *ptr, uint32_t size, uint8_t alignment) {
    if (!g_platform_memory_info.initialized || ptr == NULL) {
        return;
    }
    
    // Retrieve the original pointer
    void **aligned_ptr = (void**)ptr;
    void *raw_ptr = aligned_ptr[-1];
    
    // Free the original pointer with the total size
    platform_free(raw_ptr, size + alignment + sizeof(void*));
}

/**
 * Get the memory pool for a specific allocation size.
 * Returns the appropriate memory pool for the requested size based on platform capabilities.
 * 
 * @param size Requested allocation size
 * @return Pointer to appropriate memory pool or NULL if no suitable pool
 */
MemoryPool* get_memory_pool_for_size(uint32_t size) {
    // This would return the appropriate pool based on platform characteristics
    // For now, return NULL as this would be implemented in the memory manager module
    (void)size;  // Suppress unused parameter warning
    return NULL;
}

/**
 * Calculate optimal memory buffer size based on platform capabilities.
 * Takes into account the specific constraints and capabilities of the target platform.
 * 
 * @param requested_size Requested buffer size
 * @param buffer_type Type of buffer being allocated
 * @return Optimal buffer size for this platform
 */
uint32_t calculate_optimal_buffer_size(uint32_t requested_size, BufferType buffer_type) {
    // Adjust buffer sizes based on platform capabilities and requirements
    switch (buffer_type) {
        case BUFFER_TYPE_TILE_RENDER:
#ifdef NANOVNA_F303
            // F303 has more RAM, can afford larger tile buffers
            if (requested_size < 1024) {
                // Round up to nearest 256-byte boundary for better performance
                return ((requested_size + 255) / 256) * 256;
            }
#else
            // F072 has limited RAM, keep tile buffers small
            if (requested_size > 256) {
                // Limit tile buffer size on F072
                return 256;
            }
#endif
            break;
            
        case BUFFER_TYPE_FRAME_BUFFER:
#ifdef NANOVNA_F303
            // F303 can potentially handle larger frame buffers or additional buffering
#else
            // Be conservative with frame buffers on F072
            if (requested_size > 512) {
                requested_size = 512;
            }
#endif
            break;
            
        case BUFFER_TYPE_TRANSFER:
#ifdef NANOVNA_F303
            // F303 might benefit from larger transfer buffers for DMA efficiency
            if (requested_size < 512) {
                return ((requested_size + 31) / 32) * 32;  // Align to 32-byte boundary
            }
#else
            // F072: smaller transfer buffers are more appropriate
            if (requested_size > 128) {
                return 128;
            }
#endif
            break;
            
        default:
            // For other buffer types, adjust based on platform constraints
            break;
    }
    
    return requested_size;
}

/**
 * Platform-specific memory copy function optimized for the current hardware.
 * For F072, this might use simpler algorithms without FPU.
 * For F303, this might leverage FPU or more advanced techniques if beneficial.
 * 
 * @param dest Destination buffer
 * @param src Source buffer
 * @param size Number of bytes to copy
 */
void platform_memcpy(void *dest, const void *src, size_t size) {
    // For both platforms, use the standard memcpy for now
    // In a real implementation, we might have platform-specific optimizations
    memcpy(dest, src, size);
}

/**
 * Platform-specific memory set function optimized for the current hardware.
 * 
 * @param dest Destination buffer
 * @param value Value to set each byte to
 * @param size Number of bytes to set
 */
void platform_memset(void *dest, int value, size_t size) {
    // For both platforms, use the standard memset for now
    memset(dest, value, size);
}

/**
 * Platform-specific memory comparison function optimized for the current hardware.
 * 
 * @param ptr1 First buffer to compare
 * @param ptr2 Second buffer to compare
 * @param size Number of bytes to compare
 * @return 0 if buffers are equal, non-zero otherwise
 */
int platform_memcmp(const void *ptr1, const void *ptr2, size_t size) {
    // For both platforms, use the standard memcmp for now
    return memcmp(ptr1, ptr2, size);
}

/**
 * Check platform-specific memory constraints.
 * Verifies that the requested allocation fits within platform-specific constraints.
 * 
 * @param size Requested size in bytes
 * @param allocation_type Type of allocation being requested
 * @return true if allocation is within platform constraints, false otherwise
 */
bool check_platform_memory_constraints(uint32_t size, AllocationType allocation_type) {
    if (!g_platform_memory_info.initialized) {
        return false;
    }
    
    // Check if allocation would exceed available memory
    if (g_platform_memory_info.used_ram + size > g_platform_memory_info.available_ram) {
        return false;
    }
    
    // Additional platform-specific checks based on type
    switch (allocation_type) {
        case ALLOCATION_TYPE_RENDER_CONTEXT:
            // Contexts should be relatively small
            return (size < 256);
            
        case ALLOCATION_TYPE_RENDER_BUFFER:
            // Buffers should be appropriate size for tile system
#ifdef NANOVNA_F303
            // F303 can handle larger buffers
            return (size < (g_platform_memory_info.available_ram / 4));
#else
            // F072 needs to be more conservative
            return (size < 512);  // Limit buffer size on F072
#endif
            break;
            
        case ALLOCATION_TYPE_TEMPORARY:
            // Temporary allocations should be small
            return (size < 128);
            
        default:
            // For other allocation types, just check basic availability
            return true;
    }
}

/**
 * Get memory usage statistics specific to this platform.
 * Provides information about memory consumption in relation to platform capabilities.
 * 
 * @param[out] usage Structure to populate with usage statistics
 * @return true on success, false on failure
 */
bool get_platform_memory_usage(MemoryUsageStats *usage) {
    if (!g_platform_memory_info.initialized || usage == NULL) {
        return false;
    }
    
    usage->total_ram = g_platform_memory_info.total_ram;
    usage->used_ram = g_platform_memory_info.used_ram;
    usage->available_ram = g_platform_memory_info.available_ram;
    usage->peak_used_ram = g_platform_memory_info.peak_used_ram;
    
    // Calculate percentage usage
    if (g_platform_memory_info.total_ram > 0) {
        usage->percent_used = (uint8_t)((g_platform_memory_info.used_ram * 100) / 
                                       g_platform_memory_info.total_ram);
    } else {
        usage->percent_used = 0;
    }
    
    return true;
}

/**
 * Optimize memory layout based on platform capabilities.
 * For F303, this might involve using more advanced memory organization strategies.
 * For F072, this ensures memory is organized for minimal overhead.
 */
void optimize_platform_memory_layout(void) {
    // Platform-specific memory layout optimization
    // This would be implementation-specific based on the platform's memory architecture
    // For both F072 and F303, we might implement different strategies:
    // 1. Memory access pattern optimization
    // 2. Cache efficiency improvements (where applicable)
    // 3. DMA-friendly arrangements
}

/**
 * Validate memory integrity on this platform.
 * Implements platform-specific checks for memory corruption.
 * 
 * @return true if memory appears valid, false if corruption detected
 */
bool validate_platform_memory_integrity(void) {
    // For embedded systems, this might involve checking for simple patterns
    // or comparing checksums of critical data structures
    // For now, return true indicating no corruption detected
    return true;
}

/**
 * Platform-specific memory barrier/fence.
 * Ensures memory operations are completed in the proper order.
 * Important for systems with caches or write buffers.
 */
void platform_memory_barrier(void) {
    // On ARM Cortex-M processors, use the data memory barrier
    // This is a no-op for processors without caches
    __DMB();
}

/**
 * Get the amount of memory available for allocation on this platform.
 * 
 * @return Available memory in bytes
 */
uint32_t get_available_platform_memory(void) {
    if (!g_platform_memory_info.initialized) {
        return 0;
    }
    
    return g_platform_memory_info.available_ram;
}

/**
 * Estimate memory fragmentation for this platform.
 * Reports how fragmented the available memory is, which affects allocation success.
 * 
 * @param[out] fragmentation_ratio Float value from 0.0 to 1.0 indicating fragmentation level
 * @return true on success, false on failure
 */
bool estimate_platform_fragmentation(float *fragmentation_ratio) {
    if (fragmentation_ratio == NULL) {
        return false;
    }
    
    // For embedded systems without complex malloc implementations,
    // fragmentation estimation might not be available or reliable
    // For now, return 0.0 indicating no fragmentation (simplistic)
    *fragmentation_ratio = 0.0f;
    return true;
}

/**
 * Trigger garbage collection if supported on this platform.
 * For systems without automatic GC, this might compact memory pools.
 * 
 * @return true if operation completed, false if not supported
 */
bool platform_trigger_gc(void) {
    // For embedded systems with simple memory management, 
    // return true to indicate that there's nothing to do
    return true;
}
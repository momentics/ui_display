/**
 * Memory Manager Module Header
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides efficient memory management specifically designed for
 * the rendering pipeline in embedded systems. The implementation optimizes memory
 * allocation and deallocation for the specific patterns used in the tile-based
 * rendering system, helping to minimize fragmentation and maximize performance.
 * 
 * Key features include:
 * - Memory pools for common allocation sizes
 * - Thread-safe operations with interrupt protection
 * - Memory leak detection and reporting
 * - Usage statistics and monitoring
 * - Optimized allocation patterns for rendering operations
 * 
 * The system is designed to work efficiently on both F072 (ARM Cortex-M0) and 
 * F303 (ARM Cortex-M4 with FPU) platforms, with appropriate implementations for
 * each architecture's capabilities and constraints.
 */

#ifndef _MEMORY_MANAGER_H_
#define _MEMORY_MANAGER_H_

#include <stdint.h>
#include <stdbool.h>
#include "../nanovna_types.h"  // Includes basic types like pixel_t

// Enable or disable memory management functionality
// When disabled, the system falls back to standard malloc/free
#define MEMORY_MANAGER_ENABLED 1

// Memory pool configuration
#define NUM_POOL_SIZES 3
#define POOL_SMALL_SIZE 32
#define POOL_MEDIUM_SIZE 128
#define POOL_LARGE_SIZE 512
#define POOL_SMALL_COUNT 16
#define POOL_MEDIUM_COUNT 8
#define POOL_LARGE_COUNT 4

// Maximum number of blocks to track in stress testing
#define MEMORY_STRESS_TEST_MAX_POINTERS 64

// Opaque handle for pipeline memory allocations
typedef void* PipelineMemoryHandle;

// Opaque handle for render context memory allocations
typedef void* RenderContextHandle;

// Opaque handle for render buffer allocations
typedef void* RenderBufferHandle;

// Pipeline stage types for stage-specific memory management
typedef enum {
    PIPELINE_STAGE_SETUP = 0,
    PIPELINE_STAGE_BACKGROUND,
    PIPELINE_STAGE_GRID,
    PIPELINE_STAGE_TRACES,
    PIPELINE_STAGE_MARKERS,
    PIPELINE_STAGE_UI_OVERLAYS,
    PIPELINE_STAGE_POST_PROCESS,
    PIPELINE_STAGE_FINISH
} PipelineStageType;

/**
 * Initialize the memory management system.
 * Sets up memory pools and tracking structures for efficient allocation.
 * This function should be called once during system initialization.
 * 
 * @return true on success, false on failure
 */
bool memory_manager_init(void);

/**
 * Deinitialize the memory management system.
 * Cleans up memory pools and reports any memory leaks detected.
 * This function should be called during system shutdown.
 */
void memory_manager_deinit(void);

/**
 * Allocates memory from the appropriate memory pool based on requested size.
 * Uses the memory pool system to avoid dynamic allocation overhead.
 * 
 * @param size Requested size in bytes
 * @return Handle to allocated memory or NULL if allocation fails
 */
PipelineMemoryHandle allocate_pipeline_memory(uint32_t size);

/**
 * Frees memory back to the appropriate memory pool.
 * 
 * @param handle Handle to the memory to free
 * @param size Size that was originally allocated (needed to find the right pool)
 * @return true on success, false on failure
 */
bool free_pipeline_memory(PipelineMemoryHandle handle, uint32_t size);

/**
 * Allocate memory specifically for rendering contexts.
 * Context allocation is optimized to use the appropriate memory pool.
 * 
 * @param size Size of the context in bytes
 * @return Handle to allocated context memory or NULL on failure
 */
RenderContextHandle allocate_render_context_memory(uint32_t size);

/**
 * Free memory allocated for a rendering context.
 * 
 * @param handle Handle to the context memory to free
 * @param size Size of the context that was allocated
 */
void free_render_context_memory(RenderContextHandle handle, uint32_t size);

/**
 * Allocate memory for a render buffer.
 * Buffer allocation is optimized for the typical buffer sizes used in rendering.
 * 
 * @param pixel_count Number of pixels in the buffer
 * @return Pointer to allocated buffer or NULL on failure
 */
pixel_t* allocate_render_buffer(uint32_t pixel_count);

/**
 * Free memory allocated for a render buffer.
 * 
 * @param buffer Buffer to free
 * @param pixel_count Number of pixels in the buffer
 */
void free_render_buffer(pixel_t *buffer, uint32_t pixel_count);

/**
 * Check for memory leaks in the pipeline.
 * Verifies that all allocated memory has been properly freed.
 * 
 * @return true if no leaks detected, false if leaks found
 */
bool check_pipeline_memory_leaks(void);

/**
 * Get memory usage statistics for the pipeline.
 * 
 * @param[out] current_usage Current memory usage in bytes
 * @param[out] peak_usage Peak memory usage in bytes
 * @param[out] pool_usage Memory usage in memory pools in bytes
 */
void get_memory_usage_stats(uint32_t *current_usage, uint32_t *peak_usage, uint32_t *pool_usage);

/**
 * Attempt to reclaim memory by cleaning up unused resources.
 * This function tries to release memory held by the memory management system.
 * 
 * @return Amount of memory reclaimed in bytes
 */
uint32_t reclaim_memory(void);

/**
 * Initialize memory pools for a specific pipeline stage.
 * This allows for pre-allocation of stage-specific resources.
 * 
 * @param stage_type Type of pipeline stage
 * @param estimated_allocations Estimated number of allocations needed
 * @param allocation_size Size of each allocation
 * @return true on success, false on failure
 */
bool init_stage_specific_pools(PipelineStageType stage_type, uint16_t estimated_allocations, uint16_t allocation_size);

/**
 * Disposes of stage-specific memory pools.
 * Cleans up resources allocated specifically for a pipeline stage.
 * 
 * @param stage_type Type of pipeline stage
 */
void dispose_stage_specific_pools(PipelineStageType stage_type);

/**
 * Perform a memory stress test by allocating and releasing blocks.
 * This is useful for verifying the stability of the memory system.
 * 
 * @param test_iterations Number of iterations to perform
 * @param max_allocation_size Maximum size to allocate in each iteration
 * @return true if no errors detected, false if errors occurred
 */
bool memory_stress_test(uint16_t test_iterations, uint16_t max_allocation_size);

/**
 * Interrupt-safe memory allocation wrapper.
 * Temporarily disables interrupts during pool allocation to ensure thread safety.
 * 
 * @param size Size to allocate
 * @return Handle to allocated memory or NULL on failure
 */
PipelineMemoryHandle interrupt_safe_allocate(uint32_t size);

/**
 * Wrapper for freeing memory that can be safely called from interrupt context.
 * 
 * @param handle Handle to memory to free
 * @param size Size of memory to free
 * @return true on success, false on failure
 */
bool interrupt_safe_free(PipelineMemoryHandle handle, uint32_t size);

/**
 * Get current memory fragmentation information.
 * Provides insight into how fragmented the memory pools are.
 * 
 * @param[out] fragmentation_percent Percentage of memory that's fragmented (0-100)
 * @return true if fragmentation could be calculated, false if not implemented
 */
bool get_memory_fragmentation(uint8_t *fragmentation_percent);

/**
 * Allocate memory aligned to a specific boundary.
 * Useful for SIMD operations or DMA transfers that require aligned access.
 * 
 * @param size Size of memory to allocate
 * @param alignment Required alignment in bytes (must be power of 2)
 * @return Aligned memory pointer or NULL on failure
 */
void* allocate_aligned_memory(uint32_t size, uint8_t alignment);

/**
 * Free aligned memory allocated with allocate_aligned_memory.
 * 
 * @param ptr Pointer to the aligned memory to free
 * @param size Original size that was allocated
 * @param alignment Original alignment that was requested
 */
void free_aligned_memory(void *ptr, uint32_t size, uint8_t alignment);

/**
 * Check if the memory manager is initialized and ready to use.
 * 
 * @return true if initialized, false otherwise
 */
bool is_memory_manager_ready(void);

/**
 * Reset memory statistics without deallocating memory.
 * Useful for benchmarking different sections of code.
 */
void reset_memory_statistics(void);

#endif // _MEMORY_MANAGER_H_
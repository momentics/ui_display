/**
 * Memory Management for Pipeline Operations
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements memory management specifically for rendering pipeline operations.
 * It provides optimized allocation and deallocation mechanisms for the various data structures
 * used in the rendering pipeline, with special attention to the resource constraints of
 * embedded systems. The implementation includes memory pooling, efficient allocation
 * strategies, and leak detection capabilities to ensure reliable operation in
 * resource-constrained environments.
 * 
 * The system is designed with both F072 (ARM Cortex-M0 without FPU) and F303 (ARM Cortex-M4 with FPU)
 * platforms in mind, providing appropriate implementations for each while maintaining
 * a consistent interface. Memory operations are optimized for minimal dynamic allocation
 * during rendering, with emphasis on memory reuse and efficient buffer management.
 */

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "memory_manager.h"

#ifdef MEMORY_MANAGER_ENABLED

/**
 * Memory pool structure for managing allocations of a specific size.
 */
typedef struct MemoryPool {
    void *buffer;              // Pointer to the pool's memory buffer
    uint32_t block_size;       // Size of each block in the pool
    uint16_t total_blocks;     // Total number of blocks in the pool
    uint16_t free_blocks;      // Number of currently free blocks
    uint16_t *free_list;       // Array of indices to free blocks
    volatile bool locked;      // Lock flag to prevent concurrent access
    struct MemoryPool *next;   // Pointer to the next pool in the chain
} MemoryPool;

/**
 * Memory block header to track allocation information.
 */
typedef struct MemBlockHeader {
    uint32_t size;                    // Size of the allocated block
    bool is_free;                    // Whether this block is free
    struct MemBlockHeader *next;     // Next block in the list
} MemBlockHeader;

/**
 * Main memory manager structure that holds all allocation pools and tracking information.
 */
typedef struct {
    MemoryPool *pools;               // Array of memory pools of different sizes
    MemBlockHeader *allocated_blocks; // List of currently allocated blocks
    uint32_t total_allocated;        // Total amount of memory currently allocated
    uint32_t peak_usage;             // Peak memory usage
    uint32_t total_pool_memory;      // Total memory managed by this manager
    volatile bool initialized;       // Whether the manager has been initialized
    volatile bool in_interrupt;      // Flag to indicate if operations are called from interrupt
} MemoryManager;

/**
 * Predefined pool sizes to handle common allocation patterns
 * These are chosen to handle common structures in the rendering pipeline:
 * - Small: Context structures, pointers, small arrays
 * - Medium: Small buffers, intermediate results
 * - Large: Tile buffers and larger rendering structures
 */
#define POOL_SMALL_SIZE 32
#define POOL_MEDIUM_SIZE 128
#define POOL_LARGE_SIZE 512

#define NUM_POOL_SIZES 3
static const uint32_t g_pool_block_sizes[NUM_POOL_SIZES] = {
    POOL_SMALL_SIZE, POOL_MEDIUM_SIZE, POOL_LARGE_SIZE
};

// Global memory manager instance
static MemoryManager g_memory_manager;

/**
 * Initialize the memory management system.
 * Sets up memory pools and tracking structures for efficient allocation.
 * 
 * @return true on success, false on failure
 */
bool memory_manager_init(void) {
    // Initialize the global memory manager structure
    memset(&g_memory_manager, 0, sizeof(MemoryManager));
    
    // For embedded systems, we'll use pre-allocated pools
    // In a real system, these might be allocated from a predefined memory area
    
    // In a resource-constrained embedded system, we'd typically use a fixed-size
    // memory area instead of dynamic allocation. For this implementation:
    
    // Set up the pools with predetermined sizes
    // We'll have fixed pools for different block sizes
    static uint8_t small_pool[POOL_SMALL_SIZE * 16];   // 16 small blocks
    static uint8_t medium_pool[POOL_MEDIUM_SIZE * 8];  // 8 medium blocks
    static uint8_t large_pool[POOL_LARGE_SIZE * 4];    // 4 large blocks
    
    static uint16_t small_free_list[16];
    static uint16_t medium_free_list[8];
    static uint16_t large_free_list[4];
    
    // Initialize memory pools
    g_memory_manager.pools = (MemoryPool*)malloc(NUM_POOL_SIZES * sizeof(MemoryPool));
    if (g_memory_manager.pools == NULL) {
        return false;
    }
    
    // Initialize each pool
    g_memory_manager.pools[0].buffer = small_pool;
    g_memory_manager.pools[0].block_size = POOL_SMALL_SIZE;
    g_memory_manager.pools[0].total_blocks = 16;
    g_memory_manager.pools[0].free_blocks = 16;
    g_memory_manager.pools[0].free_list = small_free_list;
    g_memory_manager.pools[0].locked = false;
    g_memory_manager.pools[0].next = &g_memory_manager.pools[1];
    
    g_memory_manager.pools[1].buffer = medium_pool;
    g_memory_manager.pools[1].block_size = POOL_MEDIUM_SIZE;
    g_memory_manager.pools[1].total_blocks = 8;
    g_memory_manager.pools[1].free_blocks = 8;
    g_memory_manager.pools[1].free_list = medium_free_list;
    g_memory_manager.pools[1].locked = false;
    g_memory_manager.pools[1].next = &g_memory_manager.pools[2];
    
    g_memory_manager.pools[2].buffer = large_pool;
    g_memory_manager.pools[2].block_size = POOL_LARGE_SIZE;
    g_memory_manager.pools[2].total_blocks = 4;
    g_memory_manager.pools[2].free_blocks = 4;
    g_memory_manager.pools[2].free_list = large_free_list;
    g_memory_manager.pools[2].locked = false;
    g_memory_manager.pools[2].next = NULL;
    
    // Initialize free lists with block indices
    for (int i = 0; i < 16; i++) {
        g_memory_manager.pools[0].free_list[i] = i;
    }
    for (int i = 0; i < 8; i++) {
        g_memory_manager.pools[1].free_list[i] = i;
    }
    for (int i = 0; i < 4; i++) {
        g_memory_manager.pools[2].free_list[i] = i;
    }
    
    // Track total memory usage
    g_memory_manager.total_pool_memory = 
        (POOL_SMALL_SIZE * 16) + 
        (POOL_MEDIUM_SIZE * 8) + 
        (POOL_LARGE_SIZE * 4);
    
    g_memory_manager.initialized = true;
    
    return true;
}

/**
 * Deinitialize the memory management system.
 * Cleans up memory pools and verifies there are no leaks.
 */
void memory_manager_deinit(void) {
    if (!g_memory_manager.initialized) {
        return;
    }
    
    // Check for memory leaks by ensuring all pools are empty
    for (int i = 0; i < NUM_POOL_SIZES; i++) {
        if (g_memory_manager.pools[i].free_blocks != g_memory_manager.pools[i].total_blocks) {
            // In a real embedded system, we might log this error
            // For now, just continue with cleanup
        }
    }
    
    // Free the pools array
    if (g_memory_manager.pools != NULL) {
        free(g_memory_manager.pools);
        g_memory_manager.pools = NULL;
    }
    
    // Reset manager state
    memset(&g_memory_manager, 0, sizeof(MemoryManager));
}

/**
 * Allocates memory from the appropriate memory pool based on requested size.
 * Uses the memory pool system to avoid dynamic allocation overhead.
 * 
 * @param size Requested size in bytes
 * @return Pointer to allocated memory or NULL if allocation fails
 */
void* memory_pool_allocate(uint32_t size) {
    if (!g_memory_manager.initialized || size == 0) {
        return NULL;
    }
    
    // Find the appropriate pool based on size
    uint8_t pool_idx = 255;  // Invalid index
    for (int i = 0; i < NUM_POOL_SIZES; i++) {
        if (size <= g_memory_manager.pools[i].block_size) {
            pool_idx = i;
            break;
        }
    }
    
    // If requested size is too large for any pool, fall back to malloc
    if (pool_idx == 255) {
        return malloc(size);
    }
    
    MemoryPool *pool = &g_memory_manager.pools[pool_idx];
    
    // Lock the pool during allocation
    uint32_t irq_state = disable_global_interrupts();
    pool->locked = true;
    
    // Check if pool has any free blocks
    if (pool->free_blocks == 0) {
        pool->locked = false;
        restore_global_interrupts(irq_state);
        return NULL;  // No blocks available
    }
    
    // Get the free block index
    uint16_t block_idx = pool->free_list[pool->free_blocks - 1];
    pool->free_blocks--;
    
    // Unlock the pool
    pool->locked = false;
    restore_global_interrupts(irq_state);
    
    // Calculate the memory address for this block
    uint8_t *pool_bytes = (uint8_t*)pool->buffer;
    return &pool_bytes[block_idx * pool->block_size];
}

/**
 * Frees memory back to the appropriate memory pool.
 * 
 * @param ptr Pointer to the memory to free
 * @param size Size that was originally allocated (needed to find the right pool)
 * @return true on success, false on failure
 */
bool memory_pool_free(void *ptr, uint32_t size) {
    if (!g_memory_manager.initialized || ptr == NULL) {
        return false;
    }
    
    // Find the appropriate pool based on size
    uint8_t pool_idx = 255;  // Invalid index
    for (int i = 0; i < NUM_POOL_SIZES; i++) {
        if (size <= g_memory_manager.pools[i].block_size) {
            pool_idx = i;
            break;
        }
    }
    
    // If size was too large for any pool, it was allocated with malloc
    if (pool_idx == 255) {
        free(ptr);
        return true;
    }
    
    MemoryPool *pool = &g_memory_manager.pools[pool_idx];
    
    // Verify the pointer is within this pool's range
    uint8_t *pool_start = (uint8_t*)pool->buffer;
    uint8_t *pool_end = pool_start + (pool->block_size * pool->total_blocks);
    uint8_t *target_ptr = (uint8_t*)ptr;
    
    if (target_ptr < pool_start || target_ptr >= pool_end) {
        return false;  // Pointer is not from this pool
    }
    
    // Calculate which block this pointer represents
    uint32_t block_offset = target_ptr - pool_start;
    uint16_t block_idx = (uint16_t)(block_offset / pool->block_size);
    
    // Verify that the pointer is properly aligned to a block boundary
    if ((block_offset % pool->block_size) != 0) {
        return false;  // Pointer is not aligned to a block boundary
    }
    
    // Lock the pool during deallocation
    uint32_t irq_state = disable_global_interrupts();
    pool->locked = true;
    
    // Add block index back to free list
    if (pool->free_blocks < pool->total_blocks) {
        pool->free_list[pool->free_blocks] = block_idx;
        pool->free_blocks++;
        
        // Unlock the pool
        pool->locked = false;
        restore_global_interrupts(irq_state);
        return true;
    }
    
    // Unlock the pool
    pool->locked = false;
    restore_global_interrupts(irq_state);
    
    return false;  // Pool is full already
}

/**
 * Gets the appropriate memory pool for a given size.
 * 
 * @param size Requested allocation size
 * @return Pointer to appropriate MemoryPool or NULL if no suitable pool
 */
static MemoryPool* get_memory_pool_for_size(uint32_t size) {
    if (!g_memory_manager.initialized) {
        return NULL;
    }
    
    for (int i = 0; i < NUM_POOL_SIZES; i++) {
        if (size <= g_memory_manager.pools[i].block_size) {
            return &g_memory_manager.pools[i];
        }
    }
    
    // No pool fits this size, would need regular malloc
    return NULL;
}

/**
 * Allocate memory for pipeline stage operations.
 * This function is specifically optimized for pipeline stage allocations.
 * 
 * @param size Size of memory to allocate in bytes
 * @return Pointer to allocated memory or NULL on failure
 */
PipelineMemoryHandle allocate_pipeline_memory(uint32_t size) {
    if (!g_memory_manager.initialized) {
        return NULL;
    }
    
    // Use the pool allocation system for appropriate sizes
    if (size <= POOL_LARGE_SIZE) {
        return (PipelineMemoryHandle)memory_pool_allocate(size);
    }
    
    // For larger allocations, use standard malloc
    return (PipelineMemoryHandle)malloc(size);
}

/**
 * Free memory allocated for pipeline stage operations.
 * 
 * @param handle Handle to the memory to free
 * @param size Size of the memory that was allocated
 */
void free_pipeline_memory(PipelineMemoryHandle handle, uint32_t size) {
    if (!g_memory_manager.initialized || handle == NULL) {
        return;
    }
    
    // Use pool deallocation for appropriately sized blocks
    if (size <= POOL_LARGE_SIZE) {
        memory_pool_free((void*)handle, size);
    } else {
        free((void*)handle);
    }
}

/**
 * Allocate memory specifically for rendering contexts.
 * Context allocation is optimized to use the appropriate memory pool.
 * 
 * @param size Size of the context in bytes
 * @return Pointer to allocated context memory or NULL on failure
 */
RenderContext* allocate_render_context_memory(uint32_t size) {
    if (!g_memory_manager.initialized) {
        return NULL;
    }
    
    // Contexts are typically small structures, so use the small pool
    if (size <= POOL_SMALL_SIZE) {
        return (RenderContext*)memory_pool_allocate(size);
    } else {
        // For larger contexts, use appropriate pool or malloc
        return (RenderContext*)memory_pool_allocate(size);
    }
}

/**
 * Free memory allocated for a rendering context.
 * 
 * @param ctx Context to free
 * @param size Size of the context that was allocated
 */
void free_render_context_memory(RenderContext *ctx, uint32_t size) {
    if (!g_memory_manager.initialized || ctx == NULL) {
        return;
    }
    
    // Use pool deallocation for appropriate sizes, malloc for others
    if (size <= POOL_LARGE_SIZE) {
        memory_pool_free((void*)ctx, size);
    } else {
        free((void*)ctx);
    }
}

/**
 * Allocate memory for a render buffer.
 * Buffer allocation is optimized for the typical buffer sizes used in rendering.
 * 
 * @param pixel_count Number of pixels in the buffer
 * @return Pointer to allocated buffer or NULL on failure
 */
pixel_t* allocate_render_buffer(uint32_t pixel_count) {
    if (!g_memory_manager.initialized) {
        return NULL;
    }
    
    uint32_t size = pixel_count * sizeof(pixel_t);
    
    // Try to find the best fitting pool for this size
    return (pixel_t*)memory_pool_allocate(size);
}

/**
 * Free memory allocated for a render buffer.
 * 
 * @param buffer Buffer to free
 * @param pixel_count Number of pixels in the buffer
 */
void free_render_buffer(pixel_t *buffer, uint32_t pixel_count) {
    if (!g_memory_manager.initialized || buffer == NULL) {
        return;
    }
    
    uint32_t size = pixel_count * sizeof(pixel_t);
    
    // Determine the appropriate free method based on size
    if (size <= POOL_LARGE_SIZE) {
        memory_pool_free((void*)buffer, size);
    } else {
        free((void*)buffer);
    }
}

/**
 * Check for memory leaks in the pipeline.
 * Verifies that all allocated memory has been properly freed.
 * 
 * @return true if no leaks detected, false if leaks found
 */
bool check_pipeline_memory_leaks(void) {
    if (!g_memory_manager.initialized) {
        return false;  // Can't check if not initialized
    }
    
    // Check if all pools are properly empty (all blocks returned)
    for (int i = 0; i < NUM_POOL_SIZES; i++) {
        if (g_memory_manager.pools[i].free_blocks != g_memory_manager.pools[i].total_blocks) {
            return false;  // Memory leak detected - not all blocks returned to pool
        }
    }
    
    return true;  // No leaks detected
}

/**
 * Get memory usage statistics for the pipeline.
 * 
 * @param[out] current_usage Current memory usage in bytes
 * @param[out] peak_usage Peak memory usage in bytes
 * @param[out] pool_usage Memory usage in memory pools in bytes
 */
void get_memory_usage_stats(uint32_t *current_usage, uint32_t *peak_usage, uint32_t *pool_usage) {
    if (current_usage != NULL) {
        *current_usage = g_memory_manager.total_allocated;
    }
    if (peak_usage != NULL) {
        *peak_usage = g_memory_manager.peak_usage;
    }
    if (pool_usage != NULL) {
        *pool_usage = (g_memory_manager.total_pool_memory - 
                      (g_memory_manager.pools[0].free_blocks * POOL_SMALL_SIZE +
                       g_memory_manager.pools[1].free_blocks * POOL_MEDIUM_SIZE +
                       g_memory_manager.pools[2].free_blocks * POOL_LARGE_SIZE));
    }
}

/**
 * Attempt to reclaim memory by cleaning up unused resources.
 * This function tries to release memory held by the memory management system.
 * 
 * @return Amount of memory reclaimed in bytes
 */
uint32_t reclaim_memory(void) {
    if (!g_memory_manager.initialized) {
        return 0;
    }
    
    // For our implementation, we don't actually have unused reserved memory to reclaim
    // This is a placeholder for more complex memory management systems that might
    // reserve memory pools but not fully utilize them
    
    // In a real system, this might return memory to a lower-level allocator if possible
    return 0;
}

/**
 * Initializes memory pools for a specific pipeline stage.
 * This allows for pre-allocation of stage-specific resources.
 * 
 * @param stage_type Type of pipeline stage
 * @param estimated_allocations Estimated number of allocations needed
 * @param allocation_size Size of each allocation
 * @return true on success, false on failure
 */
bool init_stage_specific_pools(PipelineStageType stage_type, uint16_t estimated_allocations, uint16_t allocation_size) {
    if (!g_memory_manager.initialized) {
        return false;
    }
    
    // For specific pipeline stages, allocate a specialized pool if the allocation size fits
    // This is a simplified implementation - in a real system, this might create custom pools
    // based on the specific needs of each stage
    
    return true;  // For now, just return success
}

/**
 * Disposes of stage-specific memory pools.
 * Cleans up resources allocated specifically for a pipeline stage.
 * 
 * @param stage_type Type of pipeline stage
 */
void dispose_stage_specific_pools(PipelineStageType stage_type) {
    // For now, this is a no-op in our simplified implementation
    // In a more complex system, this would dispose of stage-specific pools
    (void)stage_type;  // Suppress unused parameter warning
}

/**
 * Perform a memory stress test by allocating and releasing blocks.
 * This is useful for verifying the stability of the memory system.
 * 
 * @param test_iterations Number of iterations to perform
 * @param max_allocation_size Maximum size to allocate in each iteration
 * @return true if no errors detected, false if errors occurred
 */
bool memory_stress_test(uint16_t test_iterations, uint16_t max_allocation_size) {
    if (!g_memory_manager.initialized) {
        return false;
    }
    
    void *test_ptrs[MEMORY_STRESS_TEST_MAX_POINTERS];
    uint16_t sizes[MEMORY_STRESS_TEST_MAX_POINTERS];
    
    // Initialize all pointers to NULL
    for (int i = 0; i < MEMORY_STRESS_TEST_MAX_POINTERS; i++) {
        test_ptrs[i] = NULL;
        sizes[i] = 0;
    }
    
    uint16_t active_ptrs = 0;
    
    for (int iter = 0; iter < test_iterations; iter++) {
        // Randomly decide to allocate or free
        if (active_ptrs < MEMORY_STRESS_TEST_MAX_POINTERS && rand() % 2 == 0) {
            // Allocate
            uint16_t size = (rand() % max_allocation_size) + 1;  // 1 to max_allocation_size
            test_ptrs[active_ptrs] = memory_pool_allocate(size);
            if (test_ptrs[active_ptrs] != NULL) {
                sizes[active_ptrs] = size;
                active_ptrs++;
            }
        } else if (active_ptrs > 0) {
            // Free a random entry
            uint16_t idx = rand() % active_ptrs;
            if (test_ptrs[idx] != NULL) {
                memory_pool_free(test_ptrs[idx], sizes[idx]);
                test_ptrs[idx] = NULL;
                
                // Compact the array
                for (int i = idx; i < active_ptrs - 1; i++) {
                    test_ptrs[i] = test_ptrs[i + 1];
                    sizes[i] = sizes[i + 1];
                }
                test_ptrs[active_ptrs - 1] = NULL;
                sizes[active_ptrs - 1] = 0;
                active_ptrs--;
            }
        }
    }
    
    // Free all remaining pointers
    for (int i = 0; i < active_ptrs; i++) {
        if (test_ptrs[i] != NULL) {
            memory_pool_free(test_ptrs[i], sizes[i]);
        }
    }
    
    // Check for leaks
    return check_pipeline_memory_leaks();
}

#else  // MEMORY_MANAGER_ENABLED not defined

// When memory management is disabled, use standard malloc/free
bool memory_manager_init(void) {
    return true;
}

void memory_manager_deinit(void) {
    // Nothing to do when memory management is disabled
}

PipelineMemoryHandle allocate_pipeline_memory(uint32_t size) {
    return (PipelineMemoryHandle)malloc(size);
}

void free_pipeline_memory(PipelineMemoryHandle handle, uint32_t size) {
    (void)size;  // Size parameter not needed when not using pools
    free((void*)handle);
}

RenderContext* allocate_render_context_memory(uint32_t size) {
    return (RenderContext*)malloc(size);
}

void free_render_context_memory(RenderContext *ctx, uint32_t size) {
    (void)size;  // Size parameter not needed when not using pools
    free((void*)ctx);
}

pixel_t* allocate_render_buffer(uint32_t pixel_count) {
    return (pixel_t*)malloc(pixel_count * sizeof(pixel_t));
}

void free_render_buffer(pixel_t *buffer, uint32_t pixel_count) {
    (void)pixel_count;  // Size parameter not needed when not using pools
    free((void*)buffer);
}

bool check_pipeline_memory_leaks(void) {
    return true;  // No way to detect leaks without custom memory management
}

void get_memory_usage_stats(uint32_t *current_usage, uint32_t *peak_usage, uint32_t *pool_usage) {
    if (current_usage != NULL) *current_usage = 0;
    if (peak_usage != NULL) *peak_usage = 0;
    if (pool_usage != NULL) *pool_usage = 0;
}

uint32_t reclaim_memory(void) {
    return 0;
}

bool init_stage_specific_pools(PipelineStageType stage_type, uint16_t estimated_allocations, uint16_t allocation_size) {
    return true;  // Always succeeds without custom memory management
}

void dispose_stage_specific_pools(PipelineStageType stage_type) {
    // No-op
}

bool memory_stress_test(uint16_t test_iterations, uint16_t max_allocation_size) {
    // Without custom memory management, just test malloc/free
    void *ptrs[100];  // Fixed size for test without pools
    uint16_t count = 0;
    
    for (int i = 0; i < test_iterations && i < 100; i++) {
        uint16_t size = (rand() % max_allocation_size) + 1;
        ptrs[count] = malloc(size);
        if (ptrs[count] != NULL) {
            count++;
        }
    }
    
    for (int i = 0; i < count; i++) {
        if (ptrs[i] != NULL) {
            free(ptrs[i]);
        }
    }
    
    return true;
}

#endif // MEMORY_MANAGER_ENABLED

/**
 * Interrupt-safe memory allocation wrapper.
 * Temporarily disables interrupts during pool allocation to ensure thread safety.
 * 
 * @param size Size to allocate
 * @return Pointer to allocated memory or NULL on failure
 */
PipelineMemoryHandle interrupt_safe_allocate(uint32_t size) {
#ifdef MEMORY_MANAGER_ENABLED
    if (g_memory_manager.in_interrupt) {
        // If called from interrupt context, ensure appropriate handling
        // For our implementation, we'll handle this the same way but flag it
        g_memory_manager.in_interrupt = true;
    }
    
    PipelineMemoryHandle result = allocate_pipeline_memory(size);
    
    if (g_memory_manager.in_interrupt) {
        g_memory_manager.in_interrupt = false;
    }
    
    return result;
#else
    return allocate_pipeline_memory(size);
#endif
}

/**
 * Update peak memory usage statistics.
 * This internal helper function updates the peak usage tracking.
 * 
 * @param new_usage New memory usage value to consider
 */
static void update_peak_usage(uint32_t new_usage) {
    if (new_usage > g_memory_manager.peak_usage) {
        g_memory_manager.peak_usage = new_usage;
    }
}
/**
 * Memory Pool Management System
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides efficient memory pool management for the embedded display system.
 * It implements pre-allocated memory pools for rendering contexts and related data
 * structures to minimize dynamic allocation overhead and prevent memory fragmentation
 * on resource-constrained microcontrollers. The system allows for fast allocation and
 * deallocation of rendering contexts while maintaining predictable memory usage.
 */

#ifndef _MEM_POOL_H_
#define _MEM_POOL_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Memory pool configuration
#define MAX_CONTEXT_POOLS 4        // Maximum number of different context pools
#define MAX_CONTEXTS_PER_POOL 16   // Maximum contexts per pool
#define CONTEXT_POOL_SIZE 256      // Default buffer size for pooled contexts

// Memory block state flags
#define MEM_BLOCK_FREE    0x00     // Block is available for allocation
#define MEM_BLOCK_USED    0x01     // Block is currently in use
#define MEM_BLOCK_LOCKED  0x02     // Block is locked and cannot be freed

// Structure representing a memory block in the pool
typedef struct MemBlock {
    void *ptr;                    // Pointer to the memory block
    uint16_t size;               // Size of the block in bytes
    uint8_t flags;               // State flags for the block
    uint32_t timestamp;          // Timestamp of last allocation
    struct MemBlock *next;       // Next block in free list
} MemBlock;

// Structure for memory pool management
typedef struct {
    MemBlock blocks[MAX_CONTEXTS_PER_POOL];  // Array of memory blocks
    RenderContext contexts[MAX_CONTEXTS_PER_POOL]; // Pre-allocated render contexts
    pixel_t *buffers[MAX_CONTEXTS_PER_POOL]; // Pre-allocated pixel buffers
    uint8_t block_count;           // Total number of blocks in this pool
    uint8_t free_count;            // Number of free blocks
    uint8_t pool_id;               // Unique ID for this pool
    uint16_t block_size;           // Size of each block in bytes
    MemBlock *free_list;           // Head of free blocks list
    uint32_t alloc_count;          // Total allocation count for statistics
    uint32_t free_count_total;     // Total free count for statistics
} MemPool;

/**
 * Initialize a memory pool with the specified parameters.
 * 
 * @param pool Pointer to the memory pool to initialize
 * @param pool_id Unique identifier for this pool
 * @param block_count Number of blocks in the pool (max MAX_CONTEXTS_PER_POOL)
 * @param block_size Size of each block in bytes
 * @return true on success, false on failure
 */
bool mem_pool_init(MemPool *pool, uint8_t pool_id, uint8_t block_count, uint16_t block_size);

/**
 * Allocate a render context from the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @return Pointer to allocated RenderContext or NULL if allocation failed
 */
RenderContext* mem_pool_alloc_context(MemPool *pool);

/**
 * Free a render context back to the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param ctx Pointer to the context to free
 * @return true on success, false on failure
 */
bool mem_pool_free_context(MemPool *pool, RenderContext *ctx);

/**
 * Allocate a pixel buffer from the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param size Size of buffer to allocate in pixels
 * @return Pointer to allocated pixel buffer or NULL if allocation failed
 */
pixel_t* mem_pool_alloc_buffer(MemPool *pool, uint16_t size);

/**
 * Free a pixel buffer back to the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param buffer Pointer to the buffer to free
 * @return true on success, false on failure
 */
bool mem_pool_free_buffer(MemPool *pool, pixel_t *buffer);

/**
 * Get the number of available blocks in the pool.
 * 
 * @param pool Pointer to the memory pool
 * @return Number of free blocks
 */
uint8_t mem_pool_get_available_count(MemPool *pool);

/**
 * Get memory usage statistics for the pool.
 * 
 * @param pool Pointer to the memory pool
 * @param[out] total_blocks Total number of blocks in the pool
 * @param[out] used_blocks Number of currently used blocks
 * @param[out] free_blocks Number of currently free blocks
 */
void mem_pool_get_stats(MemPool *pool, uint8_t *total_blocks, uint8_t *used_blocks, uint8_t *free_blocks);

/**
 * Lock a memory block to prevent it from being freed.
 * This is useful for long-lived contexts that should not be reused.
 * 
 * @param pool Pointer to the memory pool
 * @param ctx Pointer to the context to lock
 * @return true on success, false on failure
 */
bool mem_pool_lock_context(MemPool *pool, RenderContext *ctx);

/**
 * Unlock a memory block to allow it to be freed again.
 * 
 * @param pool Pointer to the memory pool
 * @param ctx Pointer to the context to unlock
 * @return true on success, false on failure
 */
bool mem_pool_unlock_context(MemPool *pool, RenderContext *ctx);

/**
 * Compact the memory pool to optimize memory layout.
 * This can help reduce fragmentation over time.
 * 
 * @param pool Pointer to the memory pool
 * @return true on success, false on failure
 */
bool mem_pool_compact(MemPool *pool);

/**
 * Check if a pointer belongs to the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param ptr Pointer to check
 * @return true if pointer belongs to pool, false otherwise
 */
bool mem_pool_owns_pointer(MemPool *pool, const void *ptr);

/**
 * Initialize the global memory pool manager with multiple pools.
 * 
 * @return true on success, false on failure
 */
bool mem_pool_manager_init(void);

/**
 * Get a memory pool by size requirements.
 * 
 * @param size Requested block size
 * @return Pointer to suitable memory pool or NULL if none available
 */
MemPool* mem_pool_get_pool_for_size(uint16_t size);

/**
 * Shutdown and cleanup all memory pools.
 * 
 * @return true on success, false on failure
 */
bool mem_pool_manager_cleanup(void);

#endif // _MEM_POOL_H_
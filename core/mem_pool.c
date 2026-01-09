/**
 * Memory Pool Management System Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides efficient memory pool management for the embedded display system.
 * It implements pre-allocated memory pools for rendering contexts and related data
 * structures to minimize dynamic allocation overhead and prevent memory fragmentation
 * on resource-constrained microcontrollers. The system allows for fast allocation and
 * deallocation of rendering contexts while maintaining predictable memory usage.
 */

#include <string.h>
#include <stdlib.h>
#include "mem_pool.h"
#include "render_context.h"

// Global memory pool manager
#define MAX_POOLS 3
static MemPool g_pools[MAX_POOLS];
static bool g_manager_initialized = false;
static uint8_t g_pool_count = 0;

/**
 * Initialize a memory pool with the specified parameters.
 * 
 * @param pool Pointer to the memory pool to initialize
 * @param pool_id Unique identifier for this pool
 * @param block_count Number of blocks in the pool (max MAX_CONTEXTS_PER_POOL)
 * @param block_size Size of each block in bytes
 * @return true on success, false on failure
 */
bool mem_pool_init(MemPool *pool, uint8_t pool_id, uint8_t block_count, uint16_t block_size) {
    if (pool == NULL || block_count == 0 || block_count > MAX_CONTEXTS_PER_POOL || block_size == 0) {
        return false;
    }
    
    // Initialize the pool structure
    memset(pool, 0, sizeof(MemPool));
    
    // Set pool properties
    pool->pool_id = pool_id;
    pool->block_count = block_count;
    pool->block_size = block_size;
    pool->free_count = block_count;
    
    // Initialize all blocks in the pool
    for (uint8_t i = 0; i < block_count; i++) {
        // Allocate pixel buffer for each context
        pool->buffers[i] = (pixel_t*)malloc(block_size * sizeof(pixel_t));
        if (pool->buffers[i] == NULL) {
            // Clean up already allocated buffers
            for (uint8_t j = 0; j < i; j++) {
                free(pool->buffers[j]);
            }
            return false;
        }
        
        // Initialize the memory block metadata
        pool->blocks[i].ptr = pool->buffers[i];
        pool->blocks[i].size = block_size;
        pool->blocks[i].flags = MEM_BLOCK_FREE;
        pool->blocks[i].timestamp = 0;
        pool->blocks[i].next = (i < block_count - 1) ? &pool->blocks[i + 1] : NULL;
        
        // Initialize the render context
        pool->contexts[i].buffer = pool->buffers[i];
        pool->contexts[i].width = block_size > 64 ? 8 : block_size;  // Approximate square for default
        pool->contexts[i].height = block_size > 64 ? 8 : 1;
        pool->contexts[i].x0 = 0;
        pool->contexts[i].y0 = 0;
        pool->contexts[i].foreground = 0xFFFF;
        pool->contexts[i].background = 0x0000;
        pool->contexts[i].clipping_enabled = true;
        pool->contexts[i].clip_x_min = 0;
        pool->contexts[i].clip_y_min = 0;
        pool->contexts[i].clip_x_max = pool->contexts[i].width - 1;
        pool->contexts[i].clip_y_max = pool->contexts[i].height - 1;
        pool->contexts[i].tile_id = i;
        pool->contexts[i].tile_dirty = false;
        pool->contexts[i].timestamp = 0;
    }
    
    // Set up the free list
    pool->free_list = &pool->blocks[0];
    
    return true;
}

/**
 * Allocate a render context from the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @return Pointer to allocated RenderContext or NULL if allocation failed
 */
RenderContext* mem_pool_alloc_context(MemPool *pool) {
    if (pool == NULL || pool->free_list == NULL) {
        return NULL;
    }
    
    // Get the first free block
    MemBlock *block = pool->free_list;
    pool->free_list = block->next;  // Move to next free block
    
    // Update block state
    block->flags = MEM_BLOCK_USED;
    static uint32_t fake_timestamp = 0;
    block->timestamp = ++fake_timestamp;
    
    // Update pool statistics
    pool->free_count--;
    pool->alloc_count++;
    
    // Return the corresponding context
    RenderContext *ctx = &pool->contexts[(block - pool->blocks)];  // Calculate index
    ctx->tile_dirty = true;  // New context is considered dirty
    return ctx;
}

/**
 * Free a render context back to the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param ctx Pointer to the context to free
 * @return true on success, false on failure
 */
bool mem_pool_free_context(MemPool *pool, RenderContext *ctx) {
    if (pool == NULL || ctx == NULL) {
        return false;
    }
    
    // Find the corresponding block index
    uint8_t idx = (uint8_t)(ctx - pool->contexts);
    if (idx >= pool->block_count) {
        return false;  // Context doesn't belong to this pool
    }
    
    MemBlock *block = &pool->blocks[idx];
    
    // Check if block is actually in use and not locked
    if ((block->flags & MEM_BLOCK_FREE) || (block->flags & MEM_BLOCK_LOCKED)) {
        return false;
    }
    
    // Reset context to default state
    ctx->width = pool->block_size > 64 ? 8 : pool->block_size;
    ctx->height = pool->block_size > 64 ? 8 : 1;
    ctx->foreground = 0xFFFF;
    ctx->background = 0x0000;
    ctx->clipping_enabled = true;
    ctx->clip_x_min = 0;
    ctx->clip_y_min = 0;
    ctx->clip_x_max = ctx->width - 1;
    ctx->clip_y_max = ctx->height - 1;
    ctx->tile_dirty = false;
    
    // Reset block state
    block->flags = MEM_BLOCK_FREE;
    block->timestamp = 0;
    
    // Add to the front of the free list
    block->next = pool->free_list;
    pool->free_list = block;
    
    // Update pool statistics
    pool->free_count++;
    pool->free_count_total++;
    
    return true;
}

/**
 * Allocate a pixel buffer from the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param size Size of buffer to allocate in pixels
 * @return Pointer to allocated pixel buffer or NULL if allocation failed
 */
pixel_t* mem_pool_alloc_buffer(MemPool *pool, uint16_t size) {
    if (pool == NULL || size == 0 || size > pool->block_size) {
        return NULL;
    }
    
    // Find a free block of sufficient size
    for (uint8_t i = 0; i < pool->block_count; i++) {
        if ((pool->blocks[i].flags & MEM_BLOCK_FREE) && pool->blocks[i].size >= size) {
            // Mark as used
            pool->blocks[i].flags = MEM_BLOCK_USED;
            static uint32_t fake_timestamp = 0;
            pool->blocks[i].timestamp = ++fake_timestamp;
            
            // Update pool statistics
            pool->free_count--;
            pool->alloc_count++;
            
            return (pixel_t*)pool->blocks[i].ptr;
        }
    }
    
    return NULL;  // No suitable block found
}

/**
 * Free a pixel buffer back to the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param buffer Pointer to the buffer to free
 * @return true on success, false on failure
 */
bool mem_pool_free_buffer(MemPool *pool, pixel_t *buffer) {
    if (pool == NULL || buffer == NULL) {
        return false;
    }
    
    // Find the corresponding block
    for (uint8_t i = 0; i < pool->block_count; i++) {
        if (pool->buffers[i] == buffer) {
            // Check if block is actually in use and not locked
            if ((pool->blocks[i].flags & MEM_BLOCK_FREE) || (pool->blocks[i].flags & MEM_BLOCK_LOCKED)) {
                return false;
            }
            
            // Reset block state
            pool->blocks[i].flags = MEM_BLOCK_FREE;
            pool->blocks[i].timestamp = 0;
            
            // Update pool statistics
            pool->free_count++;
            pool->free_count_total++;
            
            return true;
        }
    }
    
    return false;  // Buffer doesn't belong to this pool
}

/**
 * Get the number of available blocks in the pool.
 * 
 * @param pool Pointer to the memory pool
 * @return Number of free blocks
 */
uint8_t mem_pool_get_available_count(MemPool *pool) {
    if (pool == NULL) {
        return 0;
    }
    return pool->free_count;
}

/**
 * Get memory usage statistics for the pool.
 * 
 * @param pool Pointer to the memory pool
 * @param[out] total_blocks Total number of blocks in the pool
 * @param[out] used_blocks Number of currently used blocks
 * @param[out] free_blocks Number of currently free blocks
 */
void mem_pool_get_stats(MemPool *pool, uint8_t *total_blocks, uint8_t *used_blocks, uint8_t *free_blocks) {
    if (pool == NULL) {
        if (total_blocks) *total_blocks = 0;
        if (used_blocks) *used_blocks = 0;
        if (free_blocks) *free_blocks = 0;
        return;
    }
    
    if (total_blocks) *total_blocks = pool->block_count;
    if (used_blocks) *used_blocks = pool->block_count - pool->free_count;
    if (free_blocks) *free_blocks = pool->free_count;
}

/**
 * Lock a memory block to prevent it from being freed.
 * This is useful for long-lived contexts that should not be reused.
 * 
 * @param pool Pointer to the memory pool
 * @param ctx Pointer to the context to lock
 * @return true on success, false on failure
 */
bool mem_pool_lock_context(MemPool *pool, RenderContext *ctx) {
    if (pool == NULL || ctx == NULL) {
        return false;
    }
    
    // Find the corresponding block index
    uint8_t idx = (uint8_t)(ctx - pool->contexts);
    if (idx >= pool->block_count) {
        return false;  // Context doesn't belong to this pool
    }
    
    MemBlock *block = &pool->blocks[idx];
    
    // Check if block is in use
    if (block->flags & MEM_BLOCK_FREE) {
        return false;
    }
    
    // Set locked flag
    block->flags |= MEM_BLOCK_LOCKED;
    return true;
}

/**
 * Unlock a memory block to allow it to be freed again.
 * 
 * @param pool Pointer to the memory pool
 * @param ctx Pointer to the context to unlock
 * @return true on success, false on failure
 */
bool mem_pool_unlock_context(MemPool *pool, RenderContext *ctx) {
    if (pool == NULL || ctx == NULL) {
        return false;
    }
    
    // Find the corresponding block index
    uint8_t idx = (uint8_t)(ctx - pool->contexts);
    if (idx >= pool->block_count) {
        return false;  // Context doesn't belong to this pool
    }
    
    MemBlock *block = &pool->blocks[idx];
    
    // Clear locked flag
    block->flags &= ~MEM_BLOCK_LOCKED;
    return true;
}

/**
 * Compact the memory pool to optimize memory layout.
 * This can help reduce fragmentation over time.
 * 
 * @param pool Pointer to the memory pool
 * @return true on success, false on failure
 */
bool mem_pool_compact(MemPool *pool) {
    if (pool == NULL) {
        return false;
    }
    
    // Reset the free list
    pool->free_list = NULL;
    
    // Recreate the free list by linking all free blocks
    for (int i = pool->block_count - 1; i >= 0; i--) {
        if (pool->blocks[i].flags & MEM_BLOCK_FREE) {
            pool->blocks[i].next = pool->free_list;
            pool->free_list = &pool->blocks[i];
        } else {
            pool->blocks[i].next = NULL;  // Used blocks don't need to be linked
        }
    }
    
    return true;
}

/**
 * Check if a pointer belongs to the memory pool.
 * 
 * @param pool Pointer to the memory pool
 * @param ptr Pointer to check
 * @return true if pointer belongs to pool, false otherwise
 */
bool mem_pool_owns_pointer(MemPool *pool, const void *ptr) {
    if (pool == NULL || ptr == NULL) {
        return false;
    }
    
    const pixel_t *p = (const pixel_t*)ptr;
    
    for (uint8_t i = 0; i < pool->block_count; i++) {
        if (p >= pool->buffers[i] && p < pool->buffers[i] + pool->block_size) {
            return true;
        }
    }
    
    return false;
}

/**
 * Initialize the global memory pool manager with multiple pools.
 * 
 * @return true on success, false on failure
 */
bool mem_pool_manager_init(void) {
    if (g_manager_initialized) {
        return true;  // Already initialized
    }
    
    // Initialize different sized pools for different use cases
    bool success = true;
    
    // Small context pool (for UI elements)
    success &= mem_pool_init(&g_pools[0], 0, 8, 64);  // 8 contexts of 64 pixels each
    
    // Medium context pool (for grid tiles) 
    success &= mem_pool_init(&g_pools[1], 1, 8, 256);  // 8 contexts of 256 pixels each
    
    // Large context pool (for trace tiles)
    success &= mem_pool_init(&g_pools[2], 2, 4, 512);  // 4 contexts of 512 pixels each
    
    if (success) {
        g_pool_count = 3;
        g_manager_initialized = true;
    }
    
    return success;
}

/**
 * Get a memory pool by size requirements.
 * 
 * @param size Requested block size
 * @return Pointer to suitable memory pool or NULL if none available
 */
MemPool* mem_pool_get_pool_for_size(uint16_t size) {
    if (!g_manager_initialized) {
        return NULL;
    }
    
    // Look for a pool that can accommodate the requested size
    for (uint8_t i = 0; i < g_pool_count; i++) {
        if (g_pools[i].block_size >= size && mem_pool_get_available_count(&g_pools[i]) > 0) {
            return &g_pools[i];
        }
    }
    
    // If no exact match, return the smallest pool that can accommodate the size
    MemPool *best_pool = NULL;
    uint16_t best_size = 0xffff;  // Max value
    
    for (uint8_t i = 0; i < g_pool_count; i++) {
        if (g_pools[i].block_size >= size && g_pools[i].block_size < best_size) {
            if (mem_pool_get_available_count(&g_pools[i]) > 0) {
                best_pool = &g_pools[i];
                best_size = g_pools[i].block_size;
            }
        }
    }
    
    return best_pool;
}

/**
 * Shutdown and cleanup all memory pools.
 * 
 * @return true on success, false on failure
 */
bool mem_pool_manager_cleanup(void) {
    if (!g_manager_initialized) {
        return true;
    }
    
    bool success = true;
    
    // Free all allocated buffers in all pools
    for (uint8_t i = 0; i < g_pool_count; i++) {
        for (uint8_t j = 0; j < g_pools[i].block_count; j++) {
            if (g_pools[i].buffers[j] != NULL) {
                free(g_pools[i].buffers[j]);
                g_pools[i].buffers[j] = NULL;
            }
        }
    }
    
    // Reset the global state
    memset(g_pools, 0, sizeof(g_pools));
    g_manager_initialized = false;
    g_pool_count = 0;
    
    return success;
}

/**
 * Get the memory pool that owns a specific render context.
 * 
 * @param ctx Pointer to the render context
 * @return Pointer to the owning memory pool or NULL if not found
 */
MemPool* mem_pool_get_context_pool(RenderContext *ctx) {
    if (ctx == NULL || !g_manager_initialized) {
        return NULL;
    }
    
    // Search through all pools to find the one containing this context
    for (uint8_t i = 0; i < g_pool_count; i++) {
        if (ctx >= &g_pools[i].contexts[0] && ctx <= &g_pools[i].contexts[g_pools[i].block_count - 1]) {
            return &g_pools[i];
        }
    }
    
    return NULL;  // Context doesn't belong to any managed pool
}
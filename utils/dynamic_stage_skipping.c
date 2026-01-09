/**
 * Dynamic Stage Skipping Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements intelligent skipping of rendering pipeline stages based on
 * dirty region tracking. By monitoring which areas of the display have changed,
 * the system can skip pipeline stages that don't need to be executed for unchanged
 * regions, significantly improving rendering performance in many scenarios.
 * 
 * The implementation tracks dirty regions using an efficient bitmapped approach
 * that indicates which areas require updates. The system can then selectively
 * execute pipeline stages only for areas that actually need processing,
 * dramatically reducing computational overhead when only small portions of the
 * display have changed.
 */

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "dynamic_stage_skipping.h"

/**
 * Stage priority levels that determine how likely a stage is to be skipped
 */
#define STAGE_PRIORITY_LOW        0   // E.g., background rendering - can often be skipped
#define STAGE_PRIORITY_MEDIUM     1   // E.g., grid rendering - sometimes skippable
#define STAGE_PRIORITY_HIGH       2   // E.g., trace rendering - usually needed
#define STAGE_PRIORITY_CRITICAL   3   // E.g., final flush - never skipped

/**
 * Stage type constants for classification
 */
#define STAGE_TYPE_SETUP          0
#define STAGE_TYPE_BACKGROUND     1
#define STAGE_TYPE_GRID           2
#define STAGE_TYPE_TRACE          3
#define STAGE_TYPE_MARKER         4
#define STAGE_TYPE_OVERLAY        5
#define STAGE_TYPE_FINISH         6

/**
 * Macro to calculate the number of bytes needed to store bits for tiles
 */
#define BITS_TO_BYTES(n) (((n) + 7) / 8)

/**
 * Callback array to store custom execution conditions for each stage
 */
static StageExecutionConditionCb stage_callbacks[256];  // Assuming max 256 stages

/**
 * Initialize a dirty region map for tracking areas that need updating.
 * 
 * @param[out] dirty_map Structure to initialize
 * @param width Display width in pixels
 * @param height Display height in pixels
 * @param tile_width Width of individual tiles in pixels
 * @param tile_height Height of individual tiles in pixels
 * @return true on success, false on failure
 */
bool dirty_region_map_init(DirtyRegionMap *dirty_map, uint16_t width, uint16_t height,
                          uint16_t tile_width, uint16_t tile_height) {
    if (dirty_map == NULL || width == 0 || height == 0 || tile_width == 0 || tile_height == 0) {
        return false;
    }
    
    // Calculate dimensions in tiles
    dirty_map->width = width;
    dirty_map->height = height;
    dirty_map->tile_width = tile_width;
    dirty_map->tile_height = tile_height;
    dirty_map->map_width_tiles = (width + tile_width - 1) / tile_width;  // Ceiling division
    dirty_map->map_height_tiles = (height + tile_height - 1) / tile_height;
    dirty_map->total_tiles = dirty_map->map_width_tiles * dirty_map->map_height_tiles;
    
    // Calculate memory needed for the dirty map
    uint32_t bytes_needed = BITS_TO_BYTES(dirty_map->total_tiles);
    dirty_map->dirty_map = (uint8_t*)calloc(bytes_needed, sizeof(uint8_t));
    if (dirty_map->dirty_map == NULL) {
        return false;  // Memory allocation failed
    }
    
    return true;
}

/**
 * Deinitializes a dirty region map, freeing any allocated resources.
 * 
 * @param dirty_map The map to deinitialize
 */
void dirty_region_map_deinit(DirtyRegionMap *dirty_map) {
    if (dirty_map == NULL) {
        return;
    }
    
    if (dirty_map->dirty_map != NULL) {
        free(dirty_map->dirty_map);
        dirty_map->dirty_map = NULL;
    }
    
    // Reset the map dimensions
    dirty_map->width = 0;
    dirty_map->height = 0;
    dirty_map->tile_width = 0;
    dirty_map->tile_height = 0;
    dirty_map->map_width_tiles = 0;
    dirty_map->map_height_tiles = 0;
    dirty_map->total_tiles = 0;
}

/**
 * Marks a rectangular region as dirty (changed).
 * The region is registered as needing to be updated in the next rendering pass.
 * 
 * @param dirty_map The dirty region map to update
 * @param x X-coordinate of the region to mark as dirty
 * @param y Y-coordinate of the region to mark as dirty
 * @param width Width of the region to mark as dirty
 * @param height Height of the region to mark as dirty
 */
void mark_region_dirty(DirtyRegionMap *dirty_map, uint16_t x, uint16_t y, 
                      uint16_t width, uint16_t height) {
    if (dirty_map == NULL || dirty_map->dirty_map == NULL) {
        return;
    }
    
    // Calculate tile indices that encompass the dirty region
    uint16_t start_tile_x = x / dirty_map->tile_width;
    uint16_t start_tile_y = y / dirty_map->tile_height;
    uint16_t end_tile_x = (x + width + dirty_map->tile_width - 1) / dirty_map->tile_width;
    uint16_t end_tile_y = (y + height + dirty_map->tile_height - 1) / dirty_map->tile_height;
    
    // Ensure we don't exceed the map bounds
    if (end_tile_x > dirty_map->map_width_tiles) end_tile_x = dirty_map->map_width_tiles;
    if (end_tile_y > dirty_map->map_height_tiles) end_tile_y = dirty_map->map_height_tiles;
    
    // Mark each tile in the region as dirty by setting its bit
    for (uint16_t ty = start_tile_y; ty < end_tile_y; ty++) {
        for (uint16_t tx = start_tile_x; tx < end_tile_x; tx++) {
            uint32_t tile_index = (uint32_t)ty * dirty_map->map_width_tiles + tx;
            
            // Calculate byte and bit position
            uint32_t byte_idx = tile_index / 8;
            uint32_t bit_idx = tile_index % 8;
            
            // Set the bit to mark this tile as dirty
            dirty_map->dirty_map[byte_idx] |= (1 << bit_idx);
        }
    }
}

/**
 * Marks an entire tile as dirty.
 * This is more efficient when marking a complete tile as changed.
 * 
 * @param dirty_map The dirty region map to update
 * @param tile_x X-index of the tile to mark dirty
 * @param tile_y Y-index of the tile to mark dirty
 */
void mark_tile_dirty(DirtyRegionMap *dirty_map, uint16_t tile_x, uint16_t tile_y) {
    if (dirty_map == NULL || dirty_map->dirty_map == NULL || 
        tile_x >= dirty_map->map_width_tiles || tile_y >= dirty_map->map_height_tiles) {
        return;
    }
    
    // Calculate the tile index
    uint32_t tile_index = (uint32_t)tile_y * dirty_map->map_width_tiles + tile_x;
    
    // Calculate byte and bit position
    uint32_t byte_idx = tile_index / 8;
    uint32_t bit_idx = tile_index % 8;
    
    // Set the bit to mark this tile as dirty
    dirty_map->dirty_map[byte_idx] |= (1 << bit_idx);
}

/**
 * Clears all dirty markings from the map.
 * This is typically done after a complete display refresh.
 * 
 * @param dirty_map The dirty region map to clear
 */
void clear_dirty_regions(DirtyRegionMap *dirty_map) {
    if (dirty_map == NULL || dirty_map->dirty_map == NULL) {
        return;
    }
    
    // Calculate number of bytes in the dirty map
    uint32_t num_bytes = BITS_TO_BYTES(dirty_map->total_tiles);
    
    // Clear all bits
    memset(dirty_map->dirty_map, 0, num_bytes);
}

/**
 * Checks if a specific region is marked as dirty.
 * 
 * @param dirty_map The dirty region map to check
 * @param x X-coordinate of the region to check
 * @param y Y-coordinate of the region to check
 * @param width Width of the region to check
 * @param height Height of the region to check
 * @return true if any part of the region is dirty, false otherwise
 */
bool is_region_dirty(const DirtyRegionMap *dirty_map, uint16_t x, uint16_t y, 
                    uint16_t width, uint16_t height) {
    if (dirty_map == NULL || dirty_map->dirty_map == NULL) {
        return false;
    }
    
    // Calculate tile indices that encompass the region
    uint16_t start_tile_x = x / dirty_map->tile_width;
    uint16_t start_tile_y = y / dirty_map->tile_height;
    uint16_t end_tile_x = (x + width + dirty_map->tile_width - 1) / dirty_map->tile_width;
    uint16_t end_tile_y = (y + height + dirty_map->tile_height - 1) / dirty_map->tile_height;
    
    // Ensure we don't exceed the map bounds
    if (end_tile_x > dirty_map->map_width_tiles) end_tile_x = dirty_map->map_width_tiles;
    if (end_tile_y > dirty_map->map_height_tiles) end_tile_y = dirty_map->map_height_tiles;
    
    // Check if any tile in the region is marked as dirty
    for (uint16_t ty = start_tile_y; ty < end_tile_y; ty++) {
        for (uint16_t tx = start_tile_x; tx < end_tile_x; tx++) {
            uint32_t tile_index = (uint32_t)ty * dirty_map->map_width_tiles + tx;
            
            // Calculate byte and bit position
            uint32_t byte_idx = tile_index / 8;
            uint32_t bit_idx = tile_index % 8;
            
            // Check if the bit is set
            if (dirty_map->dirty_map[byte_idx] & (1 << bit_idx)) {
                return true;  // Found a dirty tile
            }
        }
    }
    
    return false;  // No dirty tiles found in the region
}

/**
 * Checks if a specific tile is marked as dirty.
 * 
 * @param dirty_map The dirty region map to check
 * @param tile_x X-index of the tile to check
 * @param tile_y Y-index of the tile to check
 * @return true if the tile is dirty, false otherwise
 */
bool is_tile_dirty(const DirtyRegionMap *dirty_map, uint16_t tile_x, uint16_t tile_y) {
    if (dirty_map == NULL || dirty_map->dirty_map == NULL ||
        tile_x >= dirty_map->map_width_tiles || tile_y >= dirty_map->map_height_tiles) {
        return false;
    }
    
    // Calculate the tile index
    uint32_t tile_index = (uint32_t)tile_y * dirty_map->map_width_tiles + tile_x;
    
    // Calculate byte and bit position
    uint32_t byte_idx = tile_index / 8;
    uint32_t bit_idx = tile_index % 8;
    
    // Check if the bit is set
    return (dirty_map->dirty_map[byte_idx] & (1 << bit_idx)) != 0;
}

/**
 * Counts the total number of dirty tiles in the map.
 * This is useful for estimating rendering complexity.
 * 
 * @param dirty_map The dirty region map to count
 * @return Number of tiles marked as dirty
 */
uint32_t count_dirty_tiles(const DirtyRegionMap *dirty_map) {
    if (dirty_map == NULL || dirty_map->dirty_map == NULL) {
        return 0;
    }
    
    uint32_t count = 0;
    uint32_t total_bits = dirty_map->total_tiles;
    
    // Count bits set in the entire dirty map
    for (uint32_t i = 0; i < total_bits; i++) {
        uint32_t byte_idx = i / 8;
        uint32_t bit_idx = i % 8;
        
        if (dirty_map->dirty_map[byte_idx] & (1 << bit_idx)) {
            count++;
        }
    }
    
    return count;
}

/**
 * Gets the percentage of the display area that is marked as dirty.
 * This is useful for selecting different rendering strategies based on the amount of change.
 * 
 * @param dirty_map The dirty region map to measure
 * @return Percentage of display area that is dirty (0-100)
 */
uint8_t get_dirty_percentage(const DirtyRegionMap *dirty_map) {
    if (dirty_map == NULL || dirty_map->total_tiles == 0) {
        return 0;
    }
    
    uint32_t dirty_count = count_dirty_tiles(dirty_map);
    
    // Calculate percentage using integer arithmetic with rounding
    return (uint8_t)((dirty_count * 100 + dirty_map->total_tiles / 2) / dirty_map->total_tiles);
}

/**
 * Determines if a pipeline stage should be executed based on dirty region analysis.
 * This is the core function for the stage skipping functionality.
 * 
 * @param dirty_map The dirty region map to analyze
 * @param stage_index Index of the pipeline stage being evaluated
 * @param stage_type Type of the pipeline stage being evaluated
 * @param ctx Render context representing the area being rendered
 * @param priority Priority of the stage (some stages should run even if not directly needed)
 * @return true if the stage should be executed, false if it can be safely skipped
 */
bool should_execute_stage(const DirtyRegionMap *dirty_map, uint8_t stage_index,
                         uint8_t stage_type, const RenderContext *ctx, uint8_t priority) {
    if (dirty_map == NULL || ctx == NULL) {
        // If no dirty map is provided, assume everything is dirty (execute all stages)
        return true;
    }
    
    // Critical stages should never be skipped
    if (priority >= STAGE_PRIORITY_CRITICAL) {
        return true;
    }
    
    // Check if the stage has a custom callback
    if (stage_callbacks[stage_index] != NULL) {
        return stage_callbacks[stage_index](dirty_map, stage_index, ctx);
    }
    
    // For context-based decisions, check if the current context area is dirty
    bool context_dirty = is_region_dirty(dirty_map, 
                                        ctx->x0, ctx->y0, 
                                        ctx->width, ctx->height);
    
    // Determine if stage should execute based on context dirtiness and priority
    switch (stage_type) {
        case STAGE_TYPE_SETUP:
            // Setup stages are critical but may be optimized in some cases
            return true;
            
        case STAGE_TYPE_BACKGROUND:
            // Background stages can often be skipped if context isn't dirty
            // except on first draw or when needed for proper compositing
            if (priority <= STAGE_PRIORITY_LOW) {
                // If context is not dirty, consider skipping if we're not on first render
                return context_dirty;  // Only run if the area is marked dirty
            }
            return true;  // Otherwise, run it
            
        case STAGE_TYPE_GRID:
            // Grid stages can be skipped if the area hasn't changed
            if (priority <= STAGE_PRIORITY_MEDIUM) {
                return context_dirty;
            }
            return true;
            
        case STAGE_TYPE_TRACE:
            // Trace stages are typically important and should run if area is dirty
            if (priority >= STAGE_PRIORITY_HIGH) {
                return context_dirty;  // Run if the area needs updating
            }
            return true;
            
        case STAGE_TYPE_MARKER:
            // Marker stages are important for interaction and updates
            if (priority >= STAGE_PRIORITY_HIGH) {
                return context_dirty;  // Only update if needed
            }
            return true;
            
        case STAGE_TYPE_OVERLAY:
            // Overlay stages might be skippable if no UI changes
            if (priority <= STAGE_PRIORITY_LOW) {
                return context_dirty;
            }
            return true;
            
        case STAGE_TYPE_FINISH:
            // Finish stages are critical - always execute
            return true;
            
        default:
            // For unknown stage types, be conservative and execute
            return true;
    }
}

/**
 * Registers a custom callback to determine if a stage should execute.
 * This allows for custom logic for different stages.
 * 
 * @param stage_index Index of the stage to register the callback for
 * @param cb Callback function to register
 * @return true on success, false on failure
 */
bool register_stage_execution_callback(uint8_t stage_index, StageExecutionConditionCb cb) {
    if (stage_index >= 256) {
        return false;  // Index out of range
    }
    
    stage_callbacks[stage_index] = cb;
    return true;
}

/**
 * Executes a pipeline stage with dynamic skipping based on dirty regions.
 * This function wraps a stage execution function and conditionally skips it
 * based on the current dirty region map state.
 * 
 * @param dirty_map The dirty region map to evaluate
 * @param stage_index Index of the stage to potentially execute
 * @param stage_type Type of the stage
 * @param ctx Render context to pass to the stage
 * @param stage_execute_fn Function to execute the stage if it should run
 * @param priority Stage priority (higher priority stages are less likely to be skipped)
 * @return true if the stage was executed, false if it was skipped
 */
bool execute_stage_with_skip_logic(DirtyRegionMap *dirty_map, uint8_t stage_index,
                                 uint8_t stage_type, RenderContext *ctx,
                                 void (*stage_execute_fn)(RenderContext *ctx),
                                 uint8_t priority) {
    if (stage_execute_fn == NULL || ctx == NULL) {
        return false;
    }
    
    // Determine if the stage should be executed
    bool should_execute = should_execute_stage(dirty_map, stage_index, stage_type, ctx, priority);
    
    if (should_execute) {
        // Execute the stage
        stage_execute_fn(ctx);
        
        // If this is a critical stage (like finish/flush), update the dirty map appropriately
        if (priority >= STAGE_PRIORITY_CRITICAL) {
            // Clear the region that was just updated
            mark_region_dirty(dirty_map, ctx->x0, ctx->y0, ctx->width, ctx->height);
        }
        
        return true;  // Stage was executed
    }
    
    return false;  // Stage was skipped
}

/**
 * Default callback for the setup stage - always run this stage.
 * 
 * @param dirty_map The dirty region map
 * @param stage_index Index of the stage (ignored)
 * @param ctx Render context
 * @return true to always execute the setup stage
 */
static bool default_setup_stage_condition(const DirtyRegionMap *dirty_map, 
                                       uint8_t stage_index, const RenderContext *ctx) {
    (void)dirty_map; (void)stage_index; (void)ctx;
    return true;  // Setup stage should always run
}

/**
 * Default callback for background stages - only run if region is dirty.
 * 
 * @param dirty_map The dirty region map
 * @param stage_index Index of the stage (ignored)
 * @param ctx Render context
 * @return true if the region is dirty, false otherwise
 */
static bool default_background_stage_condition(const DirtyRegionMap *dirty_map, 
                                            uint8_t stage_index, const RenderContext *ctx) {
    if (dirty_map == NULL || ctx == NULL) {
        return true;  // If no map, execute anyway
    }
    
    // Only execute if the context area is marked as dirty
    return is_region_dirty(dirty_map, ctx->x0, ctx->y0, ctx->width, ctx->height);
}

/**
 * Default callback for grid stages - only run if region is dirty.
 * 
 * @param dirty_map The dirty region map
 * @param stage_index Index of the stage (ignored)
 * @param ctx Render context
 * @return true if the region is dirty, false otherwise
 */
static bool default_grid_stage_condition(const DirtyRegionMap *dirty_map, 
                                      uint8_t stage_index, const RenderContext *ctx) {
    if (dirty_map == NULL || ctx == NULL) {
        return true;  // If no map, execute anyway
    }
    
    // Only execute if the context area is marked as dirty
    return is_region_dirty(dirty_map, ctx->x0, ctx->y0, ctx->width, ctx->height);
}

/**
 * Initializes default callbacks for common stages.
 * This should be called once during system initialization to set up typical behavior.
 */
void init_default_stage_callbacks(void) {
    // Register default behaviors for different stage types
    register_stage_execution_callback(0, default_setup_stage_condition);   // Setup stage
    register_stage_execution_callback(1, default_background_stage_condition); // Background
    register_stage_execution_callback(2, default_grid_stage_condition);      // Grid
    // For other stages, the should_execute_stage function will handle the logic
}

/**
 * Utility function to estimate rendering workload based on dirty regions.
 * This can be used to select different rendering algorithms or optimization levels
 * based on the amount of work needed.
 * 
 * @param dirty_map The dirty region map to analyze
 * @return Workload level (0=light, 1=medium, 2=heavy)
 */
uint8_t estimate_render_workload(const DirtyRegionMap *dirty_map) {
    if (dirty_map == NULL) {
        return 2;  // Assume heavy if no map is provided
    }
    
    uint8_t dirty_percent = get_dirty_percentage(dirty_map);
    
    if (dirty_percent < 10) {
        return 0;  // Light workload - small changes
    } else if (dirty_percent < 50) {
        return 1;  // Medium workload
    } else {
        return 2;  // Heavy workload - large changes
    }
}

/**
 * Optimizes the dirty region map by combining adjacent dirty tiles.
 * This can improve performance by reducing the number of individual regions that need
 * to be processed, at the cost of potentially updating slightly more area than needed.
 * 
 * @param dirty_map The dirty region map to optimize
 * @param optimization_level Level of optimization (0=no optimization, higher=more aggressive)
 */
void optimize_dirty_regions(DirtyRegionMap *dirty_map, uint8_t optimization_level) {
    // For now, this is a stub. In a more advanced implementation, this could
    // implement algorithms to merge adjacent dirty regions for better performance
    // at the cost of potentially updating more area than absolutely necessary.
    
    if (dirty_map == NULL) {
        return;
    }
    
    // Depending on the optimization level, we might:
    // 0 - No optimization (keep individual tiles)
    // 1 - Merge horizontally adjacent dirty tiles
    // 2 - Merge horizontally and vertically adjacent dirty tiles
    // 3 - More aggressive merging with potential for larger overdraw
    
    // For now, we'll just leave the map as is
    switch (optimization_level) {
        case 1:  // Horizontal merging
            // Could implement horizontal neighbor merging here
            break;
        case 2:  // Horizontal and vertical merging
            // Could implement full adjacent region merging here
            break;
        default:
            // No optimization
            break;
    }
}
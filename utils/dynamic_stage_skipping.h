/**
 * Dynamic Stage Skipping Module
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

#ifndef _DYNAMIC_STAGE_SKIPPER_H_
#define _DYNAMIC_STAGE_SKIPPER_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

/**
 * Data structure to represent dirty regions in the display
 */
typedef struct {
    uint16_t width;                    // Width of the display in pixels
    uint16_t height;                   // Height of the display in pixels
    uint16_t tile_width;              // Width of each tile in pixels
    uint16_t tile_height;             // Height of each tile in pixels
    uint8_t *dirty_map;               // Bitmapped representation of dirty tiles
    uint16_t map_width_tiles;         // Width of the map in tiles
    uint16_t map_height_tiles;        // Height of the map in tiles
    uint32_t total_tiles;             // Total number of tiles in the map
} DirtyRegionMap;

/**
 * Initializes a dirty region map for tracking which areas need updating.
 * The map divides the display into tiles of the specified dimensions and tracks
 * which tiles have been marked as dirty (changed).
 * 
 * @param[out] dirty_map Structure to initialize
 * @param width Display width in pixels
 * @param height Display height in pixels
 * @param tile_width Width of individual tiles in pixels
 * @param tile_height Height of individual tiles in pixels
 * @return true on success, false on failure (e.g., memory allocation failure)
 */
bool dirty_region_map_init(DirtyRegionMap *dirty_map, uint16_t width, uint16_t height,
                          uint16_t tile_width, uint16_t tile_height);

/**
 * Deinitializes a dirty region map, freeing any allocated resources.
 * 
 * @param dirty_map The map to deinitialize
 */
void dirty_region_map_deinit(DirtyRegionMap *dirty_map);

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
                      uint16_t width, uint16_t height);

/**
 * Marks an entire tile as dirty.
 * This is more efficient when marking a complete tile as changed.
 * 
 * @param dirty_map The dirty region map to update
 * @param tile_x X-index of the tile to mark dirty
 * @param tile_y Y-index of the tile to mark dirty
 */
void mark_tile_dirty(DirtyRegionMap *dirty_map, uint16_t tile_x, uint16_t tile_y);

/**
 * Clears all dirty markings from the map.
 * This is typically done after a complete display refresh.
 * 
 * @param dirty_map The dirty region map to clear
 */
void clear_dirty_regions(DirtyRegionMap *dirty_map);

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
                    uint16_t width, uint16_t height);

/**
 * Checks if a specific tile is marked as dirty.
 * 
 * @param dirty_map The dirty region map to check
 * @param tile_x X-index of the tile to check
 * @param tile_y Y-index of the tile to check
 * @return true if the tile is dirty, false otherwise
 */
bool is_tile_dirty(const DirtyRegionMap *dirty_map, uint16_t tile_x, uint16_t tile_y);

/**
 * Counts the total number of dirty tiles in the map.
 * This is useful for estimating rendering complexity.
 * 
 * @param dirty_map The dirty region map to count
 * @return Number of tiles marked as dirty
 */
uint32_t count_dirty_tiles(const DirtyRegionMap *dirty_map);

/**
 * Gets the percentage of the display area that is marked as dirty.
 * This is useful for selecting different rendering strategies based on the amount of change.
 * 
 * @param dirty_map The dirty region map to measure
 * @return Percentage of display area that is dirty (0-100)
 */
uint8_t get_dirty_percentage(const DirtyRegionMap *dirty_map);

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
                         uint8_t stage_type, const RenderContext *ctx, uint8_t priority);

/**
 * Callback function type for custom stage execution conditions.
 * Allows implementing custom logic for when specific stages should run.
 * 
 * @param dirty_map The dirty region map
 * @param stage_index Index of the stage being evaluated
 * @param ctx Render context for the current tile
 * @return true if the stage should run, false if it can be skipped
 */
typedef bool (*StageExecutionConditionCb)(const DirtyRegionMap *dirty_map, 
                                         uint8_t stage_index,
                                         const RenderContext *ctx);

/**
 * Registers a custom callback to determine if a stage should execute.
 * This allows for custom logic for different stages.
 * 
 * @param stage_index Index of the stage to register the callback for
 * @param cb Callback function to register
 * @return true on success, false on failure
 */
bool register_stage_execution_callback(uint8_t stage_index, StageExecutionConditionCb cb);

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
                                 uint8_t priority);

#endif // _DYNAMIC_STAGE_SKIPPER_H_
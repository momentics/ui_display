/**
 * Tile Management System
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides efficient tile management for the embedded display system.
 * It implements tile-based rendering with dirty region tracking, caching mechanisms,
 * and optimized tile layout algorithms to maximize performance on resource-constrained
 * microcontrollers. The system enables efficient rendering by updating only changed
 * tiles rather than the entire display.
 */

#ifndef _TILE_MANAGER_H_
#define _TILE_MANAGER_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Define tile dimensions - adjust based on typical display and memory constraints
#define TILE_WIDTH 32
#define TILE_HEIGHT 32

// Maximum number of tiles that can be managed
#define MAX_TILES 64

// Tile state flags
#define TILE_FLAG_DIRTY      0x01  // Tile content has changed and needs to be updated
#define TILE_FLAG_VISIBLE    0x02  // Tile is currently visible on display
#define TILE_FLAG_CACHED     0x04  // Tile content is cached in memory
#define TILE_FLAG_LOCKED     0x08  // Tile is currently being rendered to

// Structure representing a single tile in the display
typedef struct {
    uint8_t id;                    // Unique tile identifier
    uint16_t x;                    // X coordinate in display space (pixels)
    uint16_t y;                    // Y coordinate in display space (pixels)
    uint8_t flags;                 // Tile state flags
    uint32_t last_updated;         // Timestamp of last update
    uint32_t render_count;         // Number of times this tile has been rendered
    RenderContext *context;        // Associated render context
} TileInfo;

// Structure for the tile manager system
typedef struct {
    TileInfo tiles[MAX_TILES];     // Array of tile information
    uint8_t total_tiles;           // Total number of tiles in the layout
    uint8_t dirty_count;           // Number of dirty tiles needing update
    uint16_t display_width;        // Width of the entire display
    uint16_t display_height;       // Height of the entire display
    uint8_t tile_width;            // Width of each tile in pixels
    uint8_t tile_height;           // Height of each tile in pixels
} TileManager;

/**
 * Initialize the tile manager for a given display size.
 * 
 * @param tm Pointer to the TileManager to initialize
 * @param display_width Width of the display in pixels
 * @param display_height Height of the display in pixels
 * @param tile_width Width of individual tiles (recommend 16-64 pixels)
 * @param tile_height Height of individual tiles (recommend 16-64 pixels)
 * @return true on success, false on failure
 */
bool tile_manager_init(TileManager *tm, uint16_t display_width, uint16_t display_height,
                       uint8_t tile_width, uint8_t tile_height);

/**
 * Get the tile at specific coordinates.
 * 
 * @param tm Pointer to the TileManager
 * @param x X coordinate in display space
 * @param y Y coordinate in display space
 * @return Tile ID or -1 if invalid coordinates
 */
int8_t get_tile_at(TileManager *tm, uint16_t x, uint16_t y);

/**
 * Mark a tile as dirty (needing update).
 * 
 * @param tm Pointer to the TileManager
 * @param tile_id ID of the tile to mark as dirty
 * @return true on success, false on failure
 */
bool mark_tile_dirty_by_id(TileManager *tm, uint8_t tile_id);

/**
 * Mark a tile as dirty using display coordinates.
 * 
 * @param tm Pointer to the TileManager
 * @param x X coordinate in display space
 * @param y Y coordinate in display space
 * @return true on success, false on failure
 */
bool mark_tile_dirty_by_coords(TileManager *tm, uint16_t x, uint16_t y);

/**
 * Get the next dirty tile for rendering.
 * 
 * @param tm Pointer to the TileManager
 * @param[out] tile_id Output parameter for tile ID
 * @return true if a dirty tile was found, false if none remain
 */
bool get_next_dirty_tile(TileManager *tm, uint8_t *tile_id);

/**
 * Update tile visibility based on current viewport.
 * This is useful when implementing scrolling or partial display updates.
 * 
 * @param tm Pointer to the TileManager
 * @param viewport_x X coordinate of viewport top-left
 * @param viewport_y Y coordinate of viewport top-left
 * @param viewport_width Width of the visible viewport
 * @param viewport_height Height of the visible viewport
 */
void update_tile_visibility(TileManager *tm, uint16_t viewport_x, uint16_t viewport_y,
                           uint16_t viewport_width, uint16_t viewport_height);

/**
 * Get render context for a specific tile.
 * 
 * @param tm Pointer to the TileManager
 * @param tile_id ID of the tile
 * @return Pointer to RenderContext or NULL if invalid
 */
RenderContext* get_tile_context(TileManager *tm, uint8_t tile_id);

/**
 * Get the number of dirty tiles currently in the system.
 * 
 * @param tm Pointer to the TileManager
 * @return Number of tiles marked as dirty
 */
uint8_t get_dirty_tile_count(TileManager *tm);

/**
 * Reset all tiles to a clean state.
 * 
 * @param tm Pointer to the TileManager
 */
void reset_all_tiles(TileManager *tm);

/**
 * Allocate a buffer for a tile's context.
 * 
 * @param tm Pointer to the TileManager
 * @param tile_id ID of the tile
 * @param buffer_size Size of buffer to allocate
 * @return Pointer to allocated buffer or NULL on failure
 */
pixel_t* allocate_tile_buffer(TileManager *tm, uint8_t tile_id, uint32_t buffer_size);

#endif // _TILE_MANAGER_H_
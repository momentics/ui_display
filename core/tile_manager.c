/**
 * Tile Management System Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides efficient tile management for the embedded display system.
 * It implements tile-based rendering with dirty region tracking, caching mechanisms,
 * and optimized tile layout algorithms to maximize performance on resource-constrained
 * microcontrollers. The system enables efficient rendering by updating only changed
 * tiles rather than the entire display.
 */

#include <stdlib.h>
#include <string.h>
#include "tile_manager.h"
#include "render_context.h"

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
                       uint8_t tile_width, uint8_t tile_height) {
    if (tm == NULL || display_width == 0 || display_height == 0 || 
        tile_width == 0 || tile_height == 0) {
        return false;
    }
    
    // Initialize the tile manager structure
    memset(tm, 0, sizeof(TileManager));
    
    // Store display and tile dimensions
    tm->display_width = display_width;
    tm->display_height = display_height;
    tm->tile_width = tile_width;
    tm->tile_height = tile_height;
    
    // Calculate the number of tiles needed (round up)
    tm->total_tiles = (uint8_t)(((display_width + tile_width - 1) / tile_width) * 
                                ((display_height + tile_height - 1) / tile_height));
    
    // Ensure we don't exceed maximum tiles
    if (tm->total_tiles > MAX_TILES) {
        tm->total_tiles = MAX_TILES;
    }
    
    // Initialize each tile
    for (uint8_t i = 0; i < tm->total_tiles; i++) {
        tm->tiles[i].id = i;
        tm->tiles[i].x = (i % ((display_width + tile_width - 1) / tile_width)) * tile_width;
        tm->tiles[i].y = (i / ((display_width + tile_width - 1) / tile_width)) * tile_height;
        tm->tiles[i].flags = TILE_FLAG_DIRTY;  // Start with all tiles dirty
        tm->tiles[i].last_updated = 0;
        tm->tiles[i].render_count = 0;
        tm->tiles[i].context = NULL;
    }
    
    return true;
}

/**
 * Get the tile at specific coordinates.
 * 
 * @param tm Pointer to the TileManager
 * @param x X coordinate in display space
 * @param y Y coordinate in display space
 * @return Tile ID or -1 if invalid coordinates
 */
int8_t get_tile_at(TileManager *tm, uint16_t x, uint16_t y) {
    if (tm == NULL || x >= tm->display_width || y >= tm->display_height) {
        return -1;
    }
    
    // Calculate which tile contains the given coordinates
    uint8_t col = x / tm->tile_width;
    uint8_t row = y / tm->tile_height;
    uint16_t tiles_per_row = (tm->display_width + tm->tile_width - 1) / tm->tile_width;
    
    uint8_t tile_id = (uint8_t)(row * tiles_per_row + col);
    
    // Verify the tile ID is valid
    if (tile_id >= tm->total_tiles) {
        return -1;
    }
    
    return tile_id;
}

/**
 * Mark a tile as dirty (needing update).
 * 
 * @param tm Pointer to the TileManager
 * @param tile_id ID of the tile to mark as dirty
 * @return true on success, false on failure
 */
bool mark_tile_dirty_by_id(TileManager *tm, uint8_t tile_id) {
    if (tm == NULL || tile_id >= tm->total_tiles) {
        return false;
    }
    
    // Set the dirty flag if not already set, and increment dirty count
    if (!(tm->tiles[tile_id].flags & TILE_FLAG_DIRTY)) {
        tm->tiles[tile_id].flags |= TILE_FLAG_DIRTY;
        tm->dirty_count++;
    }
    
    // Update timestamp
    static uint32_t fake_timestamp = 0;
    tm->tiles[tile_id].last_updated = ++fake_timestamp;
    
    return true;
}

/**
 * Mark a tile as dirty using display coordinates.
 * 
 * @param tm Pointer to the TileManager
 * @param x X coordinate in display space
 * @param y Y coordinate in display space
 * @return true on success, false on failure
 */
bool mark_tile_dirty_by_coords(TileManager *tm, uint16_t x, uint16_t y) {
    int8_t tile_id = get_tile_at(tm, x, y);
    if (tile_id < 0) {
        return false;
    }
    
    return mark_tile_dirty_by_id(tm, (uint8_t)tile_id);
}

/**
 * Get the next dirty tile for rendering.
 * 
 * @param tm Pointer to the TileManager
 * @param[out] tile_id Output parameter for tile ID
 * @return true if a dirty tile was found, false if none remain
 */
bool get_next_dirty_tile(TileManager *tm, uint8_t *tile_id) {
    if (tm == NULL || tile_id == NULL) {
        return false;
    }
    
    // Find the next dirty tile
    for (uint8_t i = 0; i < tm->total_tiles; i++) {
        if (tm->tiles[i].flags & TILE_FLAG_DIRTY) {
            *tile_id = i;
            return true;
        }
    }
    
    return false;  // No dirty tiles found
}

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
                           uint16_t viewport_width, uint16_t viewport_height) {
    if (tm == NULL) {
        return;
    }
    
    // Calculate viewport boundaries
    uint16_t vp_right = viewport_x + viewport_width;
    uint16_t vp_bottom = viewport_y + viewport_height;
    
    // Process each tile to determine visibility
    for (uint8_t i = 0; i < tm->total_tiles; i++) {
        TileInfo *tile = &tm->tiles[i];
        
        // Calculate tile boundaries
        uint16_t tile_right = tile->x + tm->tile_width;
        uint16_t tile_bottom = tile->y + tm->tile_height;
        
        // Check for overlap between viewport and tile
        bool visible = !(tile->x >= vp_right || tile_right <= viewport_x ||
                         tile->y >= vp_bottom || tile_bottom <= viewport_y);
        
        if (visible) {
            tile->flags |= TILE_FLAG_VISIBLE;
        } else {
            tile->flags &= ~TILE_FLAG_VISIBLE;
        }
    }
}

/**
 * Get render context for a specific tile.
 * 
 * @param tm Pointer to the TileManager
 * @param tile_id ID of the tile
 * @return Pointer to RenderContext or NULL if invalid
 */
RenderContext* get_tile_context(TileManager *tm, uint8_t tile_id) {
    if (tm == NULL || tile_id >= tm->total_tiles) {
        return NULL;
    }
    
    return tm->tiles[tile_id].context;
}

/**
 * Get the number of dirty tiles currently in the system.
 * 
 * @param tm Pointer to the TileManager
 * @return Number of tiles marked as dirty
 */
uint8_t get_dirty_tile_count(TileManager *tm) {
    if (tm == NULL) {
        return 0;
    }
    
    // Recalculate dirty count to ensure accuracy
    uint8_t count = 0;
    for (uint8_t i = 0; i < tm->total_tiles; i++) {
        if (tm->tiles[i].flags & TILE_FLAG_DIRTY) {
            count++;
        }
    }
    
    return count;
}

/**
 * Reset all tiles to a clean state.
 * 
 * @param tm Pointer to the TileManager
 */
void reset_all_tiles(TileManager *tm) {
    if (tm == NULL) {
        return;
    }
    
    for (uint8_t i = 0; i < tm->total_tiles; i++) {
        tm->tiles[i].flags &= ~TILE_FLAG_DIRTY;  // Clear dirty flag
        tm->tiles[i].flags &= ~TILE_FLAG_VISIBLE;  // Reset visibility
    }
    
    tm->dirty_count = 0;
}

/**
 * Allocate a buffer for a tile's context.
 * 
 * @param tm Pointer to the TileManager
 * @param tile_id ID of the tile
 * @param buffer_size Size of buffer to allocate
 * @return Pointer to allocated buffer or NULL on failure
 */
pixel_t* allocate_tile_buffer(TileManager *tm, uint8_t tile_id, uint32_t buffer_size) {
    if (tm == NULL || tile_id >= tm->total_tiles) {
        return NULL;
    }
    
    // Allocate memory for the pixel buffer
    pixel_t *buffer = (pixel_t*)malloc(buffer_size * sizeof(pixel_t));
    if (buffer == NULL) {
        return NULL;
    }
    
    // Create or update the render context for this tile
    if (tm->tiles[tile_id].context != NULL) {
        // If context already exists, just update the buffer
        tm->tiles[tile_id].context->buffer = buffer;
    } else {
        // Create a new context
        uint16_t width = tm->tile_width;
        uint16_t height = tm->tile_height;
        
        // Adjust for tiles at the edge that might be smaller
        if ((tm->tiles[tile_id].x + tm->tile_width) > tm->display_width) {
            width = tm->display_width - tm->tiles[tile_id].x;
        }
        if ((tm->tiles[tile_id].y + tm->tile_height) > tm->display_height) {
            height = tm->display_height - tm->tiles[tile_id].y;
        }
        
        tm->tiles[tile_id].context = create_render_context(buffer, width, height,
                                                          tm->tiles[tile_id].x, tm->tiles[tile_id].y);
        if (tm->tiles[tile_id].context == NULL) {
            free(buffer);  // Clean up on failure
            return NULL;
        }
        
        // Set the tile ID in the context
        set_tile_id(tm->tiles[tile_id].context, tile_id);
    }
    
    return buffer;
}

/**
 * Cleanup tile manager and free associated resources.
 * 
 * @param tm Pointer to the TileManager to cleanup
 */
void tile_manager_cleanup(TileManager *tm) {
    if (tm == NULL) {
        return;
    }
    
    // Free all tile buffers and contexts
    for (uint8_t i = 0; i < tm->total_tiles; i++) {
        if (tm->tiles[i].context != NULL) {
            if (tm->tiles[i].context->buffer != NULL) {
                free(tm->tiles[i].context->buffer);
                tm->tiles[i].context->buffer = NULL;
            }
            destroy_render_context(tm->tiles[i].context);
            tm->tiles[i].context = NULL;
        }
    }
}
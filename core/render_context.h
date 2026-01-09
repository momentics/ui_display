/**
 * Render Context Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module defines the core rendering context used throughout the graphics 
 * pipeline. The RenderContext encapsulates all state required for rendering
 * operations including canvas dimensions, coordinate systems, drawing colors,
 * and buffer management. It serves as the central hub for all rendering operations
 * while maintaining minimal memory footprint for embedded systems.
 * 
 * The context uses relative coordinates for efficient clipping and rendering
 * within specific regions of the display, which is crucial for performance
 * in tiled rendering systems like those used in embedded devices.
 */

#ifndef _RENDER_CONTEXT_H_
#define _RENDER_CONTEXT_H_

#include <stdint.h>
#include <stdbool.h>
#include "../nanovna_types.h"  // Assuming this contains pixel_t and other basic types

// Define the structure for the rendering context
typedef struct {
    pixel_t *buffer;        // Pointer to pixel buffer for the current cell/region
    uint16_t width;         // Width of the rendering area in pixels
    uint16_t height;        // Height of the rendering area in pixels
    uint16_t x0;           // Absolute X offset in the overall display
    uint16_t y0;           // Absolute Y offset in the overall display
    pixel_t foreground;     // Current foreground drawing color
    pixel_t background;     // Current background color
    bool clipping_enabled;  // Flag to enable/disable clipping
    // Enhanced coordinate system for efficiency
    int16_t clip_x_min;     // Minimum X for clipping (relative to context)
    int16_t clip_y_min;     // Minimum Y for clipping (relative to context) 
    int16_t clip_x_max;     // Maximum X for clipping (relative to context)
    int16_t clip_y_max;     // Maximum Y for clipping (relative to context)
    // Tile management
    uint8_t tile_id;       // ID of the tile this context represents
    bool tile_dirty;       // Flag indicating if this tile has been modified
    uint32_t timestamp;    // Timestamp of last modification for cache management
} RenderContext;

// Context initialization and management functions
RenderContext *create_render_context(pixel_t *buffer, uint16_t width, uint16_t height, 
                                   uint16_t x0, uint16_t y0);
void destroy_render_context(RenderContext *ctx);
void reset_render_context(RenderContext *ctx);
void set_render_colors(RenderContext *ctx, pixel_t fg, pixel_t bg);

// Enhanced coordinate system and tile management functions
void set_clipping_bounds(RenderContext *ctx, int16_t x_min, int16_t y_min, int16_t x_max, int16_t y_max);
void mark_tile_dirty(RenderContext *ctx);
void set_tile_id(RenderContext *ctx, uint8_t tile_id);
bool is_within_clipping_bounds(const RenderContext *ctx, int16_t x, int16_t y);

// Coordinate conversion utilities
static inline int16_t ctx_to_absolute_x(const RenderContext *ctx, uint16_t x) {
    return (int16_t)(ctx->x0 + x);
}

static inline int16_t ctx_to_absolute_y(const RenderContext *ctx, uint16_t y) {
    return (int16_t)(ctx->y0 + y);
}

static inline bool is_within_context_bounds(const RenderContext *ctx, int16_t x, int16_t y) {
    return (x >= 0 && x < (int16_t)ctx->width && 
            y >= 0 && y < (int16_t)ctx->height);
}

// More efficient bounds checking using enhanced clipping system
static inline bool is_pixel_visible(const RenderContext *ctx, int16_t x, int16_t y) {
    if (!ctx->clipping_enabled) {
        return (x >= 0 && x < (int16_t)ctx->width && 
                y >= 0 && y < (int16_t)ctx->height);
    }
    return is_within_clipping_bounds(ctx, x, y);
}

#endif // _RENDER_CONTEXT_H_
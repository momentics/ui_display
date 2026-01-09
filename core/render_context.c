/**
 * Render Context Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This implementation provides the core rendering context functionality for the 
 * graphics pipeline. The implementation focuses on performance and minimal
 * memory usage, which is essential for microcontroller environments with
 * limited RAM and flash storage. The context supports clipping and coordinate
 * transformations to efficiently render to specific regions of the display.
 * 
 * The module implements safe pixel access with bounds checking and provides
 * optimized implementations for common rendering operations. The design allows
 * for pluggable render backends for different display controllers and hardware
 * configurations.
 */

#include <stdlib.h>
#include <stdbool.h>
#include "render_context.h"

/**
 * Creates a new rendering context with the specified parameters.
 * 
 * @param buffer Pointer to pixel buffer to render into
 * @param width Width of the rendering region in pixels
 * @param height Height of the rendering region in pixels
 * @param x0 X offset in absolute display coordinates
 * @param y0 Y offset in absolute display coordinates
 * @return Pointer to newly created RenderContext or NULL on failure
 */
RenderContext *create_render_context(pixel_t *buffer, uint16_t width, uint16_t height, 
                                   uint16_t x0, uint16_t y0) {
    // Validate input parameters
    if (buffer == NULL || width == 0 || height == 0) {
        return NULL;
    }
    
    // Allocate and initialize the render context
    RenderContext *ctx = (RenderContext *)malloc(sizeof(RenderContext));
    if (ctx == NULL) {
        return NULL;
    }
    
    // Initialize all fields of the context
    ctx->buffer = buffer;
    ctx->width = width;
    ctx->height = height;
    ctx->x0 = x0;
    ctx->y0 = y0;
    ctx->foreground = 0xFFFF;  // Default to white
    ctx->background = 0x0000;  // Default to black
    ctx->clipping_enabled = true;
    
    // Initialize enhanced coordinate system
    ctx->clip_x_min = 0;
    ctx->clip_y_min = 0;
    ctx->clip_x_max = (int16_t)(width - 1);
    ctx->clip_y_max = (int16_t)(height - 1);
    
    // Initialize tile management
    ctx->tile_id = 0;
    ctx->tile_dirty = true;  // New contexts are considered dirty initially
    ctx->timestamp = 0;      // Will be updated with system timestamp
    
    return ctx;
}

/**
 * Frees the memory associated with a render context.
 * 
 * @param ctx Pointer to the RenderContext to destroy
 */
void destroy_render_context(RenderContext *ctx) {
    if (ctx != NULL) {
        free(ctx);
    }
}

/**
 * Resets the render context to its default state.
 * 
 * @param ctx Pointer to the RenderContext to reset
 */
void reset_render_context(RenderContext *ctx) {
    if (ctx != NULL) {
        ctx->foreground = 0xFFFF;  // White
        ctx->background = 0x0000;  // Black
        ctx->clipping_enabled = true;
        
        // Reset enhanced coordinate system
        ctx->clip_x_min = 0;
        ctx->clip_y_min = 0;
        ctx->clip_x_max = (int16_t)(ctx->width - 1);
        ctx->clip_y_max = (int16_t)(ctx->height - 1);
        
        // Reset tile management
        ctx->tile_dirty = true;  // Reset contexts are considered dirty
        ctx->timestamp = 0;      // Will be updated with system timestamp
    }
}

/**
 * Sets the foreground and background colors for the render context.
 * 
 * @param ctx Pointer to the RenderContext
 * @param fg New foreground color
 * @param bg New background color
 */
void set_render_colors(RenderContext *ctx, pixel_t fg, pixel_t bg) {
    if (ctx != NULL) {
        ctx->foreground = fg;
        ctx->background = bg;
    }
}

/**
 * Sets the clipping boundaries for the render context.
 * These boundaries are relative to the context's origin.
 * 
 * @param ctx Pointer to the RenderContext
 * @param x_min Minimum X coordinate for clipping
 * @param y_min Minimum Y coordinate for clipping
 * @param x_max Maximum X coordinate for clipping
 * @param y_max Maximum Y coordinate for clipping
 */
void set_clipping_bounds(RenderContext *ctx, int16_t x_min, int16_t y_min, int16_t x_max, int16_t y_max) {
    if (ctx != NULL) {
        // Ensure bounds are within context dimensions
        ctx->clip_x_min = (x_min < 0) ? 0 : (x_min >= ctx->width) ? (int16_t)(ctx->width - 1) : x_min;
        ctx->clip_y_min = (y_min < 0) ? 0 : (y_min >= ctx->height) ? (int16_t)(ctx->height - 1) : y_min;
        ctx->clip_x_max = (x_max < 0) ? 0 : (x_max >= ctx->width) ? (int16_t)(ctx->width - 1) : x_max;
        ctx->clip_y_max = (y_max < 0) ? 0 : (y_max >= ctx->height) ? (int16_t)(ctx->height - 1) : y_max;
        
        // Ensure min <= max
        if (ctx->clip_x_min > ctx->clip_x_max) {
            int16_t temp = ctx->clip_x_min;
            ctx->clip_x_min = ctx->clip_x_max;
            ctx->clip_x_max = temp;
        }
        if (ctx->clip_y_min > ctx->clip_y_max) {
            int16_t temp = ctx->clip_y_min;
            ctx->clip_y_min = ctx->clip_y_max;
            ctx->clip_y_max = temp;
        }
    }
}

/**
 * Updates the tile dirty flag and timestamp when content changes.
 * 
 * @param ctx Pointer to the RenderContext
 */
void mark_tile_dirty(RenderContext *ctx) {
    if (ctx != NULL) {
        ctx->tile_dirty = true;
        // In a real system, this would use the actual system timestamp
        // For now, we'll just increment a counter or use a placeholder
        static uint32_t fake_timestamp = 0;
        ctx->timestamp = ++fake_timestamp;
    }
}

/**
 * Sets the tile ID for this render context.
 * 
 * @param ctx Pointer to the RenderContext
 * @param tile_id Unique identifier for this tile
 */
void set_tile_id(RenderContext *ctx, uint8_t tile_id) {
    if (ctx != NULL) {
        ctx->tile_id = tile_id;
    }
}

/**
 * Checks if coordinates are within the clipping bounds.
 * 
 * @param ctx Pointer to the RenderContext
 * @param x X coordinate to check
 * @param y Y coordinate to check
 * @return true if coordinates are within clipping bounds, false otherwise
 */
bool is_within_clipping_bounds(const RenderContext *ctx, int16_t x, int16_t y) {
    if (ctx == NULL) {
        return false;
    }
    
    return (x >= ctx->clip_x_min && x <= ctx->clip_x_max &&
            y >= ctx->clip_y_min && y <= ctx->clip_y_max);
}
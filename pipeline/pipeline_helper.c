/**
 * Pipeline Helper Functions Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides helper functions for the rendering pipeline that are referenced 
 * in the render_pipeline.c file but not defined elsewhere. These functions implement
 * the actual drawing operations for different rendering stages.
 * 
 * Key functionality includes:
 * - Grid rendering functions for rectangular and round (Smith/Polar) grids
 * - Trace and marker configuration management
 * - Overlay rendering for UI elements
 * - Context setup and management utilities
 */

#include <stdint.h>
#include <stdbool.h>
#include "../primitives/primitive_ops.h"
#include "../layers/grid_layer.h"
#include "../layers/trace_layer.h"
#include "../layers/marker_layer.h"
#include "../core/render_context.h"
#include "render_pipeline.h"

// Define necessary constants and masks
#define LCD_BG_COLOR 0
#define LCD_GRID_COLOR 1
#define RECTANGULAR_GRID_MASK 0x01
#define ROUND_GRID_MASK 0x02
#define GRID_MASK 0x04

// Mock configurations to represent actual trace and marker data
extern TraceConfig trace_configs[4];  // External reference to trace configurations
extern uint8_t active_trace_count;    // Number of active traces
extern MarkerConfig marker_configs[16];  // External reference to marker configurations
extern uint8_t active_marker_count;      // Number of active markers

/**
 * Clear a render context with the specified color/palette index.
 * This function is used in the setup stage of the rendering pipeline.
 * 
 * @param ctx Render context to clear
 * @param color_palette_index Index in color palette to use for clearing
 */
void cell_clear(RenderContext *ctx, uint8_t color_palette_index) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    // Use a default color based on palette index
    pixel_t clear_color = 0x0000; // Default to black
    
    // For demonstration, let's use a specific color based on palette index
    switch(color_palette_index) {
        case 0: // Background color
            clear_color = 0x0000; // Black background
            break;
        case 1: // Grid color
            clear_color = 0xFFFF; // White grid lines
            break;
        default:
            clear_color = 0x0000; // Default to black
            break;
    }
    
    // Fill the entire context with the clear color
    for (uint16_t y = 0; y < ctx->height; y++) {
        for (uint16_t x = 0; x < ctx->width; x++) {
            uint32_t pos = (uint32_t)y * ctx->width + x;
            ctx->buffer[pos] = clear_color;
        }
    }
}

/**
 * Gather trace mask to determine which types of grid to render.
 * This function analyzes active traces to determine if rectangular or round
 * (Smith chart/polar) grids should be drawn.
 * 
 * @param[out] smith_impedance Pointer to boolean indicating if Smith impedance grid needed
 * @return Bit mask indicating which grid types are needed
 */
uint32_t gather_trace_mask(bool *smith_impedance) {
    if (smith_impedance == NULL) {
        return 0;
    }
    
    uint32_t mask = 0;
    *smith_impedance = false;
    
    // For demonstration purposes, we'll set some basic logic
    // In a real implementation, this would check the actual trace configurations
    for (int i = 0; i < active_trace_count && i < 4; i++) {
        switch (trace_configs[i].type) {
            case TRC_SMITH:
                mask |= ROUND_GRID_MASK;
                *smith_impedance = true;
                break;
            case TRC_POLAR:
                mask |= ROUND_GRID_MASK;
                break;
            case TRC_LOGMAG:
            case TRC_PHASE:
            case TRC_LINEAR:
            case TRC_SWR:
            case TRC_REAL:
            case TRC_IMAG:
            case TRC_DELAY:
            default:
                mask |= RECTANGULAR_GRID_MASK;
                break;
        }
        
        // If we have any round grid type, we also need regular grid
        if (mask & ROUND_GRID_MASK) {
            mask |= GRID_MASK;
        }
    }
    
    return mask;
}

/**
 * Render rectangular grid layer based on current context.
 * This function draws rectangular coordinate grid lines for linear/log magnitude displays.
 * 
 * @param ctx Render context to draw to
 * @param grid_color Color to use for grid lines
 */
void render_rectangular_grid_layer(RenderContext *ctx, pixel_t grid_color) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = grid_color;
    
    // Draw major grid lines every 50 pixels for demonstration
    for (uint16_t x = 0; x < ctx->width; x += 50) {
        draw_line(ctx, (int16_t)x, 0, (int16_t)x, (int16_t)(ctx->height - 1), grid_color);
    }
    
    for (uint16_t y = 0; y < ctx->height; y += 50) {
        draw_line(ctx, 0, (int16_t)y, (int16_t)(ctx->width - 1), (int16_t)y, grid_color);
    }
    
    // Draw minor grid lines every 10 pixels (between major lines)
    for (uint16_t x = 0; x < ctx->width; x += 10) {
        if (x % 50 != 0) { // Skip if it's also a major line
            draw_line(ctx, (int16_t)x, 0, (int16_t)x, (int16_t)(ctx->height - 1), grid_color);
        }
    }
    
    for (uint16_t y = 0; y < ctx->height; y += 10) {
        if (y % 50 != 0) { // Skip if it's also a major line
            draw_line(ctx, 0, (int16_t)y, (int16_t)(ctx->width - 1), (int16_t)y, grid_color);
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Render round grid layer (Smith chart or polar) based on current context.
 * This function draws round coordinate grid lines for Smith chart and polar displays.
 * 
 * @param ctx Render context to draw to
 * @param grid_color Color to use for grid lines
 * @param mask Bit mask indicating specific grid requirements
 * @param smith_impedance Whether to draw impedance Smith chart (true) or admittance (false)
 */
void render_round_grid_layer(RenderContext *ctx, pixel_t grid_color, uint32_t mask, bool smith_impedance) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = grid_color;
    
    // Calculate center and radius for circular grids
    uint16_t center_x = ctx->width / 2;
    uint16_t center_y = ctx->height / 2;
    uint16_t radius = (ctx->width < ctx->height) ? ctx->width / 4 : ctx->height / 4;
    
    // Draw concentric circles for radial grids
    for (uint16_t r = radius / 4; r <= radius; r += radius / 4) {
        // Draw a circle using line segments (approximation)
        for (int angle = 0; angle < 360; angle += 10) {  // 10 degree increments for efficiency
            float rad1 = angle * M_PI / 180.0f;
            float rad2 = (angle + 10) * M_PI / 180.0f;
            
            int x1 = center_x + (int)(cosf(rad1) * r);
            int y1 = center_y + (int)(sinf(rad1) * r);
            int x2 = center_x + (int)(cosf(rad2) * r);
            int y2 = center_y + (int)(sinf(rad2) * r);
            
            // Only draw if within bounds
            if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
                x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
                draw_line(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, grid_color);
            }
        }
    }
    
    // Draw radial lines for angular grids
    for (int angle = 0; angle < 360; angle += 30) {  // 30-degree increments
        float rad = angle * M_PI / 180.0f;
        int end_x = center_x + (int)(cosf(rad) * radius);
        int end_y = center_y + (int)(sinf(rad) * radius);
        
        // Draw line from center to edge
        draw_line(ctx, (int16_t)center_x, (int16_t)center_y, (int16_t)end_x, (int16_t)end_y, grid_color);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Render UI overlays such as marker info, frequencies, and other text elements.
 * In a tile-based system, this may only render certain elements depending on the context.
 * 
 * @param ctx Render context to draw to
 */
void render_overlays(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    // For now, this is a placeholder implementation
    // In a real system, this would render text overlays, marker info, etc.
    // For example, it might render frequency info, marker values, or other UI elements
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = 0xFFFF; // Use white for text
    
    // Example: Draw a small indicator box in the corner
    // This would typically contain actual UI information
    if (ctx->width > 20 && ctx->height > 10) {
        fill_rect(ctx, 2, 2, 16, 8, 0x0F00); // Small red box as example
    }
    
    ctx->foreground = original_fg;
}
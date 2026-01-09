/**
 * Main UI Display System Interface
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This header provides the unified interface for the complete modern display rendering system.
 * The system implements a modular, efficient rendering architecture for embedded devices like
 * the NanoVNA. The design separates concerns into distinct layers:
 * - Core rendering contexts and primitives
 * - Rendering pipeline with configurable stages
 * - Backend abstractions for different display controllers
 * - Specialized layer renderers for different UI elements
 * - Utilities for common rendering tasks
 * - Compatibility layer for legacy integration
 * 
 * The architecture is designed to work with the tile-based rendering approach used 
 * in NanoVNA, where the display is divided into small areas that can be updated 
 * individually to minimize memory usage and maximize responsiveness.
 */

#ifndef _UI_DISPLAY_H_
#define _UI_DISPLAY_H_

#include <stdint.h>
#include <stdbool.h>

// Basic pixel type - matches the underlying LCD pixel format
typedef uint16_t pixel_t;

// Common rendering context structure
typedef struct {
    pixel_t *buffer;        // Pointer to pixel buffer for the current cell/region
    uint16_t width;         // Width of the rendering area in pixels
    uint16_t height;        // Height of the rendering area in pixels
    uint16_t offset_x;      // Absolute X offset in the overall display
    uint16_t offset_y;      // Absolute Y offset in the overall display
    pixel_t foreground;     // Current foreground drawing color
    pixel_t background;     // Current background color
} RenderContext;

// Render operation function pointers
typedef struct {
    void (*draw_pixel)(RenderContext *ctx, uint16_t x, uint16_t y);
    void (*draw_line)(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1);
    void (*fill_rect)(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
    void (*blit_bitmap)(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h, 
                        const uint8_t *bitmap);
} RenderOps;

// Include sub-components
#include "core/render_context.h"
#include "primitives/primitive_ops.h"
#include "layers/trace_layer.h"
#include "layers/grid_layer.h"
#include "layers/marker_layer.h"
#include "layers/overlay_layer.h"
#include "pipeline/render_pipeline.h"
#include "backend/generic_backend.h"
#include "utils/utils.h"
#include "utils/perf_counters.h"
#include "utils/resource_monitor.h"
#include "utils/debug_visualization.h"
#include "compat/compat_layer.h"

// Redraw request flags
#define REDRAW_ALL 0x01
#define REDRAW_DIRTY_REGIONS 0x02
#define REDRAW_GRID_ONLY 0x04
#define REDRAW_TRACE_ONLY 0x08
#define REDRAW_MARKER_ONLY 0x10

/**
 * Initialize the UI display system.
 * Sets up all components of the rendering pipeline and prepares for drawing operations.
 */
void ui_display_init(void);

/**
 * Redraw the display content.
 * Performs a complete redraw of all UI elements.
 */
void ui_display_redraw(void);

/**
 * Set the display area size.
 * Configures the rendering system for a display of the specified dimensions.
 * 
 * @param w Display width in pixels
 * @param h Display height in pixels
 */
void ui_display_set_area_size(uint16_t w, uint16_t h);

/**
 * Request a display refresh with specified flags.
 * Allows control over what parts of the display are refreshed.
 * 
 * @param flags Flags specifying which parts to refresh
 */
void ui_display_request_redraw(uint16_t flags);

/**
 * Get the current display dimensions.
 * 
 * @param[out] w Output parameter for display width
 * @param[out] h Output parameter for display height
 */
void ui_display_get_dimensions(uint16_t *w, uint16_t *h);

/**
 * Enable or disable specific rendering layers.
 * 
 * @param layer_type Type of layer to enable/disable
 * @param enable true to enable, false to disable
 */
void ui_display_enable_layer(uint8_t layer_type, bool enable);

/**
 * Check if the display system is initialized and ready to use.
 * 
 * @return true if initialized, false otherwise
 */
bool ui_display_is_initialized(void);

#endif // _UI_DISPLAY_H_
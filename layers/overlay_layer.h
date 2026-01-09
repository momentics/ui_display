/**
 * Overlay Layer Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module handles rendering of UI overlays and annotations in the NanoVNA display system.
 * It provides optimized functions for displaying UI elements such as buttons, menus, text labels,
 * frequency displays, and other overlay graphics. The implementation efficiently handles
 * rendering of multiple overlay elements simultaneously with support for different visual styles
 * and transparency effects.
 * 
 * The module implements algorithms optimized for the tile-based rendering system used
 * in the display, minimizing computation by only processing overlay elements that
 * intersect with the current tile. This approach significantly reduces CPU load
 * during frequent updates of small screen regions.
 */

#ifndef _OVERLAY_LAYER_H_
#define _OVERLAY_LAYER_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Overlay element types supported by the system
typedef enum {
    OVERLAY_TEXT = 0,        // Text label or information display
    OVERLAY_BUTTON,          // Interactive button element
    OVERLAY_MENU,            // Menu or submenu display
    OVERLAY_STATUS_BAR,      // Status information bar
    OVERLAY_CURSOR,          // Cursor or selection indicator
    OVERLAY_FOCUS_BOX,       // Focus highlighting box
    OVERLAY_CUSTOM           // Custom overlay type
} OverlayType;

// Structure to hold overlay rendering configuration
typedef struct {
    bool enabled;              // Whether this overlay is enabled
    OverlayType type;          // Type of overlay to render
    uint16_t x_position;       // X coordinate in display pixels
    uint16_t y_position;       // Y coordinate in display pixels
    uint16_t width;            // Width of the overlay in pixels
    uint16_t height;           // Height of the overlay in pixels
    pixel_t bg_color;          // Background color for the overlay
    pixel_t fg_color;          // Foreground/text color for the overlay
    bool transparent_bg;       // Whether to use transparent background
    uint8_t opacity;           // Opacity level (0=transparent, 255=opaque)
    const char *text;          // Text content for TEXT type overlays
    uint8_t font_size;         // Font size multiplier (1-4 typical)
    bool centered;             // Whether to center the overlay horizontally/vertically
} OverlayConfig;

// Maximum number of simultaneous overlays that can be rendered
#define OVERLAYS_MAX 16

// Maximum number of stored overlays that can be displayed
#define STORED_OVERLAYS 32

/**
 * Renders all enabled overlays to the provided render context.
 * Only renders the portions of overlays that intersect with the context area,
 * optimizing performance by avoiding processing of off-screen data.
 * 
 * @param ctx Render context to draw to
 * @param overlays Array of overlay configurations
 * @param overlay_count Number of overlays in the array
 */
void render_overlays_layer(RenderContext *ctx, const OverlayConfig *overlays, uint8_t overlay_count);

/**
 * Renders a single overlay to the provided context.
 * Optimized to only process overlay elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the overlay to render
 */
void render_single_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Calculates whether an overlay is visible within the current context.
 * This optimization reduces computation by only processing overlays that might
 * be visible in the current tile.
 * 
 * @param ctx Render context representing the tile area
 * @param overlay_config Configuration for the overlay
 * @return true if the overlay could be visible in this context, false otherwise
 */
bool is_overlay_visible_in_context(const RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Renders a text overlay to the context.
 * Draws text with specified formatting and styling options.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the text overlay
 */
void render_text_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Renders a button overlay to the context.
 * Draws button with appropriate styling and interactive appearance.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the button overlay
 */
void render_button_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Renders a menu overlay to the context.
 * Draws menu with appropriate styling for menu items and selection indicators.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the menu overlay
 */
void render_menu_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Renders a status bar overlay to the context.
 * Draws status information bar with common status indicators.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the status bar overlay
 */
void render_status_bar_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Renders a cursor or selection indicator overlay.
 * Draws interactive cursor or selection highlighting.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the cursor overlay
 */
void render_cursor_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Renders a focus box highlight to indicate focused elements.
 * Draws a highlighted border around a UI element to indicate focus.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the focus box overlay
 */
void render_focus_box_overlay(RenderContext *ctx, const OverlayConfig *overlay_config);

/**
 * Calculates the position for an overlay to avoid overlapping with other elements.
 * This optimization reduces visual clutter by intelligently positioning overlays.
 * 
 * @param ctx Render context 
 * @param overlay_config Configuration for the overlay
 * @param[out] x_pos Calculated X position for the overlay
 * @param[out] y_pos Calculated Y position for the overlay
 * @return true if position could be calculated, false otherwise
 */
bool calculate_overlay_position(const RenderContext *ctx, const OverlayConfig *overlay_config,
                              uint16_t *x_pos, uint16_t *y_pos);

/**
 * Applies transparency effect to a region of the context.
 * Used internally by overlays that support transparency effects.
 * 
 * @param ctx Render context 
 * @param x X-coordinate of region to apply transparency to
 * @param y Y-coordinate of region to apply transparency to
 * @param w Width of region to apply transparency to
 * @param h Height of region to apply transparency to
 * @param opacity Opacity level (0=transparent, 255=opaque)
 */
void apply_transparency(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t opacity);

#endif // _OVERLAY_LAYER_H_
#include "deco-theme.hpp"
#include "deco-layout-model.hpp"
#include <wayfire/core.hpp>
#include <wayfire/opengl.hpp>
#include <wayfire/toplevel-view.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <map>
#include <mutex>
#include <stdlib.h>

namespace wf
{
namespace vectorator
{
wf::option_wrapper_t<int> border_size{"vectorator/border_size"};
wf::option_wrapper_t<std::string> titlebar{"vectorator/titlebar"};
wf::option_wrapper_t<wf::color_t> fg_color{"vectorator/fg_color"};
wf::option_wrapper_t<wf::color_t> bg_color{"vectorator/bg_color"};
wf::option_wrapper_t<wf::color_t> fg_text_color{"vectorator/fg_text_color"};
wf::option_wrapper_t<wf::color_t> bg_text_color{"vectorator/bg_text_color"};
wf::option_wrapper_t<int> button_size{"vectorator/button_size"};
wf::option_wrapper_t<int> title_height{"vectorator/title_height"};
wf::option_wrapper_t<int> button_y_offset{"vectorator/button_y_offset"};
wf::option_wrapper_t<wf::color_t> button_color{"vectorator/button_color"};
wf::option_wrapper_t<wf::color_t> button_inactive_color{"vectorator/button_inactive_color"};
wf::option_wrapper_t<wf::color_t> button_hover_color{"vectorator/button_hover_color"};
wf::option_wrapper_t<wf::color_t> button_pressed_color{"vectorator/button_pressed_color"};
wf::option_wrapper_t<double> button_line_thickness{"vectorator/button_line_thickness"};

namespace
{
wf::option_wrapper_t<std::string> title_font_option{"vectorator/title_font"};

int resolve_font_height_px(const PangoFontDescription *font_desc)
{
    std::int64_t font_height = pango_font_description_get_size(font_desc);

    if (!pango_font_description_get_size_is_absolute(font_desc))
    {
        font_height = font_height * 4 / 3;
    }

    font_height /= PANGO_SCALE;
    if (font_height > std::numeric_limits<int>::max())
    {
        return std::numeric_limits<int>::max();
    }

    if (font_height < std::numeric_limits<int>::min())
    {
        return std::numeric_limits<int>::min();
    }

    return static_cast<int>(font_height);
}

geometry::geometry_input_t get_title_geometry_input(
    int font_height, int title_height_extension)
{
    return {
        .font_height = font_height,
        .requested_button_size  = button_size,
        .requested_title_height = title_height,
        .title_height_extension = title_height_extension,
        .button_y_offset = button_y_offset,
        .output_scale    = 1.0,
        .svg_proportions = geometry::full_box_svg_proportions(),
    };
}

bool same_button_prepare_config(
    const button_prepare_config_t& lhs, const button_prepare_config_t& rhs)
{
    return (lhs.logical_size == rhs.logical_size) &&
           (lhs.svg_proportions == rhs.svg_proportions) &&
           (lhs.output_scale == rhs.output_scale) &&
           (lhs.line_thickness == rhs.line_thickness) &&
           (lhs.theme_generation == rhs.theme_generation) &&
           (lhs.palette.active == rhs.palette.active) &&
           (lhs.palette.inactive == rhs.palette.inactive) &&
           (lhs.palette.hover == rhs.palette.hover) &&
           (lhs.palette.pressed == rhs.palette.pressed);
}
}

/** Create a new theme with the default parameters */
vectorator_theme_t::vectorator_theme_t(button_renderer_t& renderer, const std::uint64_t& generation) :
    button_renderer(renderer), generation(generation),
    font_description(nullptr, pango_font_description_free)
{
    // read initial colours
    update_colors();
}

vectorator_theme_t::~vectorator_theme_t()
{}

void vectorator_theme_t::update_colors(void)
{
    fg = wf::color_t(fg_color);
    bg = wf::color_t(bg_color);
    fg_text = wf::color_t(fg_text_color);
    bg_text = wf::color_t(bg_text_color);
}

std::unique_ptr<PangoFontDescription,
    decltype(& pango_font_description_free)> vectorator_theme_t::get_font_description()
{
    font_description.reset(pango_font_description_from_string(title_font.value().c_str()));
    return std::move(font_description);
}

/** @return The available height for displaying the title */
int vectorator_theme_t::get_font_height_px()
{
    auto font_desc = get_font_description();
    return resolve_font_height_px(font_desc.get());
}

int vectorator_theme_t::get_base_title_height()
{
    std::unique_ptr<PangoFontDescription, decltype(& pango_font_description_free)> font_desc(
        pango_font_description_from_string(title_font_option.value().c_str()),
        pango_font_description_free);
    return geometry::resolve_base_title_height(get_title_geometry_input(
        resolve_font_height_px(font_desc.get()), 0));
}

int vectorator_theme_t::get_title_height()
{
    const int extension = int(border_size) - get_border_size();
    const int height    = geometry::resolve_geometry(
        get_title_geometry_input(get_font_height_px(), extension)).title_height;

    const std::string titlebar_mode = titlebar;
    const bool tiled = tiled_edges != 0;
    const bool show_titlebar = (titlebar_mode == "always") ||
        ((titlebar_mode == "windowed") && !tiled) ||
        ((titlebar_mode == "maximized") && tiled);
    return show_titlebar ? height : 0;
}

geometry::logical_bounds_t vectorator_theme_t::get_button_bounds()
{
    const int extension = int(border_size) - get_border_size();
    return geometry::resolve_geometry(
        get_title_geometry_input(get_font_height_px(), extension)).button_bounds;
}

geometry::svg_proportions_t vectorator_theme_t::get_svg_proportions() const
{
    return geometry::resolve_svg_proportions(geometry::full_box_svg_proportions());
}

std::uint64_t vectorator_theme_t::get_generation() const
{
    return generation;
}

namespace
{
geometry::rgba_t to_rgba(const wf::color_t& colour)
{
    return {colour.r, colour.g, colour.b, colour.a};
}
}

button_prepare_config_t vectorator_theme_t::get_button_prepare_config(
    geometry::logical_size_t logical_size, double output_scale) const
{
    return {
        .logical_size     = logical_size,
        .svg_proportions  = get_svg_proportions(),
        .output_scale     = output_scale,
        .line_thickness   = button_line_thickness,
        .theme_generation = generation,
        .palette    = {
            .active = to_rgba(wf::color_t(button_color)),
            .inactive = to_rgba(wf::color_t(button_inactive_color)),
            .hover    = to_rgba(wf::color_t(button_hover_color)),
            .pressed  = to_rgba(wf::color_t(button_pressed_color)),
        },
    };
}

bool vectorator_theme_t::prepare_buttons(double output_scale)
{
    const auto bounds = get_button_bounds();
    const auto config = get_button_prepare_config(
        {bounds.width, bounds.height}, output_scale);
    buttons_prepared = button_renderer.prepare(config);
    if (buttons_prepared)
    {
        prepared_button_config = config;
    }

    return buttons_prepared;
}

const uploaded_button_texture_t*vectorator_theme_t::get_prepared_fallback(
    const geometry::button_state_t& state, const button_prepare_config_t& requested) const
{
    auto fallback_state = state;
    fallback_state.interaction = geometry::interaction_state_t::normal;
    if (auto texture = button_renderer.lookup(fallback_state, requested))
    {
        return texture;
    }

    if (!buttons_prepared)
    {
        return nullptr;
    }

    if (auto texture = button_renderer.lookup(fallback_state, prepared_button_config))
    {
        return texture;
    }

    fallback_state = {};
    return button_renderer.lookup(fallback_state, prepared_button_config);
}

const wf::owned_texture_t*vectorator_theme_t::get_button_texture(
    const geometry::button_state_t& state, geometry::logical_size_t logical_size,
    double output_scale, const std::function<void()>& damage_callback)
{
    const auto requested = get_button_prepare_config(logical_size, output_scale);
    auto texture = button_renderer.lookup(state, requested);
    const auto cache_decision = geometry::resolve_button_frame_cache_decision(texture != nullptr,
        [this, &requested, &damage_callback] (auto prepare)
    {
        auto pending = std::find_if(pending_button_prepares.begin(), pending_button_prepares.end(),
            [&requested] (const auto& item)
        {
            return same_button_prepare_config(item.config, requested);
        });
        if (pending == pending_button_prepares.end())
        {
            pending_button_prepares.push_back({requested, {}});
            pending = std::prev(pending_button_prepares.end());
        }

        pending->damage_callbacks.push_back(damage_callback);
        idle_prepare_buttons.run_once(std::move(prepare));
    }, [this]
    {
        auto pending = std::move(pending_button_prepares);
        pending_button_prepares.clear();
        for (auto& item : pending)
        {
            const bool prepared = button_renderer.prepare(item.config);
            if (prepared)
            {
                prepared_button_config = item.config;
                buttons_prepared = true;
                for (const auto& damage : item.damage_callbacks)
                {
                    damage();
                }
            }
        }
    });
    if (cache_decision == geometry::button_frame_cache_decision_t::schedule_idle_prepare)
    {
        texture = get_prepared_fallback(state, requested);
    }

    return texture ? texture->wayfire_texture() : nullptr;
}

/** @return The available border for resizing */
int vectorator_theme_t::get_border_size() const
{
    return resolve_tiling_decoration_policy(tiled_edges, wf::TILED_EDGES_ALL,
        int(border_size), bool(maximized_borders)).border_size;
}

/** @return The input area for resizing */
int vectorator_theme_t::get_input_size() const
{
    return std::max(get_border_size(), MIN_RESIZE_HANDLE_SIZE);
}

wf::color_t vectorator_theme_t::get_decor_color(bool active) const
{
    return active ? fg : bg;
}

void vectorator_theme_t::set_tiled_edges(std::uint32_t edges)
{
    tiled_edges = edges;
}

/**
 * Fill the given rectangle with the background color(s).
 *
 * @param rectangle The rectangle to redraw.
 * @param active Whether to use active or inactive colors
 */
void vectorator_theme_t::render_background(const wf::scene::render_instruction_t& data,
    wf::geometry_t rectangle, bool active, background_state_t state)
{
    const auto colour = get_decor_color(active);
    const auto result = background_renderer.prepare({
                .logical_size = {
                    static_cast<int>(rectangle.width),
                    static_cast<int>(rectangle.height),
                },
                .output_scale = data.target.scale,
                .active = active,
                .colour = {colour.r, colour.g, colour.b, colour.a},
                .corner_radius = int(rounded_corner_radius),
                .state = state,
            });
    if (result == background_prepare_result_t::invalid)
    {
        return;
    }

    if (result == background_prepare_result_t::rendered)
    {
        background_texture = wf::owned_texture_t{background_renderer.surface()};
    }

    OpenGL::render_texture(wf::gles_texture_t{background_texture.get_texture()}, data.target, rectangle,
        glm::vec4(1.0f), OpenGL::RENDER_FLAG_CACHED);

    data.pass->custom_gles_subpass(data.target, [&]
    {
        wf::gles::for_each_scissor_rect(data.target, data.damage, [&]
        {
            OpenGL::draw_cached();
        });
    });

    OpenGL::clear_cached();
}

/**
 * Render the given text on a cairo_surface_t with the given size. The caller is responsible for freeing the
 * memory afterwards.
 */
cairo_surface_t*vectorator_theme_t::render_text(std::string text,
    int width, int height, int title_width, int border, bool active, double scale)
{
    const auto format = CAIRO_FORMAT_ARGB32;
    auto surface = cairo_image_surface_create(format, width, height);

    if ((width <= 0) || (height <= 0))
    {
        return surface;
    }

    const double effective_scale = (std::isfinite(scale) && (scale > 0.0)) ? scale : 1.0;
    cairo_surface_set_device_scale(surface, effective_scale, effective_scale);
    auto cr = cairo_create(surface);

    PangoLayout *layout;
    int w, h;

    // render text
    auto font_desc = get_font_description();

    layout = pango_cairo_create_layout(cr);
    pango_layout_set_font_description(layout, font_desc.get());
    pango_layout_set_text(layout, text.c_str(), text.size());
    cairo_set_source_rgba(cr, active ? fg_text.r : bg_text.r, active ? fg_text.g : bg_text.g,
        active ? fg_text.b : bg_text.b, 1);
    pango_layout_get_pixel_size(layout, &w, &h);
    const auto placement = geometry::resolve_title_text_layout({
                .surface_width  = width,
                .surface_height = height,
                .title_width    = title_width,
                .border = border,
                .align  = int(title_text_align),
                .text_width  = w,
                .text_height = h,
                .scale = effective_scale,
            });
    const int pango_width = std::min(placement.max_text_width,
        std::numeric_limits<int>::max() / PANGO_SCALE) * PANGO_SCALE;
    pango_layout_set_width(layout, pango_width);
    pango_layout_set_ellipsize(layout, PANGO_ELLIPSIZE_END);
    cairo_rectangle(cr, placement.x, 0, placement.max_text_width, placement.logical_height);
    cairo_clip(cr);
    cairo_translate(cr, placement.x, placement.y);
    pango_cairo_show_layout(cr, layout);
    g_object_unref(layout);
    cairo_destroy(cr);

    return surface;
}
}
}

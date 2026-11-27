#include "deco-button.hpp"
#include "deco-layout-model.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>
#include <wayfire/config/option-wrapper.hpp>

namespace vectorator = wf::vectorator;
namespace geometry   = wf::vectorator::geometry;

namespace
{
int failures = 0;

void expect(bool condition, const std::string& message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

class fake_timer_t : public vectorator::layout_timer_t
{
  public:
    bool is_connected() override
    {
        if (deadline && (now >= *deadline))
        {
            deadline.reset();
        }

        return deadline.has_value();
    }

    void set_timeout(std::uint32_t timeout_ms) override
    {
        deadline     = now + timeout_ms;
        last_timeout = timeout_ms;
    }

    void advance(std::uint32_t milliseconds)
    {
        now += milliseconds;
    }

    std::uint32_t last_timeout = 0;

  private:
    std::uint32_t now = 0;
    std::optional<std::uint32_t> deadline;
};

struct button_backend_probe_t : public vectorator::button_render_backend_t
{
    std::vector<geometry::button_state_t> requested_states;
    std::vector<std::pair<vectorator::button_texture_slot_t, double>> draws;

    bool request_texture(vectorator::button_texture_slot_t,
        const geometry::button_state_t& state, geometry::logical_size_t) override
    {
        requested_states.push_back(state);
        return true;
    }

    void draw_texture(vectorator::button_texture_slot_t slot, double alpha) override
    {
        draws.emplace_back(slot, alpha);
    }
};

struct rendered_button_t
{
    geometry::button_state_t state;
    bool complete = false;
};

enum class input_source_t
{
    pointer,
    touch,
};

struct fixture_t
{
    static constexpr int width    = 300;
    static constexpr int offset_x = 13;
    static constexpr int offset_y = 17;

    struct button_entry_t
    {
        std::size_t target_id = 0;
        vectorator::button_type_t type = vectorator::BUTTON_CLOSE;
        int redraw_count = 0;
        std::unique_ptr<vectorator::button_t> button;
    };

    fake_timer_t timer;
    vectorator::layout_input_model_t model{timer};
    std::vector<vectorator::layout_target_t> targets;
    std::vector<std::unique_ptr<button_entry_t>> buttons;
    std::unique_ptr<vectorator::layout_input_adapter_t> input;
    std::vector<vectorator::decoration_layout_action_t> actions;
    int coordinate_calls = 0;

    fixture_t()
    {
        const auto layout = vectorator::parse_button_layout("minimize,maximize:close");
        geometry::button_group_input_t group;
        group.button_count  = layout.left.size();
        group.button_bounds = {0, 8, 20, 20};
        group.spacing = 4;
        group.corner_inset = 8;
        group.title_width  = width;

        const auto left = geometry::resolve_left_group_positions(group);
        group.button_count = layout.right.size();
        const auto right = geometry::resolve_right_group_positions(group);

        std::size_t id = 0;
        for (std::size_t i = 0; i < left.buttons.size(); ++i)
        {
            add_button(id++, layout.left[i], left.buttons[i]);
        }

        for (std::size_t i = 0; i < right.buttons.size(); ++i)
        {
            const auto type = layout.right[layout.right.size() - i - 1];
            add_button(id++, type, right.buttons[i]);
        }

        targets.push_back({id, vectorator::layout_target_kind_t::move,
                {80, 0, 140, 32}, vectorator::BUTTON_CLOSE, 0});
        model.set_targets(targets);
        input = std::make_unique<vectorator::layout_input_adapter_t>(
            vectorator::layout_input_adapter_dependencies_t{
                [this] (vectorator::layout_input_point_t point)
            {
                ++coordinate_calls;
                return vectorator::layout_input_point_t{
                    point.x - offset_x, point.y - offset_y};
            },
                [this] (int x, int y) { return model.motion(x, y); },
                [this] (bool pressed)
            {
                return pressed ? model.press() : model.release();
            },
                [this] (int delta) { return model.axis(delta); },
                [this] (bool clear_double_click)
            {
                return model.focus_lost(clear_double_click);
            },
                [this] (const vectorator::layout_button_update_t& update)
            {
                apply_button_update(update);
            },
                [this] (const vectorator::layout_input_response_t& response)
            {
                if (response.action != vectorator::DECORATION_ACTION_NONE)
                {
                    actions.push_back(response.action);
                }
            },
            });
        reset_observation();
    }

    std::pair<int, int> centre(vectorator::button_type_t type) const
    {
        const auto target = std::find_if(targets.begin(), targets.end(),
            [=] (const auto& candidate)
        {
            return (candidate.kind == vectorator::layout_target_kind_t::button) &&
                   (candidate.button == type);
        });
        return {target->bounds.x + target->bounds.width / 2,
            target->bounds.y + target->bounds.height / 2};
    }

    std::pair<int, int> global(std::pair<int, int> point) const
    {
        return {point.first + offset_x, point.second + offset_y};
    }

    std::pair<int, int> move_centre() const
    {
        return {150, 16};
    }

    button_entry_t& button(vectorator::button_type_t type)
    {
        const auto found = std::find_if(buttons.begin(), buttons.end(), [=] (const auto& entry)
        {
            return entry->type == type;
        });
        return **found;
    }

    rendered_button_t render(vectorator::button_type_t type, bool maximized = false)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
        button_backend_probe_t backend;
        button(type).button->render(backend, {20, 20}, true, maximized);
        if ((backend.requested_states.size() != 2) || (backend.draws.size() != 2))
        {
            return {};
        }

        const std::size_t visible = backend.draws[1].second > backend.draws[0].second ? 1 : 0;
        return {backend.requested_states[visible], true};
    }

    int redraw_count() const
    {
        int result = 0;
        for (const auto& entry : buttons)
        {
            result += entry->redraw_count;
        }

        return result;
    }

    void reset_observation()
    {
        actions.clear();
        for (auto& entry : buttons)
        {
            entry->redraw_count = 0;
        }
    }

  private:
    void add_button(std::size_t id, vectorator::button_type_t type,
        const geometry::logical_bounds_t& bounds)
    {
        targets.push_back({id, vectorator::layout_target_kind_t::button,
                {bounds.x, bounds.y, bounds.width, bounds.height}, type, 0});
        auto entry = std::make_unique<button_entry_t>();
        entry->target_id = id;
        entry->type = type;
        auto *stored = entry.get();
        entry->button = std::make_unique<vectorator::button_t>(vectorator::button_runtime_t{
                [] (const std::string&) { return wf::create_option(1); },
                [bounds] () { return bounds; },
                [stored] () { ++stored->redraw_count; },
            });
        entry->button->set_button_type(type);
        buttons.push_back(std::move(entry));
    }

    void apply_button_update(const vectorator::layout_button_update_t& update)
    {
        const auto found = std::find_if(buttons.begin(), buttons.end(), [&] (const auto& entry)
        {
            return entry->target_id == update.state.target_id;
        });
        if (found == buttons.end())
        {
            return;
        }

        if (update.hover_changed)
        {
            (*found)->button->set_hover(update.state.hovered);
        }

        if (update.pressed_changed)
        {
            (*found)->button->set_pressed(update.state.pressed);
        }
    }
};

void motion(input_source_t source, fixture_t& fixture, std::pair<int, int> point)
{
    const auto [x, y] = fixture.global(point);
    if (source == input_source_t::pointer)
    {
        fixture.input->pointer_motion({double(x), double(y)});
    } else
    {
        fixture.input->touch_motion({double(x), double(y)});
    }
}

void press(input_source_t source, fixture_t& fixture, std::pair<int, int> point)
{
    const auto [x, y] = fixture.global(point);
    if (source == input_source_t::pointer)
    {
        fixture.input->pointer_motion({double(x), double(y)});
        fixture.input->pointer_button(true);
    } else
    {
        fixture.input->touch_down({double(x), double(y)});
    }
}

void release(input_source_t source, fixture_t& fixture, std::pair<int, int> point)
{
    if (source == input_source_t::pointer)
    {
        fixture.input->pointer_button(false);
    } else
    {
        const auto [x, y] = fixture.global(point);
        fixture.input->touch_up({double(x), double(y)});
    }
}

geometry::button_kind_t expected_kind(vectorator::button_type_t button)
{
    switch (button)
    {
      case vectorator::BUTTON_CLOSE:
        return geometry::button_kind_t::close;

      case vectorator::BUTTON_TOGGLE_MAXIMIZE:
        return geometry::button_kind_t::maximize;

      case vectorator::BUTTON_MINIMIZE:
        return geometry::button_kind_t::minimize;
    }

    return geometry::button_kind_t::close;
}

void expect_transition(fixture_t& fixture, vectorator::button_type_t button, bool maximized,
    geometry::interaction_state_t interaction,
    vectorator::decoration_layout_action_t action, int redraw_count, const std::string& name)
{
    const int event_redraw_count = fixture.redraw_count();
    const auto rendered = fixture.render(button, maximized);
    expect(rendered.complete && (rendered.state.kind == expected_kind(button)) &&
        (rendered.state.maximize == (maximized ? geometry::maximize_state_t::restore :
            geometry::maximize_state_t::maximize)) &&
        (rendered.state.interaction == interaction),
        name + " selects the expected production texture output");
    expect((action == vectorator::DECORATION_ACTION_NONE) ? fixture.actions.empty() :
        (fixture.actions == std::vector<vectorator::decoration_layout_action_t>{action}),
        name + " emits the expected action");
    expect(event_redraw_count == redraw_count,
        name + " requests " + std::to_string(redraw_count) + " redraws, got " +
        std::to_string(event_redraw_count));
}

bool same_state(const std::vector<vectorator::layout_button_state_t>& lhs,
    const std::vector<vectorator::layout_button_state_t>& rhs, bool compare_hover)
{
    if (lhs.size() != rhs.size())
    {
        return false;
    }

    for (std::size_t i = 0; i < lhs.size(); ++i)
    {
        if ((lhs[i].target_id != rhs[i].target_id) || (lhs[i].button != rhs[i].button) ||
            (lhs[i].pressed != rhs[i].pressed) ||
            (compare_hover && (lhs[i].hovered != rhs[i].hovered)))
        {
            return false;
        }
    }

    return true;
}

void test_layout_parser()
{
    const auto mixed = vectorator::parse_button_layout(
        "appmenu,unknown,minimize:maximize,spacer,close");
    expect(mixed.left == std::vector<vectorator::button_type_t>{vectorator::BUTTON_MINIMIZE},
        "a mixed layout ignores unknown left tokens");
    expect(mixed.right == std::vector<vectorator::button_type_t>{
            vectorator::BUTTON_TOGGLE_MAXIMIZE, vectorator::BUTTON_CLOSE},
        "a mixed layout keeps known right tokens in order");

    const auto fallback = vectorator::parse_button_layout("appmenu,menu:spacer,unknown");
    const auto expected = vectorator::default_button_layout();
    expect(fallback.left == expected.left && fallback.right == expected.right &&
        fallback.left.empty() &&
        fallback.right == std::vector<vectorator::button_type_t>{vectorator::BUTTON_CLOSE},
        "an all-unknown layout selects the appmenu:close production default");

    const auto explicit_fallback = vectorator::parse_button_layout("appmenu:close");
    expect(explicit_fallback.left.empty() &&
        explicit_fallback.right == std::vector<vectorator::button_type_t>{vectorator::BUTTON_CLOSE},
        "the explicit appmenu:close fallback keeps the close button");
}

void test_motion_press_and_same_control_actions()
{
    struct activation_t
    {
        const char *name;
        vectorator::button_type_t button;
        vectorator::decoration_layout_action_t action;
        bool maximized;
    };

    const std::vector<activation_t> activations = {
        {"close", vectorator::BUTTON_CLOSE, vectorator::DECORATION_ACTION_CLOSE, false},
        {"minimise", vectorator::BUTTON_MINIMIZE, vectorator::DECORATION_ACTION_MINIMIZE, false},
        {"maximise", vectorator::BUTTON_TOGGLE_MAXIMIZE,
            vectorator::DECORATION_ACTION_TOGGLE_MAXIMIZE, false},
        {"restore", vectorator::BUTTON_TOGGLE_MAXIMIZE,
            vectorator::DECORATION_ACTION_TOGGLE_MAXIMIZE, true},
    };

    for (const auto& activation : activations)
    {
        fixture_t pointer;
        motion(input_source_t::pointer, pointer, pointer.centre(activation.button));
        expect_transition(pointer, activation.button, activation.maximized,
            geometry::interaction_state_t::hover, vectorator::DECORATION_ACTION_NONE, 1,
            std::string{"pointer "} + activation.name + " motion");
        pointer.reset_observation();
        pointer.input->pointer_button(true);
        expect_transition(pointer, activation.button, activation.maximized,
            geometry::interaction_state_t::pressed, vectorator::DECORATION_ACTION_NONE, 1,
            std::string{"pointer "} + activation.name + " press");
        pointer.reset_observation();
        release(input_source_t::pointer, pointer, pointer.centre(activation.button));
        expect_transition(pointer, activation.button, activation.maximized,
            geometry::interaction_state_t::hover, activation.action, 1,
            std::string{"pointer "} + activation.name + " release");

        fixture_t touch;
        press(input_source_t::touch, touch, touch.centre(activation.button));
        expect_transition(touch, activation.button, activation.maximized,
            geometry::interaction_state_t::pressed, vectorator::DECORATION_ACTION_NONE, 2,
            std::string{"touch "} + activation.name + " press");
        touch.reset_observation();
        release(input_source_t::touch, touch, touch.centre(activation.button));
        expect_transition(touch, activation.button, activation.maximized,
            geometry::interaction_state_t::normal, activation.action, 2,
            std::string{"touch "} + activation.name + " release");

        expect(pointer.actions == touch.actions &&
            same_state(pointer.model.button_states(), touch.model.button_states(), false),
            std::string{activation.name} + " has pointer and touch action and pressed-state parity");
        expect(std::none_of(pointer.model.button_states().begin(),
            pointer.model.button_states().end(), [] (const auto& state) { return state.pressed; }) &&
            std::none_of(touch.model.button_states().begin(),
                touch.model.button_states().end(), [] (const auto& state) { return state.pressed; }),
            std::string{activation.name} + " clears pointer and touch pressed state");
        expect(pointer.coordinate_calls == 1 && touch.coordinate_calls == 2,
            std::string{activation.name} + " uses the injected production coordinate conversion");
    }
}

void test_move_action()
{
    for (const auto source : {input_source_t::pointer, input_source_t::touch})
    {
        fixture_t fixture;
        press(source, fixture, fixture.move_centre());
        fixture.reset_observation();
        motion(source, fixture, fixture.move_centre());
        expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_MOVE, 0,
            source == input_source_t::pointer ? "pointer move" : "touch move");
    }
}

void test_button_grab_does_not_move()
{
    for (const auto source : {input_source_t::pointer, input_source_t::touch})
    {
        const std::string source_name = source == input_source_t::pointer ? "pointer" : "touch";
        fixture_t fixture;
        press(source, fixture, fixture.centre(vectorator::BUTTON_CLOSE));
        fixture.reset_observation();
        motion(source, fixture, fixture.move_centre());
        expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::pressed, vectorator::DECORATION_ACTION_NONE, 1,
            source_name + " button grab entering move target");
        fixture.reset_observation();
        motion(source, fixture, fixture.move_centre());
        expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::pressed, vectorator::DECORATION_ACTION_NONE, 0,
            source_name + " button grab remaining in move target");
    }
}

void test_cross_control_and_release_outside()
{
    for (const auto source : {input_source_t::pointer, input_source_t::touch})
    {
        const std::string source_name = source == input_source_t::pointer ? "pointer" : "touch";
        fixture_t cross;
        press(source, cross, cross.centre(vectorator::BUTTON_CLOSE));
        cross.reset_observation();
        motion(source, cross, cross.centre(vectorator::BUTTON_TOGGLE_MAXIMIZE));
        expect_transition(cross, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::pressed, vectorator::DECORATION_ACTION_NONE, 2,
            source_name + " cross-control motion");
        cross.reset_observation();
        release(source, cross, cross.centre(vectorator::BUTTON_TOGGLE_MAXIMIZE));
        expect_transition(cross, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_NONE,
            source == input_source_t::pointer ? 1 : 2,
            source_name + " cross-control release");

        fixture_t outside;
        press(source, outside, outside.centre(vectorator::BUTTON_CLOSE));
        outside.reset_observation();
        motion(source, outside, {-20, -20});
        expect_transition(outside, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::pressed, vectorator::DECORATION_ACTION_NONE, 1,
            source_name + " move outside");
        outside.reset_observation();
        release(source, outside, {-20, -20});
        expect_transition(outside, vectorator::BUTTON_CLOSE, false,
            geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_NONE, 1,
            source_name + " release outside");
    }
}

void test_touch_release_uses_lift_position()
{
    fixture_t fixture;
    press(input_source_t::touch, fixture, fixture.centre(vectorator::BUTTON_CLOSE));
    fixture.reset_observation();
    release(input_source_t::touch, fixture, {-20, -20});
    expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
        geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_NONE, 2,
        "touch release outside without a final motion event");
    expect(fixture.coordinate_calls == 2,
        "touch release converts the lift position");
}

void test_focus_loss()
{
    fixture_t fixture;
    press(input_source_t::pointer, fixture, fixture.centre(vectorator::BUTTON_CLOSE));
    fixture.reset_observation();
    fixture.input->pointer_focus_lost();
    expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
        geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_NONE, 2,
        "pointer focus loss");
    fixture.reset_observation();
    fixture.input->pointer_button(false);
    expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
        geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_NONE, 0,
        "release after focus loss");
}

void test_pointer_focus_loss_clears_double_click()
{
    fixture_t fixture;
    const auto point = fixture.move_centre();
    press(input_source_t::pointer, fixture, point);
    release(input_source_t::pointer, fixture, point);
    fixture.input->pointer_focus_lost();
    fixture.timer.advance(299);
    fixture.reset_observation();
    press(input_source_t::pointer, fixture, point);
    release(input_source_t::pointer, fixture, point);
    expect(fixture.actions.empty(),
        "click after pointer focus loss does not toggle maximize");
}

void test_outside_touch_release_clears_double_click()
{
    fixture_t fixture;
    const auto point = fixture.move_centre();
    press(input_source_t::touch, fixture, point);
    motion(input_source_t::touch, fixture, {-20, -20});
    release(input_source_t::touch, fixture, {-20, -20});
    fixture.timer.advance(299);
    fixture.reset_observation();
    press(input_source_t::touch, fixture, point);
    release(input_source_t::touch, fixture, point);
    expect(fixture.actions.empty(),
        "touch tap after an outside release does not toggle maximize");
}

void test_axis_actions()
{
    fixture_t fixture;
    fixture.input->pointer_axis(-1);
    expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
        geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_SHADE, 0,
        "vertical shade axis");
    fixture.reset_observation();
    fixture.input->pointer_axis(1);
    expect_transition(fixture, vectorator::BUTTON_CLOSE, false,
        geometry::interaction_state_t::normal, vectorator::DECORATION_ACTION_UNSHADE, 0,
        "vertical unshade axis");
}

vectorator::decoration_layout_action_t double_click_after(input_source_t source,
    std::uint32_t delay)
{
    fixture_t fixture;
    const auto point = fixture.move_centre();
    press(source, fixture, point);
    release(source, fixture, point);
    fixture.timer.advance(delay);
    press(source, fixture, point);
    release(source, fixture, point);
    expect(fixture.timer.last_timeout == vectorator::layout_input_model_t::DOUBLE_CLICK_TIMEOUT_MS,
        "the production adapter sends the 300 ms timeout to the timer");
    return fixture.actions.empty() ? vectorator::DECORATION_ACTION_NONE : fixture.actions.back();
}

void test_double_click_boundary()
{
    for (const auto delay : {299u, 300u, 301u})
    {
        const auto pointer  = double_click_after(input_source_t::pointer, delay);
        const auto touch    = double_click_after(input_source_t::touch, delay);
        const auto expected = delay < 300 ? vectorator::DECORATION_ACTION_TOGGLE_MAXIMIZE :
            vectorator::DECORATION_ACTION_NONE;
        expect(pointer == expected && touch == expected,
            "pointer and touch use the 300 ms double-click boundary at " +
            std::to_string(delay) + " ms");
    }
}

void test_titlebar_drag_clears_double_click()
{
    for (const auto source : {input_source_t::pointer, input_source_t::touch})
    {
        for (const auto delay : {299u, 300u})
        {
            fixture_t first_drag;
            const auto point = first_drag.move_centre();
            press(source, first_drag, point);
            first_drag.reset_observation();
            motion(source, first_drag, point);
            expect(first_drag.actions ==
                std::vector<vectorator::decoration_layout_action_t>{
                    vectorator::DECORATION_ACTION_MOVE},
                "titlebar drag starts at the double-click boundary");
            first_drag.reset_observation();
            release(source, first_drag, point);
            first_drag.timer.advance(delay);
            press(source, first_drag, point);
            release(source, first_drag, point);
            expect(first_drag.actions.empty(),
                "click after a titlebar drag does not toggle maximize");

            fixture_t second_drag;
            press(source, second_drag, point);
            release(source, second_drag, point);
            second_drag.timer.advance(delay);
            press(source, second_drag, point);
            second_drag.reset_observation();
            motion(source, second_drag, point);
            second_drag.reset_observation();
            release(source, second_drag, point);
            press(source, second_drag, point);
            release(source, second_drag, point);
            expect(second_drag.actions.empty(),
                "titlebar drag during a double-click does not leave maximize armed");
        }
    }
}

void test_title_area_height_avoids_content_overlap()
{
    for (const int border : {0, 1, 4, 5})
    {
        const int title_height = 30;
        const int floating_y   = border / 2;
        const int floating_h   = vectorator::resolve_title_area_height(title_height, border, false);
        expect(floating_h == title_height + border / 2,
            "floating title area height does not add an extra pixel");
        expect(floating_y + floating_h <= title_height + border,
            "floating title area ends at or above the content top edge");

        const int max_h = vectorator::resolve_title_area_height(title_height, border, true);
        expect(max_h == title_height,
            "maximised title area height matches the titlebar height");
    }

    expect(vectorator::resolve_title_area_height(0, 0, true) == 1,
        "title area height clamps to at least 1");
}

void test_content_box_and_region_subtraction()
{
    const auto floating = vectorator::resolve_content_box(808, 638, -4, -34);
    expect((floating.x == 0) && (floating.y == 0) &&
        (floating.width == 800) && (floating.height == 600),
        "floating content box removes side, bottom, and titlebar margins");

    const auto maximised = vectorator::resolve_content_box(800, 634, 0, -34);
    expect((maximised.x == 0) && (maximised.y == 0) &&
        (maximised.width == 800) && (maximised.height == 600),
        "maximised content box removes only the titlebar margin");

    const auto fullscreen = vectorator::resolve_content_box(800, 600, 0, 0);
    expect((fullscreen.x == 0) && (fullscreen.y == 0) &&
        (fullscreen.width == 800) && (fullscreen.height == 600),
        "fullscreen content box matches the full view dimensions");

    const auto degenerate = vectorator::resolve_content_box(2, 10, -4, -34);
    expect((degenerate.x == 0) && (degenerate.y == 0) &&
        (degenerate.width == 0) && (degenerate.height == 0),
        "degenerate window sizes clamp content dimensions to zero");

    /* Expanded maximised move area extends 5 px into content rows 0..4 */
    expect(!maximised.contains(100, -10) && !maximised.contains(100, -1),
        "titlebar pixels remain outside the subtracted content box");
    expect(maximised.contains(100, 0) && maximised.contains(100, 4) &&
        maximised.contains(799, 599),
        "content rows below the titlebar fall inside the subtracted content box");
    expect(!floating.contains(-1, 100) && !floating.contains(800, 100) &&
        !floating.contains(100, 600),
        "left, right, and bottom borders remain outside the subtracted content box");
}

void test_zero_thickness_resize_strips_and_cursor_consistency()
{
    constexpr std::uint32_t edge_top  = 1u << 0;
    constexpr std::uint32_t edge_left = 1u << 2;
    constexpr int min_handle = 5;

    const auto top_zero = vectorator::resolve_resize_strip_bounds(
        {0, -1, 305, 0}, vectorator::resize_strip_axis_t::horizontal, 5, min_handle);
    expect((top_zero.x == -5) && (top_zero.y == -6) &&
        (top_zero.width == 315) && (top_zero.height == 11),
        "zero-thickness top resize strip clamps height to 1 before expansion");

    const auto left_zero = vectorator::resolve_resize_strip_bounds(
        {-1, 0, 0, 205}, vectorator::resize_strip_axis_t::vertical, 5, min_handle);
    expect((left_zero.x == -6) && (left_zero.y == -5) &&
        (left_zero.width == 11) && (left_zero.height == 215),
        "zero-thickness left resize strip clamps width to 1 before expansion");

    const auto thick_top = vectorator::resolve_resize_strip_bounds(
        {0, 5, 305, -5}, vectorator::resize_strip_axis_t::horizontal, 10, min_handle);
    expect((thick_top.x == 0) && (thick_top.y == -5) &&
        (thick_top.width == 305) && (thick_top.height == 15),
        "thick border top resize strip preserves negative base height and expands vertically");

    const auto thick_left = vectorator::resolve_resize_strip_bounds(
        {5, 0, -5, 205}, vectorator::resize_strip_axis_t::vertical, 10, min_handle);
    expect((thick_left.x == -5) && (thick_left.y == 0) &&
        (thick_left.width == 15) && (thick_left.height == 205),
        "thick border left resize strip preserves negative base width and expands horizontally");

    fake_timer_t timer;
    vectorator::layout_input_model_t model{timer};
    model.set_targets({
            {0, vectorator::layout_target_kind_t::button, {270, 2, 20, 20},
                vectorator::BUTTON_CLOSE, 0},
            {1, vectorator::layout_target_kind_t::resize, top_zero,
                vectorator::BUTTON_CLOSE, edge_top},
            {2, vectorator::layout_target_kind_t::resize, left_zero,
                vectorator::BUTTON_CLOSE, edge_left},
            {3, vectorator::layout_target_kind_t::move, {4, 2, 260, 32},
                vectorator::BUTTON_CLOSE, 0},
        });

    /* Row y == 4 is the extra row added by the zero-thickness clamp; cursor and grab must agree. */
    model.motion(100, 4);
    expect(model.cursor_resize_edges() == edge_top,
        "clamped top resize row reports top resize cursor edges");
    const auto top_press = model.press();
    expect((top_press.action == vectorator::DECORATION_ACTION_RESIZE) &&
        (top_press.edges == edge_top),
        "clicking the clamped top resize row starts a top resize");

    /* Corner hit reports both edges in cursor and press. */
    model.motion(4, 4);
    expect(model.cursor_resize_edges() == (edge_top | edge_left),
        "top-left corner reports combined resize cursor edges");
    const auto corner_press = model.press();
    expect((corner_press.action == vectorator::DECORATION_ACTION_RESIZE) &&
        (corner_press.edges == (edge_top | edge_left)),
        "clicking the top-left corner starts a combined corner resize");

    /* Just below the resize strip on the titlebar move area: no resize cursor, no resize grab. */
    model.motion(100, 5);
    expect(model.cursor_resize_edges() == 0,
        "titlebar move area below the top resize strip reports no resize cursor");
    const auto title_press = model.press();
    expect(title_press.action == vectorator::DECORATION_ACTION_NONE,
        "clicking the titlebar move area does not start a resize");
    model.release();

    /* Button overlapping the top resize strip: button takes precedence over resize. */
    model.motion(275, 4);
    expect(model.cursor_resize_edges() == 0,
        "button overlapping the top resize strip reports no resize cursor");
    const auto button_press = model.press();
    expect(button_press.action == vectorator::DECORATION_ACTION_NONE,
        "clicking a button overlapping the top resize strip does not start a resize");
    const auto button_release = model.release();
    expect(button_release.action == vectorator::DECORATION_ACTION_CLOSE,
        "releasing the button still activates its button action");
}

void test_tiling_decoration_policy_for_floating_partial_and_maximised()
{
    constexpr std::uint32_t edge_top    = 1u << 0;
    constexpr std::uint32_t edge_bottom = 1u << 1;
    constexpr std::uint32_t edge_left   = 1u << 2;
    constexpr std::uint32_t edge_right  = 1u << 3;
    constexpr std::uint32_t all_edges   = edge_top | edge_bottom | edge_left | edge_right;
    constexpr int border = 4;

    /* Floating window keeps borders and resize handles regardless of maximized_borders. */
    for (const bool max_borders : {false, true})
    {
        const auto floating = vectorator::resolve_tiling_decoration_policy(
            0, all_edges, border, max_borders);
        expect(!floating.tiled && !floating.fully_maximised && floating.allow_resize &&
            (floating.border_size == border) && (floating.title_height_extension == 0) &&
            floating.include_border_areas && !floating.zero_horizontal_offset,
            "floating window keeps borders, resize handles, and border offset");
    }

    /* Partially tiled windows (half, quarter, and three-edge snaps) keep borders and resize handles. */
    const std::vector<std::uint32_t> partial_states = {
        edge_left,
        edge_top | edge_left,
        edge_left | edge_top | edge_bottom,
        edge_right | edge_bottom,
    };
    for (const auto edges : partial_states)
    {
        for (const bool max_borders : {false, true})
        {
            const auto partial = vectorator::resolve_tiling_decoration_policy(
                edges, all_edges, border, max_borders);
            expect(partial.tiled && !partial.fully_maximised && partial.allow_resize &&
                (partial.border_size == border) && (partial.title_height_extension == 0) &&
                partial.include_border_areas && !partial.zero_horizontal_offset,
                "partially tiled window keeps configured borders and resize handles");
        }
    }

    /* Fully maximised window disables resize handles; maximized_borders controls border drawing. */
    const auto max_no_borders = vectorator::resolve_tiling_decoration_policy(
        all_edges, all_edges, border, false);
    expect(max_no_borders.tiled && max_no_borders.fully_maximised && !max_no_borders.allow_resize &&
        (max_no_borders.border_size == 0) && (max_no_borders.title_height_extension == border) &&
        !max_no_borders.include_border_areas && max_no_borders.zero_horizontal_offset,
        "fully maximised window without maximized_borders drops borders and resize handles");

    const auto max_with_borders = vectorator::resolve_tiling_decoration_policy(
        all_edges, all_edges, border, true);
    expect(max_with_borders.tiled && max_with_borders.fully_maximised &&
        !max_with_borders.allow_resize && (max_with_borders.border_size == border) &&
        (max_with_borders.title_height_extension == 0) &&
        max_with_borders.include_border_areas && !max_with_borders.zero_horizontal_offset,
        "fully maximised window with maximized_borders keeps border drawing but disables resize handles");

    /* Verify input model omits resize handles when allow_resize is false. */
    fake_timer_t timer;
    vectorator::layout_input_model_t model{timer};
    const auto top_strip = vectorator::resolve_resize_strip_bounds(
        {0, -1, 305, 0}, vectorator::resize_strip_axis_t::horizontal, 5, 5);
    std::vector<vectorator::layout_target_t> targets = {
        {0, vectorator::layout_target_kind_t::move, {4, 0, 292, 34},
            vectorator::BUTTON_CLOSE, 0},
    };
    if (max_with_borders.allow_resize)
    {
        targets.insert(targets.begin(),
        {1, vectorator::layout_target_kind_t::resize, top_strip,
            vectorator::BUTTON_CLOSE, edge_top});
    }

    model.set_targets(targets);
    model.motion(100, 2);
    expect(model.cursor_resize_edges() == 0,
        "fully maximised window with borders reports no resize cursor");
    expect(model.press().action == vectorator::DECORATION_ACTION_NONE,
        "clicking a fully maximised border does not start a resize");
    model.release();
}
}

int main()
{
    test_layout_parser();
    test_motion_press_and_same_control_actions();
    test_move_action();
    test_button_grab_does_not_move();
    test_cross_control_and_release_outside();
    test_touch_release_uses_lift_position();
    test_focus_loss();
    test_pointer_focus_loss_clears_double_click();
    test_outside_touch_release_clears_double_click();
    test_axis_actions();
    test_double_click_boundary();
    test_titlebar_drag_clears_double_click();
    test_title_area_height_avoids_content_overlap();
    test_content_box_and_region_subtraction();
    test_zero_thickness_resize_strips_and_cursor_consistency();
    test_tiling_decoration_policy_for_floating_partial_and_maximised();
    return failures == 0 ? 0 : 1;
}

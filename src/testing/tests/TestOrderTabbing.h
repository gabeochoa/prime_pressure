#pragma once

#include <afterhours/ah.h>

#include <stdexcept>
#include <vector>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_order_tabbing) {
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_in_progress_order_count() >= 2; }, 2000);
    if (TestApp::get_in_progress_order_count() < 2) {
        throw std::runtime_error("Need at least 2 orders to test tabbing");
    }
    size_t order_count = TestApp::get_in_progress_order_count();

    TestApp::simulate_key(raylib::KEY_ONE);
    co_await TestApp::wait_for_frames(2);
    co_await TestApp::wait_for_condition(
        []() { return TestApp::is_order_selected(); }, 120);
    afterhours::EntityID first_id = TestApp::get_selected_order_id().value();

    // TAB cycles forward through every selectable order and wraps back.
    std::vector<afterhours::EntityID> cycle;
    cycle.push_back(first_id);
    for (size_t i = 1; i < order_count; ++i) {
        TestApp::simulate_key(raylib::KEY_TAB);
        co_await TestApp::wait_for_frames(2);
        co_await TestApp::wait_for_condition(
            [&cycle]() {
                auto id = TestApp::get_selected_order_id();
                return id.has_value() && id.value() != cycle.back();
            },
            120);
        cycle.push_back(TestApp::get_selected_order_id().value());
    }
    TestApp::simulate_key(raylib::KEY_TAB);
    co_await TestApp::wait_for_frames(2);
    co_await TestApp::wait_for_condition(
        [first_id]() { return TestApp::get_selected_order_id() == first_id; },
        120);

    // Shift+TAB cycles backward: from the first order to the last in cycle.
    TestApp::simulate_key_down(raylib::KEY_LEFT_SHIFT);
    TestApp::simulate_key(raylib::KEY_TAB);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key_up(raylib::KEY_LEFT_SHIFT);
    co_await TestApp::wait_for_condition(
        [&cycle]() {
            return TestApp::get_selected_order_id() == cycle.back();
        },
        120);

    // TAB clears the typing buffer.
    TestApp::simulate_char('z');
    co_await TestApp::wait_for_frames(2);
    if (TestApp::get_typing_buffer_text() != "z") {
        throw std::runtime_error("Typing buffer did not hold the typed char");
    }
    TestApp::simulate_key(raylib::KEY_TAB);
    co_await TestApp::wait_for_frames(2);
    if (!TestApp::get_typing_buffer_text().empty()) {
        throw std::runtime_error("TAB did not clear the typing buffer");
    }

    co_return 0;
}

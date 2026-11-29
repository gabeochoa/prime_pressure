#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_order_cleanup) {
    co_await TestApp::wait_for_condition(
        []() { return TestApp::has_order(); }, 1200);
    if (!TestApp::has_order()) {
        throw std::runtime_error("No order generated");
    }

    afterhours::EntityID order_id =
        TestApp::force_create_order({ItemType::Book});
    co_await TestApp::wait_for_frames(2);
    int slot = TestApp::get_slot_index_for_order(order_id);
    TestApp::simulate_key(raylib::KEY_ONE + slot);
    co_await TestApp::wait_for_frames(2);
    co_await TestApp::wait_for_condition(
        [order_id]() {
            return TestApp::get_selected_order_id() == order_id;
        },
        120);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Requesting_NeedsInput);
        },
        120);

    TestApp::simulate_char('b');
    co_await TestApp::wait_for_condition(
        []() { return TestApp::are_all_items_received(); }, 2000);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Boxing_FoldBox);
        },
        600);
    TestApp::simulate_key(raylib::KEY_B);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key(raylib::KEY_P);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key(raylib::KEY_F);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key(raylib::KEY_T);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key(raylib::KEY_S);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Shipped_Stamp0);
        },
        240);
    TestApp::simulate_key(raylib::KEY_R);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key(raylib::KEY_T);
    co_await TestApp::wait_for_frames(2);
    TestApp::simulate_key(raylib::KEY_S);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Complete_ClosedOut);
        },
        2400);

    // The slot is freed by the shipping animation, and the closed-out
    // entity itself is removed after the 1s closeout delay.
    co_await TestApp::wait_for_condition(
        [order_id]() { return !TestApp::order_exists(order_id); }, 2400);
    if (TestApp::order_exists(order_id)) {
        throw std::runtime_error("Closed-out order was never cleaned up");
    }
    if (TestApp::get_in_progress_order_count() > 3) {
        throw std::runtime_error("More than 3 in-progress orders exist");
    }

    co_return 0;
}

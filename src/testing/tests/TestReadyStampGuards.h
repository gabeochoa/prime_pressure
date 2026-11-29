#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_ready_stamp_guards) {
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
    if (TestApp::get_ready_stamp_progress() != 0) {
        throw std::runtime_error("Stamp progress is not 0 at Stamp0");
    }

    // Wrong key at Stamp0 (READY expects R): no advance.
    TestApp::simulate_key(raylib::KEY_T);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Shipped_Stamp0)) {
        throw std::runtime_error("T advanced out of Stamp0");
    }

    TestApp::simulate_key(raylib::KEY_R);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Shipped_Stamp1);
        },
        120);
    if (TestApp::get_ready_stamp_progress() != 1) {
        throw std::runtime_error("Stamp progress is not 1 at Stamp1");
    }

    // Wrong key at Stamp1 (TO expects T): no advance.
    TestApp::simulate_key(raylib::KEY_R);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Shipped_Stamp1)) {
        throw std::runtime_error("R advanced out of Stamp1");
    }

    TestApp::simulate_key(raylib::KEY_T);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Shipped_Stamp2);
        },
        120);
    if (TestApp::get_ready_stamp_progress() != 2) {
        throw std::runtime_error("Stamp progress is not 2 at Stamp2");
    }

    // Wrong key at Stamp2 (SHIP expects S): no advance, no animation.
    TestApp::simulate_key(raylib::KEY_T);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Shipped_Stamp2) ||
        TestApp::is_shipping_animation_active()) {
        throw std::runtime_error("T advanced out of Stamp2 or started shipping");
    }

    // S confirms shipment and starts the shipping animation.
    TestApp::simulate_key(raylib::KEY_S);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Complete_CloseoutDelay);
        },
        120);
    if (!TestApp::is_shipping_animation_active() ||
        TestApp::get_shipping_animation_order_id() != order_id) {
        throw std::runtime_error("Shipping animation did not start for the order");
    }

    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Complete_ClosedOut);
        },
        2400);
    if (TestApp::get_ready_stamp_progress() != 4) {
        throw std::runtime_error("Stamp progress is not 4 when complete");
    }

    co_return 0;
}

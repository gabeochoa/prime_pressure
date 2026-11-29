#pragma once

#include <afterhours/ah.h>

#include <algorithm>
#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_conveyor_receiving) {
    co_await TestApp::wait_for_condition(
        []() { return TestApp::has_order(); }, 1200);
    if (!TestApp::has_order()) {
        throw std::runtime_error("No order generated");
    }

    afterhours::EntityID order_id =
        TestApp::force_create_order({ItemType::Book, ItemType::Pen});
    co_await TestApp::wait_for_frames(5);

    // Conveyor items spawn for the order, stationary, before any input.
    if (TestApp::count_conveyor_items_for_order(order_id) != 2) {
        throw std::runtime_error("Expected 2 conveyor items for the order");
    }
    if (TestApp::count_conveyor_items_for_order(order_id, true) != 0) {
        throw std::runtime_error("Conveyor items moved before any input");
    }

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

    // Typing a key starts exactly that item moving on the conveyor.
    TestApp::simulate_char('b');
    co_await TestApp::wait_for_condition(
        [order_id]() {
            return TestApp::count_conveyor_items_for_order(order_id, true) ==
                   1;
        },
        120);
    TestApp::simulate_char('p');
    co_await TestApp::wait_for_condition(
        [order_id]() {
            return TestApp::count_conveyor_items_for_order(order_id, true) ==
                   2;
        },
        120);

    // Items are received when they reach the ready area; conveyor travel
    // is real-time, so allow well over the ~5s trip.
    co_await TestApp::wait_for_condition(
        []() { return TestApp::are_all_items_received(); }, 2000);
    if (!TestApp::are_all_items_received()) {
        throw std::runtime_error("Conveyor items were not all received");
    }

    std::vector<ItemType> ready =
        TestApp::get_ready_items_for_order(order_id);
    std::sort(ready.begin(), ready.end());
    if (ready.size() != 2 || ready[0] != ItemType::Book ||
        ready[1] != ItemType::Pen) {
        throw std::runtime_error("Ready items do not match the order");
    }
    if (TestApp::count_conveyor_items_for_order(order_id) != 0) {
        throw std::runtime_error("Received items are still on the conveyor");
    }
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::was_selected_order_state_seen(
                OrderState::Receiving_ReceivedToReady);
        },
        240);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::ReadyToBox_Staged);
        },
        600);

    co_return 0;
}

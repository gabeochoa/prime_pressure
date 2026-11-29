#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_duplicate_items) {
    co_await TestApp::wait_for_condition(
        []() { return TestApp::has_order(); }, 1200);
    if (!TestApp::has_order()) {
        throw std::runtime_error("No order generated");
    }

    afterhours::EntityID order_id = TestApp::force_create_order(
        {ItemType::Book, ItemType::Book, ItemType::Pen});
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

    auto requested = [](ItemType type) {
        auto counts = TestApp::get_selected_order_requested_counts();
        auto it = counts.find(type);
        return it == counts.end() ? 0 : it->second;
    };

    // Each duplicate instance needs its own key press.
    TestApp::simulate_char('b');
    co_await TestApp::wait_for_condition(
        [&requested]() { return requested(ItemType::Book) == 1; }, 120);
    if (TestApp::are_all_items_requested()) {
        throw std::runtime_error("One 'b' requested both books");
    }
    TestApp::simulate_char('b');
    co_await TestApp::wait_for_condition(
        [&requested]() { return requested(ItemType::Book) == 2; }, 120);
    TestApp::simulate_char('p');
    co_await TestApp::wait_for_condition(
        [&requested]() { return requested(ItemType::Pen) == 1; }, 120);

    if (!TestApp::are_all_items_requested()) {
        throw std::runtime_error("Duplicate order was not fully requested");
    }
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::was_selected_order_state_seen(
                OrderState::Requesting_AllRequested);
        },
        240);

    co_return 0;
}

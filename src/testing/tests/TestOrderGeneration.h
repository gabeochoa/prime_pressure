#pragma once

#include <afterhours/ah.h>

#include <set>
#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_order_generation) {
    co_await TestApp::wait_for_condition(
        []() { return TestApp::has_order(); }, 1200);
    if (!TestApp::has_order()) {
        throw std::runtime_error("No order generated");
    }

    // Generation fills up to the 3-order cap (interval is 1s of game time).
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_in_progress_order_count() == 3; }, 2000);
    if (TestApp::get_in_progress_order_count() != 3) {
        throw std::runtime_error("Order generation did not reach the 3-order cap");
    }

    std::set<int> slots;
    for (afterhours::EntityID id : TestApp::get_all_order_ids()) {
        int slot = TestApp::get_slot_index_for_order(id);
        if (slot < 0 || slot > 2) {
            throw std::runtime_error("Order has slot index outside 0..2");
        }
        if (!slots.insert(slot).second) {
            throw std::runtime_error("Two orders share a slot");
        }
        std::vector<ItemType> items = TestApp::get_order_items_for_order(id);
        if (items.empty() || items.size() > 3) {
            throw std::runtime_error("Generated order has an unexpected item count");
        }
        if (TestApp::get_order_state(id) != OrderState::Incoming_Arrived) {
            throw std::runtime_error("Newly generated order is not Incoming_Arrived");
        }
    }
    if (slots.size() != 3) {
        throw std::runtime_error("Expected 3 distinct slots");
    }

    // The cap holds: no fourth in-progress order appears over time.
    co_await TestApp::wait_for_frames(120);
    if (TestApp::get_in_progress_order_count() > 3) {
        throw std::runtime_error("More than 3 in-progress orders exist");
    }

    co_return 0;
}

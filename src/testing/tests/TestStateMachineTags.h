#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_state_machine_tags) {
    // The documented happy-path chain through the state table. The
    // Receiving_ReceivedToReady -> Receiving_OnConveyorWaiting loop is the
    // conditional branch (loops until all items are received), so it is
    // asserted separately from the linear chain.
    const std::pair<OrderState, OrderState> chain[] = {
        {OrderState::Incoming_Arrived, OrderState::Opened_Active},
        {OrderState::Opened_Active, OrderState::Requesting_NeedsInput},
        {OrderState::Requesting_NeedsInput,
         OrderState::Requesting_AllRequested},
        {OrderState::Requesting_AllRequested,
         OrderState::Receiving_OnConveyorWaiting},
        {OrderState::Receiving_OnConveyorWaiting,
         OrderState::Receiving_OnConveyorMoving},
        {OrderState::Receiving_OnConveyorMoving,
         OrderState::Receiving_ReceivedToReady},
        {OrderState::ReadyToBox_Staged, OrderState::Boxing_FoldBox},
        {OrderState::Boxing_FoldBox, OrderState::Boxing_PutItems},
        {OrderState::Boxing_PutItems, OrderState::Boxing_Fold},
        {OrderState::Boxing_Fold, OrderState::Boxing_Tape},
        {OrderState::Boxing_Tape, OrderState::Boxing_Ship},
        {OrderState::Boxing_Ship, OrderState::Shipped_Stamp0},
        {OrderState::Shipped_Stamp0, OrderState::Shipped_Stamp1},
        {OrderState::Shipped_Stamp1, OrderState::Shipped_Stamp2},
        {OrderState::Shipped_Stamp2, OrderState::Complete_CloseoutDelay},
        {OrderState::Complete_CloseoutDelay, OrderState::Complete_ClosedOut},
        {OrderState::Complete_ClosedOut, OrderState::Complete_ClosedOut},
    };
    for (const auto &[from, to] : chain) {
        if (next_of(from) != to) {
            throw std::runtime_error("State table next() mismatch for state " +
                                     std::to_string(static_cast<int>(from)));
        }
    }
    if (next_of(OrderState::Receiving_ReceivedToReady) !=
        OrderState::Receiving_OnConveyorWaiting) {
        throw std::runtime_error(
            "ReceivedToReady does not loop to OnConveyorWaiting");
    }
    if (kind_of(OrderState::Complete_ClosedOut) != OrderStateKind::Terminal) {
        throw std::runtime_error("Complete_ClosedOut is not Terminal");
    }
    if (kind_of(OrderState::Requesting_NeedsInput) != OrderStateKind::Input) {
        throw std::runtime_error("Requesting_NeedsInput is not Input");
    }
    if (macro_state_of(OrderState::Boxing_FoldBox) !=
        OrderMacroState::Boxing) {
        throw std::runtime_error("Boxing_FoldBox macro is not Boxing");
    }

    // Live: exactly one micro tag and one macro tag, matching the workflow
    // state, at every stage of a real order's life.
    co_await TestApp::wait_for_condition(
        []() { return TestApp::has_order(); }, 1200);
    if (!TestApp::has_order()) {
        throw std::runtime_error("No order generated");
    }

    afterhours::EntityID order_id =
        TestApp::force_create_order({ItemType::Book});
    co_await TestApp::wait_for_frames(2);
    co_await TestApp::wait_for_condition(
        [order_id]() { return TestApp::order_tags_match_state(order_id); },
        120);
    if (!TestApp::order_tags_match_state(order_id)) {
        throw std::runtime_error("Tags do not match Incoming_Arrived state");
    }

    int slot = TestApp::get_slot_index_for_order(order_id);
    TestApp::simulate_key(raylib::KEY_ONE + slot);
    co_await TestApp::wait_for_frames(2);
    co_await TestApp::wait_for_condition(
        [order_id]() { return TestApp::order_tags_match_state(order_id); },
        240);
    if (TestApp::get_order_state(order_id) !=
        OrderState::Requesting_NeedsInput) {
        throw std::runtime_error("Order did not open to Requesting_NeedsInput");
    }

    TestApp::simulate_char('b');
    co_await TestApp::wait_for_condition(
        []() { return TestApp::are_all_items_received(); }, 2000);
    // Receipt is recorded by a system that runs after the workflow
    // system, so give the workflow a pass to advance out of
    // Receiving_ReceivedToReady before asserting the new state/tags.
    co_await TestApp::wait_for_condition(
        [order_id]() {
            OrderState state = TestApp::get_order_state(order_id);
            return state == OrderState::ReadyToBox_Staged ||
                   state == OrderState::Boxing_FoldBox;
        },
        600);
    co_await TestApp::wait_for_condition(
        [order_id]() { return TestApp::order_tags_match_state(order_id); },
        240);
    OrderState state = TestApp::get_order_state(order_id);
    if (state != OrderState::ReadyToBox_Staged &&
        state != OrderState::Boxing_FoldBox) {
        throw std::runtime_error("Order did not reach the boxing stages");
    }

    co_return 0;
}

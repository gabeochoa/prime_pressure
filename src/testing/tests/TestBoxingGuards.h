#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_boxing_guards) {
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

    // Boxing input is inert before the order is ready to box.
    if (TestApp::get_boxing_state() != BoxingState::None) {
        throw std::runtime_error("BoxingProgress is not None before boxing");
    }

    TestApp::simulate_char('b');
    co_await TestApp::wait_for_condition(
        []() { return TestApp::are_all_items_received(); }, 2000);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Boxing_FoldBox);
        },
        600);
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_boxing_state() == BoxingState::FoldBox; },
        600);

    // Wrong key in FoldBox: nothing happens.
    TestApp::simulate_key(raylib::KEY_P);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Boxing_FoldBox) ||
        TestApp::get_boxing_state() != BoxingState::FoldBox) {
        throw std::runtime_error("P advanced out of FoldBox");
    }

    TestApp::simulate_key(raylib::KEY_B);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Boxing_PutItems);
        },
        120);

    // Wrong key in PutItems: nothing is placed.
    TestApp::simulate_key(raylib::KEY_F);
    co_await TestApp::wait_for_frames(3);
    if (TestApp::get_items_placed() != 0) {
        throw std::runtime_error("F placed an item in PutItems");
    }

    // One P places exactly one item; the last item advances to Fold.
    TestApp::simulate_key(raylib::KEY_P);
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_items_placed() == 1; }, 120);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(OrderState::Boxing_Fold);
        },
        120);

    // Extra P in Fold: no extra placement, no advance.
    TestApp::simulate_key(raylib::KEY_P);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Boxing_Fold) ||
        TestApp::get_items_placed() != 1) {
        throw std::runtime_error("Extra P changed Fold state");
    }

    TestApp::simulate_key(raylib::KEY_F);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(OrderState::Boxing_Tape);
        },
        120);

    // Wrong key in Tape: no advance.
    TestApp::simulate_key(raylib::KEY_P);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Boxing_Tape)) {
        throw std::runtime_error("P advanced out of Tape");
    }

    TestApp::simulate_key(raylib::KEY_T);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(OrderState::Boxing_Ship);
        },
        120);

    // Wrong key in Ship: no advance.
    TestApp::simulate_key(raylib::KEY_B);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_selected_order_in_state(OrderState::Boxing_Ship)) {
        throw std::runtime_error("B advanced out of Ship");
    }

    TestApp::simulate_key(raylib::KEY_S);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Shipped_Stamp0);
        },
        120);
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_boxing_state() == BoxingState::None; },
        120);
    if (TestApp::get_items_placed() != 0) {
        throw std::runtime_error("BoxingProgress was not reset after shipping");
    }

    co_return 0;
}

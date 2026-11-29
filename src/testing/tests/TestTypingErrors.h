#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_typing_errors) {
    co_await TestApp::wait_for_condition(
        []() { return TestApp::has_order(); }, 1200);
    if (!TestApp::has_order()) {
        throw std::runtime_error("No order generated");
    }

    // With no order selected, an unmatched buffer clears itself after the
    // typing timeout.
    TestApp::simulate_char('z');
    co_await TestApp::wait_for_frames(2);
    if (TestApp::get_typing_buffer_text() != "z") {
        throw std::runtime_error("Typing buffer did not hold the typed char");
    }
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_typing_buffer_text().empty(); }, 1500);
    if (TestApp::get_typing_status() != TypingStatus::Idle) {
        throw std::runtime_error("Typing status did not return to Idle");
    }

    // ENTER clears the buffer immediately, before any timeout.
    TestApp::simulate_char('z');
    co_await TestApp::wait_for_frames(2);
    if (TestApp::get_typing_buffer_text() != "z") {
        throw std::runtime_error("Typing buffer did not hold the typed char");
    }
    TestApp::simulate_key(raylib::KEY_ENTER);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::get_typing_buffer_text().empty()) {
        throw std::runtime_error("ENTER did not clear the typing buffer");
    }
    if (TestApp::get_typing_status() != TypingStatus::Idle) {
        throw std::runtime_error("ENTER did not reset typing status to Idle");
    }

    afterhours::EntityID order_id =
        TestApp::force_create_order({ItemType::Book, ItemType::Pen});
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

    // Uppercase input is treated as lowercase and matches.
    TestApp::simulate_char('B');
    co_await TestApp::wait_for_condition(
        [&requested]() { return requested(ItemType::Book) == 1; }, 120);
    if (requested(ItemType::Book) != 1) {
        throw std::runtime_error("Uppercase 'B' did not request the book");
    }

    // Typing a key whose item is already fully requested is an error: the
    // buffer clears, the error state is seen, and it recovers.
    TestApp::simulate_char('B');
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::was_selected_order_state_seen(
                OrderState::Requesting_InputError);
        },
        120);
    co_await TestApp::wait_for_condition(
        []() { return TestApp::get_typing_buffer_text().empty(); }, 120);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Requesting_NeedsInput);
        },
        600);
    if (requested(ItemType::Book) != 1 || requested(ItemType::Pen) != 0) {
        throw std::runtime_error("Error input changed requested counts");
    }

    // A key with no matching item at all is also an error.
    TestApp::simulate_char('z');
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::was_selected_order_state_seen(
                OrderState::Requesting_InputError);
        },
        120);
    co_await TestApp::wait_for_condition(
        []() {
            return TestApp::is_selected_order_in_state(
                OrderState::Requesting_NeedsInput);
        },
        600);

    // Non-alphabetic characters are ignored entirely.
    TestApp::simulate_char('1');
    co_await TestApp::wait_for_frames(5);
    if (!TestApp::get_typing_buffer_text().empty()) {
        throw std::runtime_error("Non-alpha char entered the typing buffer");
    }
    if (requested(ItemType::Book) != 1 || requested(ItemType::Pen) != 0) {
        throw std::runtime_error("Non-alpha char changed requested counts");
    }

    co_return 0;
}

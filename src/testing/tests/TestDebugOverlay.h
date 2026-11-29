#pragma once

#include <afterhours/ah.h>

#include <stdexcept>

#include "../../components.h"
#include "../../order_components.h"
#include "../../rl.h"
#include "../test_app.h"
#include "../test_macros.h"

TEST(test_debug_overlay) {
    if (TestApp::is_debug_overlay_enabled()) {
        throw std::runtime_error("Debug overlay starts enabled");
    }

    TestApp::simulate_key(raylib::KEY_F1);
    co_await TestApp::wait_for_frames(3);
    if (!TestApp::is_debug_overlay_enabled()) {
        throw std::runtime_error("F1 did not enable the debug overlay");
    }

    TestApp::simulate_key(raylib::KEY_F1);
    co_await TestApp::wait_for_frames(3);
    if (TestApp::is_debug_overlay_enabled()) {
        throw std::runtime_error("F1 did not disable the debug overlay");
    }

    co_return 0;
}

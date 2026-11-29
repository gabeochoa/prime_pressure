#pragma once

#include <afterhours/ah.h>

#include "../testing/test_app.h"
#include "../testing/test_input.h"

// Ensures test input consumption flags + frame counter advance at the start of
// a frame (before any other systems read input).
struct TestFrameBeginSystem : afterhours::System<> {
    void once(float) override {
        if (!test_input::test_mode) {
            return;
        }
        test_input::reset_frame();
        test_app::frame_counter++;
        // Record every order's state at the frame boundary. Update and
        // input systems advance at most one workflow step per frame, so
        // the end-of-frame state of every frame is observed here; without
        // this, record_state_trace was never called and tests waiting on
        // was_state_seen() timed out unconditionally.
        for (const afterhours::Entity &entity :
             afterhours::EntityQuery()
                 .whereHasComponent<OrderWorkflow>()
                 .gen()) {
            test_app::record_state_trace(
                test_app::frame_counter,
                entity.get<OrderWorkflow>().state);
        }
    }
};

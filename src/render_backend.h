#pragma once

#include "rl.h"

namespace render_backend {
inline void BeginDrawing() { afterhours::graphics::begin_drawing(); }

inline void EndDrawing() { afterhours::graphics::end_drawing(); }

inline void BeginTextureMode(afterhours::RenderTarget &target) {
  afterhours::begin_texture_mode(target.rt);
}

inline void EndTextureMode() { afterhours::end_texture_mode(); }

inline void ClearBackground(raylib::Color color) {
  afterhours::graphics::clear_background(color);
}
} // namespace render_backend

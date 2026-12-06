#include "../game.h"
#include "LetterboxLayout.h"

struct RenderRenderTextureSystem : afterhours::System<> {
  virtual ~RenderRenderTextureSystem() {}
  virtual void once(float) const override {
    const int window_w = afterhours::graphics::get_screen_width();
    const int window_h = afterhours::graphics::get_screen_height();
    const int content_w = mainRT.width();
    const int content_h = mainRT.height();

    const LetterboxLayout layout =
        compute_letterbox_layout(window_w, window_h, content_w, content_h);

    const raylib::Rectangle src{0.0f, 0.0f, static_cast<float>(content_w),
                                -static_cast<float>(content_h)};
    afterhours::draw_texture_pro(mainRT.texture(), src, layout.dst,
                                 {0.0f, 0.0f}, 0.0f, raylib::WHITE);
  }
};

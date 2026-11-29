#include "preload.h"

#include <iostream>
#include <sstream>
#include <vector>

#include "log.h"
#include "rl.h"

#include "input_mapping.h"
#include "settings.h"
#include <afterhours/src/plugins/color.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/plugins/ui/theme.h>

using namespace afterhours;

static void load_gamepad_mappings() {
  std::ifstream ifs(
      files::get_resource_path("", "gamecontrollerdb.txt").string().c_str());
  if (!ifs.is_open()) {
    log_warn("failed to load game controller db");
    return;
  }
  std::stringstream buffer;
  buffer << ifs.rdbuf();
  input::set_gamepad_mappings(buffer.str().c_str());
}

Preload::Preload() {}

Preload &Preload::init(const char *title, bool headless) {
  files::init("Prime Pressure", "resources");

  int width = Settings::get().get_screen_width();
  int height = Settings::get().get_screen_height();

  if (headless) {
    // Hidden GLFW window: same GL context and frame loop as windowed,
    // no visible window. Must be set before InitWindow.
    raylib::SetConfigFlags(raylib::FLAG_WINDOW_HIDDEN);
  }
  raylib::InitWindow(width, height, title);
  raylib::SetWindowSize(width, height);
  raylib::SetWindowState(raylib::FLAG_WINDOW_RESIZABLE);

  raylib::TraceLogLevel logLevel = raylib::LOG_ERROR;
  raylib::SetTraceLogLevel(logLevel);
  raylib::SetTargetFPS(200);

  raylib::SetAudioStreamBufferSizeDefault(4096);
  raylib::InitAudioDevice();
  if (!raylib::IsAudioDeviceReady()) {
    log_warn("audio device not ready; continuing without audio");
  }
  raylib::SetMasterVolume(1.f);

  raylib::SetExitKey(0);

  load_gamepad_mappings();

  return *this;
}

Preload &Preload::make_singleton() {
  auto &sophie = EntityHelper::createEntity();
  {
    input::add_singleton_components(sophie, get_mapping());
    window_manager::add_singleton_components(sophie, 200);
    // Creates the root UI entity + UI singletons (UIContext, FontManager,
    // TextMeasureCache, UIEntityMappingCache, DragGroupState, AutoLayoutRoot,
    // fullscreen UIComponent). Replaces add_singleton_components, which was
    // removed upstream in 128dbaa.
    ui::init_ui_plugin<InputAction>();

    ui::imm::ThemeDefaults::get()
        .set_theme_color(ui::Theme::Usage::Primary, colors::UI_GREEN)
        .set_theme_color(ui::Theme::Usage::Error, colors::UI_RED)
        .set_theme_color(ui::Theme::Usage::Font, colors::UI_WHITE)
        .set_theme_color(ui::Theme::Usage::Background, colors::UI_BLACK)
        .set_theme_color(ui::Theme::Usage::Secondary, raylib::YELLOW)
        .set_theme_color(ui::Theme::Usage::Accent, raylib::GREEN);
  }
  return *this;
}

Preload::~Preload() {
  if (raylib::IsAudioDeviceReady()) {
    raylib::CloseAudioDevice();
  }
  if (raylib::IsWindowReady()) {
    raylib::CloseWindow();
  }
}

#include "game.h"

#include <afterhours/src/plugins/animation.h>
#include <afterhours/src/plugins/files.h>
#include <afterhours/src/random_engine.h>
#include <afterhours/src/plugins/timer.h>
#include <afterhours/src/plugins/toast.h>
#include <afterhours/src/plugin.h>

#include <chrono>
#include <random>
#include <thread>

#include "components.h"
#include "input_mapping.h"
#include "input_wrapper.h"
#include "log.h"
#include "preload.h"
#include "render_backend.h"
#include "render_views.h"
#include "settings.h"
#include "systems/BoxItemSystem.h"
#include "systems/GrabItemSystem.h"
#include "systems/ManageConveyorItemsSystem.h"
#include "systems/ProcessBoxingInputSystem.h"
#include "systems/ProcessReadyStampSystem.h"
#include "systems/ProcessTypingInputSystem.h"
#include "systems/RenderDebugOverlaySystem.h"
#include "systems/RenderOrders.h"
#include "systems/RenderRenderTextureSystem.h"
#include "systems/RenderSystemHelpers.h"
#include "systems/RenderTypingBufferSystem.h"
#include "systems/SpawnConveyorItemsSystem.h"
#include "systems/SpawnItemsSystem.h"
#include "systems/TestFrameBeginSystem.h"
#include "systems/TestSystem.h"
#include "systems/UpdateRenderTextureSystem.h"
#include "systems/UpdateShippingAnimationSystem.h"
#include "systems/order_systems.h"
#include "testing/test_input.h"
#include "testing/test_macros.h"
#include "testing/tests/all_tests.h"

// Afterhours library plugins. Installed in both game() and run_test()
// so tests exercise the exact plugin configuration the game runs with.
// With no timers, motion tracks, or toasts pushed, all three are
// no-ops; they exist so game code can use HasTimer, motion::Track,
// and toast pushes without further wiring.
void install_afterhours_plugins(afterhours::SystemManager &systems) {
    afterhours::PluginContext(systems)
        .use(afterhours::TimerPlugin{})
        .use(afterhours::AnimationPlugin{})
        .use(afterhours::ToastPlugin<InputAction>{});
}

bool running = true;
afterhours::RenderTarget mainRT;
afterhours::RenderTarget screenRT;
raylib::Font uiFont;

namespace {
struct RenderTargetCleanup {
    ~RenderTargetCleanup() {
        mainRT.reset();
        screenRT.reset();
    }
};
}  // namespace

void game() {
    RenderTargetCleanup rt_cleanup;
    // Production variety: a fresh random_device seed every launch.
    afterhours::RandomEngine::get().set_seed(
        static_cast<std::uint32_t>(std::random_device{}()));
    mainRT.ensure(Settings::get().get_screen_width(),
                  Settings::get().get_screen_height());
    screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());
    uiFont = afterhours::load_font_from_file(
        afterhours::files::get_resource_path("fonts", "Gaegu-Bold.ttf")
            .string()
            .c_str());

    afterhours::SystemManager systems;

    {
        afterhours::window_manager::enforce_singletons(systems);
        afterhours::ui::enforce_singletons<InputAction>(systems);
        afterhours::input::enforce_singletons(systems);
        install_afterhours_plugins(systems);
    }

    {
        // Create singleton entities for TypingBuffer, OrderQueue, ActiveView,
        // SelectedOrder, and ActiveOrder
        afterhours::Entity &typing_buffer_entity =
            afterhours::EntityHelper::createEntity();
        typing_buffer_entity.addComponent<TypingBuffer>();
        afterhours::EntityHelper::registerSingleton<TypingBuffer>(
            typing_buffer_entity);

        // OrderQueue singleton no longer needed - using OrderSlot components
        // instead

        afterhours::Entity &active_view_entity =
            afterhours::EntityHelper::createEntity();
        active_view_entity.addComponent<ActiveView>();
        afterhours::EntityHelper::registerSingleton<ActiveView>(
            active_view_entity);

        afterhours::Entity &selected_order_entity =
            afterhours::EntityHelper::createEntity();
        selected_order_entity.addComponent<SelectedOrder>();
        afterhours::EntityHelper::registerSingleton<SelectedOrder>(
            selected_order_entity);

        afterhours::Entity &active_order_entity =
            afterhours::EntityHelper::createEntity();
        active_order_entity.addComponent<ActiveOrder>();
        afterhours::EntityHelper::registerSingleton<ActiveOrder>(
            active_order_entity);

        afterhours::Entity &boxing_progress_entity =
            afterhours::EntityHelper::createEntity();
        boxing_progress_entity.addComponent<BoxingProgress>();
        afterhours::EntityHelper::registerSingleton<BoxingProgress>(
            boxing_progress_entity);

        afterhours::Entity &shipping_animation_entity =
            afterhours::EntityHelper::createEntity();
        shipping_animation_entity.addComponent<ShippingAnimation>();
        afterhours::EntityHelper::registerSingleton<ShippingAnimation>(
            shipping_animation_entity);

        afterhours::Entity &debug_overlay_entity =
            afterhours::EntityHelper::createEntity();
        debug_overlay_entity.addComponent<DebugOverlay>();
        afterhours::EntityHelper::registerSingleton<DebugOverlay>(
            debug_overlay_entity);

        afterhours::Entity &box_entity =
            afterhours::EntityHelper::createEntity();
        Box &box = box_entity.addComponent<Box>();
        box.capacity = 10;
        box_entity.enableTag(GameTag::IsBox);
    }

    TestSystem *test_system_ptr = nullptr;

    {
        afterhours::input::register_update_systems(systems);
        afterhours::window_manager::register_update_systems(systems);

        systems.register_update_system(
            std::make_unique<TestFrameBeginSystem>());
        systems.register_update_system(std::make_unique<SpawnItemsSystem>());
        systems.register_update_system(
            std::make_unique<ManageInProgressOrderTagSystem>());
        systems.register_update_system(
            std::make_unique<ManageSelectedOrderTagSystem>());
        systems.register_update_system(
            std::make_unique<GenerateOrdersSystem>());
        systems.register_update_system(
            std::make_unique<ProcessOrderSelectionSystem>());
        systems.register_update_system(
            std::make_unique<ProcessOrderTabbingSystem>());
        systems.register_update_system(
            std::make_unique<ProcessReadyStampSystem>());
        systems.register_update_system(
            std::make_unique<SpawnConveyorItemsSystem>());
        systems.register_update_system(
            std::make_unique<ProcessTypingInputSystem>());
        systems.register_update_system(
            std::make_unique<ProcessBoxingInputSystem>());
        systems.register_update_system(
            std::make_unique<UpdateShippingAnimationSystem>());
        systems.register_update_system(
            std::make_unique<CleanupCompletedOrdersSystem>());
        systems.register_update_system(
            std::make_unique<MatchItemToOrderSystem>());
        systems.register_update_system(
            std::make_unique<ManageConveyorItemsSystem>());
        systems.register_update_system(std::make_unique<GrabItemSystem>());
        systems.register_update_system(std::make_unique<BoxItemSystem>());
        // New order workflow systems
        systems.register_update_system(
            std::make_unique<ManageOrderMicrostateTagsSystem>());
        systems.register_update_system(
            std::make_unique<ManageOrderMacrostateTagsSystem>());
        systems.register_update_system(
            std::make_unique<ValidateOrderStateTagsSystem>());
        systems.register_update_system(
            std::make_unique<UpdateOrderWorkflowSystem>());
        systems.register_update_system(
            std::make_unique<UpdateRenderTextureSystem>());

        auto test_system = std::make_unique<TestSystem>();
        test_system_ptr = test_system.get();
        systems.register_update_system(std::move(test_system));
    }

    {
        systems.register_render_system(
            std::make_unique<BeginWorldRenderSystem>());
        register_render_cutscene_systems(systems);
        register_render_computer_systems(systems);
        register_render_warehouse_systems(systems);
        register_render_boxing_systems(systems);
        systems.register_render_system(
            std::make_unique<RenderTypingBufferSystem>());
        systems.register_render_system(
            std::make_unique<RenderDebugOverlaySystem>());
        systems.register_render_system(
            std::make_unique<EndWorldRenderSystem>());
        systems.register_render_system(
            std::make_unique<BeginPostProcessingRenderSystem>());
        systems.register_render_system(
            std::make_unique<RenderRenderTextureSystem>());
        afterhours::ui::register_render_systems<InputAction>(
            systems, InputAction::ToggleUILayoutDebug);
        systems.register_render_system(std::make_unique<EndDrawingSystem>());
    }

    while (running && !afterhours::graphics::window_should_close()) {
        // ESC quits only when no order is selected. Checking selection
        // first matters: in test mode IsKeyPressed consumes the queued
        // press, so an unconditional check here would steal the ESC that
        // ProcessOrderSelectionSystem uses to deselect.
        if (!get_singleton_as<SelectedOrder>()
                 .order_id.order_id.has_value() &&
            game_input::IsKeyPressed(raylib::KEY_ESCAPE)) {
            running = false;
        }
        if (game_input::IsKeyPressed(raylib::KEY_F1)) {
            DebugOverlay &debug_overlay = get_singleton_as<DebugOverlay>();
            debug_overlay.enabled = !debug_overlay.enabled;
        }
        float dt = afterhours::graphics::get_frame_time();
        systems.run(dt);

        if (test_system_ptr && test_system_ptr->is_complete()) {
            std::string error = test_system_ptr->get_error();
            if (!error.empty()) {
                std::cout << "Test '" << test_system_ptr->get_test_name()
                          << "' failed: " << error << std::endl;
                running = false;
            } else {
                std::cout << "Test '" << test_system_ptr->get_test_name()
                          << "' passed!" << std::endl;
                running = false;
            }
        }
    }
}

int run_test(const std::string &test_name, bool slow_mode) {
    log_info("run_test: Starting test '{}'", test_name);
    TestRegistry &registry = TestRegistry::get();
    auto it = registry.tests.find(test_name);
    if (it == registry.tests.end()) {
        std::cout << "Test '" << test_name << "' failed: not found"
                  << std::endl;
        return 2;
    }

    test_input::slow_test_mode = slow_mode;
    // Tests: fixed seed, so generated orders are identical every run
    // and failures are reproducible instead of draw-dependent.
    afterhours::RandomEngine::get().set_seed("prime_pressure_test");
    running = true;

    RenderTargetCleanup rt_cleanup;
    mainRT.ensure(Settings::get().get_screen_width(),
                  Settings::get().get_screen_height());
    screenRT.ensure(Settings::get().get_screen_width(),
                    Settings::get().get_screen_height());
    uiFont = afterhours::load_font_from_file(
        afterhours::files::get_resource_path("fonts", "Gaegu-Bold.ttf")
            .string()
            .c_str());

    afterhours::SystemManager systems;

    {
        afterhours::window_manager::enforce_singletons(systems);
        afterhours::ui::enforce_singletons<InputAction>(systems);
        afterhours::input::enforce_singletons(systems);
        install_afterhours_plugins(systems);
    }

    {
        afterhours::Entity &typing_buffer_entity =
            afterhours::EntityHelper::createEntity();
        typing_buffer_entity.addComponent<TypingBuffer>();
        afterhours::EntityHelper::registerSingleton<TypingBuffer>(
            typing_buffer_entity);

        afterhours::Entity &active_view_entity =
            afterhours::EntityHelper::createEntity();
        active_view_entity.addComponent<ActiveView>();
        afterhours::EntityHelper::registerSingleton<ActiveView>(
            active_view_entity);

        afterhours::Entity &selected_order_entity =
            afterhours::EntityHelper::createEntity();
        selected_order_entity.addComponent<SelectedOrder>();
        afterhours::EntityHelper::registerSingleton<SelectedOrder>(
            selected_order_entity);

        afterhours::Entity &active_order_entity =
            afterhours::EntityHelper::createEntity();
        active_order_entity.addComponent<ActiveOrder>();
        afterhours::EntityHelper::registerSingleton<ActiveOrder>(
            active_order_entity);

        afterhours::Entity &boxing_progress_entity =
            afterhours::EntityHelper::createEntity();
        boxing_progress_entity.addComponent<BoxingProgress>();
        afterhours::EntityHelper::registerSingleton<BoxingProgress>(
            boxing_progress_entity);

        afterhours::Entity &shipping_animation_entity =
            afterhours::EntityHelper::createEntity();
        shipping_animation_entity.addComponent<ShippingAnimation>();
        afterhours::EntityHelper::registerSingleton<ShippingAnimation>(
            shipping_animation_entity);

        afterhours::Entity &debug_overlay_entity =
            afterhours::EntityHelper::createEntity();
        debug_overlay_entity.addComponent<DebugOverlay>();
        afterhours::EntityHelper::registerSingleton<DebugOverlay>(
            debug_overlay_entity);

        afterhours::Entity &box_entity =
            afterhours::EntityHelper::createEntity();
        Box &box = box_entity.addComponent<Box>();
        box.capacity = 10;
        box_entity.enableTag(GameTag::IsBox);
    }

    TestSystem *test_system_ptr = nullptr;

    {
        afterhours::input::register_update_systems(systems);
        afterhours::window_manager::register_update_systems(systems);

        systems.register_update_system(
            std::make_unique<TestFrameBeginSystem>());
        systems.register_update_system(std::make_unique<SpawnItemsSystem>());
        systems.register_update_system(
            std::make_unique<ManageInProgressOrderTagSystem>());
        systems.register_update_system(
            std::make_unique<ManageSelectedOrderTagSystem>());
        systems.register_update_system(
            std::make_unique<GenerateOrdersSystem>());
        systems.register_update_system(
            std::make_unique<ProcessOrderSelectionSystem>());
        systems.register_update_system(
            std::make_unique<ProcessOrderTabbingSystem>());
        systems.register_update_system(
            std::make_unique<ProcessReadyStampSystem>());
        systems.register_update_system(
            std::make_unique<SpawnConveyorItemsSystem>());
        systems.register_update_system(
            std::make_unique<ProcessTypingInputSystem>());
        systems.register_update_system(
            std::make_unique<ProcessBoxingInputSystem>());
        systems.register_update_system(
            std::make_unique<ManageOrderMicrostateTagsSystem>());
        systems.register_update_system(
            std::make_unique<ManageOrderMacrostateTagsSystem>());
        systems.register_update_system(
            std::make_unique<ValidateOrderStateTagsSystem>());
        systems.register_update_system(
            std::make_unique<UpdateOrderWorkflowSystem>());
        systems.register_update_system(
            std::make_unique<UpdateShippingAnimationSystem>());
        systems.register_update_system(
            std::make_unique<CleanupCompletedOrdersSystem>());
        systems.register_update_system(
            std::make_unique<MatchItemToOrderSystem>());
        systems.register_update_system(
            std::make_unique<ManageConveyorItemsSystem>());
        systems.register_update_system(std::make_unique<GrabItemSystem>());
        systems.register_update_system(std::make_unique<BoxItemSystem>());
        systems.register_update_system(
            std::make_unique<UpdateRenderTextureSystem>());

        log_info("Test systems registered, running test...");

        auto test_system = std::make_unique<TestSystem>();
        test_system_ptr = test_system.get();
        systems.register_update_system(std::move(test_system));
    }

    {
        systems.register_render_system(
            std::make_unique<BeginWorldRenderSystem>());
        register_render_cutscene_systems(systems);
        register_render_computer_systems(systems);
        register_render_warehouse_systems(systems);
        register_render_boxing_systems(systems);
        systems.register_render_system(
            std::make_unique<RenderTypingBufferSystem>());
        systems.register_render_system(
            std::make_unique<RenderDebugOverlaySystem>());
        systems.register_render_system(
            std::make_unique<EndWorldRenderSystem>());
        systems.register_render_system(
            std::make_unique<BeginPostProcessingRenderSystem>());
        systems.register_render_system(
            std::make_unique<RenderRenderTextureSystem>());
        afterhours::ui::register_render_systems<InputAction>(
            systems, InputAction::ToggleUILayoutDebug);
        systems.register_render_system(std::make_unique<EndDrawingSystem>());
    }

    TestApp test = it->second();
    test_system_ptr->set_test(test_name, std::move(test));

    while (running && !afterhours::graphics::window_should_close()) {
        if (!get_singleton_as<SelectedOrder>()
                 .order_id.order_id.has_value() &&
            game_input::IsKeyPressed(raylib::KEY_ESCAPE)) {
            running = false;
        }
        if (game_input::IsKeyPressed(raylib::KEY_F1)) {
            DebugOverlay &debug_overlay = get_singleton_as<DebugOverlay>();
            debug_overlay.enabled = !debug_overlay.enabled;
        }
        float dt = afterhours::graphics::get_frame_time();
        systems.run(dt);

        if (test_input::slow_test_mode) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        if (test_system_ptr && test_system_ptr->is_complete()) {
            std::string error = test_system_ptr->get_error();
            if (!error.empty()) {
                std::cout << "Test '" << test_system_ptr->get_test_name()
                          << "' failed: " << error << std::endl;
                running = false;
                return 1;
            } else {
                std::cout << "Test '" << test_system_ptr->get_test_name()
                          << "' passed!" << std::endl;
                running = false;
                return 0;
            }
        }
    }

    // If we exited the loop without a result, that's a failure.
    std::cout << "Test '" << test_name
              << "' failed: runner exited without completion" << std::endl;
    return 1;
}

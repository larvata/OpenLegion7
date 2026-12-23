cmake_minimum_required(VERSION 3.24)
project(legion LANGUAGES CXX)
set(CMAKE_COMPILE_WARNING_AS_ERROR ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()
add_library(legion_core STATIC source/core/fog.cpp source/core/battlefield.cpp source/core/mission_loop.cpp source/core/mission_runtime.cpp source/core/save_game.cpp source/core/save_state.cpp source/core/mission_step.cpp source/core/map_editor.cpp source/core/screen_capture.cpp source/core/computer_base.cpp source/core/battle_cards.cpp source/core/power_up.cpp source/core/player_controls.cpp source/core/placement.cpp source/core/building_controls.cpp source/core/emplacement.cpp source/core/projectile.cpp source/core/damage.cpp source/core/removal.cpp source/core/demolition.cpp source/core/direction.cpp source/core/unit_draw.cpp source/core/unit_update.cpp source/core/carrier.cpp source/core/weapon.cpp source/core/retreat.cpp source/core/ground_path.cpp source/core/ground_motion.cpp source/core/state_checksum.cpp source/core/crt_format.cpp source/core/fire.cpp source/core/draw_list.cpp source/core/object_frame.cpp source/core/objects.cpp source/core/game_tables.cpp source/core/networks.cpp source/core/random.cpp source/core/files.cpp source/core/map.cpp source/core/map_start.cpp source/core/mission_start.cpp source/core/mission_input.cpp source/core/mission_teams.cpp source/core/mission_commands.cpp source/core/vehicles.cpp source/core/ai.cpp source/core/buildings.cpp source/core/loading_display.cpp source/core/mission_palette.cpp source/core/tiles.cpp source/core/panels.cpp source/core/mission.cpp
    source/core/mission_effects.cpp source/core/music_playback.cpp source/core/tracker.cpp source/core/xm.cpp source/core/wave_output.cpp source/core/siege.cpp source/core/effects.cpp source/core/sample.cpp source/core/mixer.cpp source/core/menu.cpp source/core/front_menu.cpp source/core/mission_options.cpp source/core/front_startup.cpp source/core/mission_flow.cpp source/core/menu_movies.cpp source/core/ws1.cpp source/core/sprite.cpp source/core/bitmap.cpp source/core/briefing.cpp source/core/briefing_flow.cpp source/core/game_text.cpp)
target_include_directories(legion_core PUBLIC source/core)
target_compile_features(legion_core PUBLIC cxx_std_20)

option(LEGION_SDL3 "Build the SDL3 executable" ON)
if(LEGION_SDL3)
    find_package(SDL3 CONFIG REQUIRED)
    add_executable(legion source/sdl3/main.cpp source/sdl3/mission_window.cpp source/sdl3/mission_events.cpp source/sdl3/data_path.cpp checks/verify.cpp checks/launch_loop.cpp checks/mission_loop.cpp checks/mission_step.cpp checks/device_audio.cpp checks/window_input.cpp checks/display_queue.cpp checks/gameplay_audio.cpp checks/site_search.cpp checks/screen_capture.cpp checks/map_editor.cpp checks/computer_cards.cpp checks/blast_queue.cpp checks/overrun.cpp checks/surface_commands.cpp checks/player_list.cpp checks/computer_base.cpp checks/occupancy.cpp checks/order_alias.cpp checks/industry.cpp checks/carrier.cpp checks/battle_cards.cpp checks/focus_restore.cpp checks/movie_audio.cpp checks/mission_clear.cpp checks/mission_flow.cpp checks/mission_options.cpp checks/player_controls.cpp checks/demolition.cpp checks/weapon.cpp checks/ray.cpp checks/removal.cpp checks/fire_span.cpp checks/fragments.cpp checks/particle_light.cpp checks/projectile.cpp checks/effect_motion.cpp checks/effect_lifetime.cpp checks/early_effect.cpp checks/emplacement.cpp checks/repair.cpp checks/ground_motion.cpp checks/ground_path.cpp checks/production.cpp checks/front_menu.cpp checks/menu.cpp checks/save.cpp checks/language.cpp checks/live_loop.cpp checks/unit_draw.cpp checks/state_checksum.cpp checks/startup.cpp checks/ai.cpp checks/objects.cpp checks/tables.cpp checks/map.cpp checks/assets.cpp checks/ws1.cpp checks/mixer.cpp checks/samples.cpp checks/xm.cpp checks/tracker.cpp checks/soundtrack.cpp)
    target_include_directories(legion PRIVATE checks)
    target_link_libraries(legion PRIVATE legion_core SDL3::SDL3)
    enable_testing()
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME check-executable-survey COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/executable_survey.py ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-rng COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/probe.py $<TARGET_FILE:legion>)
    add_test(NAME check-object-frames COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/object_frames.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-objects COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/objects.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-ai COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/ai.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-startup COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/startup.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-step COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_step.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-boot-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/boot_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --sound)
    add_test(NAME check-boot-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/boot_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-resume-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/resume_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-launch-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/launch_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-jive-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/launch_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --jive)
    add_test(NAME check-jive-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/jive_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        G13 G5 G8 B5 G14)
    add_test(NAME check-device-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/device_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-window-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-window-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-edge-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        blocked formation indoor corner fog)
    add_test(NAME check-building-drag COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        hq-clipped hq-visible health power primary-wall enemy-wall enemy-power)
    add_test(NAME check-panel-drag COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        pinned pinned-empty lost-unit)
    add_test(NAME check-indoor-window COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        work generator display sent packet queue cleared resource reloc beyond text counters gap)
    add_test(NAME check-indoor-scroll COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        mapcy effect dependency allocation description)
    add_test(NAME check-window-input COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/window_input.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-display-queue COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/display_queue.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-transition-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/transition_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-play-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/play_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-gameplay-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/gameplay_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-site-search COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/site_search.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-screen-capture COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/screen_capture.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-map-editor COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/map_editor.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-computer-cards COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/computer_cards.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-blast-queue COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/blast_queue.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-overrun COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/overrun.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-surface-commands COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/surface_commands.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-player-list COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/player_list.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-computer-base COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/computer_base.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-occupancy COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/occupancy.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-order-alias COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/order_alias.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-industry COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/industry.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-carrier COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/carrier.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-battle-cards COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/battle_cards.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-power-up COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/battle_cards.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --pickups)
    add_test(NAME check-focus-restore COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/focus_restore.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-movie-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/movie_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-next-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/next_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        G11 G4 B1)
    add_test(NAME check-next-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/next_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        G8 B2 B4 B12)
    option(LEGION_TRANSITION_TESTS "Compare every mission-to-mission victory transition" OFF)
    if(LEGION_TRANSITION_TESTS)
        foreach(side G B)
            foreach(number RANGE 1 14)
                add_test(NAME transition-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/next_loop.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number})
                add_test(NAME transition-audio-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/next_audio.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number})
                set_tests_properties(transition-${side}${number} transition-audio-${side}${number}
                    PROPERTIES LABELS transitions)
            endforeach()
        endforeach()
    endif()
    add_test(NAME check-victory-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/victory_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-victory-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/victory_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-clear COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_clear.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-restart-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/restart_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-flow COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_flow.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-options COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_options.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-player-chat COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/player_chat.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-orders-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/orders_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-group-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/player_controls.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata blocked)
    add_test(NAME check-indoor-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/player_controls.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata indoor)
    add_test(NAME check-player-controls COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/player_controls.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-demolition COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/demolition.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-weapon COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/weapon.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-ray COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/ray.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-removal COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/removal.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-fire-span COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/fire_span.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-fragments COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/fragments.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-particle-light COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/particle_light.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-projectile COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/projectile.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-shots COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/projectile.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --shots)
    add_test(NAME check-stray-shots COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/projectile.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --edges)
    add_test(NAME check-special-effects COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/projectile.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --special)
    add_test(NAME check-early-effect COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/early_effect.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-effect-lifetime COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/effect_lifetime.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-effect-motion COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/effect_motion.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-emplacement COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/emplacement.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-repair COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/repair.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-ground-motion COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/ground_motion.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-ground-path COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/ground_path.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-production COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/production.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-front-menu COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/front_menu.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-data-path COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/data_path.py $<TARGET_FILE:legion>)
    add_test(NAME window-launch COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/launch.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-opening-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/opening_audio.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-front-startup COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/front_startup.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-menu COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/menu.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-slot-startup COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/slot_startup.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-switch-slot COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/switch_slot.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        B15:0 G2:0)
    add_test(NAME check-profile-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/profile_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        G1 B15 G4 B2)
    add_test(NAME check-profile-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/profile_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        G6-west G6-balance G13-metal)
    add_test(NAME check-save-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/save_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        B15:0 G2:0 G1:0 G4:0 B2:2)
    add_test(NAME check-save COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/save.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-language COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/language.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-live-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/live_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-campaign-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/campaign_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-campaign-orders COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/campaign_orders.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata
        G6:7:160 B7:4:560)
    option(LEGION_LONG_ORDER_TESTS "Replay campaign orders, sound, saves, settings and alternate text on all 30 missions" OFF)
    if(LEGION_LONG_ORDER_TESTS)
        foreach(roll RANGE 3 6)
            add_test(NAME placement-G13-${roll} COMMAND ${Python3_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/checks/jive_orders.py $<TARGET_FILE:legion>
                ${PROJECT_SOURCE_DIR}/gamedata G13 --roll ${roll})
            set_tests_properties(placement-G13-${roll} PROPERTIES LABELS placement)
        endforeach()
        foreach(replay IN ITEMS G9-air G9-air-group G13-key B4-gap B4-message G14-vent)
            add_test(NAME profile-orders-${replay} COMMAND ${Python3_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/checks/profile_orders.py
                $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${replay})
            set_tests_properties(profile-orders-${replay} PROPERTIES LABELS profile-orders)
        endforeach()
        foreach(side G B)
            foreach(number RANGE 1 15)
                add_test(NAME save-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/save_orders.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number}:0)
                set_tests_properties(save-${side}${number} PROPERTIES LABELS save-orders)
                add_test(NAME switch-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/switch_slot.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number}:0)
                set_tests_properties(switch-${side}${number} PROPERTIES LABELS switch-slots)
                add_test(NAME profile-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/profile_loop.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number})
                set_tests_properties(profile-${side}${number} PROPERTIES LABELS profiles)
                add_test(NAME alternate-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/jive_orders.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number})
                set_tests_properties(alternate-${side}${number} PROPERTIES LABELS alternate)
                add_test(NAME sound-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/campaign_audio.py
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number}:0)
                set_tests_properties(sound-${side}${number} PROPERTIES LABELS sound-orders)
                foreach(variant RANGE 0 7)
                    add_test(NAME orders-${side}${number}-${variant} COMMAND ${Python3_EXECUTABLE}
                        ${PROJECT_SOURCE_DIR}/checks/campaign_orders.py
                        $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number}:${variant})
                    set_tests_properties(orders-${side}${number}-${variant} PROPERTIES LABELS long-orders)
                endforeach()
            endforeach()
        endforeach()
    endif()
    option(LEGION_EXTENDED_TESTS "Compare every campaign through exit or 4800 iterations" OFF)
    if(LEGION_EXTENDED_TESTS)
        foreach(side G B)
            foreach(number RANGE 1 15)
                add_test(NAME campaign-${side}${number} COMMAND ${Python3_EXECUTABLE}
                    ${PROJECT_SOURCE_DIR}/checks/campaign_loop.py --extended
                    $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata ${side}${number})
                set_tests_properties(campaign-${side}${number} PROPERTIES LABELS extended)
            endforeach()
        endforeach()
    endif()
    add_test(NAME check-field-loop COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/field_loop.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-unit-draw COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/unit_draw.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-state-checksum COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/state_checksum.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-reset COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_reset.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-loading COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/loading.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-tables COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/tables.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --mission-audio)
    add_test(NAME audio-mission COMMAND legion --smoke-mission-music G5 3 ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME audio-position COMMAND legion --mission-effect 8 44 38 ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME audio-countdown COMMAND legion --mission-countdown ${PROJECT_SOURCE_DIR}/gamedata)
    set_tests_properties(audio-countdown audio-position audio-mission PROPERTIES ENVIRONMENT "SDL_AUDIO_DRIVER=dummy")
    add_test(NAME check-wave-formats COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/wave_formats.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-menu-audio COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --menu-audio)
    add_test(NAME check-soundtrack COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --soundtrack)
    add_test(NAME check-scalar-tracker COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --scalar-tracker)
    add_test(NAME check-tracker COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata --tracker)
    add_test(NAME check-xm-heap COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm_heap.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-xm COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/xm.py $<TARGET_FILE:legion>)
    add_test(NAME check-samples COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/samples.py $<TARGET_FILE:legion>)
    add_test(NAME check-mixer COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mixer.py $<TARGET_FILE:legion>)
    add_test(NAME check-ws1 COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/ws1.py $<TARGET_FILE:legion>)
    add_test(NAME check-map COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/map.py $<TARGET_FILE:legion>)
    add_test(NAME check-panels COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/panels.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-tiles COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/tiles.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-mission-palette COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/mission_palette.py $<TARGET_FILE:legion> ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME check-assets COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/assets.py $<TARGET_FILE:legion>)
    add_test(NAME audio-click COMMAND legion --menu-click ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME audio-xm COMMAND legion --smoke-xm Anim/INTRO.XM ${PROJECT_SOURCE_DIR}/gamedata)
    set_tests_properties(audio-click audio-xm PROPERTIES ENVIRONMENT "SDL_AUDIO_DRIVER=dummy")
    add_test(NAME window-logo COMMAND legion --smoke-window ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-resize COMMAND legion --smoke-resize ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-good COMMAND legion --smoke-briefing G1 ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-bad COMMAND legion --smoke-briefing B5 ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-title-menu COMMAND legion --smoke-title-menu ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-menu COMMAND legion --smoke-menu ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-cinematic COMMAND legion --smoke-cinematic ANIM01C ${PROJECT_SOURCE_DIR}/gamedata)
    add_test(NAME window-mission COMMAND legion --smoke-mission G11 ${PROJECT_SOURCE_DIR}/gamedata)
    set_tests_properties(window-mission window-cinematic window-title-menu window-menu window-logo window-resize window-good window-bad PROPERTIES ENVIRONMENT "SDL_VIDEO_DRIVER=dummy")
    add_test(NAME check-verification-catalog COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/verification.py $<TARGET_FILE:legion> ${CMAKE_BINARY_DIR})
    add_test(NAME check-mutation-catalog COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/scripts/mutate.py --catalog ${CMAKE_BINARY_DIR})
    add_test(NAME core-headers COMMAND ${Python3_EXECUTABLE}
        ${PROJECT_SOURCE_DIR}/checks/core_headers.py)
    include(checks/gates.cmake)
endif()

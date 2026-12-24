# NamNam PC simulator (PLAYBOOK §14): renders the embedded specimens with the real widget code and LVGL.
#
#   npm run sim                         configure, build, write PNGs to ui-embedded/sim/out (tools/sim/sim.mjs)
#   -DNN_LVGL_DIR=<lvgl checkout>       use a local LVGL instead of downloading NN_LVGL_VERSION
cmake_minimum_required(VERSION 3.16)
project(nn_sim C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(NN_LVGL_VERSION v9.6.0 CACHE STRING "LVGL release to build against (PLAYBOOK §13)")
set(NN_LVGL_DIR "" CACHE PATH "Local LVGL checkout; empty downloads NN_LVGL_VERSION")

# LVGL: our lv_conf.h; no demos, examples, ThorVG (C++) or install rules.
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/lv_conf.h CACHE PATH "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)

if(NN_LVGL_DIR)
    add_subdirectory(${NN_LVGL_DIR} ${CMAKE_BINARY_DIR}/lvgl EXCLUDE_FROM_ALL)
    set(nn_lvgl_source_dir "${NN_LVGL_DIR}")
else()
    include(FetchContent)
    FetchContent_Declare(lvgl
        GIT_REPOSITORY https://github.com/lvgl/lvgl.git
        GIT_TAG ${NN_LVGL_VERSION}
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE)
    FetchContent_MakeAvailable(lvgl)
    set(nn_lvgl_source_dir "${lvgl_SOURCE_DIR}")
endif()

# Let the QR reference check use the source actually configured for the simulator.
file(WRITE "${CMAKE_BINARY_DIR}/lvgl-source.txt" "${nn_lvgl_source_dir}\n")

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. ${CMAKE_BINARY_DIR}/namnam_ui)

add_executable(nn_sim main.c sim_media.c sim_media_video.c sim_caro.c sim_game.c sim_chatbot.c sim_parity.c sim_png.c sim_home.c nn_mock_hal.c)
add_executable(nn_test test_widgets.c)
add_executable(nn_test_player test_player.c test_media_lifetime.c test_media_video.c test_press.c test_scroll.c test_caro.c test_game.c test_game_memory.c)
add_executable(nn_test_modules test_modules.c)
add_executable(nn_test_home test_home.c nn_mock_hal.c)
add_executable(nn_test_chatbot test_chatbot.c)
foreach(target nn_sim nn_test nn_test_player nn_test_modules nn_test_home nn_test_chatbot)
    target_link_libraries(${target} PRIVATE namnam_ui)
    if(MSVC)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()

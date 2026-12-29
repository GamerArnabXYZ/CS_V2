cmake_minimum_required(VERSION 3.10)
project(CraftSprint)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

option(CRAFTSPRINT_DEBUG_LAB "Enable hidden Experimental Debug Lab bridge" OFF)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})
file(GLOB_RECURSE ENGINE_SOURCES "engine/*.cpp")
# Explicitly include newly added engine sources in already-configured platform builds.
list(APPEND ENGINE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/engine/world/BlockTextureLibrary.cpp")
list(REMOVE_DUPLICATES ENGINE_SOURCES)

if(CRAFTSPRINT_DEBUG_LAB)
    add_definitions(-DCRAFTSPRINT_DEBUG_LAB=1)
endif()

if(EMSCRIPTEN)
    add_executable(craftsprint ${ENGINE_SOURCES}
        "platform/android/app/src/main/cpp/jni_bridge.cpp")
    set_target_properties(craftsprint PROPERTIES OUTPUT_NAME "craftsprint" SUFFIX ".js")
    target_compile_options(craftsprint PRIVATE "-fno-exceptions" "-fno-rtti" "-O2")
    target_link_options(craftsprint PRIVATE
        "-sUSE_WEBGL2=0" "-sFULL_ES2=1" "-sWASM=1" "-sLEGACY_VM_SUPPORT=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_FUNCTIONS=['_start_game','_handle_swipe','_stop_game','_restart_game','_debug_build_enabled','_debug_version_tap','_debug_set_enabled','_debug_is_enabled','_debug_select_lab','_debug_get_selected_lab','_debug_get_lab_status','_debug_get_fps','_debug_get_frame_time_ms','_debug_get_active_chunks','_debug_get_visible_faces','_debug_get_draw_calls','_debug_get_memory_kb','_debug_camera_adjust','_debug_camera_move','_debug_world_player_move','_debug_world_player_modes','_debug_world_player_vertical','_debug_world_player_jump','_debug_player_mode','_debug_player_sneak','_debug_player_slide','_debug_player_jump','_malloc','_free']"
        "-sEXPORTED_RUNTIME_METHODS=['ccall','cwrap','FS']"
        "-sNO_EXIT_RUNTIME=1" "-sDISABLE_EXCEPTION_CATCHING=1"
        "-sFILESYSTEM=1" "--embed-file=${CMAKE_SOURCE_DIR}/assets/player/arnix/model.glb@/assets/player/arnix/model.glb" "--embed-file=${CMAKE_SOURCE_DIR}/assets/player/arnix/arnix90.png@/assets/player/arnix/arnix90.png" "--embed-file=${CMAKE_SOURCE_DIR}/assets/player/arnix/gamerarnabxyz.png@/assets/player/arnix/gamerarnabxyz.png" "--embed-file=${CMAKE_SOURCE_DIR}/assets/player/arnix/fallback.png@/assets/player/arnix/fallback.png"
        "--embed-file=${CMAKE_SOURCE_DIR}/assets/blocks/textures@/assets/blocks/textures" "--no-entry" "-fno-exceptions" "-O3")
elseif(ANDROID)
    add_library(craftsprint SHARED ${ENGINE_SOURCES}
        "platform/android/app/src/main/cpp/jni_bridge.cpp")
    target_link_libraries(craftsprint GLESv2 log android)
else()
    # Host builds run logic-only tests; Android and Emscripten keep their own targets.
    if(BUILD_TESTING)
        add_subdirectory(tests)
    endif()
endif()

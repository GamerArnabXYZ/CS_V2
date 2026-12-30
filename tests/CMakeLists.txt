add_executable(craftsprint_native_tests native_gameplay_tests.cpp)
target_include_directories(craftsprint_native_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_native_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_native_tests COMMAND craftsprint_native_tests)

add_executable(craftsprint_gltf_tests
    gltf_asset_tests.cpp
    ../engine/assets/GltfAsset.cpp
    ../engine/assets/ImageDecoder.cpp
    ../engine/assets/PlayerModelAsset.cpp)
target_include_directories(craftsprint_gltf_tests PRIVATE ${PROJECT_SOURCE_DIR})
target_compile_definitions(craftsprint_gltf_tests PRIVATE CRAFTSPRINT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_gltf_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_gltf_tests COMMAND craftsprint_gltf_tests)

add_executable(craftsprint_animation_tests
    gltf_animation_tests.cpp
    ../engine/assets/GltfAsset.cpp
    ../engine/assets/GltfAnimation.cpp)
target_include_directories(craftsprint_animation_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_animation_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_animation_tests COMMAND craftsprint_animation_tests)

add_executable(craftsprint_image_tests
    image_decoder_tests.cpp
    ../engine/assets/ImageDecoder.cpp
    ../engine/assets/TextureAsset.cpp)
target_include_directories(craftsprint_image_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_image_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_image_tests COMMAND craftsprint_image_tests)

add_executable(craftsprint_node_hierarchy_tests
    gltf_node_hierarchy_tests.cpp
    ../engine/assets/GltfAsset.cpp
    ../engine/assets/GltfNodeHierarchy.cpp)
target_include_directories(craftsprint_node_hierarchy_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_node_hierarchy_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_node_hierarchy_tests COMMAND craftsprint_node_hierarchy_tests)

add_executable(craftsprint_ui_screen_tests
    ui_screen_manager_tests.cpp
    ../engine/ui/ScreenManager.cpp)
target_include_directories(craftsprint_ui_screen_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_ui_screen_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_ui_screen_tests COMMAND craftsprint_ui_screen_tests)

add_executable(craftsprint_world_core_tests
    world_core_tests.cpp
    ../engine/world/WorldSeed.cpp
    ../engine/world/TerrainGenerator.cpp
    ../engine/world/ChunkGenerator.cpp
    ../engine/world/RoutePlanner.cpp\n    ../engine/world/RouteTrackGenerator.cpp)
target_include_directories(craftsprint_world_core_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_world_core_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_world_core_tests COMMAND craftsprint_world_core_tests)

add_executable(craftsprint_voxel_mesher_tests
    voxel_mesher_tests.cpp
    ../engine/world/ChunkMesher.cpp)
target_include_directories(craftsprint_voxel_mesher_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_voxel_mesher_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_voxel_mesher_tests COMMAND craftsprint_voxel_mesher_tests)

add_executable(craftsprint_voxel_mesh_builder_tests
    voxel_mesh_builder_tests.cpp
    ../engine/world/ChunkMesher.cpp
    ../engine/world/VoxelMeshBuilder.cpp
    ../engine/world/BlockMaterialRegistry.cpp)
target_include_directories(craftsprint_voxel_mesh_builder_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_voxel_mesh_builder_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_voxel_mesh_builder_tests COMMAND craftsprint_voxel_mesh_builder_tests)

add_executable(craftsprint_block_material_registry_tests
    block_material_registry_tests.cpp
    ../engine/world/BlockMaterialRegistry.cpp)
target_include_directories(craftsprint_block_material_registry_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_block_material_registry_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_block_material_registry_tests COMMAND craftsprint_block_material_registry_tests)
 
add_executable(craftsprint_debug_manager_tests
    debug_manager_tests.cpp
    ../engine/debug/DebugManager.cpp)
target_include_directories(craftsprint_debug_manager_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_debug_manager_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_debug_manager_tests COMMAND craftsprint_debug_manager_tests)

add_executable(craftsprint_block_texture_library_tests
    block_texture_library_tests.cpp
    ../engine/world/BlockTextureLibrary.cpp
    ../engine/world/BlockMaterialRegistry.cpp
    ../engine/assets/ImageDecoder.cpp)
target_include_directories(craftsprint_block_texture_library_tests PRIVATE ${PROJECT_SOURCE_DIR})
target_compile_definitions(craftsprint_block_texture_library_tests PRIVATE CRAFTSPRINT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_block_texture_library_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_block_texture_library_tests COMMAND craftsprint_block_texture_library_tests)

add_executable(craftsprint_arnix_player_package_tests
    arnix_player_package_tests.cpp
    ../engine/assets/GltfAsset.cpp
    ../engine/assets/GltfAnimation.cpp
    ../engine/assets/GltfNodeHierarchy.cpp
    ../engine/assets/GltfAnimationPlayer.cpp)
target_include_directories(craftsprint_arnix_player_package_tests PRIVATE ${PROJECT_SOURCE_DIR})
target_compile_definitions(craftsprint_arnix_player_package_tests PRIVATE CRAFTSPRINT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_arnix_player_package_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_arnix_player_package_tests COMMAND craftsprint_arnix_player_package_tests)

add_executable(craftsprint_animation_player_tests
    gltf_animation_player_tests.cpp
    ../engine/assets/GltfAsset.cpp
    ../engine/assets/GltfAnimationPlayer.cpp
    ../engine/assets/GltfAnimation.cpp
    ../engine/assets/GltfNodeHierarchy.cpp)
target_include_directories(craftsprint_animation_player_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_animation_player_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_animation_player_tests COMMAND craftsprint_animation_player_tests)

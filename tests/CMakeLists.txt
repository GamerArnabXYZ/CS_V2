add_executable(craftsprint_native_tests native_gameplay_tests.cpp)
target_include_directories(craftsprint_native_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_native_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_native_tests COMMAND craftsprint_native_tests)

add_executable(craftsprint_gltf_tests
    gltf_asset_tests.cpp
    ../engine/assets/GltfAsset.cpp)
target_include_directories(craftsprint_gltf_tests PRIVATE ${PROJECT_SOURCE_DIR})
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(craftsprint_gltf_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME craftsprint_gltf_tests COMMAND craftsprint_gltf_tests)

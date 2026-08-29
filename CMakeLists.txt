cmake_minimum_required(VERSION 3.21)

project(cpu_software_rasterizer VERSION 0.2.0 LANGUAGES CXX)

include(CTest)
include(FetchContent)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(CG_WARNINGS_AS_ERRORS "Treat project compiler warnings as errors" OFF)
option(CG_ENABLE_SANITIZERS "Enable AddressSanitizer and UBSan" OFF)

function(cg_apply_project_options target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
        if(CG_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
        )
        if(CG_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()

    if(CG_ENABLE_SANITIZERS)
        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
            target_compile_options(${target} PRIVATE
                -fsanitize=address,undefined
                -fno-omit-frame-pointer
            )
            target_link_options(${target} PRIVATE
                -fsanitize=address,undefined
            )
        else()
            message(FATAL_ERROR
                "CG_ENABLE_SANITIZERS requires Clang or GCC"
            )
        endif()
    endif()
endfunction()

# SDL2 is intentionally discovered from the platform. On Windows, you may
# pass -DSDL2_DIR=E:/SDL/lib/cmake/SDL2. On macOS, Homebrew can be found by
# passing -DCMAKE_PREFIX_PATH=/opt/homebrew (Apple Silicon) or /usr/local.
find_package(SDL2 CONFIG REQUIRED)

# Dear ImGui is a C++ immediate-mode UI library. Pinning a release keeps the
# build reproducible while its official SDL2 backends handle input and drawing.
FetchContent_Declare(
    dear_imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.9
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(dear_imgui)

add_library(dear_imgui STATIC
    ${dear_imgui_SOURCE_DIR}/imgui.cpp
    ${dear_imgui_SOURCE_DIR}/imgui_draw.cpp
    ${dear_imgui_SOURCE_DIR}/imgui_tables.cpp
    ${dear_imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${dear_imgui_SOURCE_DIR}/backends/imgui_impl_sdl2.cpp
    ${dear_imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer2.cpp
)

target_include_directories(dear_imgui PUBLIC
    ${dear_imgui_SOURCE_DIR}
    ${dear_imgui_SOURCE_DIR}/backends
)

target_link_libraries(dear_imgui PUBLIC SDL2::SDL2)

add_library(cg_engine STATIC
    src/geometry/geometry_2d.cpp
    src/lighting/point_lighting.cpp
    src/rendering/clipper.cpp
    src/rendering/rasterizer.cpp
    src/rendering/software_renderer.cpp
    src/scene/camera_2d.cpp
    src/scene/camera_3d.cpp
    src/scene/mesh_3d.cpp
    src/scene/transform_2d.cpp
    src/scene/transform_3d.cpp
)
add_library(cg::engine ALIAS cg_engine)

target_include_directories(cg_engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
cg_apply_project_options(cg_engine)

add_executable(cg_app
    src/app/application.cpp
    src/app/main.cpp
    src/platform/display.cpp
    src/platform/input.cpp
    src/ui/editor_ui.cpp
)

target_link_libraries(cg_app PRIVATE cg_engine)

if(WIN32)
    # SDL2main must precede SDL2 when using the MinGW static import library.
    target_link_libraries(cg_app PRIVATE SDL2::SDL2main SDL2::SDL2)
else()
    target_link_libraries(cg_app PRIVATE SDL2::SDL2)
endif()

target_link_libraries(cg_app PRIVATE dear_imgui)
cg_apply_project_options(cg_app)

if(BUILD_TESTING)
    function(cg_add_test test_name source_file)
        set(target_name test_${test_name})
        add_executable(${target_name} ${source_file})
        target_link_libraries(${target_name} PRIVATE cg::engine)
        cg_apply_project_options(${target_name})
        add_test(NAME ${test_name} COMMAND ${target_name})
    endfunction()

    cg_add_test(vec2 tests/math/test_vec2.cpp)
    cg_add_test(vectors tests/math/test_vectors.cpp)
    cg_add_test(matrices tests/math/test_matrices.cpp)
    cg_add_test(point_light tests/lighting/test_point_light.cpp)
    cg_add_test(camera_3d tests/scene/test_camera_3d.cpp)
    cg_add_test(scene_3d tests/scene/test_scene_3d.cpp)
    cg_add_test(rasterizer tests/rendering/test_rasterizer.cpp)
    cg_add_test(clipper tests/rendering/test_clipper.cpp)
endif()

# Keep runtime DLLs next to the executable on Windows. macOS and Linux use
# shared libraries installed by the system package manager.
if(WIN32)
    add_custom_command(TARGET cg_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:cg_app>
                $<TARGET_FILE_DIR:cg_app>
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
endif()

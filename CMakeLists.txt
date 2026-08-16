cmake_minimum_required(VERSION 3.20)

get_filename_component(PROJECT_FOLDER_NAME "${CMAKE_CURRENT_SOURCE_DIR}" NAME)
project(${PROJECT_FOLDER_NAME} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# SDL2 is intentionally discovered from the platform. On Windows, you may
# pass -DSDL2_DIR=E:/SDL/lib/cmake/SDL2. On macOS, Homebrew can be found by
# passing -DCMAKE_PREFIX_PATH=/opt/homebrew (Apple Silicon) or /usr/local.
find_package(SDL2 CONFIG REQUIRED)

add_executable(cg_app
    src/application.cpp
    src/main.cpp
    src/display.cpp
    src/geometry.cpp
    src/input.cpp
    src/bitmap_font.cpp
    src/menu.cpp
    src/rasterizer.cpp
    src/software_renderer.cpp
    src/transform2d.cpp
)

target_include_directories(cg_app PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(WIN32)
    # SDL2main must precede SDL2 when using the MinGW static import library.
    target_link_libraries(cg_app PRIVATE SDL2::SDL2main SDL2::SDL2)
else()
    target_link_libraries(cg_app PRIVATE SDL2::SDL2)
endif()

if(MINGW)
    target_compile_options(cg_app PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Keep the runtime DLL next to the executable on Windows. macOS and Linux
# use the SDL2 shared library installed by the system/package manager.
if(WIN32)
    add_custom_command(TARGET cg_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "E:/SDL/bin/SDL2.dll"
                "$<TARGET_FILE_DIR:cg_app>/SDL2.dll"
        VERBATIM
    )
endif()

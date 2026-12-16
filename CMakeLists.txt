cmake_minimum_required(VERSION 3.20)
project(game3d_template VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SOURCES
    src/main.cpp
    src/core/gl_api.cpp
    src/core/window.cpp
    src/core/input.cpp
    src/gfx/bitmap_font.cpp
    src/gfx/shader.cpp
    src/gfx/texture.cpp
    src/gfx/mesh.cpp
    src/gfx/hud_renderer.cpp
    src/scene/camera.cpp
    src/scene/physics.cpp
    src/scene/world.cpp
    src/game/weapons.cpp
    src/game/player.cpp
    src/game/game.cpp
)

if(ANDROID)
    # SDLActivity loads "SDL2" and "main" (libmain.so)
    add_library(main SHARED ${SOURCES})
    set(APP_TARGET main)

    # Locate or fetch SDL2
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt")
        set(SDL_SHARED ON CACHE BOOL "" FORCE)
        set(SDL_STATIC OFF CACHE BOOL "" FORCE)
        set(SDL_TEST OFF CACHE BOOL "" FORCE)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL"
                         "${CMAKE_CURRENT_BINARY_DIR}/sdl2-build" EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        set(SDL_SHARED ON CACHE BOOL "" FORCE)
        set(SDL_STATIC OFF CACHE BOOL "" FORCE)
        set(SDL_TEST OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(
            SDL2
            URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.32.4.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(SDL2)
    endif()

    # Locate or fetch header-only GLM
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm/glm/glm.hpp")
        target_include_directories(${APP_TARGET} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm")
    else()
        include(FetchContent)
        FetchContent_Declare(
            glm
            URL https://github.com/g-truc/glm/archive/refs/tags/0.9.9.8.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        FetchContent_MakeAvailable(glm)
        target_include_directories(${APP_TARGET} PRIVATE "${glm_SOURCE_DIR}")
    endif()

    target_include_directories(${APP_TARGET} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(${APP_TARGET} PRIVATE
        SDL2::SDL2
        SDL2::SDL2main
        GLESv3
        EGL
        android
        log
    )
else()
    find_package(SDL2 REQUIRED)
    find_package(glm QUIET)

    add_executable(${PROJECT_NAME} ${SOURCES})
    set(APP_TARGET ${PROJECT_NAME})

    target_include_directories(${APP_TARGET} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${SDL2_INCLUDE_DIRS}
    )

    if(glm_FOUND)
        target_link_libraries(${APP_TARGET} PRIVATE glm::glm)
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm/glm/glm.hpp")
        target_include_directories(${APP_TARGET} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm")
    endif()

    target_link_libraries(${APP_TARGET} PRIVATE
        ${SDL2_LIBRARIES}
        ${CMAKE_DL_LIBS}
    )

    target_compile_definitions(${APP_TARGET} PRIVATE
        GAME_SOURCE_ASSETS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
    )

    # Copy assets next to the built desktop executable
    add_custom_command(TARGET ${APP_TARGET} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:${APP_TARGET}>/assets"
        COMMENT "Copying assets to build output directory"
    )
endif()

if(MSVC)
    target_compile_options(${APP_TARGET} PRIVATE /W4 /permissive-)
else()
    target_compile_options(${APP_TARGET} PRIVATE -Wall -Wextra -Wpedantic)
endif()

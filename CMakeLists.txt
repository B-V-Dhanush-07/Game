cmake_minimum_required(VERSION 3.20)

project(ShadowKnight LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

add_executable(ShadowKnight
    src/main.cpp
    src/Game.cpp
    Engine/Input/Input.cpp
    Engine/Time/Time.cpp
    Engine/Renderer/Renderer.cpp
    Engine/Renderer/Texture.cpp
    Engine/Renderer/Animation.cpp
    Game/Player/Player.cpp
    Game/Levels/TileMap.cpp
)

target_include_directories(ShadowKnight PRIVATE
    include
    .
)
target_link_libraries(ShadowKnight PRIVATE 
    SDL3::SDL3
    SDL3_image::SDL3_image
)
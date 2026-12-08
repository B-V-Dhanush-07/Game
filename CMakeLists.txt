cmake_minimum_required(VERSION 3.20)

project(ShadowWorld LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

if(BUILD_TESTING)
    add_executable(test_elements tests/test_elements.cpp)
    target_include_directories(test_elements PRIVATE .)
    add_test(NAME elements COMMAND test_elements)

    add_executable(test_campaign tests/test_campaign.cpp Game/Campaign/Chapter.cpp Game/Campaign/SideRoute.cpp)
    target_include_directories(test_campaign PRIVATE .)
    add_test(NAME campaign_data COMMAND test_campaign)
endif()

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

add_executable(ShadowWorld
    src/main.cpp
    src/Game.cpp
    Game/CombatTrial.cpp
    Game/Menu/Menu.cpp
    Game/Art/Animation.cpp
    Game/Art/EffectSprites.cpp
    Game/Campaign/Atmosphere.cpp
    Game/Campaign/Battle.cpp
    Game/Campaign/CombatAudio.cpp
    Game/Campaign/Campaign.cpp
    Game/Campaign/Chapter.cpp
    Game/Campaign/SideRoute.cpp
    Engine/Input/Input.cpp
    Engine/Time/Time.cpp
    Engine/Renderer/Renderer.cpp
    Engine/Renderer/Texture.cpp
    Engine/Renderer/Animation.cpp
    Game/Player/Player.cpp
    Game/Levels/TileMap.cpp
)

target_include_directories(ShadowWorld PRIVATE
    include
    .
)
target_link_libraries(ShadowWorld PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
)
install(TARGETS ShadowWorld RUNTIME DESTINATION .)
install(DIRECTORY Assets DESTINATION .)
if(UNIX AND NOT APPLE)
    set_target_properties(ShadowWorld PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
endif()

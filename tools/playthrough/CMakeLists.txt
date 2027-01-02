# The robot player (Phase 82): a real game server in the process and a player on it who plays the road from level 1, or one
# quest at a time; or a raid of them (Phase 85). A library (shared with the tests) and the emberfall-playthrough tool.
add_library(ef_playthrough STATIC world.cpp kit.cpp robot.cpp robot_fight.cpp robot_quests.cpp runs.cpp raid.cpp raid_fight.cpp)
target_include_directories(ef_playthrough PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ef_playthrough PUBLIC ef_server_core)

add_executable(emberfall-playthrough main.cpp)
target_link_libraries(emberfall-playthrough PRIVATE ef_playthrough)
target_compile_definitions(emberfall-playthrough PRIVATE EF_DEFAULT_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content")

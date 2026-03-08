cmake_minimum_required (VERSION 3.25)

project(Filling-Game DESCRIPTION "Filling Game")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # this exports a json file contain compile commands so the intellisense works correctly

add_subdirectory("${CMAKE_SOURCE_DIR}/ext/raylib")

file(GLOB_RECURSE sources "src/*.c") # find source files
add_executable( filling-game ${sources} ) # access variable in cmake with ${variable name}
target_link_libraries( filling-game PRIVATE raylib )

if (CMAKE_VERSION VERSION_GREATER 3.12)
    set_property(TARGET filling-game PROPERTY C_STANDARD 17) # set the standard of C we are using
endif()

add_custom_command(TARGET filling-game POST_BUILD
    COMMAND "${CMAKE_COMMAND}"
    -E copy_directory_if_different "${CMAKE_SOURCE_DIR}/resources" "${CMAKE_BINARY_DIR}/resources"
    COMMENT "Copying Resources to Out"
)
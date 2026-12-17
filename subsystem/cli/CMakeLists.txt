add_library(subsystem-cli
    src/cli.cpp
    src/command_table.cpp
    src/console.cpp
    src/motor_commands.cpp
    src/tmc_shell.cpp
    src/tuner_commands.cpp
)
target_include_directories(subsystem-cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(subsystem-cli PUBLIC subsystem-interface lru-interface uart-driver tmc2209-driver line-editor lru-motor subsystem-tuner etl)

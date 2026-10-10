add_library(subsystem-cli src/cli.cpp)
target_include_directories(subsystem-cli PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(subsystem-cli PUBLIC subsystem-interface uart-driver harmonist subsystem-microphone)

add_library(harmonist
    src/harmonist.cpp
)

target_include_directories(harmonist PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(harmonist PRIVATE
    driver-interface
    subsystem-interface
    subsystem-microphone
    subsystem-motor
    uart-driver
    subsystem-cli
    dma-driver
    stm32cubemx
    etl
)

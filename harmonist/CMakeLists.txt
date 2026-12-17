add_library(harmonist
    src/harmonist.cpp
)

target_include_directories(harmonist PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(harmonist PRIVATE
    driver-interface
    subsystem-interface
    lru-interface
    lru-microphone
    lru-piezo-microphone
    adc-driver
    lru-motor
    uart-driver
    tmc2209-driver
    linear-actuator-driver
    subsystem-cli
    subsystem-tuner
    dma-driver
    stm32cubemx
    etl
)

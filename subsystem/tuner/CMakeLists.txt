add_library(subsystem-tuner
    src/tuner.cpp
)

target_include_directories(subsystem-tuner PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(subsystem-tuner PUBLIC
    stm32cubemx etl CMSISDSP subsystem-interface lru-interface lru-piezo-microphone
    musician lru-motor linear-actuator-driver
)

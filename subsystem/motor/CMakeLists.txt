add_library(subsystem-motor
    src/motor.cpp
)

target_include_directories(subsystem-motor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(subsystem-motor PUBLIC
    stm32cubemx etl subsystem-interface stepper-driver
)

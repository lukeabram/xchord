add_library(lru-motor
    src/motor.cpp
)

target_include_directories(lru-motor PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(lru-motor PUBLIC
    stm32cubemx etl lru-interface stepper-driver
)

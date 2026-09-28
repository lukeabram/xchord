add_library(stepper-driver
    src/stepper.cpp
)

target_include_directories(stepper-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(stepper-driver PUBLIC stm32cubemx etl driver-interface
)

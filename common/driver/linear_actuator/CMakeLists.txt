add_library(linear-actuator-driver
    src/linear_actuator.cpp
)

target_include_directories(linear-actuator-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(linear-actuator-driver PUBLIC stm32cubemx driver-interface)

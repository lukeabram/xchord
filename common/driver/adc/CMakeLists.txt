add_library(adc-driver
    src/adc_driver.cpp
)

target_include_directories(adc-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(adc-driver PUBLIC stm32cubemx etl driver-interface)

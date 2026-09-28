add_library(uart-driver
    src/uart_driver.cpp
)

target_include_directories(uart-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(uart-driver PUBLIC harmonist stm32cubemx etl dma-driver driver-interface)

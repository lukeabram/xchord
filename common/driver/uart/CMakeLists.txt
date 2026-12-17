add_library(uart-driver
    src/uart_driver.cpp
    src/uart_irq.cpp
)

target_include_directories(uart-driver PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(uart-driver PUBLIC stm32cubemx etl driver-interface spsc-ring)

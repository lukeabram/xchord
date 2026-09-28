add_library(subsystem-microphone
    src/microphone.cpp
)

target_include_directories(subsystem-microphone PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(subsystem-microphone PUBLIC stm32cubemx etl subsystem-interface dma-driver harmonist
    stepper-driver CMSISDSP)

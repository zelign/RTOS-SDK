# gpio.c contains the optional public GPIO device and the STM32 GPIO
# primitives required by UART/SPI/I2C and other drivers.
set(SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/gpio.c)
set(INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})
add_link_objs(${SOURCE_FILES})

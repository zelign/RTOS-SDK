set(SOC_LIB "soc__stm32")
add_library(${SOC_LIB} STATIC)
set_target_properties(${SOC_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_gpio.c
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_uart.c
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_spi.c
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_sdio.c
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_fsmc.c
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_rtc.c
	${CMAKE_CURRENT_SOURCE_DIR}/st/stm32/soc_usb.c
)

target_sources(${SOC_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${SOC_LIB} PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${SDK_DIR}/soc/st/cmsis_core/CMSIS/Core/Include
	${SDK_DIR}/soc/st/stm32f1/cmsis_device/Include
	${SDK_DIR}/soc/st/stm32f4/cmsis_device/Include
)

add_link_libs("${SOC_LIB}")
add_link_objs("${SOURCE_FILES}")
set(SDK_SOC_LIB ${SOC_LIB} CACHE INTERNAL "")

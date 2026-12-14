set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/board_init.c
)

if(CHIP STREQUAL "f103z100mini")
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/f103z100mini)
elseif(CHIP STREQUAL "f407t100")
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/f407t100)
endif()

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}
	"${CMAKE_CURRENT_SOURCE_DIR}/${CHIP}"
	${SDK_DIR}/drivers/core
	${SDK_DIR}/drivers/clock
	${SDK_DIR}/drivers/led
	${SDK_DIR}/drivers/key
	${SDK_DIR}/drivers/gpio
	${SDK_DIR}/drivers/usart
	${SDK_DIR}/drivers/spi
	${SDK_DIR}/drivers/nor_flash
	${SDK_DIR}/drivers/i2c
	${SDK_DIR}/drivers/sdio
	${SDK_DIR}/drivers/nrf24
	${SDK_DIR}/drivers/lcd
	${SDK_DIR}/drivers/touch
	${SDK_DIR}/drivers/rtc
	${SDK_DIR}/drivers/usb_dc
	${SDK_DIR}/drivers/wwdg
	${SDK_DIR}/drivers/adc
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_objs("${SOURCE_FILES}")

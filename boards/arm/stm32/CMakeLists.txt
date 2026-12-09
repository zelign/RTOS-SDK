set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/board_init.c
)

if(CONFIG_SOC_STM32F4)
	list(APPEND SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/exti.c)
endif()

if(CHIP STREQUAL "f103z100mini")
	add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/f103z100mini)
endif()

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}
	"${CMAKE_CURRENT_SOURCE_DIR}/${CHIP}"
	${SDK_DIR}/drivers/led
	${SDK_DIR}/drivers/key
	${SDK_DIR}/drivers/gpio
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_objs("${SOURCE_FILES}")

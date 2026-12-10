set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/boot_main.c
	${CMAKE_CURRENT_SOURCE_DIR}/initcall.c
	${CMAKE_CURRENT_SOURCE_DIR}/nvic.c
	${CMAKE_CURRENT_SOURCE_DIR}/systick.c
)

if(CONFIG_SOC_STM32F1)
	list(APPEND SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/startup_stm32f103.S)
	target_include_directories(${CUR_LIB} PUBLIC
		${SDK_DIR}/soc/st/cmsis_core/CMSIS/Core/Include
		${SDK_DIR}/soc/st/stm32f1/cmsis_device/Include
	)
else()
	list(APPEND SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/boot.S)
	if(CONFIG_SOC_STM32F4)
		target_include_directories(${CUR_LIB} PUBLIC
			${SDK_DIR}/soc/st/cmsis_core/CMSIS/Core/Include
			${SDK_DIR}/soc/st/stm32f4/cmsis_device/Include
		)
	endif()
endif()

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/cortex-M3
	${CMAKE_CURRENT_SOURCE_DIR}/cortex-M4
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

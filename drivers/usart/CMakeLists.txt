if(CONFIG_SOC_STM32F1)
	set(SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/usart_f1.c)
else()
	set(SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/usart.c)
endif()

set(INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_objs(${SOURCE_FILES})

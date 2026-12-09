set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/usb_dc_stm32f1.c
)
set(INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})
add_link_objs(${SOURCE_FILES})

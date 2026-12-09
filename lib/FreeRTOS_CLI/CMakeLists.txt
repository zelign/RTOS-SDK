set(CUR_LIB "lib__cli")
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS_CLI.c
	${CMAKE_CURRENT_SOURCE_DIR}/cli.c
)

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

# Link the SDK include interface so arch sources can find SDK headers
target_link_libraries(${CUR_LIB} PUBLIC arch__${ARCH})
if(SDK_KERNEL_LIB)
	target_link_libraries(${CUR_LIB} PUBLIC ${SDK_KERNEL_LIB})
endif()

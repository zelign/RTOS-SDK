set(SOURCE_FILES
	${CMAKE_CURRENT_SOURCE_DIR}/boot_main.c
	${CMAKE_CURRENT_SOURCE_DIR}/boot.S
	${CMAKE_CURRENT_SOURCE_DIR}/initcall.c
	${CMAKE_CURRENT_SOURCE_DIR}/mem_init.c
	${CMAKE_CURRENT_SOURCE_DIR}/nvic.c
	${CMAKE_CURRENT_SOURCE_DIR}/systick.c
)

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${CMAKE_CURRENT_SOURCE_DIR}/cortex-M3
	${CMAKE_CURRENT_SOURCE_DIR}/cortex-M4
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

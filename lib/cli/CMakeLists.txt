set(CUR_LIB lib__cli)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/cli.c
    ${CMAKE_CURRENT_SOURCE_DIR}/peripheral_cmd.c)
if(CONFIG_FLASH_CMD)
	list(APPEND SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/flash_cmd.c)
endif()
set(INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})
target_link_libraries(${CUR_LIB} PUBLIC lib__libc drivers)
if(CONFIG_POSIX)
        target_link_libraries(${CUR_LIB} PUBLIC lib__posix)
endif()
add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

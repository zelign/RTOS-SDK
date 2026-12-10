set(CUR_LIB "lib__libc")
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(SM_LIBC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/sm_libc")
set(SOURCE_FILES
	${SM_LIBC_DIR}/atoi.c
	${SM_LIBC_DIR}/isalpha.c
	${SM_LIBC_DIR}/isdigit.c
	${SM_LIBC_DIR}/islower.c
	${SM_LIBC_DIR}/isspace.c
	${SM_LIBC_DIR}/isupper.c
	${SM_LIBC_DIR}/memcmp.S
	${SM_LIBC_DIR}/memcpy.S
	${SM_LIBC_DIR}/memset.S
	${SM_LIBC_DIR}/printf.c
	${SM_LIBC_DIR}/strcat.c
	${SM_LIBC_DIR}/strcmp.c
	${SM_LIBC_DIR}/strcpy.c
	${SM_LIBC_DIR}/strchr.c
	${SM_LIBC_DIR}/strspn.c
	${SM_LIBC_DIR}/strcspn.c
	${SM_LIBC_DIR}/strlen.c
	${SM_LIBC_DIR}/strncat.c
	${SM_LIBC_DIR}/strncmp.c
	${SM_LIBC_DIR}/strncpy.c
	${SM_LIBC_DIR}/strtoul.c
	${SM_LIBC_DIR}/syscalls.c
	${SM_LIBC_DIR}/tolower.c
	${CMAKE_CURRENT_SOURCE_DIR}/heap.c
	${CMAKE_CURRENT_SOURCE_DIR}/console.c
	${CMAKE_CURRENT_SOURCE_DIR}/errno.c
)

if(CONFIG_NANO_PRINTF)
	list(APPEND SOURCE_FILES ${SDK_DIR}/lib/nanoprintf/nanoprintf_impl.c)
endif()

set(INCLUDE_DIRS
	${CMAKE_CURRENT_SOURCE_DIR}
	${SM_LIBC_DIR}
	${SDK_DIR}/lib/include
	${SDK_DIR}/lib/nanoprintf
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC ${INCLUDE_DIRS})

target_link_libraries(${CUR_LIB} PUBLIC arch__${ARCH})
add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

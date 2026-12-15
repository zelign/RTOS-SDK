set(CUR_LIB lib__posix)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

if(CONFIG_FREERTOS)
	set(POSIX_PORT ${CMAKE_CURRENT_SOURCE_DIR}/port/freertos.c)
elseif(CONFIG_UCOSII)
	set(POSIX_PORT ${CMAKE_CURRENT_SOURCE_DIR}/port/ucos2.c)
elseif(CONFIG_UCOSIII)
	set(POSIX_PORT ${CMAKE_CURRENT_SOURCE_DIR}/port/ucos3.c)
elseif(CONFIG_RT_THREAD)
	set(POSIX_PORT ${CMAKE_CURRENT_SOURCE_DIR}/port/rtthread.c)
else()
	message(FATAL_ERROR "CONFIG_POSIX requires an RTOS kernel")
endif()

target_sources(${CUR_LIB} PRIVATE ${POSIX_PORT} ${CMAKE_CURRENT_SOURCE_DIR}/posix_attr.c
    ${CMAKE_CURRENT_SOURCE_DIR}/port/uname.c)
target_include_directories(${CUR_LIB} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(${CUR_LIB}
	PUBLIC
		${SDK_KERNEL_LIB}
		arch__${ARCH}
		boards__${BOARD}__${CHIP}
)

add_link_libs("${CUR_LIB}")

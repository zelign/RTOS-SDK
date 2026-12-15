set(CUR_LIB ucos2_kernel)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(UCOS2_DIR ${SDK_DIR}/kernel/ucos2/upstream)
set(SOURCE_FILES
	${UCOS2_DIR}/Source/os_core.c
	${UCOS2_DIR}/Source/os_flag.c
	${UCOS2_DIR}/Source/os_mbox.c
	${UCOS2_DIR}/Source/os_mem.c
	${UCOS2_DIR}/Source/os_mutex.c
	${UCOS2_DIR}/Source/os_q.c
	${UCOS2_DIR}/Source/os_sem.c
	${UCOS2_DIR}/Source/os_task.c
	${UCOS2_DIR}/Source/os_time.c
	${UCOS2_DIR}/Source/os_tmr.c
	${UCOS2_DIR}/Ports/ARM-Cortex-M/ARMv7-M/GNU/os_cpu_a.S
	${UCOS2_DIR}/Ports/ARM-Cortex-M/ARMv7-M/os_cpu_c.c
	${CMAKE_CURRENT_SOURCE_DIR}/port/handlers.c
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC
	${UCOS2_DIR}/Source
	${UCOS2_DIR}/Ports/ARM-Cortex-M/ARMv7-M/GNU
	${CMAKE_CURRENT_SOURCE_DIR}/config
	${SDK_DIR}/arch/arm/include
	${SDK_DIR}/boards/${ARCH}/${BOARD}/${CHIP}
)

target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
)

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

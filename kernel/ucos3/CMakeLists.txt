set(CUR_LIB ucos3_kernel)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(UCOS3_DIR ${SDK_DIR}/third_party/ucos3)
set(UCCPU_DIR ${SDK_DIR}/third_party/uc_cpu)
set(UCLIB_DIR ${SDK_DIR}/third_party/uc_lib)

set(SOURCE_FILES
	${UCOS3_DIR}/Source/os_cfg_app.c
	${UCOS3_DIR}/Source/os_core.c
	${UCOS3_DIR}/Source/os_dbg.c
	${UCOS3_DIR}/Source/os_flag.c
	${UCOS3_DIR}/Source/os_mem.c
	${UCOS3_DIR}/Source/os_msg.c
	${UCOS3_DIR}/Source/os_mutex.c
	${UCOS3_DIR}/Source/os_prio.c
	${UCOS3_DIR}/Source/os_q.c
	${UCOS3_DIR}/Source/os_sem.c
	${UCOS3_DIR}/Source/os_stat.c
	${UCOS3_DIR}/Source/os_task.c
	${UCOS3_DIR}/Source/os_tick.c
	${UCOS3_DIR}/Source/os_time.c
	${UCOS3_DIR}/Source/os_tmr.c
	${UCOS3_DIR}/Source/os_var.c
	${UCOS3_DIR}/Ports/ARM-Cortex-M/ARMv7-M/GNU/os_cpu_a.S
	${UCOS3_DIR}/Ports/ARM-Cortex-M/ARMv7-M/os_cpu_c.c
	${CMAKE_CURRENT_SOURCE_DIR}/port/handlers.c
	${UCCPU_DIR}/cpu_core.c
	${UCCPU_DIR}/ARM-Cortex-M/ARMv7-M/cpu_c.c
	${UCCPU_DIR}/ARM-Cortex-M/ARMv7-M/GNU/cpu_a.s
	${UCLIB_DIR}/lib_ascii.c
	${UCLIB_DIR}/lib_mem.c
	${UCLIB_DIR}/lib_str.c
	${UCLIB_DIR}/lib_math.c
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_include_directories(${CUR_LIB} PUBLIC
	${UCOS3_DIR}/Source
	${UCOS3_DIR}/Ports/ARM-Cortex-M/ARMv7-M/GNU
	${CMAKE_CURRENT_SOURCE_DIR}/config
	${UCCPU_DIR}
	${UCCPU_DIR}/ARM-Cortex-M/ARMv7-M
	${UCCPU_DIR}/ARM-Cortex-M/ARMv7-M/GNU
	${UCLIB_DIR}
	${SDK_DIR}/arch/arm/include
	${SDK_DIR}/boards/${ARCH}/${BOARD}/${CHIP}
)

target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
)

add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

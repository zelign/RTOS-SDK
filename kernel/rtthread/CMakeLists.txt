set(CUR_LIB rtthread_kernel)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(RT_DIR ${SDK_DIR}/kernel/rtthread/upstream)
set(SOURCE_FILES
	${RT_DIR}/src/clock.c
	${RT_DIR}/src/components.c
	${RT_DIR}/src/cpu_up.c
	${RT_DIR}/src/defunct.c
	${RT_DIR}/src/idle.c
	${RT_DIR}/src/ipc.c
	${RT_DIR}/src/irq.c
	${RT_DIR}/src/kservice.c
	${RT_DIR}/src/mem.c
	${RT_DIR}/src/memheap.c
	${RT_DIR}/src/mempool.c
	${RT_DIR}/src/object.c
	${RT_DIR}/src/scheduler_comm.c
	${RT_DIR}/src/scheduler_up.c
	${RT_DIR}/src/signal.c
	${RT_DIR}/src/slab.c
	${RT_DIR}/src/thread.c
	${RT_DIR}/src/timer.c
	${RT_DIR}/src/klibc/kerrno.c
	${RT_DIR}/src/klibc/kstdio.c
	${RT_DIR}/src/klibc/kstring.c
	${RT_DIR}/src/klibc/rt_vsnprintf_tiny.c
	${RT_DIR}/libcpu/arm/cortex-m3/cpuport.c
	${RT_DIR}/libcpu/arm/cortex-m3/context_gcc.S
	${CMAKE_CURRENT_SOURCE_DIR}/port/board.c
)

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_compile_definitions(${CUR_LIB} PRIVATE __RTTHREAD__ __RT_KERNEL_SOURCE__)
target_include_directories(${CUR_LIB} PUBLIC
	${RT_DIR}/include
	${RT_DIR}/src
	${RT_DIR}/libcpu/arm/cortex-m3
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

# The upstream Cortex-M3 port declares a context variable that is only used
# when the optional finsh shell is enabled.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
	set_source_files_properties(
		${RT_DIR}/libcpu/arm/cortex-m3/cpuport.c
		PROPERTIES COMPILE_OPTIONS "-Wno-unused-variable")
endif()

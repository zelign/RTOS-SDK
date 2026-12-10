cmake_minimum_required(VERSION 3.16)
project(8051 C)

set(SDK_DIR $ENV{SDK_DIR})
if(NOT SDK_DIR)
	set(SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../..")
endif()
set(AUTO_CONFIG $ENV{AUTO_CONFIG})
if(NOT EXISTS "${AUTO_CONFIG}/autoconfig.cmake")
	message(FATAL_ERROR "missing ${AUTO_CONFIG}/autoconfig.cmake")
endif()
include("${AUTO_CONFIG}/autoconfig.cmake")

set(CHIP "${CONFIG_CHIP}")
if(NOT CHIP)
	set(CHIP "${CONFIG_BOARD}")
endif()
if(EXISTS "${SDK_DIR}/boards/8051/c51/${CHIP}")
	set(BOARD_DIR "${SDK_DIR}/boards/8051/c51/${CHIP}")
elseif(EXISTS "${SDK_DIR}/boards/8051/stc/${CHIP}")
	set(BOARD_DIR "${SDK_DIR}/boards/8051/stc/${CHIP}")
else()
	message(FATAL_ERROR "no 8051 board directory for CHIP=${CHIP}")
endif()

set(OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}")
set(OBJ_DIR "${OUTPUT_DIR}/obj")
file(MAKE_DIRECTORY ${OBJ_DIR})

find_program(SDCC sdcc REQUIRED)
find_program(PACKIHX packihx REQUIRED)

set(SDCC_FLAGS -mmcs51 --model-${CONFIG_MODEL} --stack-auto --opt-code-size --data-loc 0x2c --Werror --disable-warning 126 -I${AUTO_CONFIG} -I${BOARD_DIR})
set(INCLUDE_DIRS ${BOARD_DIR})

set(SOURCES
	${CMAKE_CURRENT_SOURCE_DIR}/main.c
	${BOARD_DIR}/board.c
)
set(EXTRA_FLAGS "")

if(CONFIG_FREERTOS)
	list(APPEND SOURCES
		${SDK_DIR}/kernel/FreeRTOS/tasks.c
		${SDK_DIR}/kernel/FreeRTOS/queue.c
		${SDK_DIR}/kernel/FreeRTOS/list.c
		${SDK_DIR}/kernel/FreeRTOS/portable/SDCC/Cygnal/port.c
		${SDK_DIR}/kernel/FreeRTOS/portable/SDCC/Cygnal/serial_isr.c
		${SDK_DIR}/kernel/FreeRTOS/portable/MemMang/heap_1.c
	)
	if(CONFIG_POSIX)
		list(APPEND SOURCES
			${SDK_DIR}/lib/posix/posix_attr.c
			${SDK_DIR}/lib/posix/port/freertos.c
		)
		list(APPEND INCLUDE_DIRS ${SDK_DIR}/lib/posix/include)
	endif()
	list(APPEND SDCC_FLAGS --disable-warning 110 --disable-warning 126 --disable-warning 127)
	list(APPEND INCLUDE_DIRS
		${SDK_DIR}/kernel/FreeRTOS/include
		${SDK_DIR}/kernel/FreeRTOS/portable/SDCC/Cygnal
	)
endif()

if(CONFIG_UCOSII)
	list(APPEND SOURCES
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_core.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_flag.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_mbox.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_mem.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_mutex.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_q.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_sem.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_task.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_time.c
		${SDK_DIR}/kernel/ucos2/upstream/Source/os_tmr.c
		${SDK_DIR}/kernel/ucos2/port/8051/os_cpu_c.c
	)
	if(CONFIG_POSIX)
		list(APPEND SOURCES
			${SDK_DIR}/lib/posix/posix_attr.c
			${SDK_DIR}/lib/posix/port/ucos2.c
		)
		list(APPEND INCLUDE_DIRS ${SDK_DIR}/lib/posix/include)
	endif()
	list(APPEND SDCC_FLAGS --disable-warning 88)
	list(APPEND INCLUDE_DIRS
		${SDK_DIR}/kernel/ucos2/upstream/Source
		${SDK_DIR}/kernel/ucos2/port/8051
	)
endif()

if(CONFIG_UCOSIII)
	list(APPEND SOURCES
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_cfg_app.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_core.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_dbg.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_flag.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_mem.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_msg.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_mutex.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_prio.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_q.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_sem.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_stat.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_task.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_tick.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_time.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_tmr.c
		${SDK_DIR}/kernel/ucos3/upstream/Source/os_var.c
		${SDK_DIR}/kernel/ucos3/port/8051/os_cpu_c.c
	)
	if(CONFIG_POSIX)
		list(APPEND SOURCES
			${SDK_DIR}/lib/posix/posix_attr.c
			${SDK_DIR}/lib/posix/port/ucos3.c
		)
		list(APPEND INCLUDE_DIRS ${SDK_DIR}/lib/posix/include)
	endif()
	list(APPEND SDCC_FLAGS --disable-warning 110 --disable-warning 126)
	list(APPEND INCLUDE_DIRS
		${SDK_DIR}/kernel/ucos3/upstream/Source
		${SDK_DIR}/kernel/ucos3/port/8051
	)
endif()

if(CONFIG_RT_THREAD)
	list(APPEND SDCC_FLAGS -D__RTTHREAD__ -D__RT_KERNEL_SOURCE__)
	list(APPEND SOURCES
		${SDK_DIR}/kernel/rtthread/upstream/src/clock.c
		${SDK_DIR}/kernel/rtthread/upstream/src/idle.c
		${SDK_DIR}/kernel/rtthread/upstream/src/irq.c
		${SDK_DIR}/kernel/rtthread/upstream/src/object.c
		${SDK_DIR}/kernel/rtthread/upstream/src/scheduler_comm.c
		${SDK_DIR}/kernel/rtthread/upstream/src/scheduler_up.c
		${SDK_DIR}/kernel/rtthread/upstream/src/thread.c
		${SDK_DIR}/kernel/rtthread/upstream/src/cpu_up.c
		${SDK_DIR}/kernel/rtthread/upstream/src/klibc/kstring.c
		${SDK_DIR}/kernel/rtthread/port/8051/mem_port.c
		${SDK_DIR}/kernel/rtthread/port/8051/board.c
		${SDK_DIR}/kernel/rtthread/port/8051/context.c
	)
	if(CONFIG_POSIX)
		list(APPEND SOURCES
			${SDK_DIR}/lib/posix/posix_attr.c
			${SDK_DIR}/lib/posix/port/rtthread_8051.c
		)
		list(APPEND INCLUDE_DIRS ${SDK_DIR}/lib/posix/include)
	endif()
	list(APPEND SDCC_FLAGS --disable-warning 85 --disable-warning 94 --disable-warning 110 --disable-warning 126 --disable-warning 127 --disable-warning 244)
	list(APPEND INCLUDE_DIRS
		${SDK_DIR}/kernel/rtthread/port/8051
		${SDK_DIR}/kernel/rtthread/upstream/include
	)
endif()

foreach(dir ${INCLUDE_DIRS})
	list(APPEND SDCC_FLAGS -I${dir})
endforeach()

set(OBJECTS "")
foreach(src ${SOURCES})
	get_filename_component(src_abs ${src} ABSOLUTE)
	file(RELATIVE_PATH rel ${SDK_DIR} ${src_abs})
	string(REPLACE "/" "_" obj_name ${rel})
	string(REPLACE "." "_" obj_name ${obj_name})
	set(obj ${OBJ_DIR}/${obj_name}.rel)
	set(flags ${SDCC_FLAGS})
	add_custom_command(
		OUTPUT ${obj}
		COMMAND ${SDCC} ${flags} -c ${src_abs} -o ${obj}
		DEPENDS ${src_abs} ${AUTO_CONFIG}/autoconfig.h ${BOARD_DIR}/board.h
		COMMENT "SDCC ${rel}"
	)
	list(APPEND OBJECTS ${obj})
endforeach()

add_custom_command(
	OUTPUT ${OUTPUT_DIR}/firmware.ihx
	COMMAND ${SDCC} -mmcs51 --model-${CONFIG_MODEL} --stack-auto --opt-code-size
		--code-size ${CONFIG_CODE_SIZE} --xram-size ${CONFIG_XRAM_SIZE}
		--iram-size 256 --data-loc 0x2c ${OBJECTS} -o ${OUTPUT_DIR}/firmware.ihx
	DEPENDS ${OBJECTS}
	COMMENT "SDCC link"
)
add_custom_command(
	OUTPUT ${OUTPUT_DIR}/firmware.hex
	COMMAND ${PACKIHX} ${OUTPUT_DIR}/firmware.ihx > ${OUTPUT_DIR}/firmware.hex
	DEPENDS ${OUTPUT_DIR}/firmware.ihx
	COMMENT "packihx"
)
add_custom_target(firmware ALL
	DEPENDS ${OUTPUT_DIR}/firmware.hex ${OUTPUT_DIR}/firmware.ihx)

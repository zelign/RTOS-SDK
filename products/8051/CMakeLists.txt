cmake_minimum_required(VERSION 3.16)
project(8051 C)

set(SDK_DIR $ENV{SDK_DIR})
if(NOT SDK_DIR)
	set(SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../..")
endif()
set(BOARD_DIR "${SDK_DIR}/boards/8051/c51/stc89c52")
set(AUTO_CONFIG $ENV{AUTO_CONFIG})
set(OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}")

find_program(SDCC sdcc REQUIRED)
find_program(PACKIHX packihx REQUIRED)

add_custom_command(
	OUTPUT ${OUTPUT_DIR}/main.rel
	COMMAND ${SDCC} -mmcs51 --model-small -I${AUTO_CONFIG} -I${BOARD_DIR}
		-c ${CMAKE_CURRENT_SOURCE_DIR}/main.c -o ${OUTPUT_DIR}/main.rel
	DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/main.c ${BOARD_DIR}/board.h
	COMMENT "SDCC main.c"
)
add_custom_command(
	OUTPUT ${OUTPUT_DIR}/board.rel
	COMMAND ${SDCC} -mmcs51 --model-small -I${AUTO_CONFIG} -I${BOARD_DIR}
		-c ${BOARD_DIR}/board.c -o ${OUTPUT_DIR}/board.rel
	DEPENDS ${BOARD_DIR}/board.c ${BOARD_DIR}/board.h ${BOARD_DIR}/board_cfg.h
	COMMENT "SDCC board.c"
)
add_custom_command(
	OUTPUT ${OUTPUT_DIR}/firmware.ihx
	COMMAND ${SDCC} -mmcs51 --model-small ${OUTPUT_DIR}/main.rel
		${OUTPUT_DIR}/board.rel -o ${OUTPUT_DIR}/firmware.ihx
	DEPENDS ${OUTPUT_DIR}/main.rel ${OUTPUT_DIR}/board.rel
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

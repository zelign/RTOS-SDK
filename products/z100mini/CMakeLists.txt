cmake_minimum_required(VERSION 3.16)

set(COMPILER $ENV{COMPILER})
if(NOT COMPILER)
	set(COMPILER "arm-none-eabi")
endif()
string(REPLACE "\"" "" COMPILER "${COMPILER}")
set(CMAKE_C_COMPILER "${COMPILER}-gcc")
set(CMAKE_CXX_COMPILER "${COMPILER}-g++")
set(CMAKE_ASM_COMPILER "${COMPILER}-gcc")
set(CMAKE_RULE_MESSAGES OFF)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(SDK_DIR $ENV{SDK_DIR} CACHE INTERNAL "")
if(NOT SDK_DIR)
	set(SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../..")
endif()
set(ARCH $ENV{ARCH} CACHE INTERNAL "")
set(BOARD $ENV{BOARD} CACHE INTERNAL "")
set(PRODUCT $ENV{PRODUCT} CACHE INTERNAL "z100mini")
set(CHIP $ENV{CHIP} CACHE INTERNAL "")
set(AUTO_CONFIG $ENV{AUTO_CONFIG} CACHE INTERNAL "")
if(NOT AUTO_CONFIG)
	set(AUTO_CONFIG "${SDK_DIR}/output")
endif()
set(OBJ_DIR "${CMAKE_CURRENT_BINARY_DIR}/obj")
set(CMAKE_DIR "${SDK_DIR}/cmake")
set(TARGET_SUFFIX "elf" CACHE INTERNAL "")

project(${PRODUCT})

set(CMAKE_OBJCOPY "${COMPILER}-objcopy" CACHE INTERNAL "")
set(CMAKE_OBJDUMP "${COMPILER}-objdump" CACHE INTERNAL "")
set(CMAKE_NM "${COMPILER}-nm" CACHE INTERNAL "")
set(CMAKE_READELF "${COMPILER}-readelf" CACHE INTERNAL "")

set(TARGET_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}")
set(TARGET_NAME "${PRODUCT}")
set(LINKER_SCRIPT "${SDK_DIR}/boards/${ARCH}/${BOARD}/${CHIP}/lscript.ld")
if(NOT EXISTS "${LINKER_SCRIPT}")
	set(LINKER_SCRIPT "${SDK_DIR}/boards/${ARCH}/${BOARD}/lscript.ld")
endif()

set(LINK_LIBS "" CACHE INTERNAL "" FORCE)
set(LINK_OBJS "" CACHE INTERNAL "" FORCE)
include("${AUTO_CONFIG}/autoconfig.cmake")
include("${CMAKE_DIR}/cmake_lib.cmake")
include("${CMAKE_DIR}/toolchain/${ARCH}_compiler_options.cmake")

add_executable(${TARGET_NAME})
set_target_properties(${TARGET_NAME} PROPERTIES
	OUTPUT_NAME "${TARGET_NAME}.${TARGET_SUFFIX}")

add_subdirectory(${SDK_DIR} ${OBJ_DIR})

target_link_options(${TARGET_NAME} PRIVATE
	-Wl,-Map=${TARGET_OUTPUT}/${PRODUCT}.map,--cref,--gc-sections
	-Wl,-T${LINKER_SCRIPT},--print-memory-usage
)

if(LINK_LIBS)
	list(REMOVE_DUPLICATES LINK_LIBS)
endif()

target_link_libraries(${TARGET_NAME}
	PUBLIC
		-Wl,--start-group
		-Wl,--whole-archive
		${LINK_LIBS}
		-Wl,--no-whole-archive
		${LINK_OBJS}
		-Wl,--end-group
	-lgcc
)

target_include_directories(${TARGET_NAME} PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${AUTO_CONFIG}
)

target_sources(${TARGET_NAME} PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/main.c
	${CMAKE_CURRENT_SOURCE_DIR}/selftest.c
)

add_custom_command(
	TARGET ${TARGET_NAME} POST_BUILD
	COMMAND ${CMAKE_OBJCOPY} -O ihex ${TARGET_OUTPUT}/${TARGET_NAME}.${TARGET_SUFFIX} ${TARGET_OUTPUT}/${TARGET_NAME}.hex
	COMMAND ${CMAKE_OBJCOPY} -O binary ${TARGET_OUTPUT}/${TARGET_NAME}.${TARGET_SUFFIX} ${TARGET_OUTPUT}/${TARGET_NAME}.bin
	COMMENT "Converting ELF to HEX/BIN"
)

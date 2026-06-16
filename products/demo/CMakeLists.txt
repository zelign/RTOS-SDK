cmake_minimum_required(VERSION 3.13.1)

set(COMPILER $ENV{COMPILER})
string(REPLACE "\"" "" COMPILER "${COMPILER}")
set(CMAKE_C_COMPILER "${COMPILER}-gcc")
set(CMAKE_CXX_COMPILER "${COMPILER}-g++")
set(CMAKE_RULE_MESSAGES OFF)
set(LINK_LIBS "" CACHE INTERNAL "")
set(LINK_OBJS "" CACHE INTERNAL "")
# 1.To tell CMake not to try to link an executable during the test, but only try
# to compile a static library object. This because there is an error when
# project() is called, CMake attempts to compile and link a simple test program
# to verify the compiler works.
# Tell CMake this is not a hosted OS (Linux/Windows), but a Generic embedded
# system
set(CMAKE_SYSTEM_NAME Generic)
# Tell CMake to check the compiler by building a static lib, not an executable.
# This bypasses the linker error about missing _exit, _sbrk, etc.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# 2.It tells the compiler/linker: "Do not link ANY standard system startup files
# or standard libraries." It is the second method to resolve the above error.
# set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -nostdlib")

set(SDK_DIR $ENV{SDK_DIR} CACHE INTERNAL "")
set(ARCH $ENV{ARCH} CACHE INTERNAL "")
set(BOARD $ENV{BOARD} CACHE INTERNAL "")
set(PRODUCT $ENV{PRODUCT} CACHE INTERNAL "")
set(CHIP $ENV{CHIP} CACHE INTERNAL "")
set(OBJ_DIR "${SDK_DIR}/output/${ARCH}_${BOARD}_${CHIP}_${PRODUCT}/obj")
set(CMAKE_DIR "${SDK_DIR}/cmake")
set(TARGET_SUFFIX "elf" CACHE INTERNAL "")
# Note: Usually TOOLCHAIN_FILE is passed via command line
# (-DCMAKE_TOOLCHAIN_FILE=...)
# set(CMAKE_TOOLCHAIN_FILE "${SDK_DIR}/arch/${ARCH}/toolchain.cmake")

project(${PRODUCT})

set(CMAKE_OBJCOPY "${COMPILER}-objcopy" CACHE INTERNAL "")
set(CMAKE_OBJDUMP "${COMPILER}-objdump" CACHE INTERNAL "")
set(CMAKE_NM "${COMPILER}-nm" CACHE INTERNAL "")
set(CMAKE_READELF "${COMPILER}-readelf" CACHE INTERNAL "")

set(TARGET_OUTPUT "${SDK_DIR}/output/${ARCH}_${BOARD}_${CHIP}_${PRODUCT}")
set(AUTO_CONFIG "${SDK_DIR}/output")
set(TARGET_NAME "${PRODUCT}")
set(LINKER_SCRIPT "${SDK_DIR}/boards/${ARCH}/${BOARD}/lscript.ld")

include("${CMAKE_DIR}/cmake_lib.cmake")
include("${CMAKE_DIR}/toolchain/${ARCH}_compiler_options.cmake")

add_executable(${TARGET_NAME})
set_target_properties(${TARGET_NAME} PROPERTIES 
	OUTPUT_NAME "${TARGET_NAME}.${TARGET_SUFFIX}"
)
add_subdirectory(${SDK_DIR} ${OBJ_DIR})

# adding a directory (${SDK_DIR}) that is physically outside of your current
# project directory (products/demo), and CMake needs to know where to store the
# intermediate build files (object files) for that external directory.
# Therefore, to provide a second argument to add_subdirectory to specify the
# binary output directory (where the build artifacts for the SDK should go).
file(MAKE_DIRECTORY ${TARGET_OUTPUT})
target_link_options(${TARGET_NAME} PRIVATE
	-Wl,-Map=${TARGET_OUTPUT}/${BOARD}-${CHIP}.map,--cref,--gc-sections,-lgcc,-T${LINKER_SCRIPT},--print-memory-usage,-nostdlib
)

target_link_libraries( ${TARGET_NAME}
	PUBLIC
		-Wl,--start-group
		${LINK_OBJS}
		${LINK_LIBS}
		-Wl,--end-group
)

target_include_directories(${TARGET_NAME} PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_sources(${TARGET_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/main.c)


add_custom_command(
	TARGET ${TARGET_NAME} POST_BUILD
	COMMAND ${CMAKE_OBJCOPY} -O ihex ${TARGET_OUTPUT}/${TARGET_NAME}.${TARGET_SUFFIX} ${TARGET_OUTPUT}/${TARGET_NAME}.hex
	COMMAND ${CMAKE_OBJCOPY} -I ihex -O binary ${TARGET_OUTPUT}/${TARGET_NAME}.${TARGET_SUFFIX} ${TARGET_OUTPUT}/${TARGET_NAME}.bin
	COMMENT "Converting ELF to HEX: ${ELF_FILE} -> ${HEX_FILE}"
)

add_custom_command(
	TARGET ${TARGET_NAME} POST_BUILD
	COMMAND find ${SDK_DIR} -type f -not -path '*/.*' -exec dos2unix -q {} +
	COMMENT "Converting all source files to LF (Unix) line endings..."
)

add_custom_command(
	TARGET ${TARGET_NAME} POST_BUILD
	COMMAND find ${SDK_DIR} -type f 
			! -name "*.sh" 
			! -name "*.py" 
			! -name "Makefile" 
			! -name "makefile"
			-exec chmod -x {} +
	COMMENT "Disabling executable permissions on non-script files..."
)
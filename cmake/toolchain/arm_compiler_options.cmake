# Compiler flags are derived from the Kconfig-generated autoconfig.cmake.
# The product CMakeLists includes that file before including this one.

set(_cpu_flags "")
if(CONFIG_Cortex_M3)
	set(_cpu_flags "-mcpu=cortex-m3")
elseif(CONFIG_Cortex_M4)
	set(_cpu_flags "-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
elseif(CONFIG_CPU)
	set(_cpu_flags "${CONFIG_CPU}")
endif()

if(CONFIG_INSTRCTION_SET)
	string(APPEND _cpu_flags " ${CONFIG_INSTRCTION_SET}")
endif()
if(CONFIG_FPU)
	string(APPEND _cpu_flags " ${CONFIG_FPU}")
endif()
if(CONFIG_FLOAT_ABI)
	string(APPEND _cpu_flags " ${CONFIG_FLOAT_ABI}")
endif()

set(_opt_flags "-O2")
if(CONFIG_OPTIMIZATION_PEVEL)
	set(_opt_flags "${CONFIG_OPTIMIZATION_PEVEL}")
endif()

set(_std_flags "")
if(CONFIG_NO_STD_LIBS)
	set(_std_flags "-nostdlib")
endif()

set(CMAKE_C_FLAGS
	"${CMAKE_C_FLAGS} ${_cpu_flags} ${_opt_flags} ${_std_flags} \
	-Wall -Werror -Wno-unused-parameter -Wno-unused-function \
	-fdata-sections -ffunction-sections -fno-common \
	-fno-builtin-printf -fno-builtin-malloc -fno-builtin-free \
	-fno-builtin-memset -fno-builtin-memcpy -fno-builtin-memcmp \
	-ffreestanding")

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${_cpu_flags} ${_opt_flags} -Wall -Werror")
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS} ${_cpu_flags}")
set(CMAKE_EXE_LINKER_FLAGS "")

include_directories(${AUTO_CONFIG} ${SDK_DIR}/lib/include ${SDK_DIR}/lib/nanoprintf)
add_compile_options(-fdiagnostics-color=always)

if(CONFIG_SOC_STM32F1)
	add_compile_definitions(STM32F103xE)
endif()
if(CONFIG_SOC_STM32F4)
	add_compile_definitions(STM32F407xx STM32_F407ZGT6)
endif()

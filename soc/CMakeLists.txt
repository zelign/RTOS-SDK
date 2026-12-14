# The SoC target is an interface: register-level implementations live in the
# driver directories, while this target exports the SoC API and CMSIS headers.
add_library(soc__stm32 INTERFACE)
target_include_directories(soc__stm32 INTERFACE
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${SDK_DIR}/soc/st/cmsis_core/CMSIS/Core/Include
	${SDK_DIR}/soc/st/stm32f1/cmsis_device/Include
	${SDK_DIR}/soc/st/stm32f4/cmsis_device/Include
)
set(SDK_SOC_LIB soc__stm32 CACHE INTERNAL "")

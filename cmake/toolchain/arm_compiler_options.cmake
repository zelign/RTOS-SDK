set(CMAKE_C_FLAGS
	"${CMAKE_C_FLAGS} -Wall \
	-fdata-sections \
	-ffunction-sections \
	-fno-builtin-printf \
	-mcpu=cortex-m4 \
	-mfpu=fpv4-sp-d16 \
	-mthumb \
	-mfloat-abi=hard \
	-fno-builtin-malloc \
	-fno-builtin-free \
	-fno-builtin-memset \
	-fno-builtin-memcpy \
	-fno-builtin-memcmp \
	-O2"
)
include_directories(${AUTO_CONFIG} ${SDK_DIR}/lib/include)
set(CMAKE_CXX_FLAGS
	"${CMAKE_CXX_FLAGS}"
)


add_compile_options(-fdiagnostics-color=always)
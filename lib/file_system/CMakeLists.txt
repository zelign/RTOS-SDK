set(FS_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(INC_DIRS
	${FS_DIR}/include
	${SDK_DIR}/drivers/core
	${SDK_DIR}/boards/${ARCH}/${BOARD}/${CHIP}
)

if(CONFIG_FS_LITTLEFS)
	set(CUR_LIB lib__littlefs)
	add_library(${CUR_LIB} STATIC)
	set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${FS_DIR})
	set(SOURCE_FILES
		${FS_DIR}/littlefs/lfs.c
		${FS_DIR}/littlefs/lfs_util.c
		${FS_DIR}/fs_block.c
		${FS_DIR}/fs_littlefs.c
	)
	target_include_directories(${CUR_LIB} PUBLIC ${INC_DIRS}
		${FS_DIR}/littlefs)
	target_compile_definitions(${CUR_LIB} PRIVATE LFS_NO_ASSERT)
elseif(CONFIG_FS_FATFS)
	set(CUR_LIB lib__fatfs)
	add_library(${CUR_LIB} STATIC)
	set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${FS_DIR})
	set(SOURCE_FILES
		${SDK_DIR}/lib/file_system/fatfs/upstream/source/ff.c
		${FS_DIR}/fs_block.c
		${FS_DIR}/fs_fatfs.c
	)
	target_compile_options(${CUR_LIB} PRIVATE
		-include ${FS_DIR}/fatfs/ffconf.h)
	target_include_directories(${CUR_LIB} PUBLIC ${INC_DIRS}
		${FS_DIR}/fatfs
		${SDK_DIR}/lib/file_system/fatfs/upstream/source)
elseif(CONFIG_FS_FILEX)
	set(CUR_LIB lib__filex)
	add_library(${CUR_LIB} STATIC)
	set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${FS_DIR})
	file(GLOB FILEX_SOURCES ${FS_DIR}/FileX/common/src/*.c)
	set(SOURCE_FILES
		${FILEX_SOURCES}
		${FS_DIR}/fs_block.c
		${FS_DIR}/fs_filex.c
	)
	target_compile_definitions(${CUR_LIB} PRIVATE
		FX_STANDALONE_ENABLE=1
		FX_INCLUDE_USER_DEFINE_FILE=1)
	target_include_directories(${CUR_LIB} PUBLIC ${INC_DIRS}
		${FS_DIR}/FileX/common/inc
		${FS_DIR}/FileX/ports
		${FS_DIR}/FileX/ports/generic/inc)
else()
	message(FATAL_ERROR "CONFIG_FS is set without a file system")
endif()

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
	PUBLIC drivers
)
add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

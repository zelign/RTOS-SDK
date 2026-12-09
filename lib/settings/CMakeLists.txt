set(CUR_LIB lib__settings)
add_library(${CUR_LIB} STATIC)
set_target_properties(${CUR_LIB} PROPERTIES CUR_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(FDB_DIR ${SDK_DIR}/third_party/flashdb)
set(SOURCE_FILES
	${FDB_DIR}/src/fdb.c
	${FDB_DIR}/src/fdb_kvdb.c
	${FDB_DIR}/src/fdb_tsdb.c
	${FDB_DIR}/src/fdb_utils.c
	${FDB_DIR}/src/fdb_read_cache.c
	${FDB_DIR}/port/fal/src/fal.c
	${FDB_DIR}/port/fal/src/fal_flash.c
	${FDB_DIR}/port/fal/src/fal_partition.c
	${CMAKE_CURRENT_SOURCE_DIR}/fal_flash_ram.c
)
if(CONFIG_SETTINGS)
	list(APPEND SOURCE_FILES ${CMAKE_CURRENT_SOURCE_DIR}/settings.c)
endif()

target_sources(${CUR_LIB} PRIVATE ${SOURCE_FILES})
target_compile_definitions(${CUR_LIB} PRIVATE NDEBUG)
target_include_directories(${CUR_LIB} PUBLIC
	${CMAKE_CURRENT_SOURCE_DIR}
	${CMAKE_CURRENT_SOURCE_DIR}/include
	${FDB_DIR}/inc
	${FDB_DIR}/port/fal/inc
)

target_link_libraries(${CUR_LIB}
	PUBLIC arch__${ARCH}
	PUBLIC boards__${BOARD}__${CHIP}
	PUBLIC drivers
)
add_link_libs("${CUR_LIB}")
add_link_objs("${SOURCE_FILES}")

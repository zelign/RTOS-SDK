if(CONFIG_CLI_LIB AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS_CLI/CMakeLists.txt")
	add_subdirectory(FreeRTOS_CLI)
endif()

if(CONFIG_SIM_LIBC)
	add_subdirectory(libc)
endif()

if(CONFIG_POSIX)
	add_subdirectory(posix)
endif()

if(CONFIG_USB)
	add_subdirectory(usb)
endif()

if(CONFIG_FS)
	add_subdirectory(file_system)
endif()

if(CONFIG_SETTINGS OR CONFIG_FLASHDB)
	add_subdirectory(settings)
endif()

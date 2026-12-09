SHELL := /bin/bash
SDK_DIR := $(shell pwd -P)
export SDK_DIR
PYTHON ?= python3

.PHONY: all help configs menuconfig fetch validate distclean stlink west-config

all:
	@echo "Invalid parameters: select a configuration first."
	@echo "  make <name>_defconfig"
	@echo "  make configs"
	@echo "  make menuconfig"
	@exit 1

help:
	@echo "RTOS-SDK build targets"
	@echo "  make <name>_defconfig   configure Kconfig and build"
	@echo "  make configs            list available defconfigs"
	@echo "  make menuconfig         full Kconfig menu"
	@echo "  make fetch              fetch pinned third-party sources"
	@echo "  make validate           build the validation matrix"
	@echo "  make distclean          remove output/"
	@echo "  west config             single-level defconfig selector"

%defconfig:
	@$(PYTHON) $(SDK_DIR)/scripts/sdk_build.py --defconfig $@

configs:
	@$(PYTHON) -c "from pathlib import Path; [print(p.name) for p in sorted(Path('$(SDK_DIR)/boards/configs').glob('*_defconfig'))]"

menuconfig:
	@$(PYTHON) $(SDK_DIR)/scripts/menuconfig.py $(SDK_DIR)/Kconfig

fetch:
	@$(PYTHON) $(SDK_DIR)/scripts/fetch_third_party.py

validate:
	@$(PYTHON) $(SDK_DIR)/scripts/validate_matrix.py

west-config:
	@$(PYTHON) $(SDK_DIR)/scripts/west_config.py

distclean:
	@rm -rf $(SDK_DIR)/output $(SDK_DIR)/.west/config

stlink:
	@cd $(SDK_DIR)/tools/stlink && cmake -B build && cmake --build build && sudo cmake --install build

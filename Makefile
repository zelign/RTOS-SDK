SHELL := /bin/bash
PWD := $(shell pwd -P)
export SDK_DIR := $(PWD)

export Q = @
OUTPUT_DIR := $(SDK_DIR)/output
PRODUCT_DIRS := $(notdir $(wildcard $(SDK_DIR)/products/*))

.PHONY: all
all:
	$(error "Invalide parameters, please make configs first" )

%defconfig:
	$(Q) if [ ! -f "$(SDK_DIR)/boards/configs/$@" ]; then \
		echo "Invalid config: $@"; exit 1; \
	fi; \
	mapfile -t lines < $(SDK_DIR)/boards/configs/$@; \
	for line in "$${lines[@]}"; do \
		if [[ "$$line" =~ ^CONFIG_[^=]+=.*$$ ]]; then \
			export $$line; \
		fi; \
	done; \
	TARGET=$@; \
	PLATFORM=$${TARGET%_*}; \
	ARCH=$${TARGET%%_*}; \
	BOARD=$${TARGET#$${ARCH}_}; \
	BOARD=$${BOARD%%_*}; \
	CHIP=$${PLATFORM#$${ARCH}_}; \
	CHIP=$${CHIP#$${BOARD}_}; \
	CHIP=$${CHIP%_*}; \
	export PRODUCT=$${PLATFORM##*_}; \
	if ! echo "$(PRODUCT_DIRS)" | grep -qw "$$PRODUCT"; then \
		echo "Invalid product: $$PRODUCT"; \
	fi; \
	AUCOCONFIG_DIR=$(SDK_DIR)/output; \
	INPUT_CONFIG=$(SDK_DIR)/products/$$PRODUCT/prj.cfg; \
	TARGET_PATH=$(SDK_DIR)/boards/configs/$$TARGET; \
	CONFIGS_IN="$$TARGET_PATH $$INPUT_CONFIG"; \
	DOT_CONFIG=$$AUCOCONFIG_DIR/.config; \
	if [ ! -f "$$DOT_CONFIG" ]; then \
		install -D /dev/null $$DOT_CONFIG; \
	fi; \
	python3 $(SDK_DIR)/scripts/kconfig.py \
			$(SDK_DIR)/Kconfig \
			$$DOT_CONFIG \
			$$AUCOCONFIG_DIR/autoconfig.h \
			$$AUCOCONFIG_DIR/source.txt \
			$$CONFIGS_IN; \
	echo -e "\033[7m>>> Building: $$PRODUCT \033[0m"; \
	cmake -G Ninja \
			-DPRODUCT=$$PRODUCT \
			-DARCH=$$ARCH \
			-DBOARD=$$BOARD \
			-DCOMPILER=$$CONFIG_COMPILER \
			-DCHIP=$$CHIP \
			-S $(SDK_DIR)/products/$$PRODUCT \
			-B $(OUTPUT_DIR)/$$PLATFORM; \
	cmake --build $(OUTPUT_DIR)/$$PLATFORM

menuconfig:
	python3 $(SDK_DIR)/scripts/menuconfig.py

configs:
	@ ls ${SDK_DIR}/boards/configs

stlink:
	@ cd ${SDK_DIR}/tools/stlink && cmake -B build && cmake --build build && sudo cmake --install build

distclean:
	@ rm -rf ${OUTPUT_DIR}

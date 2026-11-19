BR_DIR = buildroot
BR_EXT = $(CURDIR)/buildroot-ext
DEFCONFIG = $(BR_EXT)/raspberrypi4_64_defconfig
DEBUG_FRAGMENT = $(BR_EXT)/debug/debug.config

.PHONY: all setup software config buildroot clean

all: setup software buildroot

setup:
	./init.sh

software:
	@echo "Building aeolus_pi..."
	cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=$(VCPKG_ROOT)/scripts/buildsystems/vcpkg.cmake
	cmake --build build

config:
	$(MAKE) -C $(BR_DIR) BR2_EXTERNAL=$(BR_EXT) BR2_DEFCONFIG=$(DEFCONFIG) defconfig
	@if [ -n "$(DEBUG)" ]; then \
		echo "Applying debug config fragment..."; \
		$(BR_DIR)/support/kconfig/merge_config.sh -m $(BR_DIR)/.config $(DEBUG_FRAGMENT); \
		mv .config $(BR_DIR)/.config; \
		$(MAKE) -C $(BR_DIR) BR2_EXTERNAL=$(BR_EXT) olddefconfig; \
	fi

buildroot: config
	@echo "Building Buildroot OS..."
	$(MAKE) -C $(BR_DIR)

clean:
	rm -rf build
	$(MAKE) -C $(BR_DIR) clean
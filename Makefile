# ***************************************************************************************
# ***************************************************************************************
#
#	Name     : Makefile
#	Author   : Paul Robson (paul@robsons.org.uk)
#	Date     : 20th November 2023
#	Reviewed : No
#	Purpose  : Main firmware makefile, most of the work is done by CMake.
#
# ***************************************************************************************
# ***************************************************************************************

ifeq ($(OS),Windows_NT)
include core\environment\common.make
else
include core/environment/common.make
endif


# ***************************************************************************************
#
#	Build everything. Only what has changed is rebuilt; "make release" starts from clean.
#
# ***************************************************************************************

.PHONY: all release firmware upload windows linux macos clean

all: firmware-deps emulator-deps-nix emulator-deps-win
	$(CMAKEDIR) bin
	@echo building firmware
	$(MAKE) -C core/kernel release
	$(MAKE) -C core/basic release
	$(MAKE) -C core/firmware release
	@echo building emulators
	$(MAKE) -C core/emulator release
	$(MAKE) -C examples release
	@echo building release package
	$(MAKE) -C core/release


# ***************************************************************************************
#
#	Clean build of everything (the downloaded third-party sources are kept)
#
# ***************************************************************************************

release: clean
	$(MAKE) all

# ***************************************************************************************
#
#	Make firmware only
#
# ***************************************************************************************

firmware: firmware-deps
	@echo building firmware
	$(CMAKEDIR) bin
	$(MAKE) -C core/kernel release
	$(MAKE) -C core/basic release
	$(MAKE) -C core/firmware release

# ***************************************************************************************
#
#	Upload the built firmware via picoprobe (STORAGE=SDCARD for the SD card build)
#
# ***************************************************************************************

upload:
	$(MAKE) -C core/firmware upload


# ***************************************************************************************
#
#	Make emulator only
#
# ***************************************************************************************

windows: emulator-deps-nix emulator-deps-win
	@echo building windows emulator
	$(CMAKEDIR) bin
	$(MAKE) -C core/kernel
	$(MAKE) -C core/basic release
	$(MAKE) -C core/emulator ewindows
	$(MAKE) -C examples release

linux: emulator-deps-nix
	@echo building nix emulator
	$(CMAKEDIR) bin
	$(MAKE) -C core/kernel
	$(MAKE) -C core/basic release
	$(MAKE) -C core/emulator elinux
	$(MAKE) -C examples release

macos: emulator-deps-nix
	@echo building macos emulator
	$(CMAKEDIR) bin
	$(MAKE) -C core/kernel
	$(MAKE) -C core/basic release
	$(MAKE) -C core/emulator emacos
	$(MAKE) -C examples release




# ***************************************************************************************
#
#	Verify that dependencies are installed
#
# ***************************************************************************************

firmware-deps:
	@echo checking for firmware dependencies:
	@cmake             --version
	@g++               --version
	@arm-none-eabi-g++ --version
	@# NOTE: this is not accounting for 'arm-none-eabi-newlib'

emulator-deps-win:
	@x86_64-w64-mingw32-g++ --version

emulator-deps-nix:
	@echo checking for emulator dependencies:
	@g++         --version
	@64tass      --version
	@pkg-config --modversion sdl3
	@zip         --version
	@python3     --version
	@python3 -c 'from importlib.metadata import version ; pkg="gitpython" ; print("python-%s: %s" % (pkg , version(pkg)))'
	@python3 -c 'from importlib.metadata import version ; pkg="pillow" ; print("python-%s: %s" % (pkg , version(pkg)))'

# ***************************************************************************************
#
#	Clean everything
#
# ***************************************************************************************

clean:
	$(MAKE) -C core/kernel clean
	$(MAKE) -C core/basic clean
	$(MAKE) -C core/emulator clean
	$(MAKE) -C core/firmware clean


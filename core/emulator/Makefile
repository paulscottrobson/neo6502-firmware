# *******************************************************************************************
# *******************************************************************************************
#
#		Name : 		Makefile
#		Purpose :	Build Emulator (the build itself is done by CMake, see CMakeLists.txt)
#		Date :		22nd November 2023
#		Author : 	Paul Robson (paul@robsons.org.uk)
#
# *******************************************************************************************
# *******************************************************************************************

ifeq ($(OS),Windows_NT)
include ..\..\build_env\common.make
else
include ../../build_env/common.make
endif

APPNAME = neo$(APPSTEM)

#
#		Native build : Linux, macOS, or Windows with SDL3 in C:\SDL3 (see common.make)
#
NATIVEDIR = build$(S)native
ifeq ($(OS),Windows_NT)
NATIVEOPTS = -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH=$(SDLDIR)
endif
#
#		Windows cross compile (MinGW-w64). CMake downloads the SDL3 MinGW package.
#
WINDIR = build$(S)windows
WINOPTS = -DCMAKE_TOOLCHAIN_FILE=cmake$(S)mingw-w64-x86_64.cmake

.PHONY: all clean emulator windows prelim release elinux emacos ewindows run srun krun kernel

all: emulator

always:

# ***************************************************************************************
#
#									Run emulator
#
# ***************************************************************************************

run: always emulator
	$(EMULATOR)

# ***************************************************************************************
#
#									Run sweet16 tester
#
# ***************************************************************************************

srun: always emulator
	$(EMULATOR) sweet sweet-asm/out.bin@C000 run@C000

# ***************************************************************************************
#
#						Run emulator with directly built kernel
#
# ***************************************************************************************

krun: always kernel emulator
	$(EMULATOR) $(BINDIR)kernel.bin@FC00

kernel:
	$(MAKE) -C ..$(S)kernel

# ***************************************************************************************
#
#							Make the emulator for this machine
#
# ***************************************************************************************

emulator:
	cmake -S . -B $(NATIVEDIR) $(NATIVEOPTS)
	cmake --build $(NATIVEDIR) --parallel
	$(CCOPY) $(NATIVEDIR)$(S)$(APPNAME) $(BINDIR)

# ***************************************************************************************
#
#					Cross compile the Windows emulator (neo.exe + SDL3.dll)
#
# ***************************************************************************************

windows:
	cmake -S . -B $(WINDIR) $(WINOPTS)
	cmake --build $(WINDIR) --parallel
	$(CCOPY) $(WINDIR)$(S)neo.exe $(BINDIR)
	$(CCOPY) $(WINDIR)$(S)SDL3.dll $(BINDIR)

# ***************************************************************************************
#
#				Generate the firmware headers the emulator is built from
#
# ***************************************************************************************

prelim:
	$(MAKE) -C $(CORDIR)firmware prelim

# ***************************************************************************************
#
#										Clean
#
# ***************************************************************************************

clean:
	cmake -E rm -rf build

# ***************************************************************************************
#
#									Release rebuild
#
# ***************************************************************************************

release: prelim
	cmake -E rm -rf build
	$(MAKE) emulator
	$(MAKE) windows

elinux emacos: prelim
	cmake -E rm -rf $(NATIVEDIR)
	$(MAKE) emulator

ewindows: prelim
	cmake -E rm -rf $(WINDIR)
	$(MAKE) windows

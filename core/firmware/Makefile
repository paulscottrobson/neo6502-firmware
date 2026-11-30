# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		Makefile
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		20th November 2023
#		Reviewed :	No
#		Purpose :	Main firmware makefile, most of the work is done by CMake.
#
# ***************************************************************************************
# ***************************************************************************************

ifeq ($(OS),Windows_NT)
#is this really needed?  WSL2 is the 2023.
include ..\environment\common.make
else
include ../environment/common.make
endif

TARGET = firmware
#
#		Can be SDCARD or USB. Each has its own build directory (build/sdcard, build/usb),
#		so switching between them, or building both, only recompiles what changed.
#		The third-party sources are fetched once, into build/_deps (see CMakeLists.txt).
#
STORAGE = USB
SDDIR = build$(S)sdcard
USBDIR = build$(S)usb

all: build

always:

# ***************************************************************************************
#
#									Rebuild the kernel		
#
# ***************************************************************************************

kernel: always
	$(MAKE) -C ..$(S)kernel
	$(UPDATE) $(COMDIR)include$(S)data$(S)kernel_binary.h $(BINDIR)kernel_binary.h
	$(UPDATE) $(COMDIR)include$(S)data$(S)basic_binary.h $(BINDIR)basic_binary.h

# ***************************************************************************************
#
#									Rebuild the firmware
#
# ***************************************************************************************

rebuild: clean build

# ***************************************************************************************
#
#							  Remake the preliminary files
#
# ***************************************************************************************

prelim: kernel
	$(MAKE) -B -C $(COMDIR)
	
# ***************************************************************************************
#
#									Build the firmware
#
# ***************************************************************************************

BUILDDIR = build$(S)$(if $(filter SDCARD,$(STORAGE)),sdcard,usb)
#
#		The built ELF, without the .elf suffix - used by upload (UPCOMMANDS in common.make).
#		Always '/' : it ends up inside an openocd Tcl string, where '\' is an escape.
#
BINARY = build/$(if $(filter SDCARD,$(STORAGE)),sdcard,usb)/sources/$(TARGET)

build: prelim always
	cmake -B $(BUILDDIR) -DSTORAGE_TYPE=$(STORAGE)
	cmake --build $(BUILDDIR) --parallel
	$(CCOPY) $(BUILDDIR)$(S)sources$(S)$(TARGET).elf .
	$(CCOPY) $(BUILDDIR)$(S)sources$(S)$(TARGET).uf2 .

# ***************************************************************************************
#
#								Clean build directories
#
# ***************************************************************************************

clean: always
	cmake -E rm -rf $(SDDIR) $(USBDIR)

# ***************************************************************************************
#
#								Build & Upload firmware	
#
# ***************************************************************************************

run: build upload

upload: 
	$(UPLOADER) $(UPCONFIG) $(UPCOMMANDS)

# ***************************************************************************************
#
#				Send last BASIC program translated over the serial port.
#
# ***************************************************************************************

checkserial:
	$(PYTHON) $(BINDIR)nxmit.zip /dev/ttyUSB0 b:$(CORDIR)basic$(S)build$(S)tokenised.dat

# ***************************************************************************************
#
#									Reset RP2040
#
# ***************************************************************************************

reset:
	$(UPLOADER) $(UPCONFIG) -c "adapter speed 5000" -c "init" -c "reset init" -c "reset run" -c "exit"

# ***************************************************************************************
#
#								Build both firmware
#
# ***************************************************************************************

dual: prelim always pythonapps
	$(CDEL)   firmware.elf firmware.uf2

	cmake -B $(SDDIR) -DSTORAGE_TYPE=SDCARD
	cmake -B $(USBDIR) -DSTORAGE_TYPE=USB
	cmake --build $(SDDIR) --parallel
	$(CCOPY) $(SDDIR)$(S)sources$(S)$(TARGET).elf $(BINDIR)$(TARGET)_sd.elf
	$(CCOPY) $(SDDIR)$(S)sources$(S)$(TARGET).uf2 $(BINDIR)$(TARGET)_sd.uf2
	cmake --build $(USBDIR) --parallel
	$(CCOPY) $(USBDIR)$(S)sources$(S)$(TARGET).elf $(BINDIR)$(TARGET)_usb.elf
	$(CCOPY) $(USBDIR)$(S)sources$(S)$(TARGET).uf2 $(BINDIR)$(TARGET)_usb.uf2

pythonapps:
	$(CMAKEDIR) build
	$(CCOPY) scripts$(S)nxmit.py build$(S)__main__.py
	zip -j $(BINDIR)nxmit.zip build$(S)__main__.py
	$(CDEL) build$(S)*.p
		
# ***************************************************************************************
#
#									Release rebuild
#
# ***************************************************************************************

release:
	$(MAKE) dual

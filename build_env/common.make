# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		common.make
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		20th November 2023
#		Reviewed :	No
#		Purpose :	Common hopefully cross platform elements. God knows with Windows.
#
# ***************************************************************************************
# ***************************************************************************************
#
#	NB: Windows SDL3 is hard coded, C:\SDL3 should contain the directories (bin include
# 	lib etc.) of x86_64-w64-mingw32 in the archived mingw version of SDL3.
#
ifeq ($(OS),Windows_NT)
CCOPY = copy
CMAKE = make
CDEL = del /Q
CDELQ = >NUL
CMAKEDIR = md
APPSTEM = .exe
S = \\
SDLDIR = C:\\sdl3
CXXFLAGS = -I$(SDLDIR)$(S)include -I . -fno-stack-protector -w -Wl,-subsystem,windows -DSDL_MAIN_HANDLED -std=c++17
LDFLAGS = -lmingw32
SDL_LDFLAGS = -L$(SDLDIR)$(S)lib -lSDL3 -static-libstdc++ -static-libgcc
OSNAME = windows
EXTRAFILES = libwinpthread-1.dll  SDL3.dll
PYTHON = python
TOUCH =
PICO_SDK_PATH=<somewhere, god alone knows>
PYTHON = c:\Python312\python.exe
else

UNAME_S := $(shell uname -s)

### LINUX

ifeq ($(UNAME_S),Linux)
OSNAME = linux
CXXFLAGS = $(SDL_CFLAGS) -O2 -DLINUX  -fmax-errors=5 -I. -std=c++17
PYTHON = python3
CCOPY = cp
CCOPYREC = cp -r
CDEL = rm -f
CDELQ = 
CMAKEDIR = mkdir -p 
CMAKE = make
TOUCH = touch
APPSTEM =
S = /
SDL_CFLAGS = $(shell pkg-config --cflags sdl3)
SDL_LDFLAGS = $(shell pkg-config --libs sdl3)
LDFLAGS = 

else

### MACOS

OSNAME = macos
CXXFLAGS = $(SDL_CFLAGS) -O2 -DMACOS -fms-extensions -std=c++17 -I.  
PYTHON = python3
CCOPY = cp
CCOPYREC = cp -r
CDEL = rm -f
CDELQ = 
CMAKEDIR = mkdir -p
CMAKE = make
APPSTEM =
S = /
SDL_CFLAGS = $(shell pkg-config --cflags sdl3)
SDL_LDFLAGS = $(shell pkg-config --libs sdl3)
LDFLAGS = 
TOUCH = touch

endif



endif
#
#		Directories
#
ROOTDIR := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))..$(S)
BINDIR = $(ROOTDIR)bin$(S)
CORDIR = $(ROOTDIR)core$(S)
SRCDIR = $(CORDIR)kernel$(S)
COMDIR = $(CORDIR)firmware$(S)common$(S)
CSCRIPTS = $(CORDIR)basic$(S)scripts
#
#		Current applications.
# 
ASSEMBLER = 64tass -q -b --mr65c02 -Wall
ASMEND = 
UPLOADER = openocd 
UPCONFIG = -f interface/cmsis-dap.cfg -f target/rp2040.cfg 
UPCOMMANDS = -c "adapter speed 5000" -c "program $(BINARY).elf verify reset exit"
EMULATOR = $(BINDIR)neo$(APPSTEM)
#
#		Export path to the common scripts.
#
ifeq ($(OS),Windows_NT)
PYTHONPATH=%CSCRIPTS%
else
export PYTHONPATH=$(CSCRIPTS)
endif
#
#		Uncommenting .SILENT will shut the whole build up.
#
ifndef VERBOSE
#.SILENT:
endif


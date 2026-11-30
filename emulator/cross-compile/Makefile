# *******************************************************************************************
# *******************************************************************************************
#
#		Name : 		Makefile
#		Purpose :	Build Emulator
#		Date :		13th Jan 2024
#		Author : 	Paul Robson (paul@robsons.crg.uk)
#
# *******************************************************************************************
# *******************************************************************************************

ifeq ($(OS),Windows_NT)
include ..\..\build_env\common.make
else
include ../../build_env/common.make
endif

APPNAME = neo$(APPSTEM)
FIRMDIR = $(ROOTDIR)firmware$(S)
IMPSRC = $(COMDIR)sources$(S)interface$(S)
EMUSRC = $(ROOTDIR)emulator$(S)src$(S)
FRASRC = $(ROOTDIR)emulator$(S)src$(S)framework$(S)

COMMONSOURCES = $(wildcard $(IMPSRC)*.cpp)

SOURCES = 	$(FRASRC)main.cpp $(FRASRC)gfx.cpp $(FRASRC)debugger.cpp $(FRASRC)beeper.cpp \
			$(EMUSRC)core$(S)sys_processor.cpp  $(EMUSRC)core$(S)sys_debugger.cpp $(EMUSRC)core$(S)hardware.cpp \
			$(EMUSRC)core$(S)6502.cpp \
			$(EMUSRC)core$(S)serial_tcp.cpp \
			$(COMMONSOURCES)
  			
INCLUDES= -I ../include -I ../framework -I .. -I $(COMDIR)include

SDL = x86_64-w64-mingw32

all: $(SDL)/bin/SDL3.dll
	x86_64-w64-mingw32-g++ -std=c++17 -Wall -fpermissive -Wno-sign-compare -Wno-unused-function -D IBMPC -D INCLUDE_DEBUGGING_SUPPORT -o neo.exe $(SOURCES) $(INCLUDES) -I $(SDL)/include $(SDL)/lib/libSDL3.dll.a -mwindows -static-libgcc -static-libstdc++ -static
	$(CDEL) neowin.zip
	zip -j neowin.zip neo.exe $(SDL)/bin/SDL3.dll

#
#		The SDL3 MinGW development files are downloaded (and checked) rather than kept
#		in the repository. SDL3 is only supplied as a DLL, which has to go with neo.exe.
#
$(SDL)/bin/SDL3.dll:
	$(PYTHON) getsdl.py

run: 
	wine neo.exe
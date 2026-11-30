# *******************************************************************************************
# *******************************************************************************************
#
#		Name : 		Makefile
#		Purpose :	Build Emulator
#		Date :		22nd November 2023
#		Author : 	Paul Robson (paul@robsons.org.uk)
#
# *******************************************************************************************
# *******************************************************************************************

ifeq ($(OS),Windows_NT)
include ..\build_env\common.make
else
include ../build_env/common.make
endif

APPNAME = neo$(APPSTEM)
FIRMDIR = $(ROOTDIR)firmware$(S)
IMPSRC = $(COMDIR)sources$(S)interface$(S)
COMMONSOURCES = $(wildcard $(IMPSRC)*.cpp)
#
#		Objects are built in obj/ rather than next to the sources, so the shared firmware
#		source directory stays clean. Compiles write .d files so header changes (e.g. the
#		generated dispatch_code.h) cause a rebuild.
#
OBJDIR = obj$(S)
COMMONOBJECTS = $(patsubst $(IMPSRC)%.cpp,$(OBJDIR)common$(S)%.o,$(COMMONSOURCES))

SOURCES = 	$(OBJDIR)core$(S)sys_processor.o $(OBJDIR)core$(S)hardware.o $(OBJDIR)framework$(S)beeper.o \
			$(OBJDIR)framework$(S)main.o $(OBJDIR)framework$(S)gfx.o $(OBJDIR)framework$(S)debugger.o \
			$(OBJDIR)core$(S)sys_debugger.o  \
			$(OBJDIR)core$(S)6502.o \
			$(OBJDIR)core$(S)serial_tcp.o \
			$(COMMONOBJECTS)

CC = g++

.PHONY: all clean emulator prebuild release run objdirs clearobj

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
#									Make the emulator
#
# ***************************************************************************************

emulator: prebuild $(APPNAME)
	$(CCOPY) $(APPNAME) ..$(S)bin

# ***************************************************************************************
#
#								Clear all object files								
#
# ***************************************************************************************

clearobj:
	-$(CDEL) $(OBJDIR)core$(S)*.o $(OBJDIR)core$(S)*.d
	-$(CDEL) $(OBJDIR)framework$(S)*.o $(OBJDIR)framework$(S)*.d
	-$(CDEL) $(OBJDIR)common$(S)*.o $(OBJDIR)common$(S)*.d
	
# ***************************************************************************************
#
#								 Build for Windows.
#
# ***************************************************************************************

windows: clearobj $(APPNAME)	
	$(CCOPY) $(APPNAME)	 ..$(S)bin
	$(MAKE) -B clearobj

# ***************************************************************************************
#
#							Build application / compile files
#
# ***************************************************************************************

$(APPNAME): $(SOURCES)
	$(CC) $(SOURCES) $(LDFLAGS) $(SDL_LDFLAGS) -o $@

COMPILE = $(CC) $(CADDRESSES) $(CXXFLAGS) -MMD -MP -fpermissive -D IBMPC -D INCLUDE_DEBUGGING_SUPPORT -I cpu -I src$(S)framework -I include -I $(COMDIR)include

$(OBJDIR)common$(S)%.o: $(IMPSRC)%.cpp | objdirs
	$(COMPILE) -c -o $@ $<

$(OBJDIR)%.o: src$(S)%.cpp | objdirs
	$(COMPILE) -c -o $@ $<

objdirs:
	-$(CMAKEDIR) $(OBJDIR)core $(OBJDIR)framework $(OBJDIR)common

-include $(SOURCES:.o=.d)

always:

# ***************************************************************************************
#
#						Clean & Import interface from firmware
#
# ***************************************************************************************

clean:
	$(CDEL) $(APPNAME) 
	$(MAKE) clearobj
	$(CDEL) src$(S)*.o 
	$(CDEL) src$(S)core$(S)*.o 
	$(CDEL) src$(S)framework$(S)*.o
	$(CDEL) 6502$(S)*.*
	$(CDEL) $(IMPSRC)*.o


# ***************************************************************************************
#
#						Prebuild stuff, generating files & tables		
#
# ***************************************************************************************

prebuild: 6502$(S)__6502opcodes.h include$(S)hid2sdl.h
	$(MAKE) -C $(COMDIR) dispatch
	$(CCOPY) $(BINDIR)*_binary.h include
#
#		Generated headers are only remade when their sources change, otherwise the new
#		timestamps would force a recompile of the files using them on every build.
#
6502$(S)__6502opcodes.h: processor$(S)process.py processor$(S)6502.def
	$(CMAKEDIR) 6502
	$(MAKE) -C processor

include$(S)hid2sdl.h: scripts$(S)mapper.py
	$(PYTHON) scripts$(S)mapper.py >include$(S)hid2sdl.h

# ***************************************************************************************
#
#								Force firmware rebuild		
#
# ***************************************************************************************

fwbuild:
	$(MAKE) -B -C $(FIRMWARE)

# ***************************************************************************************
#
#									Release rebuild
#
# ***************************************************************************************

release:
		$(MAKE) -C $(ROOTDIR)firmware prelim
		$(MAKE) -B clean
		$(MAKE) -B emulator
		$(CDEL) neolinux.zip
		zip neolinux.zip neo
		$(MAKE) -B -C cross-compile

# ***************************************************************************************
#
#						Make emulator
#
# ***************************************************************************************

elinux:
		$(MAKE) -C $(ROOTDIR)firmware prelim
		$(MAKE) -B clean
		$(MAKE) -B emulator

emacos:
		$(MAKE) -C $(ROOTDIR)firmware prelim
		$(MAKE) -B clean
		$(MAKE) -B prebuild
		$(MAKE) -B emulator

ewindows: 
		$(MAKE) -C $(ROOTDIR)firmware prelim
		$(MAKE) -B clean
		$(MAKE) -B prebuild
		$(MAKE) -B -C cross-compile

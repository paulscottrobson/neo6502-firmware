# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		windows.make
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		30th November 2026
#		Reviewed :	No
#		Purpose :	Build settings for Windows.
#					Included by common.make : don't include it directly.
#
# ***************************************************************************************
# ***************************************************************************************
#
#	NB: Windows SDL3 is hard coded, C:\SDL3 should contain the directories (bin include
# 	lib etc.) of x86_64-w64-mingw32 in the archived mingw version of SDL3.
#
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

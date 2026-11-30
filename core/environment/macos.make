# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		macos.make
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		30th November 2026
#		Reviewed :	No
#		Purpose :	Build settings for macOS.
#					Included by common.make : don't include it directly.
#
# ***************************************************************************************
# ***************************************************************************************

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

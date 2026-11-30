# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		linux.make
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		30th November 2026
#		Reviewed :	No
#		Purpose :	Build settings for Linux.
#					Included by common.make : don't include it directly.
#
# ***************************************************************************************
# ***************************************************************************************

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

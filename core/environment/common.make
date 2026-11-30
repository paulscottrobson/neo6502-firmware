# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		common.make
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		20th November 2023
#		Reviewed :	No
#		Purpose :	Common build settings; includes the settings for this platform.
#
# ***************************************************************************************
# ***************************************************************************************
#
#		Platform settings (copy/delete commands, path separator, Python, compilers ...)
#		are in windows.make, linux.make and macos.make in this directory.
#		This directory is remembered first : including a file changes MAKEFILE_LIST.
#
BUILDENV := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))

ifeq ($(OS),Windows_NT)
include $(BUILDENV)windows.make
else
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
include $(BUILDENV)linux.make
else
include $(BUILDENV)macos.make
endif
endif
#
#		Directories
#
ROOTDIR := $(BUILDENV)..$(S)..$(S)
BINDIR = $(ROOTDIR)bin$(S)
CORDIR = $(ROOTDIR)core$(S)
SRCDIR = $(CORDIR)kernel$(S)
COMDIR = $(CORDIR)firmware$(S)common$(S)
CSCRIPTS = $(CORDIR)basic$(S)scripts
#
#		Write a generated file only if it changed : <generator> | $(UPDATE) <target>,
#		or $(UPDATE) <target> <source> to copy. Unchanged files keep their timestamps,
#		so nothing that depends on them is rebuilt.
#
UPDATE = $(PYTHON) $(BUILDENV)update_file.py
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


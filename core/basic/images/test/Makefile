
ifeq ($(OS),Windows_NT)
include ..\..\..\environment\common.make
else
include ../../../environment/common.make
endif

all: 
	$(PYTHON) testgfx.py
	$(CCOPY) test.gfx $(CORDIR)basic$(S)storage
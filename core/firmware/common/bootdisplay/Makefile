
ifeq ($(OS),Windows_NT)
include ..\..\..\environment\common.make
else
include ../../../environment/common.make
endif

all: 
	$(PYTHON) convert.py
	$(CCOPY) *.h $(COMDIR)include$(S)data
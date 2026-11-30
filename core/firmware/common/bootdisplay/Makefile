
ifeq ($(OS),Windows_NT)
include ..\..\..\environment\common.make
else
include ../../../environment/common.make
endif

all: 
	$(PYTHON) convert.py
	$(UPDATE) --copy $(COMDIR)include$(S)data *.h
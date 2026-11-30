# ***************************************************************************************
# ***************************************************************************************
#
#		Name : 		Makefile
#		Author :	Paul Robson (paul@robsons.org.uk)
#		Date : 		20th November 2023
#		Reviewed :	No
#		Purpose :	Main firmware makefile, most of the work is done by CMake.
#
# ***************************************************************************************
# ***************************************************************************************

ifeq ($(OS),Windows_NT)
#is this really needed?  WSL2 is the 2023.
include ..\..\environment\common.make
else
include ../../environment/common.make
endif

#
#		Generated headers are only rewritten when their contents change ($(UPDATE)), so
#		an unchanged header doesn't make the firmware or emulator recompile.
#
DATADIR = $(COMDIR)include$(S)data$(S)

all: 
	$(MAKE) -C bootdisplay

	$(PYTHON) $(COMDIR)scripts$(S)makedispatch.py dispatch.config | $(UPDATE) $(DATADIR)dispatch_code.h
	$(UPDATE) $(DATADIR)basic_binary.h $(BINDIR)basic_binary.h

	$(PYTHON) $(COMDIR)scripts$(S)who.py | $(UPDATE) $(DATADIR)neowho.h

	$(PYTHON) $(COMDIR)scripts$(S)prompt.py $(COMDIR)scripts$(S)build.count | $(UPDATE) $(DATADIR)prompt.h

	$(PYTHON) $(COMDIR)scripts$(S)sfx.py | $(UPDATE) $(DATADIR)sfxdata.h

	$(PYTHON) $(COMDIR)scripts$(S)triangle.py | $(UPDATE) $(DATADIR)triangle.h

	$(PYTHON) $(COMDIR)locale$(S)keymaps.py | $(UPDATE) $(DATADIR)neolocale.h

	$(PYTHON) $(COMDIR)scripts$(S)cursors.py | $(UPDATE) $(DATADIR)cursors.h

# ***************************************************************************************
#
#		Regenerate just the API dispatch code, only when its sources have changed.
#		(Used by the emulator build so a stale dispatch_code.h is never compiled.)
#
# ***************************************************************************************

DISPATCHH = $(COMDIR)include$(S)data$(S)dispatch_code.h

dispatch: $(DISPATCHH)

$(DISPATCHH): $(wildcard config/*.config config/*/*.inc) scripts/makedispatch.py
	$(PYTHON) $(COMDIR)scripts$(S)makedispatch.py dispatch.config | $(UPDATE) $(DISPATCHH)

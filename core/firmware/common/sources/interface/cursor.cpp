// ***************************************************************************************
// ***************************************************************************************
//
//      Name :      cursor.cpp
//      Authors :   Paul Robson (paul@robsons.org.uk)
//      Date :      13th April 2024
//      Reviewed :  No
//      Purpose :   Cursor Repository.
//
// ***************************************************************************************
// ***************************************************************************************

#include "common.h"
#include "data/cursors.h"

#ifdef PICO
#define RAMFUNC(x) __not_in_flash_func(x)
#else
#define RAMFUNC(x) x
#endif

static uint8_t currentCursor;
static uint8_t currentImage[256];  												// RAM copies of the current cursor, as
static uint8_t currentHit[2];  													// core 1 (DVI) must not read flash.

static void _CURCopyToRAM(void) {
	memcpy(currentImage,cursor_data+currentCursor*256,sizeof(currentImage));
	currentHit[0] = cursor_hitPoint[currentCursor*2];
	currentHit[1] = cursor_hitPoint[currentCursor*2+1];
}

// ***************************************************************************************
//
//							Initialise cursors
//
// ***************************************************************************************

void CURInitialise(void) {
	currentCursor = 0;
	_CURCopyToRAM();
}

// ***************************************************************************************
//
//							Get current cursor
//
// ***************************************************************************************

const uint8_t *RAMFUNC(CURGetCurrent)(uint8_t *xHit,uint8_t *yHit) {
	if (xHit != NULL) *xHit = currentHit[0];
	if (yHit != NULL) *yHit = currentHit[1];
	return currentImage;
}

// ***************************************************************************************
//
//							Set current cursor
//
// ***************************************************************************************

bool CURSetCurrent(uint8_t cursorID) {
	bool isOk = cursorID < CURSOR_IMAGE_COUNT; 									// Number of cursors
	currentCursor = isOk ? cursorID : 0;  										// Bad value sets default
	_CURCopyToRAM();
	return !isOk; 																// Return false on error
}

// ***************************************************************************************
//
//		Date 		Revision
//		==== 		========
//		30-11-26 	Current cursor copied to RAM, CURGetCurrent() in RAM (called from core 1)
//
// ***************************************************************************************

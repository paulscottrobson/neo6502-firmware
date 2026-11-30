// ***************************************************************************************
// ***************************************************************************************
//
//      Name :      serialmanager.cpp
//      Authors :   Paul Robson (paul@robsons.org.uk)
//      Date :      25th January 2024
//      Reviewed :  No
//      Purpose :   Serial interface communication.
//
// ***************************************************************************************
// ***************************************************************************************

#include "common.h"

static bool SERCommand(uint8_t command,uint8_t *data,uint8_t size);

static bool isInitialised = false;

static uint8_t *dataPtr = NULL;  												// Where we write stuff
static uint8_t *dataBase,*dataEnd;  											// Start address and end of target memory
static uint16_t saveAddress,saveSize;  											// For writing.
static char fileName[32]; 														// File name

// ***************************************************************************************
//
//								Attempt to initialise Serial I/O
//
// ***************************************************************************************

bool SERSetup(void) {
	if (!isInitialised) {  															// Try to initialise it.
	    isInitialised = SERInitialise();                                         	// Initialise serial port.
	    if (!isInitialised) {
	    	CONWriteString("Serial not functioning.\r");  							// Failed to initialise.
	    	return false; 												
	    }
	    while (SERIsByteAvailable()) SERReadByte();  								// Clear anything already incoming.
	}
	SERSetSerialFormat(SERIAL_TRANSFER_BAUD_RATE,SERIAL_PROTOCOL_8N1); 				// Set transceive format.
	return true;
}

// ***************************************************************************************
//
//	Packets are <length> <checksum> <command> <data ...>. Length counts the command and
//	data, checksum is their 8 bit sum. Each packet is answered with ACK (done) or NAK
//	(damaged, timed out or rejected), which the host uses to pace and resend. Hosts
//	which ignore the reply (older nxmit) still work as before.
//
// ***************************************************************************************

#define SER_ACK 			(0x06)  												// Packet received and executed
#define SER_NAK 			(0x15)  												// Packet damaged or rejected

#define SER_BYTE_TIMEOUT 	(10)  													// Max gap inside a packet (centiseconds)
#define SER_IDLE_TIME 		(5)  													// Line quiet this long = resynchronised

static uint8_t sBuffer[256];  														// Input buffer (data only)

// ***************************************************************************************
//
//						Read a byte, giving up if none arrives in time
//
// ***************************************************************************************

static bool SERReadByteTimeout(uint8_t *b) {
	uint32_t start = TMRRead();
	while (!SERIsByteAvailable()) {
		if (TMRRead() - start > SER_BYTE_TIMEOUT) return false;
	}
	*b = SERReadByte();
	return true;
}

// ***************************************************************************************
//
//		After a damaged packet, throw input away until the line goes quiet, so the
//		next byte read is the start of a packet (the host waits for our reply).
//
// ***************************************************************************************

static void SERResynchronise(void) {
	uint32_t lastByte = TMRRead();
	while (TMRRead() - lastByte <= SER_IDLE_TIME) {
		if (SERIsByteAvailable()) {
			SERReadByte();
			lastByte = TMRRead();
		}
	}
}

// ***************************************************************************************
//
//									Input and process packets.
//
// ***************************************************************************************

void SERCheckDataAvailable(void) {

	if (!SERSetup()) return; 														// Initialise serial I/O if not done
	dataPtr = NULL;  																// No stale write address from last time.
	bool completed = false;
	CONWriteString("Serial link enabled.\r");
	while (!completed) {
		KBDSync();  																// Update USB stuff
		if (cpuMemory[controlPort+3] & 0x80) {  									// ESC pressed ?
			completed = true;
		}
		if (SERIsByteAvailable()) {   												// Something waiting.
			uint8_t length = SERReadByte();  										// Length of command + data
			uint8_t check;
			bool ok = (length != 0) && SERReadByteTimeout(&check);  				// Empty packets are not valid.
			uint8_t checksum = 0;
			for (int i = 0;ok && i < length;i++) {  								// Read in data and calculate checksum
				ok = SERReadByteTimeout(&sBuffer[i]);
				checksum += sBuffer[i];
			}
			if (ok && check == checksum) {  										// Packet arrived intact.
				uint8_t command = sBuffer[0];
				ok = SERCommand(command,sBuffer+1,length-1);  						// Do command.
				SERWriteByte(ok ? SER_ACK : SER_NAK);
				if (!ok) CONWriteString("Serial command %d rejected.\r",command);
				completed = completed || (ok && command == 0); 						// Command 0 detaches.
			} else {
				CONWriteString("Serial packet damaged, resending.\r");
				SERResynchronise();
				SERWriteByte(SER_NAK);
			}
		}
	}
	CONWriteString("Serial link disabled.\r");
}

// ***************************************************************************************
//
//									Handle serial command
//
//		Returns true if the command was valid and carried out.
//
// ***************************************************************************************

static bool SERSetTarget(uint8_t *memory,uint32_t memorySize,uint32_t address) {
	if (address >= memorySize) {  												// Off the end of that memory.
		dataPtr = NULL;
		return false;
	}
	dataBase = dataPtr = memory + address;
	dataEnd = memory + memorySize;
	return true;
}

static bool SERCopyData(uint8_t *target,uint8_t *data,uint8_t size) {
	if (target == NULL || target + size > dataEnd) return false;  			// No address set, or would overflow.
	memcpy(target,data,size);
	return true;
}

static bool SERCommand(uint8_t command,uint8_t *data,uint8_t size) {
	static const uint8_t minSize[] = { 0,0,2,2,2,1,4,1,2,0 };  					// Data bytes each command needs.
	if (command >= sizeof(minSize) || size < minSize[command]) return false;

	uint16_t a;
	switch (command) {
		case 0:  																// 0 detach
			break;
		case 1:  																// 1 data transmit (at the current address)
			if (!SERCopyData(dataPtr,data,size)) return false;
			dataPtr += size;
			break;
		case 2: 																// 2 set 6502 memory address
			return SERSetTarget(cpuMemory,MEMORY_SIZE,data[0] + (data[1] << 8));
		case 3: 																// 3 set gfxmemory address
			return SERSetTarget(gfxObjectMemory,GFX_MEMORY_SIZE,data[0] + (data[1] << 8));
		case 4:  																// 4 set 6502 memory address indirect
			a = data[0] + (data[1] << 8);  										// Get address from here.
			return SERSetTarget(cpuMemory,MEMORY_SIZE,
								cpuMemory[a] + (cpuMemory[(a+1) & 0xFFFF] << 8));
		case 5:
			KBDInsertQueue(data[0]);  											// 5 Insert key in keyboard queue
			break;
		case 6:  																// 6 Set save address
			saveAddress = data[0]+(data[1] << 8);
			saveSize = data[2]+(data[3] << 8);
			break;
		case 7:  																// 7 Save file.
			if (data[0] == 0 || data[0] >= sizeof(fileName) || data[0] > size-1) return false;
			memcpy(fileName,data+1,data[0]);  									// Make C String
			fileName[data[0]] = '\0';
			if (FIOWriteFile(fileName,saveAddress,saveSize) != 0) {  			// Save it
				CONWriteString("Failed to save '%s'\r",fileName);
				return false;
			}
			CONWriteString("Saved '%s' (%d bytes)\r",fileName,saveSize); 		// Announce it.
			break;
		case 8:  																// 8 data transmit at offset from address set
			if (dataPtr == NULL) return false; 									// (can be resent safely)
			return SERCopyData(dataBase + data[0] + (data[1] << 8),data+2,size-2);
		case 9:  																// 9 ping, just acknowledges.
			break;
	}
	return true;
}

// ***************************************************************************************
//
//		Date 		Revision
//		==== 		========
//		30-11-26 	ACK/NAK replies, timeouts and resync instead of hanging or quitting,
//					bounds checks on all commands, commands 8 (offset write) and 9 (ping).
//
// ***************************************************************************************

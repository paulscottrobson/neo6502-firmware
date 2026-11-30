# ***************************************************************************************
# ***************************************************************************************
#
#      Name :      nxmit.py
#      Authors :   Paul Robson (paul@robsons.org.uk)
#      Date :      24th January 2024
#      Reviewed :  No
#      Purpose :   Talk to Neo6502 via the Serial Interface
# 				   You can use this to automate some projects as a library.
#
# ***************************************************************************************
# ***************************************************************************************

import sys,os
import serial,time

# ***************************************************************************************
#
#										Serial Interface
#										================
#
#		Packet is <length> <checksum> <command> <data>, length counts command + data,
#		checksum is their 8 bit sum.
#
#		0 						Detach serial interface
# 		1 <data> 				Copy data to the current address, which then advances
# 		2 ll hh 				Point to memory address hhll
#		3 ll hh 				Point to graphics address hhll
#		4 ll hh 				Point to the address at memory address hhll
#		5 c  					Insert character in keyboard buffer
#		6 ll hh ll hh 			Set start and size for save.
# 		7 len name 				Save file.
#		8 ll hh <data> 			Copy data to the address set by 2/3/4 plus offset hhll
#		9 						Ping (does nothing, just replies)
#
#		Current firmware replies to each packet with ACK (06) or NAK (15). This waits
#		for the reply and resends on NAK or timeout. Older firmware sends no reply ;
#		that is detected at the start, and packets are then paced by time instead.
#
# ***************************************************************************************

class SerialError(Exception):
	pass

class SerialInterface(object):

	ACK = 0x06
	NAK = 0x15

	ACK_TIMEOUT = 1.0 																# Seconds to wait for a reply.
	SAVE_TIMEOUT = 15.0 															# Saving to USB/SD can be slow.
	RETRIES = 5 																	# Attempts per packet.
	BLOCK_SIZE = 240 																# Data bytes per packet.
	#
	#		Set up serial port at a high speed
	#
	def __init__(self,port,legacy = False):
		try:
			self.port = serial.Serial(port,230400,timeout = 0)
		except serial.SerialException as e:
			raise SerialError("Cannot open serial port {0} : {1}".format(port,e))
		self.breakTranmission = 0 													# Testing: 1 bad length, 2 short packet
		self.acknowledged = False if legacy else self._detectAcknowledge()
	#
	#		Ping the Neo6502. If it replies, it supports ACK/NAK.
	#
	def _detectAcknowledge(self):
		self.port.reset_input_buffer()
		for attempt in range(3):
			self._send([9])
			if self._waitReply(0.5) == SerialInterface.ACK:
				return True
		print("No reply from Neo6502 : either the serial link is not enabled, or the firmware")
		print("is too old to acknowledge. Sending without acknowledgement.")
		return False
	#
	#		Send a raw packet
	#
	def _send(self,data):
		data = list(data)
		header = [len(data),sum(data) & 0xFF]  										# Header is the length of attached data + checksum
		if self.breakTranmission == 1:
			header[0] = (header[0]+1) & 0xFF
		if self.breakTranmission == 2:
			data = data[:1]
		self.port.write(bytes(header+data))
		self.port.flush()  															# Wait until it has actually gone.
	#
	#		Wait for ACK or NAK, returns None on timeout. Anything else is noise.
	#
	def _waitReply(self,timeout):
		endTime = time.monotonic() + timeout
		while time.monotonic() < endTime:
			b = self.port.read(1)
			if len(b) > 0 and b[0] in (SerialInterface.ACK,SerialInterface.NAK):
				return b[0]
			if len(b) == 0:
				time.sleep(0.001)
		return None
	#
	#		Transmit a command
	#
	def transmit(self,data,timeout = None):
		if len(data) == 0 or len(data) > 255:
			raise SerialError("Packet must be 1-255 bytes, not {0}".format(len(data)))
		if not self.acknowledged:
			self._send(data)
			time.sleep(0.01) 														# Pacing, also required for Macs.
			return
		for attempt in range(SerialInterface.RETRIES):
			self.port.reset_input_buffer()  										# Ignore stale replies.
			self._send(data)
			reply = self._waitReply(timeout or SerialInterface.ACK_TIMEOUT)
			if reply == SerialInterface.ACK:
				return
			print("\tCommand {0} {1}, retrying.".format(data[0],"rejected" if reply == SerialInterface.NAK else "not acknowledged"))
		raise SerialError("Command {0} failed after {1} attempts.".format(data[0],SerialInterface.RETRIES))
	#
	#		Transmit a single block of data to whatever the current write address has been set to
	#
	def transmitDataBlock(self,data):
		data = list(data)
		packets = 0  																# Tracking information
		for offset in range(0,len(data),SerialInterface.BLOCK_SIZE):
			block = data[offset:offset+SerialInterface.BLOCK_SIZE]
			if self.acknowledged:  													# Offset write, safe to resend.
				self.transmit([8,offset & 0xFF,offset >> 8]+block)
			else:
				self.transmit([1]+block)
			packets += 1  															# Bump packet count.
		print("\tSent {0} bytes in {1} packets.".format(len(data),packets))
	#
	#		Insert the given string in the keyboard queue (use ! for return)
	#
	def transmitString(self,s):
		s = s.replace("!",chr(13))
		for c in s:  																# Send all character in turn.
			self.transmit([5,ord(c) & 0xFF])
	#
	#		Send a file to 6502 memory.
	#
	def transmit6502File(self,fileName,loadAddress,loadIndirect = False):
		self.transmit([4 if loadIndirect else 2,   									# 4 is address indirect, 2 is address
										loadAddress & 0xFF,(loadAddress >> 8) & 0xFF])
		self._transmitFile(fileName)
	#
	#		Send a BASIC program *MUST* be tokenised
	#
	def transmitBASICCode(self,fileName):
		self.transmit6502File(fileName,0x820,True)  								# In BASIC $820/1 holds PAGE.
	#
	#		Load a file to graphics memory
	#
	def transmitGraphicFile(self,fileName):
		self.transmit([3,0,0])  													# 3 sends to graphic memory.
		self._transmitFile(fileName)
	#
	#		Transmit a file.
	#
	def _transmitFile(self,file):
		print("Sending file {0}".format(file))
		self.transmitDataBlock(self._readFile(file))
	#
	def _readFile(self,file):
		try:
			with open(file,"rb") as h:
				return h.read()
		except OSError as e:
			raise SerialError("Cannot read {0} : {1}".format(file,e.strerror))
	#
	#		End a transmission.
	#
	def endTransmit(self):
		self.transmit([0])
		self.port.close()
	#
	#		Copy a file.
	#
	def copyFile(self,fileName):
		size = len(self._readFile(fileName))
		if size == 0 or size > 0xE000:
			raise SerialError("{0} is {1} bytes, must be 1-{2}".format(fileName,size,0xE000))
		loadAddress = 0xE000-size
		self.transmit6502File(fileName,loadAddress)
		self.setSaveAddress(loadAddress,size)
		self.saveFile(fileName.split(os.sep)[-1].lower())
	#
	#		Set the start and length
	#
	def setSaveAddress(self,startAddr,length): 										# 6 sets start and length
		self.transmit([6,startAddr & 0xFF,startAddr >> 8,length & 0xFF,length >> 8])
	#
	#		Save a file
	#
	def saveFile(self,fileName):
		name = [ord(x) for x in fileName]
		if len(name) == 0 or len(name) > 31 or max(name) > 255:
			raise SerialError("Bad file name '{0}' (1-31 characters)".format(fileName))
		self.transmit([7,len(name)]+name,SerialInterface.SAVE_TIMEOUT)

# ***************************************************************************************
#
#						A simple command line driven application
#
# ***************************************************************************************

if __name__ == "__main__":
	args = [a for a in sys.argv[1:] if a != "--legacy"]
	if len(args) < 1:
		print("python nxmit.zip <port> [--legacy] <cmd list>")
		print("\t<port> is COM1 or /dev/ttyUSB0 or similar.")
		print("\t--legacy sends without waiting for acknowledgement (old firmware).")
		print("\tCommands supported are :")
		print("\t\tb:<file>\t\tloads <file> as BASIC")
		print("\t\tf:<file>@<hex>\tLoads <file> into CPU Memory at address <hex>")
		print("\t\tg:<file>\t\tloads <file> into Graphic Memory")
		print("\t\tk:<text>\t\tPush text into keyboard buffer. Use ! for return")
		print("\t\ts:<file>\t\tSave <file> on hardware external storage")
		sys.exit(1)

	try:
		link = SerialInterface(args[0],"--legacy" in sys.argv)
		for cmd in args[1:]:
			if cmd.startswith("b:"):
				link.transmitBASICCode(cmd[2:])
			elif cmd.startswith("g:"):
				link.transmitGraphicFile(cmd[2:])
			elif cmd.startswith("f:"):
				cmd = cmd[2:].split("@")
				if len(cmd) != 2:
					raise SerialError("f: needs <file>@<hex address>")
				link.transmit6502File(cmd[0],int(cmd[1],16) & 0xFFFF,False)
			elif cmd.startswith("k:"):
				link.transmitString(cmd[2:])
			elif cmd.startswith("s:"):
				link.copyFile(cmd[2:])
			else:
				raise SerialError("Unknown command "+cmd)
		link.endTransmit()
	except (SerialError,ValueError) as e:
		print("Error : {0}".format(e))
		sys.exit(1)

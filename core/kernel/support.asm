; ***************************************************************************************
; ***************************************************************************************
;
;      Name :      support.asm
;      Authors :   Paul Robson (paul@robsons.org.uk)
;      Date :      23rd November 2023
;      Reviewed :  No
;      Purpose :   Support functions
;
; ***************************************************************************************
; ***************************************************************************************

; ***************************************************************************************
;
;					  Send message in the following 2 bytes
;
; ***************************************************************************************

KSendMessage:
		jsr		KWaitMessage 				; wait for command to be released.

		sta 	KSMReturnA+1 				; save A reloaded at end.
		pla 								; pop return address to the read instruction
		sta 	KSMRAddress+1 			
		pla
		sta 	KSMRAddress+2

		jsr 	KSMReadAdvance 				; read the command.
		pha 								; save, write it after the command.
		jsr 	KSMReadAdvance 				; read the function number
		sta 	DFunction 					
		pla
		sta 	DCommand 					; save the command, starting the message.
KSMAdvanceReturn:		
		jsr 	KSMReadAdvance 				; use jmp indirect so advance it again.
KSMReturnA:		
		lda 	#$FF 						; original A value
		jmp 	(KSMRAddress+1)

KSMReadAdvance:
		inc 	KSMRAddress+1 				; pre-inc because of 6502 RTS behaviour
		bne 	KSMRAddress
		inc 	KSMRAddress+2
KSMRAddress:
		lda 	$FFFF 						; holds the return address.
		rts

; ***************************************************************************************
;
;							Write character inlined (following byte)
;
; ***************************************************************************************

KWriteCharacterInLine:
		sta 	KSMReturnA+1 				; save A reloaded at end.
		pla 								; pop return address to the read instruction
		sta 	KSMRAddress+1 			
		pla
		sta 	KSMRAddress+2
		jsr 	KSMReadAdvance 				; output a character
		jsr 	KWriteCharacter
		bra 	KSMAdvanceReturn

; ***************************************************************************************
;
;							Write A to the current console
;
; ***************************************************************************************

KWriteCharacter:	
		jsr 	KWaitMessage 				; wait for any previous command to finish.
		pha
		sta 	DParameters 				; sending A
		lda 	#6
		sta 	DFunction 					; we don't inline it because inline uses it
		lda 	#2
		sta 	DCommand
		pla
		rts

; ***************************************************************************************
;
;							Read keystroke from the console
;
; ***************************************************************************************

KReadCharacter:
		jsr 	KWriteCharacterInline		; control X (reverse at cursor)
		.byte 	24
_KRCWait:		
		jsr 	KSendMessage 				; send command 2,1 read keyboard
		.byte 	2,1
		jsr 	KWaitMessage
		lda 	DParameters 				; read result
		beq 	_KRCWait 					; no key, yet.
		jsr 	KWriteCharacterInline		; control X (reverse at cursor)
		.byte 	24
		rts

; ***************************************************************************************
;
;			Wait for the handler process to acknowledge or return a value
;
; ***************************************************************************************

KWaitMessage:
		pha
KWaitMessage1:
		lda 	DCommand 					; wait until the handler has finished.
		bne 	KWaitMessage1
		pla
		rts

; ***************************************************************************************
;
;									Screen Editor input
;
; ***************************************************************************************

KReadLine:
		phx 								; save target address
		phy
_KRLLoop:
		jsr 	KReadCharacter 				; read and echo character
		cmp 	#13 						; exit if CR pressed
		beq 	_KRLExit
		jsr 	KWriteCharacter
		bra 	_KRLLoop
_KRLExit:
		ply
		plx
		stx 	DParameters 				; where the string goes.
		sty 	DParameters+1
		jsr 	KSendMessage 				; send the 'get line' message.
		.byte 	2,3
		jsr 	KWaitMessage
		rts				

; ***************************************************************************************
;
;						Load and Run a BASIC program standalone
;
; ***************************************************************************************

KChainBasicOnlyProgram:
		jsr 	KSendMessage  				; call "Load BASIC"
		.byte 	1,3
		jsr 	KWaitMessage	

		ldy 	#$20 	 					; read PAGE address (base + 32)
		lda 	(0),y
		sta 	$FF06
		iny
		lda 	(0),y
		sta 	$FF07
		iny

		jsr 	KSendMessage  				; Load BASIC program to PAGE.
		.byte 	3,2
		jsr 	KWaitMessage	
		lda 	DError 						; if the load failed, cold start BASIC
		bne 	_KCONoCarry 				; rather than running what is in memory.

		clc 								; point boot address to EXEC (base + 6)
		lda 	0
		adc 	#6
		sta 	0
		bcc 	_KCONoCarry
		inc 	1
_KCONoCarry:
		jmp 	(0)

; ***************************************************************************************
;
;					Extended load functionality with BASIC Preload
;			(Note: it is advised the filename is stored in page 0 or page 1)
;									this runs NEO programs.
;
; ***************************************************************************************

KChainBasicProgram:
		jsr 	KSendMessage  				; call "Load BASIC"
		.byte 	1,3
		jsr 	KWaitMessage	

; ***************************************************************************************
;
;								Extended load functionality
;
; ***************************************************************************************

KLoadExtended:
		jsr 	KSendMessage 				; call the file loader
		.byte 	3,2
		jsr 	KWaitMessage 				; wait for the load to complete.
		lda 	DError  					; no autorun on error
		bne 	_KLEExit
		jsr 	DParameters+4 				; call the autorun, if defined
_KLEExit:		
		rts

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "sys_processor.h"

static BYTE8 memory[MEMSIZE];
LONG32 cycles;

BYTE8 _Read(WORD16 address) {
	return memory[address];
}

void _Write(WORD16 address, BYTE8 value) {
	memory[address] = value;
}

BYTE8 CPUReadMemory(WORD16 address) {
	return memory[address];
}

static bool testBranch(BYTE8 opcode, int bitValue, BYTE8 flags, bool taken,
					   WORD16 address, BYTE8 displacement, int expectedCycles) {
	std::memset(memory, 0, sizeof(memory));
	memory[0xFFFC] = 0x00;
	memory[0xFFFD] = 0x30;
	memory[0x3000] = 0xA9;  // LDA #flags
	memory[0x3001] = flags;
	memory[0x3002] = 0x48;  // PHA
	memory[0x3003] = 0x28;  // PLP
	memory[0x3004] = 0x4C;  // JMP address
	memory[0x3005] = address & 0xFF;
	memory[0x3006] = address >> 8;
	CPUReset6502();
	for (int i = 0; i < 4; i++) CPUExecute6502();

	memory[address] = opcode;
	if (bitValue >= 0) {
		memory[WORD16(address + 1)] = 0x80;
		memory[0x80] = bitValue;
	}
	WORD16 next = WORD16(address + (bitValue >= 0 ? 3 : 2));
	memory[WORD16(next - 1)] = displacement;
	int offset = displacement < 0x80 ? displacement : displacement - 256;
	WORD16 expectedPC = taken ? WORD16(next + offset) : next;
	cycles = 0;
	CPUExecute6502();
	if (cycles == unsigned(expectedCycles) && CPUGetPC65() == expectedPC) return true;

	std::fprintf(stderr, "opcode %02X at %04X, flags %02X, bit value %d: "
				 "expected PC %04X and %d cycles; got PC %04X and %u cycles\n",
				 opcode, address, flags, bitValue, expectedPC, expectedCycles, CPUGetPC65(), cycles);
	return false;
}

// W65C02S cycles for each opcode, before any page crossing or decimal mode penalty.
// 0 marks those not checked by testOpcodes: branches (see main) and $FC, the emulator's debug opcode.
static const BYTE8 baseCycles[256] = {
//	0 1 2 3 4 5 6 7 8 9 A B C D E F
	7,6,2,1,5,3,5,5,3,2,2,1,6,4,6,0,	// 0
	0,5,5,1,5,4,6,5,2,4,2,1,6,4,6,0,	// 1
	6,6,2,1,3,3,5,5,4,2,2,1,4,4,6,0,	// 2
	0,5,5,1,4,4,6,5,2,4,2,1,4,4,6,0,	// 3
	6,6,2,1,3,3,5,5,3,2,2,1,3,4,6,0,	// 4
	0,5,5,1,4,4,6,5,2,4,3,1,8,4,6,0,	// 5
	6,6,2,1,3,3,5,5,4,2,2,1,6,4,6,0,	// 6
	0,5,5,1,4,4,6,5,2,4,4,1,6,4,6,0,	// 7
	0,6,2,1,3,3,3,5,2,2,2,1,4,4,4,0,	// 8
	0,6,5,1,4,4,4,5,2,5,2,1,4,5,5,0,	// 9
	2,6,2,1,3,3,3,5,2,2,2,1,4,4,4,0,	// A
	0,5,5,1,4,4,4,5,2,4,2,1,4,4,4,0,	// B
	2,6,2,1,3,3,5,5,2,2,2,3,4,4,6,0,	// C
	0,5,5,1,4,4,6,5,2,4,3,3,4,4,7,0,	// D
	2,6,2,1,3,3,5,5,2,2,2,1,4,4,6,0,	// E
	0,5,5,1,4,4,6,5,2,4,4,1,0,4,7,0,	// F
};

// Opcodes taking an extra cycle when indexing crosses a page.
static const BYTE8 pageCrossing[] = {
	0x11, 0x31, 0x51, 0x71, 0xB1, 0xD1, 0xF1,		// (zp),Y
	0x19, 0x39, 0x59, 0x79, 0xB9, 0xD9, 0xF9, 0xBE,	// abs,Y
	0x1D, 0x3D, 0x5D, 0x7D, 0xBD, 0xDD, 0xFD, 0xBC, 0x3C,	// abs,X
	0x1E, 0x3E, 0x5E, 0x7E							// shifts abs,X
};

// ADC and SBC, which take an extra cycle in decimal mode.
static const BYTE8 decimalPenalty[] = {
	0x61, 0x65, 0x69, 0x6D, 0x71, 0x72, 0x75, 0x79, 0x7D,
	0xE1, 0xE5, 0xE9, 0xED, 0xF1, 0xF2, 0xF5, 0xF9, 0xFD
};

// Undefined opcodes longer than one byte.
static const struct { BYTE8 opcode, length; } longNops[] = {
	{0x02, 2}, {0x22, 2}, {0x42, 2}, {0x62, 2}, {0x82, 2}, {0xC2, 2}, {0xE2, 2},
	{0x44, 2}, {0x54, 2}, {0xD4, 2}, {0xF4, 2}, {0x5C, 3}, {0xDC, 3}
};

// Every operand address is $40F0, so an index of $0F stays in the page and $10 leaves it.
static unsigned executeOpcode(BYTE8 opcode, BYTE8 index, bool decimal) {
	const BYTE8 setup[] = {
		0xA2, 0xFF, 0x9A,							// LDX #$FF ; TXS
		0xA9, BYTE8(decimal ? 0x08 : 0x00), 0x48, 0x28,	// LDA #flags ; PHA ; PLP
		0xA2, index, 0xA0, index,					// LDX #index ; LDY #index
		0x4C, 0x00, 0x21							// JMP $2100
	};
	std::memset(memory, 0, sizeof(memory));
	memory[0xFFFD] = 0x30;
	std::memcpy(memory + 0x3000, setup, sizeof(setup));
	memory[0x2100] = opcode;
	memory[0x2101] = 0xF0;
	memory[0x2102] = 0x40;
	memory[0xF0] = 0xF0;
	memory[0xF1] = 0x40;
	CPUReset6502();
	while (CPUGetPC65() != 0x2100) CPUExecute6502();
	cycles = 0;
	CPUExecute6502();
	return cycles;
}

static int testOpcodes() {
	int failures = 0;
	for (int opcode = 0; opcode < 256; opcode++) {
		if (baseCycles[opcode] == 0) continue;
		bool crossing = std::memchr(pageCrossing, opcode, sizeof(pageCrossing)) != NULL;
		bool penalty = std::memchr(decimalPenalty, opcode, sizeof(decimalPenalty)) != NULL;
		for (int crossed = 0; crossed <= 1; crossed++) {
			for (int decimal = 0; decimal <= 1; decimal++) {
				unsigned expected = baseCycles[opcode] + (crossing && crossed) + (penalty && decimal);
				unsigned actual = executeOpcode(opcode, crossed ? 0x10 : 0x0F, decimal);
				if (actual == expected) continue;
				std::fprintf(stderr, "opcode %02X, page crossed %d, decimal %d: expected %u cycles, got %u\n",
							 opcode, crossed, decimal, expected, actual);
				failures++;
			}
		}
	}
	for (const auto &nop : longNops) {
		executeOpcode(nop.opcode, 0, false);
		if (CPUGetPC65() == 0x2100 + nop.length) continue;
		std::fprintf(stderr, "opcode %02X: expected length %d, got PC %04X\n", nop.opcode, nop.length, CPUGetPC65());
		failures++;
	}
	return failures;
}

int main() {
	struct Branch {
		BYTE8 opcode, flag;
		bool takenWhenSet;
	};
	const Branch branches[] = {
		{0x10, 0x80, false}, {0x30, 0x80, true},
		{0x50, 0x40, false}, {0x70, 0x40, true},
		{0x90, 0x01, false}, {0xB0, 0x01, true},
		{0xD0, 0x02, false}, {0xF0, 0x02, true}
	};
	struct Destination {
		WORD16 address;
		BYTE8 displacement;
		bool crossesPage;
	};
	const Destination relative[] = {
		{0x2100, 0x00, false}, {0x2100, 0x7F, false}, {0x2110, 0xFE, false},
		{0x2100, 0x80, true}, {0xFFFC, 0x02, true},
		{0x20FD, 0x01, true}, {0x20FE, 0xFE, true},
		{0xFFFE, 0xFF, true}
	};
	const Destination bitRelative[] = {
		{0x2100, 0x00, false}, {0x2100, 0x7F, false}, {0x2110, 0xFE, false},
		{0x2100, 0x80, true}, {0xFFFB, 0x02, true},
		{0x20FC, 0x01, true}, {0x20FD, 0xFD, true},
		{0xFFFD, 0xFF, true}
	};
	int failures = testOpcodes();
	for (const Branch &branch : branches) {
		for (int taken = 0; taken <= 1; taken++) {
			BYTE8 flags = (taken == branch.takenWhenSet) ? branch.flag : 0;
			for (const Destination &dest : relative) {
				int expected = 2 + taken + (taken && dest.crossesPage);
				if (!testBranch(branch.opcode, -1, flags, taken, dest.address, dest.displacement, expected)) failures++;
			}
		}
	}
	for (const Destination &dest : relative) {
		if (!testBranch(0x80, -1, 0, true, dest.address, dest.displacement, 3 + dest.crossesPage)) failures++;
	}
	for (int bit = 0; bit < 8; bit++) {
		for (int set = 0; set <= 1; set++) {
			for (int taken = 0; taken <= 1; taken++) {
				BYTE8 opcode = (set ? 0x8F : 0x0F) + 16 * bit;
				int value = taken == set ? (1 << bit) : 0;
				for (const Destination &dest : bitRelative) {
					int expected = 5 + taken + (taken && dest.crossesPage);
					if (!testBranch(opcode, value, 0, taken, dest.address, dest.displacement, expected)) failures++;
				}
			}
		}
	}
	if (failures) std::fprintf(stderr, "%d CPU timing test(s) failed\n", failures);
	return failures ? 1 : 0;
}

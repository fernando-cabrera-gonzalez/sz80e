/*
 * z80.c - Core Emulation
 *
 * This file implements the core Z80 CPU emulation, including:
 *   - CPU state and register management
 *   - Instruction fetch, decode, and execute logic
 *   - Integration with memory and I/O handlers
 *   - Support for opcode tables and instruction prefixes
 *
 * This is the main engine of the Z80 emulator.
 */

#include <stdlib.h>
#include <memory.h>

#include "dbg.h"
#include "opcodes_bit.h"
#include "opcodes_ext.h"
#include "opcodes_ix.h"
#include "opcodes_iy.h"
#include "opcodes_main.h"
#include "utl.h"
#include "z80.h"

#define MEM_LENGTH          0x10000
#define MEM_BLOCK_LENGTH    0x4000
#define RAM_START           0x4000
#define RAM_LENGTH          (MEM_LENGTH - RAM_START)

#define Z80_HEADER_LENGTH   30
#define Z80_V2_EXTRA_LENGTH 23
#define Z80_RAW_BLOCK       0xFFFF
#define SNA_HEADER_LENGTH   27

#define INT_T_STATES        13
#define INT_IM2_T_STATES    19
#define HALT_T_STATES       4

Z80 z80;
uint8_t numCycles;

uint8_t opcode, extOpcode, extBitOpcode;
uint16_t notImplementedList[256];
uint8_t niSize = 0;
 
Opcode* opcodePtr;
uint16_t extraPrefixCount;
uint16_t extraPrefixBytes;

Z80MemReadFunc memReadFunc;
Z80MemWriteFunc memWriteFunc;
Z80IOReadFunc ioReadFunc;
Z80IOWriteFunc ioWriteFunc;
Z80RenderFunc renderFunc;


    /* ================================================================ */
    /*                           MISC FUNCTIONS                         */
    /* ================================================================ */

unsigned int getParity(uint8_t value) {
    int count = 0;
    uint8_t mask = 0x01;
    for (int i = 0; i < 8; i++) {
        count += (value & mask) != 0;
        mask <<= 1;
    }
    return count % 2 == 0;
}

static uint16_t readWord(const uint8_t* src) {
    return src[0] + (src[1] << 8);
}

// Expands the runs (ED ED count value) of a .z80 data block. Never reads or writes out of bounds.
// Returns false if there is not enough data to fill the destination
static bool uncompressData(const uint8_t* src, long srcLength, uint8_t* dst, long dstLength) {
    const uint8_t* srcEnd = src + srcLength;
    uint8_t* dstEnd = dst + dstLength;

    while (src < srcEnd && dst < dstEnd) {
        if (srcEnd - src >= 4 && src[0] == 0xED && src[1] == 0xED) {
            for (int i = 0; i < src[2] && dst < dstEnd; i++) {
                *dst++ = src[3];
            }
            src += 4;
        } else {
            *dst++ = *src++;
        }
    }
    return dst == dstEnd;
}

// Version 1: a single block with the 48K of RAM
static bool loadZ80V1Data(const uint8_t* bfr, long fileSize, uint8_t* dst) {
    const uint8_t* data = bfr + Z80_HEADER_LENGTH;
    long dataLength = fileSize - Z80_HEADER_LENGTH;
    bool isCompressed = bfr[12] != 0xFF && (bfr[12] & 0x20);

    if (isCompressed) {
        return uncompressData(data, dataLength, dst + RAM_START, RAM_LENGTH);
    }
    if (dataLength < RAM_LENGTH) {
        return false;
    }
    memcpy(dst + RAM_START, data, RAM_LENGTH);
    return true;
}

// Versions 2 and 3: a second header and one block for each 16K page
static bool loadZ80V2Data(const uint8_t* bfr, long fileSize, uint8_t* dst) {
    uint16_t extraLength = readWord(&bfr[30]);
    long dataIndex = Z80_HEADER_LENGTH + 2 + extraLength;

    if (extraLength < Z80_V2_EXTRA_LENGTH || dataIndex > fileSize) {
        return false;
    }

    // Hardware modes 3 (version 2) and 4 (version 3) are the first ones of the 128K models
    if (bfr[34] >= (extraLength == Z80_V2_EXTRA_LENGTH ? 3 : 4)) {
        fprintf(stderr, "Error: only 48K snapshots are supported\n");
        return false;
    }

    while (dataIndex + 3 <= fileSize) {
        uint16_t dataLength = readWord(&bfr[dataIndex]);
        uint8_t page = bfr[dataIndex + 2];
        bool isRaw = dataLength == Z80_RAW_BLOCK;
        long storedLength = isRaw ? MEM_BLOCK_LENGTH : dataLength;
        uint16_t dstAddress = 0;

        dataIndex += 3;
        if (dataIndex + storedLength > fileSize) {
            return false;
        }

        switch (page) {
            case 8:
                dstAddress = 0x4000;
                break;
            case 4:
                dstAddress = 0x8000;
                break;
            case 5:
                dstAddress = 0xC000;
                break;
        }

        // Other pages (e.g. the ROM of an interface) are skipped
        if (dstAddress) {
            if (isRaw) {
                memcpy(&dst[dstAddress], &bfr[dataIndex], MEM_BLOCK_LENGTH);
            } else if (!uncompressData(&bfr[dataIndex], storedLength, &dst[dstAddress], MEM_BLOCK_LENGTH)) {
                return false;
            }
        }
        dataIndex += storedLength;
    }
    return true;
}

bool loadZ80(char* fileName, uint8_t* dst) {
    uint8_t* bfr = (uint8_t *) calloc(MEM_LENGTH, sizeof(uint8_t));
    long fileSize = utl_load_binary(fileName, bfr, MEM_LENGTH);
    bool isV1 = readWord(&bfr[6]) != 0;

    if (fileSize < Z80_HEADER_LENGTH + 2 ||
        !(isV1 ? loadZ80V1Data(bfr, fileSize, dst) : loadZ80V2Data(bfr, fileSize, dst))) {
        free(bfr);
        return false;
    }

    z80.a   = bfr[0];
    z80.f   = bfr[1];
    z80.bc  = readWord(&bfr[2]);
    z80.hl  = readWord(&bfr[4]);
    z80.pc  = readWord(&bfr[isV1 ? 6 : 32]);
    z80.sp  = readWord(&bfr[8]);
    z80.i   = bfr[10];
    z80.r   = (bfr[11] & 0x7F) | ((bfr[12] & 0x01) << 7);

    z80.de  = readWord(&bfr[13]);
    z80.bc2 = readWord(&bfr[15]);
    z80.de2 = readWord(&bfr[17]);
    z80.hl2 = readWord(&bfr[19]);
    z80.af2 = bfr[22] + (bfr[21] << 8);
    z80.iy  = readWord(&bfr[23]);
    z80.ix  = readWord(&bfr[25]);
    z80._iff1 = bfr[27];
    z80._iff2 = bfr[28];
    z80.imode = bfr[29] & 0x03;

    free(bfr);
    return true;
}

bool loadSNA(char* fileName, uint8_t* dst) {
    uint8_t* bfr = (uint8_t *) calloc(MEM_LENGTH, sizeof(uint8_t));
    long fileSize = utl_load_binary(fileName, bfr, MEM_LENGTH);

    if (fileSize < SNA_HEADER_LENGTH + RAM_LENGTH) {
        free(bfr);
        return false;
    }

    // header
    z80.i   = bfr[0];

    z80.hl2 = readWord(&bfr[1]);
    z80.de2 = readWord(&bfr[3]);
    z80.bc2 = readWord(&bfr[5]);
    z80.af2 = readWord(&bfr[7]);

    z80.hl  = readWord(&bfr[9]);
    z80.de  = readWord(&bfr[11]);
    z80.bc  = readWord(&bfr[13]);

    z80.iy  = readWord(&bfr[15]);
    z80.ix  = readWord(&bfr[17]);

    // Only IFF2 is stored. The snapshot is resumed with a RETN, which copies it to IFF1
    z80._iff1 = z80._iff2 = (bfr[19] & 0x04) != 0;

    z80.r   = bfr[20];
    z80.af  = readWord(&bfr[21]);
    z80.sp  = readWord(&bfr[23]);
    z80.imode = bfr[25] & 0x03;

    // data blocks
    memcpy(dst + RAM_START, bfr + SNA_HEADER_LENGTH, RAM_LENGTH);
    z80.pc = dst[z80.sp] + (dst[(uint16_t) (z80.sp + 1)] << 8);
    z80.sp += 2;

    free(bfr);
    return true;
}

void not_imp() {
    uint16_t item = opcode * 256 + extOpcode; 
    bool found = false;
    
    for (int i = 0; i < niSize; i++) {
        if (notImplementedList[i] == item) {
            found = true;
            break;
        }
    }
    
    if (!found) {
        notImplementedList[niSize++] = item;
        printf("ERROR: NOT IMPLEMENTED 0x%04x 0x%01x 0x%01x 0x%01x\n", z80.pc, opcode, extOpcode, extBitOpcode);
    }
}

    /* ================================================================ */
    /*                          Z80 FUNCTIONS                           */
    /* ================================================================ */

uint8_t z80_voidIoReadFunc(uint16_t address) {
    return 0;
} 

void z80_voidIoWriteFunc(uint16_t address, uint8_t value) {
}

void z80_voidRenderFunc() {
}

void z80_init(Z80InitData* z80InitData) {
    z80_reset(z80);

    char* fileName = z80InitData->ramFileName;
    uint8_t* memoryPtr = z80InitData->memoryPtr;
    bool isZ80 = fileName && utl_has_file_extension(fileName, ".z80");
    bool isSNA = fileName && utl_has_file_extension(fileName, ".sna");

    if (fileName && !isZ80 && !isSNA) {
        utl_load_binary(fileName, memoryPtr, MEM_LENGTH);
    } else {
        utl_load_binary("./bin/rom.bin", memoryPtr, MEM_LENGTH);
        if ((isZ80 && !loadZ80(fileName, memoryPtr)) || (isSNA && !loadSNA(fileName, memoryPtr))) {
            fprintf(stderr, "Error loading snapshot %s: starting from the ROM\n", fileName);
        }
    }

    memReadFunc = z80InitData->memReadFunc;
    memWriteFunc = z80InitData->memWriteFunc;
    ioReadFunc = z80InitData->ioReadFunc ? z80InitData->ioReadFunc : z80_voidIoReadFunc;
    ioWriteFunc = z80InitData->ioWriteFunc ? z80InitData->ioWriteFunc : z80_voidIoWriteFunc;
    renderFunc = z80InitData->renderFunc ? z80InitData->renderFunc : z80_voidRenderFunc;
    if (z80InitData->startAddress) {
        z80.pc = z80InitData->startAddress;
    }
}

void z80_reset() {
    z80.f = 0;
    z80.i = 0;
    z80.r = 0;
    z80.pc = 0x0000;
    z80.sp = 0xFFFF;

    z80.imode = 0;
    z80._int = false;
    z80._iff1 = z80._iff2 = false;

    z80._halt = false;
    z80._eiDelay = false;
}

// Number of M1 (opcode fetch) cycles of the current instruction. Each one increments R,
// so prefixed instructions (CB, ED, DD, FD, DDCB, FDCB) increment it more than once.
static uint8_t m1Count = 0;

Opcode* z80_fetchAndDecode() {
    uint8_t op;
    uint8_t prefix = 0;
    uint16_t pc = z80.pc;

    m1Count = 0;
    extraPrefixCount = 0;
    extraPrefixBytes = 0;
    numCycles = 0;

    while (1) {
        op = memReadFunc(pc++);
        m1Count++;

        // DD / FD
        if (op == 0xDD || op == 0xFD) {
            if (prefix == op) {
                extraPrefixCount++;
            }
            prefix = op;
            continue;
        }

        // ED
        if (op == 0xED) {
            extOpcode = memReadFunc(pc++);
            m1Count++;
            extraPrefixBytes = extraPrefixCount;
            numCycles = extraPrefixCount * 4;
            return &extOpcodePtrs[extOpcode];
        }

        // CB
        if (op == 0xCB) {
            if (prefix == 0xDD) {
                pc++;
                extBitOpcode = memReadFunc(pc++);
                extraPrefixBytes = extraPrefixCount;
                numCycles = extraPrefixCount * 4;
                return &ixBitOpcodePtrs[extBitOpcode];
            }
            if (prefix == 0xFD) {
                pc++;
                extBitOpcode = memReadFunc(pc++);
                extraPrefixBytes = extraPrefixCount;
                numCycles = extraPrefixCount * 4;
                return &iyBitOpcodePtrs[extBitOpcode];
            }

            extOpcode = memReadFunc(pc++);
            m1Count++;
            extraPrefixBytes = extraPrefixCount; 
            numCycles = extraPrefixCount * 4;
            return &bitOpcodePtrs[extOpcode];
        }

        break;
    }

    Opcode* instr;
    if (prefix == 0xDD || prefix == 0xFD) {
        Opcode* opcode = prefix == 0xDD ? &ixOpcodePtrs[op] : &iyOpcodePtrs[op];
        if (opcode->ptr != &not_imp) {
            extraPrefixBytes = extraPrefixCount;
        } else {
            extraPrefixBytes = extraPrefixCount + 1;
            m1Count--;      // Only the prefixes are consumed: the opcode is fetched (and counted) in the next step
        }
        return opcode;
    }
    else instr = &opcodePtrs[op];

    extraPrefixBytes = extraPrefixCount;
    numCycles = extraPrefixCount * 4;

    return instr;
}

static inline void z80_inc_r_by(uint8_t count) {
    z80.r = (z80.r & 0x80) | ((z80.r + count) & 0x7f);
}

static inline void z80_inc_r() {
    z80_inc_r_by(1);
}

Opcode* z80_step() {
    Opcode* opcodePtr;
    
    #if DEBUG_LEVEL == DEBUG_LEVEL_FULL
    uint16_t oldPC = z80.pc;
    z80_printState();
    #endif

    opcodePtr = z80_fetchAndDecode();
    z80.pc += opcodePtr->numBytes + extraPrefixBytes;
    z80_inc_r_by(m1Count);

    if (opcodePtr->numCyclesNotMet == 0) {
        opcodePtr->ptr();
        numCycles += opcodePtr->numCycles;
    } else {
        bool condition = opcodePtr->ptrCC();
        numCycles += condition ? opcodePtr -> numCycles : opcodePtr->numCyclesNotMet;
    }

    #if DEBUG_LEVEL == DEBUG_LEVEL_FULL
    z80_printOpcode(opcodePtr, oldPC, 0);
    #endif

    return opcodePtr;
}

static void z80_acceptInt() {
    uint16_t oldPC = z80.pc;

    z80._int = false;
    z80._halt = false;
    z80._iff1 = false;
    z80._iff2 = false;

    z80_inc_r();
    push(oldPC);

    if (z80.imode == 2) {
        // No device drives the data bus of a Spectrum, so the low byte of the vector address is 0xFF
        uint16_t ivtAddress = (z80.i << 8) | 0xFF;
        z80.pc = memReadFunc(ivtAddress) + (memReadFunc(ivtAddress + 1) << 8);
        numCycles += INT_IM2_T_STATES;
    } else {
        // For the same reason, the instruction read in IM 0 is 0xFF (RST 38h): the same as IM 1
        z80.pc = 0x0038;
        numCycles += INT_T_STATES;
    }

    #if DEBUG_LEVEL == DEBUG_LEVEL_FULL
    printf("\n*************** INT %d! PC = 0x%04x -> 0x%04x\n\n", z80.imode, oldPC, z80.pc);
    #endif
}

uint8_t z80_update() {
    numCycles = 0;
    z80._eiDelay = false;

    #if DEBUG_LEVEL == DEBUG_LEVEL_USER
    if (dbg_requested) {
        dbg_requested = false;
        puts("");
        dbg_readCommand();
    }
    #endif

    if (!z80._halt) {
        #if DEBUG_LEVEL == DEBUG_LEVEL_USER
        if (dbg_hasBreakPoint(z80.pc)) {
            printf("Stopped at PC = 0x%04x...\n", z80.pc);
            dbg_readCommand();
        }
        #endif

        opcodePtr = z80_step();

        #if DEBUG_LEVEL == DEBUG_LEVEL_USER
        if (numSteps != -1) {
            if (--numSteps == 0) {
                numSteps = -1;
                dbg_readCommand();
            }
        }
        #endif
    } else {
        z80_inc_r();
        numCycles = HALT_T_STATES;
    }

    // Interrupts are not accepted right after EI, but after the next instruction
    if (z80._int && !z80._eiDelay) {
        renderFunc();

        if (z80._iff1) {
            z80_acceptInt();
        } else {
            z80._int = false;
        }
    }

    return numCycles;
}

#if DEBUG_LEVEL == DEBUG_LEVEL_USER
void z80_debug() {
    dbg_requested = true;
}
#endif

void z80_setInt() {
    z80._int = true;
}

bool z80_isHalted() {
    return z80._halt;
}

void z80_printState() {
    printf("PC = 0x%04x (%05u) SP = 0x%04x (%05u) IX = 0x%04x (%05u) IY = 0x%04x (%05u)\n", z80.pc, z80.pc, z80.sp, z80.sp, z80.ix, z80.ix, z80.iy, z80.iy);
    printf("A  =   0x%02x   (%03hu) F  =   0x%02x   (%03hu) AF = 0x%04x (%05u) I =    0x%02x   (%03hu)\n", z80.a, z80.a, z80.f, z80.f, z80.af, z80.af, z80.i, z80.i);
    printf("B  =   0x%02x   (%03hu) C  =   0x%02x   (%03hu) BC = 0x%04x (%05u) R =    0x%02x   (%03hu)\n", z80.b, z80.b, z80.c, z80.c, z80.bc, z80.bc, z80.r, z80.r);
    printf("D  =   0x%02x   (%03hu) E  =   0x%02x   (%03hu) DE = 0x%04x (%05u) IMODE = %i (%s)\n", z80.d, z80.d, z80.e, z80.e, z80.de, z80.de, z80.imode, z80._iff1 == 0 ? "OFF" : "ON");
    printf("H  =   0x%02x   (%03hu) L  =   0x%02x   (%03hu) HL = 0x%04x (%05u)\n", z80.h, z80.h, z80.l, z80.l, z80.hl, z80.hl);
    puts(  "FLAGS: S   Z   Y   H   X   PV  N   C");
    printf("       %u   %u   %u   %u   %u   %u   %u   %u\n", z80.flags.s, z80.flags.z, z80.flags.y, z80.flags.h, z80.flags.x, z80.flags.pv, z80.flags.n, z80.flags.c);   
}

void z80_printOpcode(Opcode* opcodePtr, uint16_t pc, uint8_t numCycles) {
    puts("-------------------------------------------------------------------------------");
    printf("OPCODE: %s = ", opcodePtr->mnemonic);

    if (numCycles) {
        printf(" -> %d cycles \n-------------------------------------------------------------------------------\n", numCycles);
    } else {
        printf(" -> %d / %d cycles \n-------------------------------------------------------------------------------\n", opcodePtr->numCycles, opcodePtr->numCyclesNotMet);
    }
}
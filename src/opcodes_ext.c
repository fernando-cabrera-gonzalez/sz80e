/*
 * opcodes_ext.c - Extended Instructions (0xED Prefix)
 *
 * This file defines the opcode table and handlers for the Z80 CPU's extended
 * instructions, which are accessed via the 0xED prefix.
 *
 * These include block transfer, I/O, and miscellaneous instructions.
 */

#include "opcodes_ext.h"
#include "z80.h"

    /* ================================================================ */
    /*                    EXT INSTRUCTIONS (0xED)                       */
    /* ================================================================ */
    
// Undefined opcodes (not_imp) behave as an 8 T-state NOP, like in the real Z80
Opcode extOpcodePtrs[256] = {
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		

    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),	

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(in_b_ci, 2, 12, 0),		
    OC(out_ci_b, 2, 12, 0),		
    OC(sbc_hl_bc, 2, 15, 0),		
    OC(ld_nni_bc, 4, 20, 0),		
    OC(neg, 2, 8, 0),		
    OC(retn, 2, 14, 0),
    OC(im_0, 2, 8, 0),
    OC(ld_i_a, 2, 9, 0),
    OC(in_c_ci, 2, 12, 0),
    OC(out_ci_c, 2, 12, 0),
    OC(adc_hl_bc, 2, 15, 0),		
    OC(ld_bc_nni, 4, 20, 0),		
    OC(neg, 2, 8, 0),
    OC(reti, 2, 14, 0),
    OC(im_0, 2, 8, 0),		
    OC(ld_r_a, 2, 9, 0),

    OC(in_d_ci, 2, 12, 0),
    OC(out_ci_d, 2, 12, 0),
    OC(sbc_hl_de, 2, 15, 0),		
    OC(ld_nni_de, 4, 20, 0),		
    OC(neg, 2, 8, 0),		
    OC(retn, 2, 14, 0),		
    OC(im_1, 2, 8, 0),
    OC(ld_a_i, 2, 9, 0),
    OC(in_e_ci, 2, 12, 0),
    OC(out_ci_e, 2, 12, 0),
    OC(adc_hl_de, 2, 15, 0),		
    OC(ld_de_nni, 4, 20, 0),		
    OC(neg, 2, 8, 0),
    OC(retn, 2, 14, 0),		
    OC(im_2, 2, 8, 0),
    OC(ld_a_r, 2, 9, 0),

    OC(in_h_ci, 2, 12, 0),
    OC(out_ci_h, 2, 12, 0),
    OC(sbc_hl_hl, 2, 15, 0),		
    OC(ld_nni_hl_ext, 4, 20, 0),
    OC(neg, 2, 8, 0),
    OC(retn, 2, 14, 0),		
    OC(im_0, 2, 8, 0),		
    OC(rrd, 2, 18, 0),		
    OC(in_l_ci, 2, 12, 0),
    OC(out_ci_l, 2, 12, 0),
    OC(adc_hl_hl, 2, 15, 0),		
    OC(ld_hl_nni_ext, 4, 20, 0),
    OC(neg, 2, 8, 0),
    OC(retn, 2, 14, 0),		
    OC(im_0, 2, 8, 0),		
    OC(rld, 2, 18, 0),	

    OC(in_f_ci, 2, 12, 0),
    OC(out_ci_0, 2, 12, 0),
    OC(sbc_hl_sp, 2, 15, 0),		
    OC(ld_nni_sp, 4, 20, 0),		
    OC(neg, 2, 8, 0),
    OC(retn, 2, 14, 0),		
    OC(im_1, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(in_a_ci, 2, 12, 0),
    OC(out_ci_a, 2, 12, 0),
    OC(adc_hl_sp, 2, 15, 0),		
    OC(ld_sp_nni, 4, 20, 0),		
    OC(neg, 2, 8, 0),
    OC(retn, 2, 14, 0),		
    OC(im_2, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),	
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),	
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(ldi, 2, 16, 0),		
    OC(cpi, 2, 16, 0),		
    OC(ini, 2, 16, 0),
    OC(outi, 2, 16, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(ldd, 2, 16, 0),		
    OC(cpd, 2, 16, 0),		
    OC(ind, 2, 16, 0),
    OC(outd, 2, 16, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC_CC(ldir, 2, 21, 16),		
    OC_CC(cpir, 2, 21, 16),		
    OC_CC(inir, 2, 21, 16),
    OC_CC(otir, 2, 21, 16),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC_CC(lddr, 2, 21, 16),		
    OC_CC(cpdr, 2, 21, 16),		
    OC_CC(indr, 2, 21, 16),
    OC_CC(otdr, 2, 21, 16),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),

    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0),		
    OC(not_imp, 2, 8, 0)
};

void sbc_hl_bc() {
    execute16BitSub(z80.bc, &z80.hl);
}

void ld_nni_bc() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    memWriteFunc(address, z80.c);
    memWriteFunc(address + 1, z80.b);
}

void neg() {
    // HACEMOS 0 - A, VER SI SE PUEDE UNIFICAR CON execute8BitSub
    int16_t uDiff  = 0 - z80.a;
    int16_t  sDiff  = 0 - (char) z80.a;

    z80.flags.c     = uDiff < 0;
    z80.flags.n     = 1;
    z80.flags.pv    = (sDiff > 127) || (sDiff < -128);
    z80.flags.h     = (char) ((0 & 0x0F) - (z80.a & 0x0F)) < 0;
    z80.flags.z     = (uDiff & 0xFF) == 0x00;
    z80.flags.s     = (sDiff & 0x80) != 0;
    
    z80.a = uDiff;
}

void im_0() {
    z80.imode = 0;
}

void ld_i_a() {
    z80.i = z80.a;
}

void adc_hl_bc() {
    execute16BitAdd(z80.bc, &z80.hl, true);
}

void ld_bc_nni() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    z80.b = memReadFunc(address + 1);
    z80.c = memReadFunc(address);
}

void reti() {
    z80.pc = pop();    
}

void retn() {
    z80._iff1 = z80._iff2;
    z80.pc = pop();
}

void ld_r_a() {
    z80.r = z80.a;
}

void sbc_hl_de() {
    execute16BitSub(z80.de, &z80.hl);
}

void ld_nni_de() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    memWriteFunc(address, z80.e);
    memWriteFunc(address + 1, z80.d);
}

void im_1() {
    z80.imode = 1;
}

void adc_hl_de() {
    execute16BitAdd(z80.de, &z80.hl, true);
}

void ld_de_nni() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    z80.d = memReadFunc(address + 1);
    z80.e = memReadFunc(address);
}

void im_2() {
    z80.imode = 2;
}

// Undocumented flags: copies of bits 3 and 5 of the result
static void setXYFlags(uint8_t value) {
    z80.flags.x     = (value >> 3) & 0x01;
    z80.flags.y     = (value >> 5) & 0x01;
}

static void executeLoadAFromIR(uint8_t value) {
    z80.a = value;

    z80.flags.n     = 0;
    z80.flags.pv    = z80._iff2;
    z80.flags.h     = 0;
    z80.flags.z     = (z80.a & 0xFF) == 0x00;
    z80.flags.s     = (z80.a & 0x80) != 0;
    setXYFlags(z80.a);
}

void ld_a_i() {
    executeLoadAFromIR(z80.i);
}

void ld_a_r() {
    executeLoadAFromIR(z80.r);
}

void sbc_hl_hl() {
    execute16BitSub(z80.hl, &z80.hl);
}

void ld_nni_hl_ext() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    memWriteFunc(address, z80.l);
    memWriteFunc(address + 1, z80.h);
}

void ld_hl_nni_ext() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    z80.l = memReadFunc(address);
    z80.h = memReadFunc(address + 1);
}

void rrd() {
    uint8_t n = memReadFunc(z80.hl);
    uint8_t oldA = z80.a;
    uint8_t result = 0;
    
    z80.a &= 0xF0;
    
    z80.a |= n & 0x0F;
    result |= oldA << 4;    
    result |= n >> 4;
    memWriteFunc(z80.hl, result);

    z80.flags.n = 0;
    z80.flags.h = 0;
    z80.flags.pv = getParity(z80.a);
    z80.flags.z = z80.a == 0x00;
    z80.flags.s = (z80.a & 0x80) != 0;
}

void adc_hl_hl() {
    execute16BitAdd(z80.hl, &z80.hl, true);
}

void rld() {
    uint8_t n = memReadFunc(z80.hl);
    uint8_t oldA = z80.a;
    uint8_t result = 0;
    
    z80.a &= 0xF0;
    
    result |= n << 4;    
    z80.a |= (n & 0xF0) >> 4;
    result |= oldA & 0x0F;
    memWriteFunc(z80.hl, result);

    z80.flags.n = 0;
    z80.flags.h = 0;
    z80.flags.pv = getParity(z80.a);
    z80.flags.z = z80.a == 0x00;
    z80.flags.s = (z80.a & 0x80) != 0;
}

void sbc_hl_sp() {
    execute16BitSub(z80.sp, &z80.hl);
}

void adc_hl_sp() {
    execute16BitAdd(z80.sp, &z80.hl, true);
}

void ld_nni_sp() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    memWriteFunc(address, z80.sp & 0x00FF);
    memWriteFunc(address + 1, (z80.sp >> 8) & 0x00FF);
}

void ld_sp_nni() {
    uint16_t address = memReadFunc(z80.pc - 2) + (memReadFunc(z80.pc - 1) << 8);
    z80.sp = memReadFunc(address) + (memReadFunc(address + 1) << 8);
}

void ldi() {
    uint8_t n = memReadFunc(z80.hl++);
    memWriteFunc(z80.de++, n);
    z80.bc--;

    z80.flags.n = 0;
    z80.flags.pv = z80.bc != 0;
    z80.flags.h = 0;
}

void cpi() {
    uint8_t n = memReadFunc(z80.hl++);
    int8_t diff = z80.a - n;
    z80.bc--;

    z80.flags.n = 1;
    z80.flags.pv = z80.bc != 0;
    z80.flags.h = (char) ((z80.a & 0x0F) - (n & 0x0F)) < 0;
    z80.flags.z = diff == 0;
    z80.flags.s = (diff & 0x80) != 0;
}

void ldd() {
    int8_t n = memReadFunc(z80.hl--);
    memWriteFunc(z80.de--, n);
    z80.bc--;

    z80.flags.n = 0;
    z80.flags.pv = z80.bc != 0;
    z80.flags.h = 0;
}

void cpd() {
    uint8_t n = memReadFunc(z80.hl--);
    int8_t diff = z80.a - n;
    z80.bc--;

    z80.flags.n = 1;
    z80.flags.pv = z80.bc != 0;
    z80.flags.h = (char) ((z80.a & 0x0F) - (n & 0x0F)) < 0;
    z80.flags.z = diff == 0;
    z80.flags.s = (diff & 0x80) != 0;
}

bool ldir() {
    return executeConditionalBlock(&ldi, &testBc);        
}

bool cpir() {
    return executeConditionalBlock(&cpi, &testBcAndZ);        
}

bool lddr() {
    return executeConditionalBlock(&ldd, &testBc);        
}

bool cpdr() {
    return executeConditionalBlock(&cpd, testBcAndZ);        
}

// Flags of the block I/O instructions, once B has been decremented. Only Z and N are documented;
// the rest follow the behaviour of the real Z80. 'offset' is C + 1 (INI), C - 1 (IND) or L (OUTI / OUTD)
static void setBlockIOFlags(uint8_t value, uint8_t offset) {
    uint16_t sum = value + offset;

    z80.flags.c     = sum > 0xFF;
    z80.flags.n     = value >> 7;
    z80.flags.pv    = getParity((sum & 0x07) ^ z80.b);
    z80.flags.h     = sum > 0xFF;
    z80.flags.z     = z80.b == 0x00;
    z80.flags.s     = (z80.b & 0x80) != 0;
    setXYFlags(z80.b);
}

static void executeBlockIn(int8_t step) {
    uint8_t n = ioReadFunc(z80.bc);
    memWriteFunc(z80.hl, n);
    z80.hl += step;
    z80.b--;
    setBlockIOFlags(n, z80.c + step);
}

static void executeBlockOut(int8_t step) {
    uint8_t n = memReadFunc(z80.hl);
    z80.hl += step;
    z80.b--;        // B is decremented before it is placed in the address bus
    ioWriteFunc(z80.bc, n);
    setBlockIOFlags(n, z80.l);
}

static bool testB() {
    return z80.b;
}

void ini() {
    executeBlockIn(1);
}

void ind() {
    executeBlockIn(-1);
}

void outi() {
    executeBlockOut(1);
}

void outd() {
    executeBlockOut(-1);
}

bool inir() {
    return executeConditionalBlock(&ini, &testB);
}

bool indr() {
    return executeConditionalBlock(&ind, &testB);
}

bool otir() {
    return executeConditionalBlock(&outi, &testB);
}

bool otdr() {
    return executeConditionalBlock(&outd, &testB);
}

void in_b_ci() {
    executeExtIn(&z80.b);
}

void in_c_ci() {
    executeExtIn(&z80.c);
}

void in_d_ci() {
    executeExtIn(&z80.d);
}

void in_e_ci() {
    executeExtIn(&z80.e);
}

void in_h_ci() {
    executeExtIn(&z80.h);
}

void in_l_ci() {
    executeExtIn(&z80.l);
}

void in_a_ci() {
    executeExtIn(&z80.a);
}

void in_f_ci() {
    uint8_t n;      // Only the flags are affected
    executeExtIn(&n);
}

void out_ci_b() {
    ioWriteFunc(z80.bc, z80.b);
}

void out_ci_c() {
    ioWriteFunc(z80.bc, z80.c);
}

void out_ci_d() {
    ioWriteFunc(z80.bc, z80.d);
}

void out_ci_e() {
    ioWriteFunc(z80.bc, z80.e);
}

void out_ci_h() {
    ioWriteFunc(z80.bc, z80.h);
}

void out_ci_l() {
    ioWriteFunc(z80.bc, z80.l);
}

void out_ci_a() {
    ioWriteFunc(z80.bc, z80.a);
}

void out_ci_0() {
    ioWriteFunc(z80.bc, 0x00);
}

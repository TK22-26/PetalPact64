// Ahead-of-time translation of the verified NHFJ program. GPL-2.0-or-later.
// Compilation finishes before the device runtime boots. No translation,
// opcode decoding or interpreter entry point exists on the execution path.
#include "sljit/sljit_src/sljitLir.h"
#include "services.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define PUBLIC __declspec(dllexport)
#else
#define PUBLIC __attribute__((visibility("default")))
#endif

typedef struct sljit_compiler Compiler;
typedef struct sljit_label Label;
typedef struct sljit_jump Jump;
typedef void (*Program)(Cpu*,int64_t*,void*);
typedef uint32_t Word;

extern int frame_break;
int g_mi_window_active;
static uint64_t blocks, instructions;
static Word failure, block_pc;
static int started;
static Program program;

PUBLIC uint64_t n64_recomp_blocks(void) { return blocks; }
PUBLIC uint64_t n64_recomp_instructions(void) { return instructions; }
PUBLIC Word n64_program_error(void) { return failure; }

static void fault(Word pc) {
    failure = pc ? pc : 1;
}

// The R4300 clock is advanced at control transfers. Exception handlers
// can replace the next address while a device access runs in a delay slot.
static void finish_branch(Cpu *cpu, Word target, Word pc, Word idle) {
    instructions+=(pc-block_pc)/4+1+cpu->delay_slot;
    if (idle && target == pc) {
        cpu->interp_PC.addr = pc;
        cp0_update_count(cpu);
        int *ticks = r4300_cp0_cycle_count(&cpu->cp0);
        if (*ticks < 0) {
            r4300_cp0_regs(&cpu->cp0)[CP0_COUNT_REG] -= *ticks;
            *ticks = 0;
        }
    }
    cp0_update_count(cpu);
    cpu->delay_slot = 0;
    if (!cpu->skip_jump) cpu->interp_PC.addr = target;
    cpu->cp0.last_addr = cpu->interp_PC.addr;
    if (*r4300_cp0_cycle_count(&cpu->cp0) >= 0) gen_interrupt(cpu);
}

static int floating_condition(Cpu *cpu) {
    if (check_cop1_unusable(cpu)) return -1;
    return (*r4300_cp1_fcr31(&cpu->cp1) & FCR31_CMP_BIT) != 0;
}

// S0 holds the device context, S1 the integer register file. S2 keeps
// a resolved branch target live across the delay slot and device calls.
#define GPR(i) SLJIT_MEM1(SLJIT_S1), (sljit_sw)(8*(i))
#define FIELD(m) SLJIT_MEM1(SLJIT_S0), (sljit_sw)offsetof(Cpu,m)
#define IMM(x) SLJIT_IMM, (sljit_sw)(x)
#define REG(x) SLJIT_R##x, 0
#define CPU SLJIT_S0, 0
#define TARGET SLJIT_S2, 0
#define MOV(dst,src) sljit_emit_op1(c, SLJIT_MOV, dst,src)
#define MOV32(dst,src) sljit_emit_op1(c, SLJIT_MOV32, dst,src)
#define EMIT_CALL(fn,args) sljit_emit_icall(c,SLJIT_CALL,args,IMM(fn))
#define BIND(j) sljit_set_label((j),sljit_emit_label(c))

static void invalid(Compiler *c,Word pc) {
    MOV32(REG(0),IMM(pc));
    EMIT_CALL(fault,SLJIT_ARGS1V(32));
    sljit_emit_return_void(c);
}

static void service(Compiler *c, Word pc, Service fn, unsigned a, unsigned b, int v, int slot) {
    if (!fn) { invalid(c,pc); return; }
    MOV32(FIELD(interp_PC.addr),IMM(pc));
    MOV(REG(0),CPU);
    MOV32(REG(1),IMM(a));
    MOV32(REG(2),IMM(b));
    MOV32(REG(3),IMM(v));
    EMIT_CALL(fn,SLJIT_ARGS4V(P,32,32,32));
    if (!b || !v) MOV(GPR(0),IMM(0));
    if (!slot && fn==hw_ERET) {
        sljit_emit_return_void(c);
    } else if (!slot) {
        Jump *ok = sljit_emit_cmp(c,SLJIT_EQUAL|SLJIT_32,FIELD(interp_PC.addr),IMM(pc+4));
        sljit_emit_return_void(c);
        BIND(ok);
    }
}

static void binary(Compiler *c,int op,unsigned dst,unsigned left,int right,sljit_sw arg) {
    if (!dst) return;
    sljit_emit_op2(c,op,REG(0),GPR(left),right,arg);
    if (op & SLJIT_32) sljit_emit_op1(c,SLJIT_MOV_S32,REG(0),REG(0));
    MOV(GPR(dst),REG(0));
}

static void less(Compiler *c,unsigned dst,unsigned left,int right,sljit_sw arg,int sign) {
    if (!dst) return;
    sljit_emit_op2u(c,SLJIT_SUB | (sign ? SLJIT_SET_SIG_LESS : SLJIT_SET_LESS),
                    GPR(left),right,arg);
    sljit_emit_op_flags(c,SLJIT_MOV,GPR(dst),sign ? SLJIT_SIG_LESS : SLJIT_LESS);
}

static int is_branch(Word w) {
    unsigned op=w>>26, rt=(w>>16)&31;
    return (op==0 && ((w&63)==8 || (w&63)==9)) ||
           (op==1 && (rt<=3 || (rt>=16 && rt<=19))) ||
           (op>=2 && op<=7) || (op>=20 && op<=23) ||
           (op==17 && ((w>>21)&31)==8);
}

static void statement(Compiler *c,Word pc,Word w,int slot) {
    unsigned op=w>>26, rs=w>>21&31, rt=w>>16&31, rd=w>>11&31, sh=w>>6&31, f=w&63;
    int imm=(int16_t)w;
    if (!w) return;
    switch (op) {
    case 0:
        switch (f) {
        case 0: binary(c,SLJIT_MSHL32,rd,rt,IMM(sh)); return;
        case 2: binary(c,SLJIT_MLSHR32,rd,rt,IMM(sh)); return;
        case 3: binary(c,SLJIT_MASHR32,rd,rt,IMM(sh)); return;
        case 4: binary(c,SLJIT_MSHL32,rd,rt,GPR(rs)); return;
        case 6: binary(c,SLJIT_MLSHR32,rd,rt,GPR(rs)); return;
        case 7: binary(c,SLJIT_MASHR32,rd,rt,GPR(rs)); return;
        case 15: return; // SYNC, one CPU thread
        case 16: if(rd) MOV(GPR(rd),FIELD(hi)); return;
        case 17: MOV(FIELD(hi),GPR(rs)); return;
        case 18: if(rd) MOV(GPR(rd),FIELD(lo)); return;
        case 19: MOV(FIELD(lo),GPR(rs)); return;
        case 20: binary(c,SLJIT_MSHL,rd,rt,GPR(rs)); return;
        case 22: binary(c,SLJIT_MLSHR,rd,rt,GPR(rs)); return;
        case 23: binary(c,SLJIT_MASHR,rd,rt,GPR(rs)); return;
        case 33: binary(c,SLJIT_ADD32,rd,rs,GPR(rt)); return;
        case 35: binary(c,SLJIT_SUB32,rd,rs,GPR(rt)); return;
        case 36: binary(c,SLJIT_AND,rd,rs,GPR(rt)); return;
        case 37: binary(c,SLJIT_OR,rd,rs,GPR(rt)); return;
        case 38: binary(c,SLJIT_XOR,rd,rs,GPR(rt)); return;
        case 39:
            if (rd) {
                sljit_emit_op2(c,SLJIT_OR,REG(0),GPR(rs),GPR(rt));
                sljit_emit_op2(c,SLJIT_XOR,GPR(rd),REG(0),IMM(-1));
            }
            return;
        case 42: case 43: less(c,rd,rs,GPR(rt),f==42); return;
        case 45: binary(c,SLJIT_ADD,rd,rs,GPR(rt)); return;
        case 47: binary(c,SLJIT_SUB,rd,rs,GPR(rt)); return;
        case 56: case 60: binary(c,SLJIT_MSHL,rd,rt,IMM(sh+(f&4)*8)); return;
        case 58: case 62: binary(c,SLJIT_MLSHR,rd,rt,IMM(sh+(f&4)*8)); return;
        case 59: case 63: binary(c,SLJIT_MASHR,rd,rt,IMM(sh+(f&4)*8)); return;
        default: service(c,pc,exceptional_ops[f],rs,rt,rd,slot); return;
        }
    case 1: service(c,pc,trap_ops[rt],rs,rt,imm,slot); return;
    case 8: case 24: service(c,pc,op==8 ? hw_ADDI : hw_DADDI,rs,rt,imm,slot); return;
    case 9: binary(c,SLJIT_ADD32,rt,rs,IMM(imm)); return;
    case 10: case 11: less(c,rt,rs,IMM(imm),op==10); return;
    case 12: binary(c,SLJIT_AND,rt,rs,IMM(w&65535)); return;
    case 13: binary(c,SLJIT_OR,rt,rs,IMM(w&65535)); return;
    case 14: binary(c,SLJIT_XOR,rt,rs,IMM(w&65535)); return;
    case 15: if(rt) MOV(GPR(rt),IMM((int32_t)(w<<16))); return;
    case 16: service(c,pc,rs==16 ? system_ops[f] : control_regs[rs],rd,rt,0,slot); return;
    case 17:
        if (rs>=16 && rs<22) service(c,pc,floating_ops[rs-16][f],rd,rt,sh,slot);
        else service(c,pc,floating_regs[rs],rd,rt,0,slot);
        return;
    case 25: binary(c,SLJIT_ADD,rt,rs,IMM(imm)); return;
    case 47: return; // CACHE
    default: service(c,pc,memory_ops[op],rs,rt,imm,slot); return;
    }
}

// Resolve a branch before its delay slot, especially when JALR aliases
// its link and source. A likely branch annuls the slot on the untaken path.
static void branch(Compiler *c,Word pc,Word w,Word delay) {
    unsigned op=w>>26, rs=w>>21&31, rt=w>>16&31, link=0;
    Word target=pc+4+4*(int32_t)(int16_t)w;
    int likely=0;
    Jump *no=NULL;
    if (op==0) {
        MOV(TARGET,GPR(rs));
        if ((w&63)==9) link=w>>11&31;
    } else if (op==2 || op==3) {
        target=((pc+4)&0xf0000000u) | ((w&0x03ffffffu)<<2);
        if (op==3) link=31;
    } else if (op==1) {
        if (rt&16) link=31;
        likely=rt&2;
        no=sljit_emit_cmp(c,rt&1 ? SLJIT_SIG_LESS : SLJIT_SIG_GREATER_EQUAL,GPR(rs),IMM(0));
    } else if (op==17) {
        MOV32(FIELD(interp_PC.addr),IMM(pc));
        MOV(REG(0),CPU);
        EMIT_CALL(floating_condition,SLJIT_ARGS1(32,P));
        Jump *usable=sljit_emit_cmp(c,SLJIT_NOT_EQUAL|SLJIT_32,REG(0),IMM(-1));
        sljit_emit_return_void(c);
        BIND(usable);
        no=sljit_emit_cmp(c,SLJIT_NOT_EQUAL|SLJIT_32,REG(0),IMM(rt&1));
        likely=rt&2;
    } else {
        likely=op&16;
        switch (op&3) {
        case 0: no=sljit_emit_cmp(c,SLJIT_NOT_EQUAL,GPR(rs),GPR(rt)); break;
        case 1: no=sljit_emit_cmp(c,SLJIT_EQUAL,GPR(rs),GPR(rt)); break;
        case 2: no=sljit_emit_cmp(c,SLJIT_SIG_GREATER,GPR(rs),IMM(0)); break;
        case 3: no=sljit_emit_cmp(c,SLJIT_SIG_LESS_EQUAL,GPR(rs),IMM(0)); break;
        }
    }
    if (op!=0) MOV(TARGET,IMM(target));
    // A likely branch uses zero for its annulled path. All direct
    // destinations in this title lie in the upper half of the address space.
    if (no) {
        Jump *taken=sljit_emit_jump(c,SLJIT_JUMP);
        BIND(no);
        MOV(TARGET,IMM(likely ? 0 : pc+8));
        BIND(taken);
    }
    if (link) MOV(GPR(link),IMM((int32_t)(pc+8)));
    Jump *annul=NULL;
    if (likely) annul=sljit_emit_cmp(c,SLJIT_EQUAL,TARGET,IMM(0));
    MOV32(FIELD(delay_slot),IMM(1));
    MOV32(FIELD(interp_PC.addr),IMM(pc+8));
    if (is_branch(delay)) invalid(c,pc+4);
    else statement(c,pc+4,delay,1);
    if (annul) {
        Jump *done=sljit_emit_jump(c,SLJIT_JUMP);
        BIND(annul);
        MOV(TARGET,IMM(pc+8));
        MOV32(FIELD(interp_PC.addr),IMM(pc+8));
        BIND(done);
    }
    MOV(REG(0),CPU);
    MOV32(REG(1),TARGET);
    MOV32(REG(2),IMM(pc));
    MOV32(REG(3),IMM(delay==0 && op && target==pc));
    EMIT_CALL(finish_branch,SLJIT_ARGS4V(P,32,32,32));
    sljit_emit_return_void(c);
}

typedef struct {
    Word start, offset, bytes;
    void **native;
} Section;

// The IPL copies part of itself into low memory. Once the main program
// starts, the OS installs the same four-word exception stub at four vectors.
static Section sections[] = {
    {0xa4000040,0x40,0xfc0,NULL},
    {0x80000000,0x4c0,0xb40,NULL},
    {0x80025c00,0x1000,0x6ba30-0x1000,NULL},
    {0x80000000,0x4d690,16,NULL},
    {0x80000080,0x4d690,16,NULL},
    {0x80000100,0x4d690,16,NULL},
    {0x80000180,0x4d690,16,NULL}
};
enum { section_count=sizeof(sections)/sizeof(sections[0]) };
static int booting;
static Word read_be(const uint8_t *p) {
    return (Word)p[0]<<24 | (Word)p[1]<<16 | (Word)p[2]<<8 | p[3];
}

PUBLIC void n64_release(void) {
    if (program) sljit_free_code((void*)program,NULL);
    program=NULL;
    for (int k=0;k<section_count;++k) {
        free(sections[k].native);
        sections[k].native=NULL;
    }
    started=0;
}

PUBLIC int n64_prepare(const uint8_t *rom,size_t size) {
    if (!rom || size!=0x800000 || memcmp(rom+59,"NHFJ",4)) return 0;
    n64_release();
    Compiler *c=sljit_create_compiler(NULL);
    if (!c) return 0;
    // One prologue serves every entry point. Only the address map and
    // native code survive compilation. All section bounds are fixed for NHFJ.
    sljit_emit_enter(c,0,SLJIT_ARGS3V(P,P,P),4,3,0);
    sljit_emit_ijump(c,SLJIT_JUMP,TARGET);
    for (int k=0;k<section_count;++k) {
        Section *s=&sections[k];
        s->native=calloc(s->bytes/4,sizeof(void*));
        if (!s->native) goto fail;
        for (unsigned off=0;off<s->bytes;off+=4) {
            Word pc=s->start+off;
            const uint8_t *p=rom+s->offset+off;
            Word w=read_be(p);
            s->native[off/4]=sljit_emit_label(c);
            if (is_branch(w)) branch(c,pc,w,read_be(p+4));
            else statement(c,pc,w,0);
            if (sljit_get_compiler_error(c)) goto fail;
        }
        invalid(c,s->start+s->bytes);
    }
    program=(Program)sljit_generate_code(c,0,NULL);
    if (!program) goto fail;
    for (int k=0;k<section_count;++k) {
        Section *s=&sections[k];
        for (unsigned j=0;j<s->bytes/4;++j)
            s->native[j]=(void*)sljit_get_label_addr((Label*)s->native[j]);
    }
    sljit_free_compiler(c);
    blocks=instructions=0;
    failure=0;
    booting=1;
    return 1;
fail:
    sljit_free_compiler(c);
    n64_release();
    return 0;
}

static void *entry(Word pc) {
    if (pc&3) return NULL;
    Section *main_text=&sections[2];
    if (pc-main_text->start<main_text->bytes) {
        booting=0;
        return main_text->native[(pc-main_text->start)/4];
    }
    for (int k=booting?0:3;k<(booting?2:section_count);++k) {
        Section *s=&sections[k];
        if (pc-s->start<s->bytes) return s->native[(pc-s->start)/4];
    }
    return NULL;
}

void run_petal_program(Cpu *cpu) {
    if (!started) {
        started=1;
        *r4300_pc_struct(cpu)=&cpu->interp_PC;
        cpu->interp_PC.addr=cpu->cp0.last_addr=cpu->start_address;
    }
    while (!*r4300_stop(cpu) && !frame_break && !failure) {
        Word pc=cpu->interp_PC.addr;
        void *address=program ? entry(pc) : NULL;
        if (!address) { fault(pc); break; }
        cpu->regs[0]=0;
        block_pc=pc;
        program(cpu,cpu->regs,address);
        ++blocks;
    }
    if (failure) *r4300_stop(cpu)=1;
}

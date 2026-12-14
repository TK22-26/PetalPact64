// Bridge to the pinned hardware runtime. This file is compiled in the
// runtime, under the same GPL terms as its MIPS arithmetic and device code.
// Each call site has a fixed destination and three predecoded operands.
// No instruction fetch, decoder or guest instruction loop is involved.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <inttypes.h>
#include "api/callbacks.h"
#include "api/debugger.h"
#include "api/m64p_types.h"
#include "device/aleck64/aleck64.h"
#include "device/memory/m64p_memory.h"
#include "device/r4300/r4300_core.h"
#include "osal/preproc.h"

typedef struct r4300_core Cpu;
typedef void (*Service)(Cpu*, unsigned, unsigned, int);

#define DECLARE_R4300
#define PCADDR r4300->interp_PC.addr
#define ADD_TO_PC(x) (PCADDR += 4*(x))
#define DECLARE_INSTRUCTION(name) \
    static inline void hw_##name(Cpu* r4300, unsigned src_, unsigned target_, int value_)
#define DECLARE_JUMP(name, destination, condition, link, likely, cop1)
#define rrs r4300->regs[src_]
#define rrt r4300->regs[target_]
#define rrd r4300->regs[value_]
#define rrs32 ((int32_t)rrs)
#define rrt32 (*(int32_t *)&rrt)
#define rrd32 ((int32_t)rrd)
#define rsa value_
#define irs rrs
#define irt rrt
#define irs32 rrs32
#define irt32 rrt32
#define iimmediate value_
#define ioffset value_
#define ibase rrs
#define lfbase src_
#define lfft target_
#define lfoffset value_
#define cffs src_
#define cfft target_
#define cffd value_
#define rfs src_
#include "device/r4300/mips_instructions.def"
#undef DECLARE_R4300
#undef PCADDR
#undef ADD_TO_PC
#undef DECLARE_INSTRUCTION
#undef DECLARE_JUMP
#undef rrs
#undef rrt
#undef rrd
#undef rrs32
#undef rrt32
#undef rrd32
#undef rsa
#undef irs
#undef irt
#undef irs32
#undef irt32
#undef iimmediate
#undef ioffset
#undef ibase
#undef lfbase
#undef lfft
#undef lfoffset
#undef cffs
#undef cfft
#undef cffd
#undef rfs

// These tables are consulted only by the compiler, before machine startup.
// The compiled code calls the chosen helper directly.
static const Service memory_ops[64] = {
    [26]=hw_LDL, [27]=hw_LDR, [32]=hw_LB, [33]=hw_LH, [34]=hw_LWL,
    [35]=hw_LW, [36]=hw_LBU, [37]=hw_LHU, [38]=hw_LWR, [39]=hw_LWU,
    [40]=hw_SB, [41]=hw_SH, [42]=hw_SWL, [43]=hw_SW, [44]=hw_SDL,
    [45]=hw_SDR, [46]=hw_SWR, [48]=hw_LL, [49]=hw_LWC1, [52]=hw_LLD,
    [53]=hw_LDC1, [55]=hw_LD, [56]=hw_SC, [57]=hw_SWC1, [60]=hw_SCD,
    [61]=hw_SDC1, [63]=hw_SD
};

static const Service exceptional_ops[64] = {
    [12]=hw_SYSCALL, [13]=hw_BREAK, [24]=hw_MULT, [25]=hw_MULTU,
    [26]=hw_DIV, [27]=hw_DIVU, [28]=hw_DMULT, [29]=hw_DMULTU,
    [30]=hw_DDIV, [31]=hw_DDIVU, [32]=hw_ADD, [34]=hw_SUB,
    [44]=hw_DADD, [46]=hw_DSUB, [48]=hw_TGE, [49]=hw_TGEU,
    [50]=hw_TLT, [51]=hw_TLTU, [52]=hw_TEQ, [54]=hw_TNE
};

static const Service trap_ops[32] = {
    [8]=hw_TGEI, [9]=hw_TGEIU, [10]=hw_TLTI, [11]=hw_TLTIU,
    [12]=hw_TEQI, [14]=hw_TNEI
};
static const Service system_ops[64] = {
    [1]=hw_TLBR, [2]=hw_TLBWI, [6]=hw_TLBWR, [8]=hw_TLBP, [24]=hw_ERET
};
static const Service control_regs[32] = {
    [0]=hw_MFC0, [1]=hw_DMFC0, [4]=hw_MTC0, [5]=hw_MTC0
};
static const Service floating_regs[32] = {
    [0]=hw_MFC1, [1]=hw_DMFC1, [2]=hw_CFC1, [3]=hw_DCFC1,
    [4]=hw_MTC1, [5]=hw_DMTC1, [6]=hw_CTC1, [7]=hw_DCTC1
};
#define PRECISION(T) \
    [0]=hw_ADD_##T, [1]=hw_SUB_##T, [2]=hw_MUL_##T, [3]=hw_DIV_##T, \
    [4]=hw_SQRT_##T, [5]=hw_ABS_##T, [6]=hw_MOV_##T, [7]=hw_NEG_##T, \
    [8]=hw_ROUND_L_##T, [9]=hw_TRUNC_L_##T, [10]=hw_CEIL_L_##T, [11]=hw_FLOOR_L_##T, \
    [12]=hw_ROUND_W_##T, [13]=hw_TRUNC_W_##T, [14]=hw_CEIL_W_##T, [15]=hw_FLOOR_W_##T, \
    [36]=hw_CVT_W_##T, [37]=hw_CVT_L_##T, \
    [48]=hw_C_F_##T, [49]=hw_C_UN_##T, [50]=hw_C_EQ_##T, [51]=hw_C_UEQ_##T, \
    [52]=hw_C_OLT_##T, [53]=hw_C_ULT_##T, [54]=hw_C_OLE_##T, [55]=hw_C_ULE_##T, \
    [56]=hw_C_SF_##T, [57]=hw_C_NGLE_##T, [58]=hw_C_SEQ_##T, [59]=hw_C_NGL_##T, \
    [60]=hw_C_LT_##T, [61]=hw_C_NGE_##T, [62]=hw_C_LE_##T, [63]=hw_C_NGT_##T
static const Service floating_ops[6][64] = {
    [0]={ PRECISION(S), [33]=hw_CVT_D_S },
    [1]={ PRECISION(D), [32]=hw_CVT_S_D },
    [4]={ [32]=hw_CVT_S_W, [33]=hw_CVT_D_W },
    [5]={ [32]=hw_CVT_S_L, [33]=hw_CVT_D_L }
};
#undef PRECISION

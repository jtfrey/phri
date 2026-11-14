
#ifndef __PHRI_AS_RSVDWORD_H__
#define __PHRI_AS_RSVDWORD_H__

#include "phri-as-str.h"
#include "phri-as-hashtable.h"

/**
 * Ids for all of the reserved words the assembler groks
 * The assembler handles three variants of reserved word:
 *
 *     1. A /directive/ is a word that affects how the assembler produces code
 *     2. A /register/ is a named CPU register in the ISA
 *     3. An /instruction/ is an entity that produces bytes within the assembled
 *        code
 *
 * Each word is assigned a variant in bits 8 and 9 and a unique index in the lowest
 * 8 bits.  Instructions are split into "pure" pseudo instructions that have no
 * direct analog in the ISA and instructions which exist in the ISA (and may have
 * recognized addressing modes that are effectively pseudo instructions).  Bit 7
 * in the \ref kphri_as_rsvdword_type_instr group is used to indicate pure
 * pseudo-instructions.
 */
enum {
    kphri_as_rsvdword_type_instr        = 0b01 << 8,
    kphri_as_rsvdword_type_directive    = 0b10 << 8,
    kphri_as_rsvdword_type_register     = 0b11 << 8,
    
    kphri_as_rsvdword_type_pure_pseudo  = 0b011 << 7
};

enum {
    kphri_as_not_rsvdword               = 0,
    
    kphri_as_rsvdword_add               = kphri_as_rsvdword_type_instr | 0,
    kphri_as_rsvdword_addc,
    kphri_as_rsvdword_sub,
    kphri_as_rsvdword_subc,
    kphri_as_rsvdword_and,
    kphri_as_rsvdword_ands,
    kphri_as_rsvdword_or,
    kphri_as_rsvdword_ors,
    kphri_as_rsvdword_xor,
    kphri_as_rsvdword_xors,
    kphri_as_rsvdword_lsl,
    kphri_as_rsvdword_lsr,
    kphri_as_rsvdword_asr,
    kphri_as_rsvdword_ror,
    kphri_as_rsvdword_cmp,
    kphri_as_rsvdword_cmn,
    kphri_as_rsvdword_sr,
    kphri_as_rsvdword_mov,
    kphri_as_rsvdword_movk,
    kphri_as_rsvdword_movkn,
    kphri_as_rsvdword_movz,
    kphri_as_rsvdword_movzn,
    kphri_as_rsvdword_ldr,
    kphri_as_rsvdword_ldl,
    kphri_as_rsvdword_ldh,
    kphri_as_rsvdword_ldr_eq,
    kphri_as_rsvdword_ldr_ne,
    kphri_as_rsvdword_ldr_vs,
    kphri_as_rsvdword_ldr_vc,
    kphri_as_rsvdword_ldr_cs,
    kphri_as_rsvdword_ldr_cc,
    kphri_as_rsvdword_ldr_mi,
    kphri_as_rsvdword_ldr_pl,
    kphri_as_rsvdword_sto,
    kphri_as_rsvdword_stl,
    kphri_as_rsvdword_sth,
    kphri_as_rsvdword_sto_eq,
    kphri_as_rsvdword_sto_ne,
    kphri_as_rsvdword_sto_vs,
    kphri_as_rsvdword_sto_vc,
    kphri_as_rsvdword_sto_cs,
    kphri_as_rsvdword_sto_cc,
    kphri_as_rsvdword_sto_mi,
    kphri_as_rsvdword_sto_pl,
    kphri_as_rsvdword_b,
    kphri_as_rsvdword_b_eq,
    kphri_as_rsvdword_b_ne,
    kphri_as_rsvdword_b_vs,
    kphri_as_rsvdword_b_vc,
    kphri_as_rsvdword_b_cs,
    kphri_as_rsvdword_b_cc,
    kphri_as_rsvdword_b_mi,
    kphri_as_rsvdword_b_pl,
    kphri_as_rsvdword_bl,
    kphri_as_rsvdword_bl_eq,
    kphri_as_rsvdword_bl_ne,
    kphri_as_rsvdword_bl_vs,
    kphri_as_rsvdword_bl_vc,
    kphri_as_rsvdword_bl_cs,
    kphri_as_rsvdword_bl_cc,
    kphri_as_rsvdword_bl_mi,
    kphri_as_rsvdword_bl_pl,
    kphri_as_rsvdword_br,
    kphri_as_rsvdword_br_eq,
    kphri_as_rsvdword_br_ne,
    kphri_as_rsvdword_br_vs,
    kphri_as_rsvdword_br_vc,
    kphri_as_rsvdword_br_cs,
    kphri_as_rsvdword_br_cc,
    kphri_as_rsvdword_br_mi,
    kphri_as_rsvdword_br_pl,
    kphri_as_rsvdword_brl,
    kphri_as_rsvdword_brl_eq,
    kphri_as_rsvdword_brl_ne,
    kphri_as_rsvdword_brl_vs,
    kphri_as_rsvdword_brl_vc,
    kphri_as_rsvdword_brl_cs,
    kphri_as_rsvdword_brl_cc,
    kphri_as_rsvdword_brl_mi,
    kphri_as_rsvdword_brl_pl,

    kphri_as_rsvdword_not                = kphri_as_rsvdword_type_pure_pseudo | 0,
    kphri_as_rsvdword_nots,
    kphri_as_rsvdword_bits,
    kphri_as_rsvdword_bitc,
    kphri_as_rsvdword_bitm,
    kphri_as_rsvdword_sra,
    kphri_as_rsvdword_sro,
    kphri_as_rsvdword_srx,
    kphri_as_rsvdword_srcc,
    kphri_as_rsvdword_srsc,
    kphri_as_rsvdword_halt,
    kphri_as_rsvdword_movk_l,
    kphri_as_rsvdword_movk_h,
    kphri_as_rsvdword_adr,
    kphri_as_rsvdword_adrs,
    kphri_as_rsvdword_push,
    kphri_as_rsvdword_pop,
    kphri_as_rsvdword_rol,
    kphri_as_rsvdword_rst,
    kphri_as_rsvdword_ret,
    kphri_as_rsvdword_ret_eq,
    kphri_as_rsvdword_ret_ne,
    kphri_as_rsvdword_ret_vs,
    kphri_as_rsvdword_ret_vc,
    kphri_as_rsvdword_ret_cs,
    kphri_as_rsvdword_ret_cc,
    kphri_as_rsvdword_ret_mi,
    kphri_as_rsvdword_ret_pl,
    kphri_as_rsvdword_db,
    kphri_as_rsvdword_dw,
    kphri_as_rsvdword_ds,
    kphri_as_rsvdword_cstr,
    kphri_as_rsvdword_ascii,
    
    kphri_as_rsvdword_include           = kphri_as_rsvdword_type_directive | 0,
    kphri_as_rsvdword_equate,
    kphri_as_rsvdword_origin,
    kphri_as_rsvdword_section,
    kphri_as_rsvdword_block,
    kphri_as_rsvdword_endblock,
    kphri_as_rsvdword_align,
    
    kphri_as_rsvdword_r0                = kphri_as_rsvdword_type_register | 0,
    kphri_as_rsvdword_r1,
    kphri_as_rsvdword_r2,
    kphri_as_rsvdword_r3,
    kphri_as_rsvdword_r4,
    kphri_as_rsvdword_r5,
    kphri_as_rsvdword_r6,
    kphri_as_rsvdword_r7,
    kphri_as_rsvdword_pc,
    kphri_as_rsvdword_ssr
};

bool phri_as_rsvdword_is_case_sensitive(void);
void phri_as_rsvdword_set_is_case_sensitive(bool is_case_sensitive);

bool phri_as_is_rsvdword(phri_as_str_ref word);
unsigned int phri_as_rsvdword_to_enum(phri_as_str_ref word);
phri_as_str_ref phri_as_rsvdword_to_str(unsigned int enum_val);

#endif /* __PHRI_AS_RSVDWORD_H__ */

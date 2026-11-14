
#include "phri-as-rsvdword.h"

typedef struct {
    unsigned int            enum_value;
    phri_as_str_onstack_t   str_value;
} phri_as_rsvdword_decl_t;

static phri_as_rsvdword_decl_t __phri_as_rsvdword_decls[] = {
            { kphri_as_rsvdword_align,		PHRI_AS_STR_STATICINIT(".align") },
            { kphri_as_rsvdword_block,		PHRI_AS_STR_STATICINIT(".block") },
            { kphri_as_rsvdword_equate,		PHRI_AS_STR_STATICINIT(".define") },
            { kphri_as_rsvdword_endblock,   PHRI_AS_STR_STATICINIT(".endblock") },
            { kphri_as_rsvdword_equate,		PHRI_AS_STR_STATICINIT(".equ") },
            { kphri_as_rsvdword_include,	PHRI_AS_STR_STATICINIT(".include") },
            { kphri_as_rsvdword_origin,		PHRI_AS_STR_STATICINIT(".org") },
            { kphri_as_rsvdword_origin,		PHRI_AS_STR_STATICINIT(".origin") },
            { kphri_as_rsvdword_section,	PHRI_AS_STR_STATICINIT(".section") },
            { kphri_as_rsvdword_equate,		PHRI_AS_STR_STATICINIT(".set") },
            { kphri_as_rsvdword_r3, 		PHRI_AS_STR_STATICINIT("a") },
            { kphri_as_rsvdword_add,		PHRI_AS_STR_STATICINIT("add") },
            { kphri_as_rsvdword_addc,		PHRI_AS_STR_STATICINIT("addc") },
            { kphri_as_rsvdword_adr,		PHRI_AS_STR_STATICINIT("adr") },
            { kphri_as_rsvdword_adrs,		PHRI_AS_STR_STATICINIT("adrs") },
            { kphri_as_rsvdword_and,		PHRI_AS_STR_STATICINIT("and") },
            { kphri_as_rsvdword_ands,		PHRI_AS_STR_STATICINIT("ands") },
            { kphri_as_rsvdword_ascii,		PHRI_AS_STR_STATICINIT("ascii") },
            { kphri_as_rsvdword_asr,		PHRI_AS_STR_STATICINIT("asr") },
            /* This could also be the B register, depending on context: */
            { kphri_as_rsvdword_b,		    PHRI_AS_STR_STATICINIT("b") },      
            { kphri_as_rsvdword_b_cc,		PHRI_AS_STR_STATICINIT("b.cc") },
            { kphri_as_rsvdword_b_cs,		PHRI_AS_STR_STATICINIT("b.cs") },
            { kphri_as_rsvdword_b_eq,		PHRI_AS_STR_STATICINIT("b.eq") },
            { kphri_as_rsvdword_b_mi,		PHRI_AS_STR_STATICINIT("b.mi") },
            { kphri_as_rsvdword_b_pl,		PHRI_AS_STR_STATICINIT("b.pl") },
            { kphri_as_rsvdword_b_ne,		PHRI_AS_STR_STATICINIT("b.ne") },
            { kphri_as_rsvdword_b_vc,		PHRI_AS_STR_STATICINIT("b.vc") },
            { kphri_as_rsvdword_b_vs,		PHRI_AS_STR_STATICINIT("b.vs") },
            { kphri_as_rsvdword_bitc,		PHRI_AS_STR_STATICINIT("bitc") },
            { kphri_as_rsvdword_bitm,		PHRI_AS_STR_STATICINIT("bitm") },
            { kphri_as_rsvdword_bits,		PHRI_AS_STR_STATICINIT("bits") },
            { kphri_as_rsvdword_bl,		    PHRI_AS_STR_STATICINIT("bl") },
            { kphri_as_rsvdword_bl_cc,		PHRI_AS_STR_STATICINIT("bl.cc") },
            { kphri_as_rsvdword_bl_cs,		PHRI_AS_STR_STATICINIT("bl.cs") },
            { kphri_as_rsvdword_bl_eq,		PHRI_AS_STR_STATICINIT("bl.eq") },
            { kphri_as_rsvdword_bl_mi,		PHRI_AS_STR_STATICINIT("bl.mi") },
            { kphri_as_rsvdword_bl_pl,		PHRI_AS_STR_STATICINIT("bl.pl") },
            { kphri_as_rsvdword_bl_ne,		PHRI_AS_STR_STATICINIT("bl.ne") },
            { kphri_as_rsvdword_bl_vc,		PHRI_AS_STR_STATICINIT("bl.vc") },
            { kphri_as_rsvdword_bl_vs,		PHRI_AS_STR_STATICINIT("bl.vs") },
            { kphri_as_rsvdword_br,		    PHRI_AS_STR_STATICINIT("br") },
            { kphri_as_rsvdword_br_cc,		PHRI_AS_STR_STATICINIT("br.cc") },
            { kphri_as_rsvdword_br_cs,		PHRI_AS_STR_STATICINIT("br.cs") },
            { kphri_as_rsvdword_br_eq,		PHRI_AS_STR_STATICINIT("br.eq") },
            { kphri_as_rsvdword_br_mi,		PHRI_AS_STR_STATICINIT("br.mi") },
            { kphri_as_rsvdword_br_pl,		PHRI_AS_STR_STATICINIT("br.pl") },
            { kphri_as_rsvdword_br_ne,		PHRI_AS_STR_STATICINIT("br.ne") },
            { kphri_as_rsvdword_br_vc,		PHRI_AS_STR_STATICINIT("br.vc") },
            { kphri_as_rsvdword_br_vs,		PHRI_AS_STR_STATICINIT("br.vs") },
            { kphri_as_rsvdword_brl,		PHRI_AS_STR_STATICINIT("brl") },
            { kphri_as_rsvdword_brl_cc,		PHRI_AS_STR_STATICINIT("brl.cc") },
            { kphri_as_rsvdword_brl_cs,		PHRI_AS_STR_STATICINIT("brl.cs") },
            { kphri_as_rsvdword_brl_eq,		PHRI_AS_STR_STATICINIT("brl.eq") },
            { kphri_as_rsvdword_brl_mi,		PHRI_AS_STR_STATICINIT("brl.mi") },
            { kphri_as_rsvdword_brl_pl,		PHRI_AS_STR_STATICINIT("brl.pl") },
            { kphri_as_rsvdword_brl_ne,		PHRI_AS_STR_STATICINIT("brl.ne") },
            { kphri_as_rsvdword_brl_vc,		PHRI_AS_STR_STATICINIT("brl.vc") },
            { kphri_as_rsvdword_brl_vs,		PHRI_AS_STR_STATICINIT("brl.vs") },
            { kphri_as_rsvdword_cmn,		PHRI_AS_STR_STATICINIT("cmn") },
            { kphri_as_rsvdword_cmp,		PHRI_AS_STR_STATICINIT("cmp") },
            { kphri_as_rsvdword_cstr,		PHRI_AS_STR_STATICINIT("cstr") },
            { kphri_as_rsvdword_db,		    PHRI_AS_STR_STATICINIT("db") },
            { kphri_as_rsvdword_ds,		    PHRI_AS_STR_STATICINIT("ds") },
            { kphri_as_rsvdword_dw,		    PHRI_AS_STR_STATICINIT("dw") },
            { kphri_as_rsvdword_halt,		PHRI_AS_STR_STATICINIT("halt") },
            { kphri_as_rsvdword_r1,		    PHRI_AS_STR_STATICINIT("i") },
            { kphri_as_rsvdword_r2,		    PHRI_AS_STR_STATICINIT("j") },
            { kphri_as_rsvdword_r6, 		PHRI_AS_STR_STATICINIT("l") },
            { kphri_as_rsvdword_ldh,		PHRI_AS_STR_STATICINIT("ldh") },
            { kphri_as_rsvdword_ldl,		PHRI_AS_STR_STATICINIT("ldl") },
            { kphri_as_rsvdword_ldr,		PHRI_AS_STR_STATICINIT("ldr") },
            { kphri_as_rsvdword_ldr_cc,		PHRI_AS_STR_STATICINIT("ldr.cc") },
            { kphri_as_rsvdword_ldr_cs,		PHRI_AS_STR_STATICINIT("ldr.cs") },
            { kphri_as_rsvdword_ldr_eq,		PHRI_AS_STR_STATICINIT("ldr.eq") },
            { kphri_as_rsvdword_ldr_mi,		PHRI_AS_STR_STATICINIT("ldr.mi") },
            { kphri_as_rsvdword_ldr_pl,		PHRI_AS_STR_STATICINIT("ldr.pl") },
            { kphri_as_rsvdword_ldr_ne,		PHRI_AS_STR_STATICINIT("ldr.ne") },
            { kphri_as_rsvdword_ldr_vc,		PHRI_AS_STR_STATICINIT("ldr.vc") },
            { kphri_as_rsvdword_ldr_vs,		PHRI_AS_STR_STATICINIT("ldr.vs") },
            { kphri_as_rsvdword_lsl,		PHRI_AS_STR_STATICINIT("lsl") },
            { kphri_as_rsvdword_lsr,		PHRI_AS_STR_STATICINIT("lsr") },
            { kphri_as_rsvdword_r5, 		PHRI_AS_STR_STATICINIT("m") },
            { kphri_as_rsvdword_mov,		PHRI_AS_STR_STATICINIT("mov") },
            { kphri_as_rsvdword_movk_h,		PHRI_AS_STR_STATICINIT("movk.h") },
            { kphri_as_rsvdword_movk_l,		PHRI_AS_STR_STATICINIT("movk.l") },
            { kphri_as_rsvdword_movk,		PHRI_AS_STR_STATICINIT("movk") },
            { kphri_as_rsvdword_movkn,		PHRI_AS_STR_STATICINIT("movkn") },
            { kphri_as_rsvdword_movz,		PHRI_AS_STR_STATICINIT("movz") },
            { kphri_as_rsvdword_movzn,		PHRI_AS_STR_STATICINIT("movzn") },
            { kphri_as_rsvdword_not,		PHRI_AS_STR_STATICINIT("not") },
            { kphri_as_rsvdword_nots,		PHRI_AS_STR_STATICINIT("nots") },
            { kphri_as_rsvdword_or,		    PHRI_AS_STR_STATICINIT("or") },
            { kphri_as_rsvdword_ors,		PHRI_AS_STR_STATICINIT("ors") },
            { kphri_as_rsvdword_pc, 		PHRI_AS_STR_STATICINIT("pc") },
            { kphri_as_rsvdword_pop,		PHRI_AS_STR_STATICINIT("pop") },
            { kphri_as_rsvdword_push,		PHRI_AS_STR_STATICINIT("push") },
            { kphri_as_rsvdword_r0,		    PHRI_AS_STR_STATICINIT("r0") },
            { kphri_as_rsvdword_r1,		    PHRI_AS_STR_STATICINIT("r1") },
            { kphri_as_rsvdword_r2,		    PHRI_AS_STR_STATICINIT("r2") },
            { kphri_as_rsvdword_r3, 		PHRI_AS_STR_STATICINIT("r3") },
            { kphri_as_rsvdword_r4,		    PHRI_AS_STR_STATICINIT("r4") },
            { kphri_as_rsvdword_r5, 		PHRI_AS_STR_STATICINIT("r5") },
            { kphri_as_rsvdword_r6, 		PHRI_AS_STR_STATICINIT("r6") },
            { kphri_as_rsvdword_r7, 		PHRI_AS_STR_STATICINIT("r7") },
            { kphri_as_rsvdword_ret,		PHRI_AS_STR_STATICINIT("ret") },
            { kphri_as_rsvdword_ret_cc,		PHRI_AS_STR_STATICINIT("ret.cc") },
            { kphri_as_rsvdword_ret_cs,		PHRI_AS_STR_STATICINIT("ret.cs") },
            { kphri_as_rsvdword_ret_eq,		PHRI_AS_STR_STATICINIT("ret.eq") },
            { kphri_as_rsvdword_ret_mi,		PHRI_AS_STR_STATICINIT("ret.mi") },
            { kphri_as_rsvdword_ret_pl,		PHRI_AS_STR_STATICINIT("ret.pl") },
            { kphri_as_rsvdword_ret_ne,		PHRI_AS_STR_STATICINIT("ret.ne") },
            { kphri_as_rsvdword_ret_vc,		PHRI_AS_STR_STATICINIT("ret.vc") },
            { kphri_as_rsvdword_ret_vs,		PHRI_AS_STR_STATICINIT("ret.vs") },
            { kphri_as_rsvdword_rol,		PHRI_AS_STR_STATICINIT("rol") },
            { kphri_as_rsvdword_ror,		PHRI_AS_STR_STATICINIT("ror") },
            { kphri_as_rsvdword_rst,		PHRI_AS_STR_STATICINIT("rst") },
            { kphri_as_rsvdword_r7, 		PHRI_AS_STR_STATICINIT("sp") },
            { kphri_as_rsvdword_sr,		    PHRI_AS_STR_STATICINIT("sr") },
            { kphri_as_rsvdword_sra,		PHRI_AS_STR_STATICINIT("sra") },
            { kphri_as_rsvdword_srcc,		PHRI_AS_STR_STATICINIT("srcc") },
            { kphri_as_rsvdword_srsc,		PHRI_AS_STR_STATICINIT("srsc") },
            { kphri_as_rsvdword_sro,		PHRI_AS_STR_STATICINIT("sro") },
            { kphri_as_rsvdword_srx,		PHRI_AS_STR_STATICINIT("srx") },
            { kphri_as_rsvdword_ssr, 		PHRI_AS_STR_STATICINIT("ssr") },
            { kphri_as_rsvdword_sth,		PHRI_AS_STR_STATICINIT("sth") },
            { kphri_as_rsvdword_stl,		PHRI_AS_STR_STATICINIT("stl") },
            { kphri_as_rsvdword_sto,		PHRI_AS_STR_STATICINIT("sto") },
            { kphri_as_rsvdword_sto_cc,		PHRI_AS_STR_STATICINIT("sto.cc") },
            { kphri_as_rsvdword_sto_cs,		PHRI_AS_STR_STATICINIT("sto.cs") },
            { kphri_as_rsvdword_sto_eq,		PHRI_AS_STR_STATICINIT("sto.eq") },
            { kphri_as_rsvdword_sto_mi,		PHRI_AS_STR_STATICINIT("sto.mi") },
            { kphri_as_rsvdword_sto_pl,		PHRI_AS_STR_STATICINIT("sto.pl") },
            { kphri_as_rsvdword_sto_ne,		PHRI_AS_STR_STATICINIT("sto.ne") },
            { kphri_as_rsvdword_sto_vc,		PHRI_AS_STR_STATICINIT("sto.vc") },
            { kphri_as_rsvdword_sto_vs,		PHRI_AS_STR_STATICINIT("sto.vs") },
            { kphri_as_rsvdword_sub,		PHRI_AS_STR_STATICINIT("sub") },
            { kphri_as_rsvdword_subc,		PHRI_AS_STR_STATICINIT("subc") },
            { kphri_as_rsvdword_xor,		PHRI_AS_STR_STATICINIT("xor") },
            { kphri_as_rsvdword_xors,		PHRI_AS_STR_STATICINIT("xors") },
            { kphri_as_rsvdword_r0,		    PHRI_AS_STR_STATICINIT("z") }
        };
static unsigned int __phri_as_rsvdword_decl_count = sizeof(__phri_as_rsvdword_decls) /
                                                        sizeof(phri_as_rsvdword_decl_t);

//

static bool __phri_as_rsvdword_is_case_sensitive = false;

bool
phri_as_rsvdword_is_case_sensitive(void)
{
    return __phri_as_rsvdword_is_case_sensitive;
}
void
phri_as_rsvdword_set_is_case_sensitive(
    bool    is_case_sensitive
)
{
    __phri_as_rsvdword_is_case_sensitive = is_case_sensitive;
}

//

static
int
__phri_as_rsvdword_cmp(
    const void  *WORD,
    const void  *DECL
)
{
    phri_as_str_ref         word = (phri_as_str_ref)WORD;
    phri_as_rsvdword_decl_t *decl = (phri_as_rsvdword_decl_t*)DECL;
    
    return -(phri_as_str_compare(word, !__phri_as_rsvdword_is_case_sensitive, (phri_as_str_ref)&decl->str_value));
}

//

bool
phri_as_is_rsvdword(
    phri_as_str_ref     word
)
{
    phri_as_rsvdword_decl_t     *rsvdword;
    
    rsvdword = bsearch((const void*)word,
                    __phri_as_rsvdword_decls,
                    __phri_as_rsvdword_decl_count,
                    sizeof(phri_as_rsvdword_decl_t),
                    __phri_as_rsvdword_cmp);
    return rsvdword ? true : false;
}

//

unsigned int
phri_as_rsvdword_to_enum(
    phri_as_str_ref     word
)
{
    phri_as_rsvdword_decl_t     *rsvdword;
    
    rsvdword = bsearch((const void*)word,
                    __phri_as_rsvdword_decls,
                    __phri_as_rsvdword_decl_count,
                    sizeof(phri_as_rsvdword_decl_t),
                    __phri_as_rsvdword_cmp);
    return rsvdword ? rsvdword->enum_value : kphri_as_not_rsvdword;
}

//

phri_as_str_ref
phri_as_rsvdword_to_str(
    unsigned int    enum_val
)
{
    phri_as_rsvdword_decl_t     *rsvdword = __phri_as_rsvdword_decls;
    unsigned int                l = __phri_as_rsvdword_decl_count;
    
    while ( l-- ) {
        if ( rsvdword->enum_value == enum_val ) return (phri_as_str_ref)&rsvdword->str_value;
        rsvdword++;
    }
    return NULL;
}


#include "phri-as-class-private.h"
#include "phri-as-number.h"

//

static phri_as_class_id_t __phri_as_number_class_id = -1;

phri_as_class_id_t
phri_as_number_get_type_id(void)
{
    return __phri_as_number_class_id;
}

//

typedef struct phri_as_number {
    phri_as_obj_t           base;
    phri_as_number_spec_t   specs;  /*!< qualifications from the source context */
    union {
        int8_t              s8;     /*!< value as a signed 8-bit integer */
        uint8_t             u8;     /*!< value as an unsigned 8-bit integer */
        int16_t             s16;    /*!< value as a signed 16-bit integer */
        uint16_t            u16;    /*!< value as an unsigned 16-bit integer */
        int32_t             s32;    /*!< value as a signed 32-bit integer */
        uint32_t            u32;    /*!< value as an unsigned 32-bit integer */
    };
} phri_as_number_t;

//

phri_as_obj_ref
__phri_as_number_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_number_t    *num_obj = (phri_as_number_t*)an_obj;
    
    num_obj->specs = kphri_as_number_type_base_10;
    num_obj->u32 = 0;
    return an_obj;
}

//

phri_as_obj_ref
__phri_as_number_copy(
    phri_as_obj_ref     an_obj
)
{
    phri_as_number_t    *num_obj = (phri_as_number_t*)an_obj;
    phri_as_number_t    *new_num = phri_as_number_create();
    
    if ( new_num ) {
        new_num->specs = num_obj->specs;
        new_num->u32 = num_obj->u32;
    }
    return (phri_as_obj_ref)new_num;
}

//

bool
__phri_as_number_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_number_t    *num_obj = (phri_as_number_t*)an_obj,
                        *other_num_obj = (phri_as_number_t*)other_obj;
                        
    return (num_obj->u32 == other_num_obj->u32) ? true : false;
}

//

phri_as_hashcode_t
__phri_as_number_hashcode(
    phri_as_obj_ref     an_obj
)
{
    phri_as_number_t    *num_obj = (phri_as_number_t*)an_obj;
    
    return (phri_as_hashcode_t)num_obj->u32;
}

//

void
__phri_as_number_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_number_t    *num_obj = (phri_as_number_t*)an_obj;

    static int          bases[4] = { 2, 8, 10, 16 };
    
    fprintf(stream, "[0x%04X|%c|B=%02d|L=%02d|C=%02d|N=%02d]",
            num_obj->u32,
            (num_obj->specs & kphri_as_number_type_signed) ? 'S' : 'U',
            bases[(num_obj->specs & kphri_as_number_type_base_mask) >> kphri_as_number_type_base_shift],
            (num_obj->specs & kphri_as_number_type_lo_bit_mask) >> kphri_as_number_type_lo_bit_shift,
            (num_obj->specs & kphri_as_number_type_cbits_mask) >> kphri_as_number_type_cbits_shift,
            num_obj->specs & kphri_as_number_type_nbits_mask);
}

//

static phri_as_class_t __phri_as_class_number = {
        .version = 0,
        .name = "number",
        .base_addl_bytes = sizeof(phri_as_number_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_number_init,
            .finalize = NULL,
            .copy = __phri_as_number_copy,
            .equal = __phri_as_number_equal,
            .hashcode = __phri_as_number_hashcode,
            .summary = __phri_as_number_summary
        }
    };

//

static phri_as_number_t __phri_as_number_zero = {
        .base.class_id = -1,
        .base.flags = kphi_as_obj_flag_is_constant,
        .base.refcount = 1,
        .specs = kphri_as_number_type_base_16 | 1,
        .u32 = 0UL };

phri_as_number_ref phri_as_number_zero = &__phri_as_number_zero;

//

__attribute__((constructor))
void
__phri_as_number_class_init(void)
{
    __phri_as_number_class_id = phri_as_class_register(&__phri_as_class_number);
    __phri_as_number_zero.base.class_id = __phri_as_number_class_id;
    fprintf(stderr, "INFO:  Registered number class = %u.\n", __phri_as_number_class_id);
}

//
////
//

static inline
int
__phri_as_number_digit2int(
    int     c
)
{
    if ( c >= '0' ) {
        if ( c <= '9' ) return c - '0';
        c |= 32;
        if ( c >= 'a' && c <= 'f' ) return 10 + c - 'a';
    }
    return -1;
}

//

#define is8digit(C) ((C) >= '0' && (C) < '8')

//

static inline
unsigned int
phri_as_number_count_cbits(
    uint32_t            u32
)
{
#if defined(HAVE_BUILTIN_CLZ) && defined(HAVE_BUILTIN_CTZ)
    return u32 ? (32 - __builtin_clz(u32) - __builtin_ctz(u32)) : 1;
#else
    unsigned int        n_contig = 0;
    
    if ( u32 ) {
        while ( (u32 & 0b1) == 0 ) u32 >>= 1;
        while ( u32 ) n_contig++, u32 >>= 1;
    } else {
        n_contig = 1;
    }
    return n_contig;
#endif
}

//

static inline
unsigned int
phri_as_number_lo_bit(
    uint32_t            u32
)
{
#ifdef HAVE_BUILTIN_CTZ
    return u32 ? __builtin_ctz(u32) : 0;
#else
    unsigned int        bit_idx = 0;
    
    if ( u32 ) {
        while ( (u32 & 0b1) == 0 ) u32 >>= 1, bit_idx++;
    }
    return bit_idx;
#endif
}

//

static inline
unsigned int
phri_as_number_count_nbits(
    uint32_t            u32
)
{
#ifdef HAVE_BUILTIN_CLZ
    return u32 ? (32 - __builtin_clz(u32)) : 0;
#else
    unsigned int        n_bits = 0;
    
    if ( u32 ) {
        while ( u32 ) n_bits++, u32 >>= 1;
    } else {
        n_bits = 1;
    }
    return n_bits;
#endif
}

//

typedef struct {
    bool                    is_negative;
    bool                    is_signed;
    phri_as_number_spec_t   nspec;
    unsigned int            n_bits;
    uint32_t                v;
} phri_as_number_info_t;

static inline
phri_as_number_info_t
__phri_as_number_info_init(void)
{
    phri_as_number_info_t   info = {
            .is_negative = false,
            .is_signed = false,
            .nspec = 0,
            .n_bits = 0,
            .v = 0UL };
    return info;
}

//

phri_as_range_t
__phri_as_str_range_of_number(
    phri_as_str_ref         str,
    phri_as_range_t         in_range,
    phri_as_number_info_t   *out_num_info
)
{
    #define CUR_CHAR        a_str_iter.cur_char
    #define PREV_CHAR       a_str_iter.prev_char
    #define NEXT_CHAR       phri_as_str_iter_next(a_str_iter)
    #define PEEK_CHAR       phri_as_str_iter_peek(a_str_iter)
    #define UPDATE_RANGE    ( in_range.location += a_str_iter.n_scanned, \
                              in_range.length -= a_str_iter.n_scanned, \
                              r_out = in_range )
    phri_as_number_info_t   num_info = __phri_as_number_info_init();
    phri_as_range_t         r, r_out;
    phri_as_str_iter_t      a_str_iter;
    
    /* Drop any leading whitespace: */
    r = phri_as_str_range_of_ctype(str, isspace, in_range);
    if ( r.length > 0 ) in_range.location += r.length, in_range.length -= r.length;
    if ( in_range.length == 0 ) { return phri_as_invalid_range; }
    
    /* Get the character iterator ready: */
    phri_as_str_init_iter(str, in_range, &a_str_iter);
    
    /* Signed value? */
    if ( CUR_CHAR == '+' || CUR_CHAR == '-' ) {
        num_info.is_signed = true, num_info.is_negative = (CUR_CHAR == '-');
        num_info.nspec = kphri_as_number_type_signed;
        if ( ! NEXT_CHAR ) { return phri_as_invalid_range; }
    }
    
    /* Is this a binary prefix? */
    if ( CUR_CHAR == '%' || (CUR_CHAR == '0' && (PEEK_CHAR | 32) == 'b') ) {
        /* Skip the prefix */
        NEXT_CHAR;
        if ( PREV_CHAR == '0' ) NEXT_CHAR;
        if ( CUR_CHAR != '0' && CUR_CHAR != '1' ) { UPDATE_RANGE; return r_out; }
        do {
            num_info.v = (num_info.v << 1) | (CUR_CHAR - '0');
            num_info.n_bits++;
            NEXT_CHAR;
        } while ( CUR_CHAR == '0' || CUR_CHAR == '1' );
        num_info.nspec |= kphri_as_number_type_base_2;
    }
    /* Is this a hex prefix? */
    else if ( CUR_CHAR == '$' || (CUR_CHAR == '0' && (PEEK_CHAR | 32) == 'x') ) {
        /* Skip the prefix */
        NEXT_CHAR;
        if ( PREV_CHAR == '0' ) NEXT_CHAR;
        if ( ! isxdigit(CUR_CHAR) ) { UPDATE_RANGE; return r_out; }
        do {
            num_info.v = (num_info.v << 4) | __phri_as_number_digit2int(CUR_CHAR);
            NEXT_CHAR;
        } while ( isxdigit(CUR_CHAR) );
        num_info.nspec |= kphri_as_number_type_base_16;
    }
    /* Is this an octal prefix? */
    else if ( (CUR_CHAR == '0') && (is8digit(PEEK_CHAR) || ((PEEK_CHAR | 32) == 'o')) ) {
        /* Skip the prefix */
        if ( (PEEK_CHAR | 32) == 'o' ) NEXT_CHAR;
        NEXT_CHAR;
        if ( ! is8digit(CUR_CHAR) ) { UPDATE_RANGE; return r_out; }
        do {
            num_info.v = (num_info.v << 3) | (CUR_CHAR - '0');
            NEXT_CHAR;
        } while ( is8digit(CUR_CHAR) );
        num_info.nspec |= kphri_as_number_type_base_8;
    }
    /* Assume it's decimal */
    else {
        if ( CUR_CHAR == '0' && (PEEK_CHAR | 32) == 'd' ) NEXT_CHAR, NEXT_CHAR;
        if ( ! isdigit(CUR_CHAR) ) { UPDATE_RANGE; return r_out; }
        do {
            num_info.v = (num_info.v * 10) + (CUR_CHAR - '0');
            NEXT_CHAR;
        } while ( isdigit(CUR_CHAR) );
        num_info.nspec |= kphri_as_number_type_base_10;
    }
    if ( (num_info.nspec & kphri_as_number_type_base_mask) != kphri_as_number_type_base_2 ) {
        uint32_t    altv;
        
        /* Count the bits: */
        altv = num_info.v >> 1;
        num_info.n_bits = 1;
        while ( altv ) num_info.n_bits++, altv >>= 1;
    }
    
    UPDATE_RANGE;
    if ( out_num_info ) *out_num_info = num_info;
    return r_out;

    #undef UPDATE_RANGE
    #undef PEEK_CHAR
    #undef NEXT_CHAR
    #undef PREV_CHAR
    #undef CUR_CHAR
}

phri_as_range_t
phri_as_str_range_of_number(
    phri_as_str_ref         str,
    phri_as_range_t         in_range
)
{
    return __phri_as_str_range_of_number(str, in_range, NULL);
}

//

phri_as_number_ref
phri_as_number_create(void)
{
    return (phri_as_number_ref)phri_as_class_alloc(__phri_as_number_class_id, 0);
}

//

void
__phri_as_number_init_unsigned(
    phri_as_number_t    *num,
    int32_t             u32
)
{
    unsigned int        l = phri_as_number_lo_bit(u32),
                        c = phri_as_number_count_cbits(u32),
                        n = phri_as_number_count_nbits(u32);
                        
    num->u32 = u32;
    num->specs = kphri_as_number_type_base_16 |
                    (phri_as_number_lo_bit(u32) << kphri_as_number_type_lo_bit_shift) |
                    (phri_as_number_count_cbits(u32) << kphri_as_number_type_cbits_shift) |
                    phri_as_number_count_nbits(u32);
}

phri_as_number_ref
phri_as_number_create_unsigned(
    uint32_t        u32
)
{
    phri_as_number_ref  new_num = phri_as_number_create();
    
    if ( new_num ) __phri_as_number_init_unsigned(new_num, u32);
    return new_num;
}

//

void
__phri_as_number_init_signed(
    phri_as_number_t    *num,
    int32_t             s32
)
{
    uint32_t            u32 = *((uint32_t*)&s32);
    unsigned int        n_bits, c_bits, lo_bit;

    num->s32 = s32;
    lo_bit = phri_as_number_lo_bit(u32);
    n_bits = (s32 < 0) ? (1 + phri_as_number_count_nbits(~u32 + 1)) : phri_as_number_count_nbits(u32);
    c_bits = (s32 < 0) ? (1 + phri_as_number_count_cbits(~u32 + 1)) : phri_as_number_count_cbits(u32);
    if ( c_bits > n_bits ) c_bits = n_bits;
    num->specs = kphri_as_number_type_signed | kphri_as_number_type_base_16 |
                        (lo_bit << kphri_as_number_type_lo_bit_shift) |
                        (c_bits << kphri_as_number_type_cbits_shift) |
                        n_bits;
}

phri_as_number_ref
phri_as_number_create_signed(
    int32_t         s32
)
{
    phri_as_number_ref  new_num = phri_as_number_create();
    
    if ( new_num ) __phri_as_number_init_signed(new_num, s32);
    return new_num;
}

//

phri_as_number_ref
phri_as_number_create_from_str(
    phri_as_str_ref     str,
    phri_as_range_t     in_range,
    phri_as_range_t     *out_range
)
{
    phri_as_number_t        *new_num = NULL;
    phri_as_number_info_t   num_info;
    phri_as_range_t         num_range = __phri_as_str_range_of_number(str, in_range, &num_info);
    
    if ( num_range.length || (num_range.location == phri_as_range_max(in_range)) ) {
        if ( (new_num = (phri_as_number_t*)phri_as_number_create()) ) {
            /* Plus one bit if the number is supposed to be negated */
            new_num->u32 = num_info.is_negative ? (~num_info.v + 1) : num_info.v;
            new_num->specs = num_info.nspec |
                                (phri_as_number_lo_bit(new_num->u32) << kphri_as_number_type_lo_bit_shift) |
                                (phri_as_number_count_cbits(new_num->u32) << kphri_as_number_type_cbits_shift) |
                                (num_info.n_bits + num_info.is_signed);
            if ( out_range ) *out_range = num_range;
        }
    }
    return new_num;
}

//

int8_t phri_as_number_value_s8(phri_as_number_ref num) { return num->s8; }
uint8_t phri_as_number_value_u8(phri_as_number_ref num) { return num->u8; }
int16_t phri_as_number_value_s16(phri_as_number_ref num) { return num->s16; }
uint16_t phri_as_number_value_u16(phri_as_number_ref num) { return num->u16; }
int32_t phri_as_number_value_s32(phri_as_number_ref num) { return num->s32; }
uint32_t phri_as_number_value_u32(phri_as_number_ref num) { return num->u32; }

//

bool
phri_as_number_value(
    phri_as_number_ref      num,
    unsigned int            max_bits,
    uint32_t                *out_u32
)
{
    if ( (num->specs & kphri_as_number_type_nbits_mask) <= max_bits ) {
        if ( out_u32 ) *out_u32 = num->u32;
        return true;
    }
    return false;
}

//

const char*
phri_as_number_to_cstr_const(
    phri_as_number_ref      num
)
{
    static char             out_buffer[64];
    phri_as_number_spec_t   nspec = num->specs;
    uint32_t                v = num->u32, mask;
    int                     n_bits = nspec & kphri_as_number_type_nbits_mask;
    char                    *s = out_buffer;
    size_t                  len_s = sizeof(out_buffer);
    
    if ( nspec & kphri_as_number_type_signed ) {
        /* Check the sign bit: */
        if ( v & (1 << n_bits) ) {
            v = ~v + 1;
            n_bits--;
            *s++ = '-';
        } else {
            *s++ = '+';
        }
        len_s--;
    }
    switch ( nspec & kphri_as_number_type_base_mask ) {
        case kphri_as_number_type_base_2: {
            memcpy(s, "0b", 2), s += 2, len_s -= 2;
            mask = 1 << (n_bits - 1);
            while ( (len_s > 1) && mask ) *s++ = '0' + ((v & mask) != 0), mask >>= 1, len_s--;
            *s = '\0';
            break;
        }
        
        case kphri_as_number_type_base_8: {
            snprintf(s, len_s, "0o%o", v);
            break;
        }
        
        case kphri_as_number_type_base_10: {
            snprintf(s, len_s, "%u", v);
            break;
        }
        
        case kphri_as_number_type_base_16: {
            snprintf(s, len_s, "0x%x", v);
            break;
        }
    }
    
    return out_buffer;
}

//

phri_as_number_ref
phri_as_number_apply_op(
    phri_as_number_ref      A,
    phri_as_number_op_t     op,
    phri_as_number_ref      B
)
{
    phri_as_number_ref      out_number = NULL;
    int64_t                 A_val = (A->specs & kphri_as_number_type_signed) ? (int64_t)A->s32 : (int64_t)A->u32,
                            B_val = B ? ((B->specs & kphri_as_number_type_signed) ? (int64_t)B->s32 : (int64_t)B->u32) : 0LL;
    bool                    is_signed = (A->specs & kphri_as_number_type_signed) || (B ? (B->specs & kphri_as_number_type_signed) : false);
    phri_as_number_spec_t   A_type = A->specs & kphri_as_number_type_base_mask;
    
    switch ( op ) {
        case kphri_as_number_op_neg:
            A_val = -A_val;
            break;
        case kphri_as_number_op_add:
            A_val += B_val;
            break;
        case kphri_as_number_op_sub:
            A_val -= B_val;
            break;
        case kphri_as_number_op_mul:
            A_val *= B_val;
            break;
        case kphri_as_number_op_div:
            A_val /= B_val;
            break;
        case kphri_as_number_op_mod:
            A_val %= B_val;
            break;
        case kphri_as_number_op_not:
            /* Bitwise NOT will be restricted to only the bits originally in the number: */
            A_val = ~A_val & ((1 << (A->specs & kphri_as_number_type_nbits_mask)) - 1);
            break;
        case kphri_as_number_op_and:
            A_val &= B_val;
            break;
        case kphri_as_number_op_or:
            A_val |= B_val;
            break;
        case kphri_as_number_op_xor:
            A_val ^= B_val;
            break;
        case kphri_as_number_op_bshl:
            A_val <<= B_val;
            break;
        case kphri_as_number_op_bshr:
            A_val >>= B_val;
            break;
    }
    out_number = ((A_val < 0) ? phri_as_number_create_signed((int32_t)A_val) : phri_as_number_create_unsigned((uint32_t)A_val));
    
    /* Replace the base with the base of A: */
    out_number->specs = (out_number->specs & ~kphri_as_number_type_base_mask) | A_type;
    if ( is_signed ) {
        /* If A_val was positive, give the result an extra bit: */
        if ( A_val >= 0 ) out_number->specs++;
        
        /* Make it signed */
        out_number->specs |= kphri_as_number_type_signed;
    }
    
    return out_number;
}

//

void
phri_as_number_apply_op_to_self(
    phri_as_number_ref      A,
    phri_as_number_op_t     op,
    phri_as_number_ref      B
)
{
    int64_t                 A_val = (A->specs & kphri_as_number_type_signed) ? (int64_t)A->s32 : (int64_t)A->u32,
                            B_val = B ? ((B->specs & kphri_as_number_type_signed) ? (int64_t)B->s32 : (int64_t)B->u32) : 0LL;
    bool                    is_signed = (A->specs & kphri_as_number_type_signed) || (B ? (B->specs & kphri_as_number_type_signed) : false);
    phri_as_number_spec_t   A_type = A->specs & kphri_as_number_type_base_mask;
    
    if ( phri_as_obj_get_flag(A, kphi_as_obj_flag_is_constant) ) return;
    
    switch ( op ) {
        case kphri_as_number_op_neg:
            A_val = -A_val;
            break;
        case kphri_as_number_op_add:
            A_val += B_val;
            break;
        case kphri_as_number_op_sub:
            A_val -= B_val;
            break;
        case kphri_as_number_op_mul:
            A_val *= B_val;
            break;
        case kphri_as_number_op_div:
            A_val /= B_val;
            break;
        case kphri_as_number_op_mod:
            A_val %= B_val;
            break;
        case kphri_as_number_op_not:
            /* Bitwise NOT will be restricted to only the bits originally in the number: */
            A_val = ~A_val & ((1 << (A->specs & kphri_as_number_type_nbits_mask)) - 1);
            break;
        case kphri_as_number_op_and:
            A_val &= B_val;
            break;
        case kphri_as_number_op_or:
            A_val |= B_val;
            break;
        case kphri_as_number_op_xor:
            A_val ^= B_val;
            break;
        case kphri_as_number_op_bshl:
            A_val <<= B_val;
            break;
        case kphri_as_number_op_bshr:
            A_val >>= B_val;
            break;
    }
    if ( A_val < 0 ) {
        __phri_as_number_init_signed(A, (int32_t)A_val);
    } else {
        __phri_as_number_init_unsigned(A, (uint32_t)A_val);
        if ( is_signed ) {
            /* Add one extra bit */
            A->specs++;
        }
    }
    
    /* Replace the base with the base of A: */
    A->specs = (A->specs & ~kphri_as_number_type_base_mask) | A_type;
    if ( is_signed ) {
        /* Make it signed */
        A->specs |= kphri_as_number_type_signed;
    }
}


#include "phri-as-token.h"
#include "phri-as-class-private.h"
#include "phri-as-rsvdword.h"

//

static phri_as_class_id_t __phri_as_token_class_id = 0;

phri_as_class_id_t
phri_as_token_get_type_id(void)
{
    return __phri_as_token_class_id;
}

//

#define T_GET_KIND(T)       phri_as_obj_get_flag((T), \
                                (kphri_as_token_kind_mask|kphri_as_token_kind_const_mask))

#define T_SET_KIND(T, K)    phri_as_obj_set_mflag((T), \
                                (kphri_as_token_kind_mask|kphri_as_token_kind_const_mask), \
                                (K))
                            

//

typedef struct phri_as_token {
    phri_as_obj_t           base;
    unsigned int            enum_id;
    union {
        phri_as_obj_ref     object;
        phri_as_str_ref     string;
        phri_as_number_ref  number;
        const char          *const_symbol;
    };
    unsigned int            rsvdword;
} phri_as_token_t;

//

phri_as_obj_ref
__phri_as_token_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_token_t     *token_obj = (phri_as_token_t*)an_obj;
    
    token_obj->enum_id = kphri_as_token_unknown;
    token_obj->rsvdword = kphri_as_not_rsvdword;
    token_obj->object = NULL;
    return an_obj;
}

//

void
__phri_as_token_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_token_t     *token_obj = (phri_as_token_t*)an_obj;
    
    switch ( T_GET_KIND(token_obj) & kphri_as_token_kind_mask ) {
        case kphri_as_token_kind_identifier:
            if ( token_obj->rsvdword != kphri_as_not_rsvdword ) break;
        case kphri_as_token_kind_number:
        case kphri_as_token_kind_string:
            if ( token_obj->object ) phri_as_obj_release(token_obj->object);
        default:
            break;
    }
}

//

phri_as_obj_ref
__phri_as_token_copy(
    phri_as_obj_ref     an_obj
)
{
    phri_as_token_t     *token_obj = (phri_as_token_t*)an_obj;
    
    switch ( T_GET_KIND(token_obj) & kphri_as_token_kind_mask ) {
        case kphri_as_token_kind_identifier:
        case kphri_as_token_kind_string:
            return (phri_as_obj_ref)phri_as_token_create_identifier(token_obj->string);
        case kphri_as_token_kind_number:
            return (phri_as_obj_ref)phri_as_token_create_number(token_obj->number);
        default:
            break;
    }
    /* If we get here it's one of the constants */
    return an_obj;
}

//

bool
__phri_as_token_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_token_t     *token_obj = (phri_as_token_t*)an_obj,
                        *other_token_obj = (phri_as_token_t*)other_obj;
                        
    if ( T_GET_KIND(token_obj) == T_GET_KIND(other_token_obj) ) {
        switch ( T_GET_KIND(token_obj) & kphri_as_token_kind_mask ) {
            case kphri_as_token_kind_identifier:
            case kphri_as_token_kind_string:
                return phri_as_obj_equal(token_obj->string, other_token_obj->string);
            case kphri_as_token_kind_number:
                return phri_as_obj_equal(token_obj->number, other_token_obj->number);
            default:
                return (token_obj == other_token_obj) ? true : false;
        }
    }
    return false;
}

//

void
__phri_as_token_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_token_t     *token_obj = (phri_as_token_t*)an_obj;
    
    fprintf(stream, "[k=%u.%u,e=%u] ", (T_GET_KIND(token_obj) & kphri_as_token_kind_const_mask) >> 2, T_GET_KIND(token_obj) & kphri_as_token_kind_mask, token_obj->enum_id);
    switch ( T_GET_KIND(token_obj) & kphri_as_token_kind_mask ) {
        case kphri_as_token_kind_identifier:
            fprintf(stream, "[rsvdword=0x%03X] ", token_obj->rsvdword);
        case kphri_as_token_kind_string:
            fprintf(stream, "%.*s", phri_as_str_length(token_obj->string), phri_as_str_charptr(token_obj->string));
            break;
        case kphri_as_token_kind_number:
            phri_as_obj_summary(token_obj->number, stream);
            //fprintf(stream, "#%s", phri_as_number_to_cstr_const(token_obj->number));
            break;
        default:
            fprintf(stream, "%s", token_obj->const_symbol);
            break;
    }
}

//

phri_as_class_t __phri_as_class_token = {
        .version = 0,
        .name = "token",
        .base_addl_bytes = sizeof(phri_as_token_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_token_init,
            .finalize = __phri_as_token_finalize,
            .copy = __phri_as_token_copy,
            .equal = __phri_as_token_equal,
            .hashcode = NULL,
            .summary = __phri_as_token_summary
        }
    };

//

static phri_as_token_t __phri_as_token_const_unknown = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_unknown,
        .base.refcount = 1,
        .enum_id = kphri_as_token_unknown,
        .const_symbol = "???" };
phri_as_token_ref T_UNKNOWN = &__phri_as_token_const_unknown;

//

static phri_as_token_t __phri_as_token_const_sep_field = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_punct,
        .base.refcount = 1,
        .enum_id = kphri_as_token_sep_field,
        .const_symbol = "," };
phri_as_token_ref T_SEP_FIELD = &__phri_as_token_const_sep_field;

//

static phri_as_token_t __phri_as_token_const_sep_label = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_punct,
        .base.refcount = 1,
        .enum_id = kphri_as_token_sep_label,
        .const_symbol = ":" };
phri_as_token_ref T_SEP_LABEL = &__phri_as_token_const_sep_label;

//

static phri_as_token_t __phri_as_token_const_not = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_not,
        .const_symbol = "~" };
phri_as_token_ref T_NOT = &__phri_as_token_const_not;

//

static phri_as_token_t __phri_as_token_const_plus = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_plus,
        .const_symbol = "+" };
phri_as_token_ref T_PLUS = &__phri_as_token_const_plus;

//

static phri_as_token_t __phri_as_token_const_minus = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_minus,
        .const_symbol = "-" };
phri_as_token_ref T_MINUS = &__phri_as_token_const_minus;

//

static phri_as_token_t __phri_as_token_const_mul = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_mul,
        .const_symbol = "*" };
phri_as_token_ref T_MUL = &__phri_as_token_const_mul;

//

static phri_as_token_t __phri_as_token_const_div = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_div,
        .const_symbol = "/" };
phri_as_token_ref T_DIV = &__phri_as_token_const_div;

//

static phri_as_token_t __phri_as_token_const_mod = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_mod,
        .const_symbol = "%" };
phri_as_token_ref T_MOD = &__phri_as_token_const_mod;

//

static phri_as_token_t __phri_as_token_const_and = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_and,
        .const_symbol = "&" };
phri_as_token_ref T_AND = &__phri_as_token_const_and;

//

static phri_as_token_t __phri_as_token_const_or = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_or,
        .const_symbol = "|" };
phri_as_token_ref T_OR = &__phri_as_token_const_or;

//

static phri_as_token_t __phri_as_token_const_xor = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_xor,
        .const_symbol = "^" };
phri_as_token_ref T_XOR = &__phri_as_token_const_xor;

//

static phri_as_token_t __phri_as_token_const_bshl = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_bshl,
        .const_symbol = "<<" };
phri_as_token_ref T_BSHL = &__phri_as_token_const_bshl;

//

static phri_as_token_t __phri_as_token_const_bshr = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_operator,
        .base.refcount = 1,
        .enum_id = kphri_as_token_bshr,
        .const_symbol = ">>" };
phri_as_token_ref T_BSHR = &__phri_as_token_const_bshr;

//

static phri_as_token_t __phri_as_token_const_lparen = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_lrpair,
        .base.refcount = 1,
        .enum_id = kphri_as_token_lparen,
        .const_symbol = "(" };
phri_as_token_ref T_LPAREN = &__phri_as_token_const_lparen;

//

static phri_as_token_t __phri_as_token_const_rparen = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_lrpair,
        .base.refcount = 1,
        .enum_id = kphri_as_token_rparen,
        .const_symbol = ")" };
phri_as_token_ref T_RPAREN = &__phri_as_token_const_rparen;

//

static phri_as_token_t __phri_as_token_const_lbracket = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_lrpair,
        .base.refcount = 1,
        .enum_id = kphri_as_token_lbracket,
        .const_symbol = "[" };
phri_as_token_ref T_LBRACKET = &__phri_as_token_const_lbracket;

//

static phri_as_token_t __phri_as_token_const_rbracket = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_token_kind_const | kphri_as_token_kind_const_lrpair,
        .base.refcount = 1,
        .enum_id = kphri_as_token_rbracket,
        .const_symbol = "]" };
phri_as_token_ref T_RBRACKET = &__phri_as_token_const_rbracket;

//

__attribute__((constructor))
void
__phri_as_token_class_init(void)
{
    __phri_as_token_class_id = phri_as_class_register(&__phri_as_class_token);
    __phri_as_token_const_unknown.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_sep_field.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_sep_label.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_not.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_plus.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_minus.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_mul.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_div.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_mod.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_and.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_or.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_xor.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_bshl.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_bshr.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_lparen.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_rparen.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_lbracket.base.class_id = __phri_as_token_class_id;
    __phri_as_token_const_rbracket.base.class_id = __phri_as_token_class_id;
    fprintf(stderr, "INFO:  Registered token class = %u.\n", __phri_as_token_class_id);
}

//

phri_as_token_ref
phri_as_token_create_identifier(
    phri_as_str_ref     an_identifier
)
{
    phri_as_token_t     *new_token = (phri_as_token_t*)phri_as_class_alloc(__phri_as_token_class_id, 0);
    
    if ( new_token ) {
        T_SET_KIND(new_token, kphri_as_token_kind_identifier);
        new_token->enum_id = kphri_as_token_identifier;
        
        /* Fill-in the reserved word id: */
        new_token->rsvdword = phri_as_rsvdword_to_enum(an_identifier);
        
        if ( new_token->rsvdword != kphri_as_not_rsvdword ) {
            new_token->string = phri_as_rsvdword_to_str(new_token->rsvdword);
        } else {
            new_token->string = (phri_as_str_ref)phri_as_obj_copy(an_identifier);
        }
    }
    return new_token;
}

//

phri_as_token_ref
phri_as_token_create_number(
    phri_as_number_ref  a_number
)
{
    phri_as_token_t     *new_token = (phri_as_token_t*)phri_as_class_alloc(__phri_as_token_class_id, 0);
    
    if ( new_token ) {
        T_SET_KIND(new_token, kphri_as_token_kind_number);
        new_token->enum_id = kphri_as_token_number;
        
        new_token->number = (phri_as_number_ref)phri_as_obj_copy(a_number);
    }
    return new_token;
}

//

phri_as_token_ref
phri_as_token_create_string_const(
    phri_as_str_ref     a_string
)
{
    phri_as_token_t     *new_token = (phri_as_token_t*)phri_as_class_alloc(__phri_as_token_class_id, 0);
    
    if ( new_token ) {
        T_SET_KIND(new_token, kphri_as_token_kind_string);
        new_token->enum_id = kphri_as_token_string;
        
        new_token->string = (phri_as_str_ref)phri_as_obj_copy(a_string);
    }
    return new_token;
}

//

unsigned int
phri_as_token_enum_id(
    phri_as_token_ref   a_token
)
{
    return a_token->enum_id;
}

//

phri_as_token_kind_t
phri_as_token_get_kind(
    phri_as_token_ref   a_token
)
{
    return T_GET_KIND(a_token);
}

//

bool
phri_as_token_is_of_kind(
    phri_as_token_ref       a_token,
    phri_as_token_kind_t    mask,
    phri_as_token_kind_t    value
)
{
    return ((T_GET_KIND(a_token) & mask) == (value & mask)) ? true : false;
}

//

phri_as_number_ref
phri_as_token_get_number_value(
    phri_as_token_ref   a_token
)
{
    if ( T_GET_KIND(a_token) == kphri_as_token_kind_number ) return a_token->number;
    return NULL;
}

//

bool
phri_as_token_is_valid_label(
    phri_as_token_ref   a_token
)
{
    if ( T_GET_KIND(a_token) == kphri_as_token_kind_identifier ) {
        unsigned int    l = phri_as_str_length(a_token->string);
        
        if ( l > 0 ) {
            char        c = phri_as_str_char_at_index(a_token->string, 0);
            
            /* First character must be alphabetic or underscore: */
            if ( isalpha(c) || (c == '_' ) ) {
                while ( l > 1 ) {
                    c = phri_as_str_char_at_index(a_token->string, --l);
                    if ( ! isalnum(c) && (c != '_') ) break;
                }
                if ( l == 1 ) return true;
            }
        }
    }
    return false;
}

//

phri_as_str_ref
phri_as_token_get_string_value(
    phri_as_token_ref   a_token
)
{
    switch ( T_GET_KIND(a_token) ) {
        case kphri_as_token_kind_identifier:
        case kphri_as_token_kind_string:
            return a_token->string;
        default:
            break;
    }
    return NULL;
}

//

const char*
phri_as_token_get_constant_symbol(
    phri_as_token_ref   a_token
)
{
    if ( (T_GET_KIND(a_token) & kphri_as_token_kind_mask) == kphri_as_token_kind_const ) {
        return a_token->const_symbol;
    }
    return NULL;
}

//

unsigned int
phri_as_token_get_rsvdword_value(
    phri_as_token_ref   a_token
)
{
    return a_token->rsvdword;
}

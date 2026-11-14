
#ifndef __PHRI_AS_TOKEN_H__
#define __PHRI_AS_TOKEN_H__

#include "phri-as-str.h"
#include "phri-as-number.h"

typedef struct phri_as_token * phri_as_token_ref;

/**
 * Get the class id used by token objects
 */
phri_as_class_id_t phri_as_token_get_type_id(void);

enum {
    kphri_as_token_unknown = 0,
    kphri_as_token_identifier,
    kphri_as_token_number,
    kphri_as_token_string,
    kphri_as_token_sep_field,
    kphri_as_token_sep_label,
    kphri_as_token_not,
    kphri_as_token_plus,
    kphri_as_token_minus,
    kphri_as_token_mul,
    kphri_as_token_div,
    kphri_as_token_mod,
    kphri_as_token_and,
    kphri_as_token_or,
    kphri_as_token_xor,
    kphri_as_token_bshl,
    kphri_as_token_bshr,
    kphri_as_token_lparen,
    kphri_as_token_rparen,
    kphri_as_token_lbracket,
    kphri_as_token_rbracket,
    kphri_as_token_max
};

typedef enum {
    kphri_as_token_kind_identifier      = 0,        /*!< generic contiguous symbolic text */
    kphri_as_token_kind_number          = 1,        /*!< a binary, octal, decimal, or hexadecimal 
                                                         number */
    kphri_as_token_kind_string          = 2,        /*!< a string literal */
    kphri_as_token_kind_const           = 3,        /*!< a fixed-form constant item */
    kphri_as_token_kind_mask            = 0b11,     /*!< mask for the base type of a token */
    
    kphri_as_token_kind_const_unknown   = 0b0000,   /*!< const subclass, unknown item */
    kphri_as_token_kind_const_punct     = 0b0100,   /*!< const subclass, puctuation */
    kphri_as_token_kind_const_operator  = 0b1000,   /*!< const subclass, operator */
    kphri_as_token_kind_const_lrpair    = 0b1100,   /*!< const subclass, left-right pair */
    kphri_as_token_kind_const_mask      = 0b1100,   /*!< mask for the const subclass */
    kphri_as_token_kind_const_shift     = 2         /*!< the shift for the subclass */
} phri_as_token_kind_t;

extern phri_as_token_ref T_UNKNOWN;

extern phri_as_token_ref T_SEP_FIELD;
extern phri_as_token_ref T_SEP_LABEL;

extern phri_as_token_ref T_NOT;
extern phri_as_token_ref T_PLUS;
extern phri_as_token_ref T_MINUS;
extern phri_as_token_ref T_MUL;
extern phri_as_token_ref T_DIV;
extern phri_as_token_ref T_MOD;
extern phri_as_token_ref T_AND;
extern phri_as_token_ref T_OR;
extern phri_as_token_ref T_XOR;
extern phri_as_token_ref T_BSHL;
extern phri_as_token_ref T_BSHR;

extern phri_as_token_ref T_LPAREN;
extern phri_as_token_ref T_RPAREN;
extern phri_as_token_ref T_LBRACKET;
extern phri_as_token_ref T_RBRACKET;

phri_as_token_ref phri_as_token_create_identifier(phri_as_str_ref an_identifier);
phri_as_token_ref phri_as_token_create_number(phri_as_number_ref a_number);
phri_as_token_ref phri_as_token_create_string_const(phri_as_str_ref a_string);

unsigned int phri_as_token_enum_id(phri_as_token_ref a_token);

phri_as_token_kind_t phri_as_token_get_kind(phri_as_token_ref a_token);

bool phri_as_token_is_of_kind(phri_as_token_ref a_token, phri_as_token_kind_t mask, phri_as_token_kind_t value);

#define T_IS_CONST(T)       (phri_as_token_is_of_kind((T), \
                                kphri_as_token_kind_mask, \
                                kphri_as_token_kind_const))

#define T_IS_PUNCT(T)       (phri_as_token_is_of_kind((T), \
                                kphri_as_token_kind_mask | kphri_as_token_kind_const_mask, \
                                kphri_as_token_kind_const | kphri_as_token_kind_const_punct))

#define T_IS_OPERATOR(T)    (phri_as_token_is_of_kind((T), \
                                kphri_as_token_kind_mask | kphri_as_token_kind_const_mask, \
                                kphri_as_token_kind_const | kphri_as_token_kind_const_operator))

#define T_IS_LRPAIR(T)    (phri_as_token_is_of_kind((T), \
                                kphri_as_token_kind_mask | kphri_as_token_kind_const_mask, \
                                kphri_as_token_kind_const | kphri_as_token_kind_const_lrpair))

bool phri_as_token_is_valid_label(phri_as_token_ref a_token);

phri_as_str_ref phri_as_token_get_string_value(phri_as_token_ref a_token);
phri_as_number_ref phri_as_token_get_number_value(phri_as_token_ref a_token);
const char* phri_as_token_get_constant_symbol(phri_as_token_ref a_token);
unsigned int phri_as_token_get_rsvdword_value(phri_as_token_ref a_token);

#endif /* __PHRI_AS_TOKEN_H__ */

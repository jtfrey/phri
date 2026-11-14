
#ifndef __PHRI_AS_NUMBER_H__
#define __PHRI_AS_NUMBER_H__

#include "phri-as-str.h"

/**
 * Type specification for a numerical constant
 * Every numerical constant coming from a source file has a few
 * qualifications that the lexer retains after parsing it.
 */
typedef enum {
    kphri_as_number_type_signed         = 0b10000000000000000000,   /*!< the value has a leading plus/minus sign */
    
    kphri_as_number_type_base_mask      = 0b01100000000000000000,   /*!< the value was in a specific numeric radix */
    kphri_as_number_type_base_shift     = 17,
    kphri_as_number_type_base_2         = 0b00000000000000000000,   /*!< the value was binary */
    kphri_as_number_type_base_8         = 0b00100000000000000000,   /*!< the value was octal */
    kphri_as_number_type_base_10        = 0b01000000000000000000,   /*!< the value was decimal */
    kphri_as_number_type_base_16        = 0b01100000000000000000,   /*!< the value was hexadecimal */
    
    kphri_as_number_type_lo_bit_mask    = 0b00011111000000000000,   /*!< index of the lowest set bit */
    kphri_as_number_type_lo_bit_shift   = 12,                       /*!< shift for bit 0 of lo_bit value */
    kphri_as_number_type_cbits_mask     = 0b00000000111111000000,   /*!< the value has this many contiguous bits present */
    kphri_as_number_type_cbits_shift    = 6,                        /*!< shift for bit 0 of cbits value */
    kphri_as_number_type_nbits_mask     = 0b00000000000000111111,   /*!< the value required at least this many bits for its
                                                                         representation */
    kphri_as_number_type_default        = 0b01000000000001000001    /*!< the default type applied to newly-allocated number
                                                                         objects */
} phri_as_number_spec_t;


typedef struct phri_as_number * phri_as_number_ref;

phri_as_class_id_t phri_as_number_get_type_id(void);

extern phri_as_number_ref phri_as_number_zero;

phri_as_range_t phri_as_str_range_of_number(phri_as_str_ref str, phri_as_range_t in_range);

phri_as_number_ref phri_as_number_create(void);
phri_as_number_ref phri_as_number_create_unsigned(uint32_t u32);
phri_as_number_ref phri_as_number_create_signed(int32_t s32);
phri_as_number_ref phri_as_number_create_from_str(phri_as_str_ref str, phri_as_range_t in_range, phri_as_range_t *out_range);

int8_t phri_as_number_value_s8(phri_as_number_ref num);
uint8_t phri_as_number_value_u8(phri_as_number_ref num);
int16_t phri_as_number_value_s16(phri_as_number_ref num);
uint16_t phri_as_number_value_u16(phri_as_number_ref num);
int32_t phri_as_number_value_s32(phri_as_number_ref num);
uint32_t phri_as_number_value_u32(phri_as_number_ref num);

bool phri_as_number_value(phri_as_number_ref num, unsigned int max_bits, uint32_t *out_u32);

/**
 * Unparse a numeric value
 * Given the information in \p the_number, returns a pointer to a character buffer
 * that contains a textual reconstitution of the number.
 *
 * The buffer is shared by calls to this function, so subsequent calls overwrite
 * previous output.
 * @param the_number    the number to unparse
 * @return              a pointer to a NUL-terminated character buffer containing
 *                      the unparse form; NULL on error
 */
const char* phri_as_number_to_cstr_const(phri_as_number_ref number);

/**
 * Operations that can be applied to numbers
 * Since we're wrapping integer values, we need to be able to do math
 * on those values.
 */
typedef enum {
    kphri_as_number_op_neg,     /*!< unary negation */
    kphri_as_number_op_add,     /*!< binary addition */
    kphri_as_number_op_sub,     /*!< binary subtraction */
    kphri_as_number_op_mul,     /*!< binary multiplication */
    kphri_as_number_op_div,     /*!< binary division */
    kphri_as_number_op_mod,     /*!< binary modulus */
    kphri_as_number_op_not,     /*!< unary bitwise NOT */
    kphri_as_number_op_and,     /*!< binary bitwise AND */
    kphri_as_number_op_or,      /*!< binary bitwise OR */
    kphri_as_number_op_xor,     /*!< binary bitwise XOR */
    kphri_as_number_op_bshl,    /*!< binary bitshift left */
    kphri_as_number_op_bshr     /*!< binary bitshift right */
} phri_as_number_op_t;

/**
 * Perform an operation on one or two numbers
 * Given a \ref phri_as_number_op_t, evaluate \p A \p op \p B (or \p op \p A for unary operators).
 * @param A         operand 1
 * @param op        operator to apply
 * @param B         operand 2 (or NULL for unary operators)
 * @return          a pointer to a NUL-terminated character buffer containing
 *                  the unparse form; NULL on error
 */
phri_as_number_ref phri_as_number_apply_op(phri_as_number_ref A, phri_as_number_op_t op, phri_as_number_ref B);

void phri_as_number_apply_op_to_self(phri_as_number_ref A, phri_as_number_op_t op, phri_as_number_ref B);

#endif /* __PHRI_AS_NUMBER_H__ */

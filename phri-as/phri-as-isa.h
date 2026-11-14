
#ifndef __PHRI_AS_ISA_H__
#define __PHRI_AS_ISA_H__

#include "phri.h"

/**
 * PHRI operands
 * In the PHRI ISA, instructions most often take register references or
 * immediate values as their operands.  There are a few syntactical
 * formalities — like the target address register's being surrounded
 * by square brackets in load/store instructions or the symbolic form
 * for status bits — for which we also account.
 */
enum {
    kphri_as_isa_operand_gpr                    = 0x0,  /*!< general-purpose register */
    kphri_as_isa_operand_gpr_indirect           = 0x1,  /*!< general-purpose register as address */
    kphri_as_isa_operand_gpr_indexed_indirect   = 0x2,  /*!< sum of two general-purpose registers as
                                                             address */
    kphri_as_isa_operand_ssr                    = 0x3,  /*!< the Segment and Status Register */
    kphri_as_isa_operand_pc                     = 0x4,  /*!< the Program Counter */
    kphri_as_isa_operand_immediate              = 0x5,  /*!< a constant integer value */
    kphri_as_isa_operand_bitshift               = 0x6,  /*!< a bit-shift operator */
    kphri_as_isa_operand_sr_op                  = 0x7,  /*!< status register bitwise operator */
    kphri_as_isa_operand_sr_bits                = 0x8,  /*!< status register bitmask */
    kphri_as_isa_operand_unused                 = 0xF   /*!< operand is unused (for the operand signature) */
};

/**
 * Type of a pointer to an operand field descriptor
 * For the sake of the callback functions, a pointer to a field descriptor
 * is forward-declared here.
 */
typedef struct phri_as_field_desc * phri_as_field_desc_ptr;

/**
 * Type of a function that parses instruction arguments
 * The array of instruction arguments will have been coerced into being
 * standalone tokens (e.g. register references) and expressions.  The parsing
 * function examines a range of token(s) in the array and attempts to turn
 * them into a bitfield value of the appropriate width (as directed by the
 * \p field_desc).
 * @param field_desc        the field parameters
 * @param arguments         the array of tokens and expressions
 * @param arg_range         the range of tokens/expressions to be parsed by
 *                          this function
 * @param out_bitfield      if successful, the lowest bits of this value are
 *                          set according to the value of the field (this
 *                          function should NOT shift the value into the final
 *                          bit range)
 * @return                  boolean true if parsing was successful and \p out_bitfield
 *                          was set by this function
 */
typedef bool (*phri_as_operand_parse)(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses a general-purpose register reference
 * E.g. "R0" or "M"
 */
bool phri_as_operand_parse_gpr(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses an indirect general-purpose register reference
 * E.g. "[L]"
 */
bool phri_as_operand_parse_gpr_indirect(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses an indexed-indirect general-purpose register reference
 * E.g. "[SP+R1]"
 */
bool phri_as_operand_parse_gpr_indexed_indirect(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses an SSR register reference
 * E.g. "SSR"
 */
bool phri_as_operand_parse_ssr(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses a PC register reference
 * E.g. "PC"
 */
bool phri_as_operand_parse_pc(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses an arbitrary integer value
 * E.g. "#$4F" or an expression like "(24+LABEL)"
 */
bool phri_as_operand_parse_immediate(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses a bit shift modifier
 * E.g. "ROL#4" or "ROR#5".  Always parses the actual integer value; enforcement
 * of ranges/multipliers happens in context.
 */
bool phri_as_operand_parse_bitshift(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses a status register bitwise operator
 * One of "AND", "OR," or "XOR".
 */
bool phri_as_operand_parse_sr_op(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);

/**
 * A function that parses a status register bitmask to apply
 * Given the status register bitwise operator, this is the second argument to
 * that operation.  Accepts expressions evaluating to a 4-bit constant or the
 * symbolic form which uses uppercase (set) versus lowercase (reset) letters
 * to form the bitmask, e.g. "McVZ" has all flags set except carry.  In
 * concert with the "AND" operator, the carry flag would be reset in the
 * register.
 */
bool phri_as_operand_parse_sr_bits(phri_as_field_desc_ptr field_desc, phri_as_array_ref arguments, phri_as_range_t arg_range, phri_word_t *out_bitfield);


/**
 * PHRI field descriptor
 * An instance of this data structure describes a component bitfield of
 * a PHRI instruction word.  The field type dictates how the argument is
 * coerced to an integer value; the bit width and sign flag dictate the
 * range of possible values and how they are coerced into the proper
 * width bitfield.
 *
 * Fields that are meant to be unsigned, when provided with a signed
 * numerical value, will sign-extend that value to match the field
 * width.  E.g. `ADD Rd, #-1` will translate to being `ADD Rd, #0xFE`
 * which is probably NOT what the programmer intended.  Likewise for
 * "ADD Rd, Rx, #-1" for which the actual constant would be
 * 0b110 = 0x6.
 *
 * Fields that are meant to be signed will always restrict arguments
 * to their signed bit-width.  A `BR #0x800` is invalid because the
 * maximum range of the 11-bit constant is 0x7FF.
 * 
 */
typedef struct phri_as_field_desc {
    unsigned int            field_type : 4; /*!< the operand type of this field */
    unsigned int            bit_lo : 4;     /*!< the low bit index into which the operand value
                                                 should be inserted */
    unsigned int            bit_hi : 4;     /*!< the high bit index into which the operand value
                                                 should be inserted */
    unsigned int            is_signed : 1;  /*!< set if the bitfield is treated as a signed integer
                                                 value, e.g. for relative offsets */
    phri_as_operand_parse   parse_fn;       /*!< pointer to the callback function that turns a
                                                 range of tokens into a bitfield to insert */
} phri_as_field_desc_t;

/**
 * Struct initializer for an arbitrary opcode field
 * Emits an initializer for a \ref phri_opcode_field_t of the given TYPE and 
 * LO/HI bit indices in the instruction word.  Values are not signed and there
 * is no parsing function associated with the field.
 */
#define PHRI_OPCODE_FIELD3(FTYPE, LO, HI) \
            { .field_type = (FTYPE), .bit_lo = (LO), .bit_hi = (HI), \
              .is_signed = false, .parse_fn = NULL }

/**
 * Struct initializer for an arbitrary opcode field
 * Emits an initializer for a \ref phri_opcode_field_t of the given TYPE and 
 * LO/HI bit indices in the instruction word.  Values are signed according to
 * the boolean value of S and there is no parsing function associated with the
 * field.
 */
#define PHRI_OPCODE_FIELD4(FTYPE, LO, HI, S) \
            { .field_type = (FTYPE), .bit_lo = (LO), .bit_hi = (HI), \
              .is_signed = ((S)?true:false), .parse_fn = NULL }

/**
 * Struct initializer for an arbitrary opcode field
 * Emits an initializer for a \ref phri_opcode_field_t of the given TYPE and 
 * LO/HI bit indices in the instruction word.  Values are signed according to
 * the boolean value of S and the parsing function FN is used.
 */
#define PHRI_OPCODE_FIELD5(FTYPE, LO, HI, S, FN) \
            { .field_type = (FTYPE), .bit_lo = (LO), .bit_hi = (HI), \
              .is_signed = ((S)?true:false), .parse_fn = (FN) }

/**
 * Struct initializer for the generic Rd operand
 * Emits an initializer for a \ref phri_as_field_desc_t representing the Rd
 * operand to a variety of instructions.
 */
#define PHRI_OPCODE_FIELD_RD() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr, 0, 2, false, phri_as_operand_parse_gpr)

/**
 * Struct initializer for the Ry operand in ALU instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the Ry
 * operand to a variety of instructions.
 */
#define PHRI_OPCODE_FIELD_ALU_RY() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr, 3, 5, false, phri_as_operand_parse_gpr)

/**
 * Struct initializer for the Rx operand in ALU instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the Rx
 * operand to ALU instructions.
 */
#define PHRI_OPCODE_FIELD_ALU_RX() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr, 7, 9, false, phri_as_operand_parse_gpr)

/**
 * Struct initializer for a 3-bit constant in ALU instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the 3-bit constant
 * operand to ALU instructions.  Since the ALU has ADD and SUB instructions, the constant
 * is an unsigned value.
 */
#define PHRI_OPCODE_FIELD_ALU_IMM3() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 3, 5, false, phri_as_operand_parse_immediate)

/**
 * Struct initializer for a 7-bit constant in ALU instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the 7-bit constant
 * operand to ALU instructions.  Since the ALU has ADD and SUB instructions, the constant
 * is an unsigned value.
 */
#define PHRI_OPCODE_FIELD_ALU_IMM7() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 3, 9, false, phri_as_operand_parse_immediate)

/**
 * Struct initializer for the PC operand
 * Emits an initializer for a \ref phri_as_field_desc_t representing the PC register.
 */
#define PHRI_OPCODE_FIELD_PC() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_pc, 3, 15, false, phri_as_operand_parse_pc)

/**
 * Struct initializer for the SSR operand
 * Emits an initializer for a \ref phri_as_field_desc_t representing the SSR register.
 */
#define PHRI_OPCODE_FIELD_SSR() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_ssr, 6, 15, false, phri_as_operand_parse_ssr)
/**
 * Struct initializer for setting the SSR via a general-purpose register 
 * Emits an initializer for a \ref phri_as_field_desc_t representing the reference to
 * the register value to assign to the SSR register.
 */
#define PHRI_OPCODE_FIELD_SSR_RX() PHRI_OPCODE_FIELD_RD
/**
 * Struct initializer for setting the SSR via a 4-bit constant 
 * Emits an initializer for a \ref phri_as_field_desc_t representing the 4-bit constant
 * to assign to the SSR register.
 */
#define PHRI_OPCODE_FIELD_SSR_IMM4() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 0, 3, false, phri_as_operand_parse_ssr)

/**
 * Struct initializer for the 4-bit constant in MOV instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the 4-bit constant
 * associated with general MOV instructions.
 */
#define PHRI_OPCODE_FIELD_MOV_IMM4() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 3, 6, false, phri_as_operand_parse_immediate)

/**
 * Struct initializer for the 8-bit constant in MOV instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the 8-bit constant
 * associated with general MOV instructions.
 */
#define PHRI_OPCODE_FIELD_MOV_IMM8() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 3, 10, false, phri_as_operand_parse_immediate)

/**
 * Struct initializer for the bitshift transform in MOV instructions
 * Emits an initializer for a \ref phri_as_field_desc_t representing the bitshift
 * associated with general MOV instructions.
 */
#define PHRI_OPCODE_FIELD_MOV_BITSHIFT() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_bitshift, 7, 9, false, phri_as_operand_parse_bitshift)

/**
 * Struct initializer for register indirection in load/store
 * Emits an initializer for a \ref phri_as_field_desc_t representing a register as
 * a memory address in load/store instructions.
 */
#define PHRI_OPCODE_FIELD_INDIRECT() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr_indirect, 3, 5, false, phri_as_operand_parse_gpr_indirect)

/**
 * Struct initializer for register indexed indirection in load/store
 * Emits an initializer for a \ref phri_as_field_desc_t representing a pair of registers
 * as an indexed memory address in load/store instructions.
 */
#define PHRI_OPCODE_FIELD_INDEXED_INDIRECT() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr_indexed_indirect, 3, 8, false, phri_as_operand_parse_gpr_indexed_indirect)

/**
 * Struct initializer for a 4-bit pre/post-increment constant in load/store
 * Emits an initializer for a \ref phri_as_field_desc_t representing a 4-bit
 * pre- or post-increment constant in load/store instructions.  The value MUST
 * be signed.
 */
#define PHRI_OPCODE_FIELD_MEMINC_IMM4() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 6, 9, true, phri_as_operand_parse_immediate)

/**
 * Struct initializer for the general Ry register in load/store
 * Emits an initializer for a \ref phri_as_field_desc_t representing a register as the
 * pre- or post-increment to a register in load/store instructions.
 */
#define PHRI_OPCODE_FIELD_MEMINC_RY() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr, 6, 8, false, phri_as_operand_parse_gpr)

/**
 * Struct initializer for register-based branch location/offset
 * Emits an initializer for a \ref phri_as_field_desc_t representing a register as the
 * location or offset of a branch instruction.
 */
#define PHRI_OPCODE_FIELD_BRANCH_RX PHRI_OPCODE_FIELD_RD

/**
 * Struct initializer for register-based linking register for branch
 * Emits an initializer for a \ref phri_as_field_desc_t representing a register as the
 * linking target in a branch instruction.
 */
#define PHRI_OPCODE_FIELD_BRANCH_LINK PHRI_OPCODE_FIELD5(kphri_as_isa_operand_gpr, 4, 6, false, phri_as_operand_parse_gpr)

/**
 * Struct initializer for an 8-bit relative offset for branch
 * Emits an initializer for a \ref phri_as_field_desc_t representing an 8-bit
 * branching offset.  Used with conditional branch instructions, the value MUST be
 * signed.
 */
#define PHRI_OPCODE_FIELD_BRANCH_IMM8() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 0, 7, true, phri_as_operand_parse_immediate)

/**
 * Struct initializer for an 11-bit relative offset for branch
 * Emits an initializer for a \ref phri_as_field_desc_t representing an 11-bit
 * branching offset.  Used with unconditional branch instructions, the value MUST
 * be signed.
 */
#define PHRI_OPCODE_FIELD_BRANCH_IMM11() PHRI_OPCODE_FIELD5(kphri_as_isa_operand_immediate, 0, 10, true, phri_as_operand_parse_immediate)





/**
 * Type of a pointer to an instruction descriptor
 * For the sake of the callback functions, a pointer to an instruction descriptor
 * is forward-declared here.
 */
typedef struct phri_as_instr_desc * phri_as_instr_desc_ptr;


/**
 * PHRI operand signature
 * For the sake of quick introspection of operand types, an instruction will have
 * its zero to three operand types encoded in a 16-bit word.  The lexer/parser
 * can analyze what it identifies as instruction arguments for a count (as
 * indicated by the number of commas separating them) and for the types of those
 * arguments.  That information can be packed into a phri_as_oprnd_sgntr_t
 * whose as_word value can be compared with instruction descriptors' signature
 * word.
 */
typedef union {
    uint16_t        as_word;            /*!< the operand signature as a 16-bit word */
    struct {
        uint32_t    operand1 : 4;       /*!< the type of operand 1 */
        uint32_t    operand2 : 4;       /*!< the type of operand 2 */
        uint32_t    operand3 : 4;       /*!< the type of operand 3 */
        uint32_t    reserved : 4;       /*!< the additional unused bits (should be set to 0xF) */
    };
} phri_as_oprnd_sgntr_t;

/**
 * Struct initializer that sets all three fields of an operand signature
 * Given three operand types (in order 1, 2, 3) emit a struct initializer that
 * sets a phri_as_oprnd_sgntr_t accordingly.  Includes the reserved bits.
 */
#define PHRI_OPSIG_3(A1, A2, A3) \
            { .operand1=(A1)&0xF, .operand2=(A2)&0xF, .operand3=(A3)&0xF, .reserved=kphri_as_isa_operand_unused }
/**
 * Struct initializer that sets the first two fields of an operand signature
 * Given two operand types (in order 1, 2) emit a struct initializer that sets
 * a phri_as_oprnd_sgntr_t accordingly.  Includes the reserved bits.
 */
#define PHRI_OPSIG_2(A1, A2) \
            PHRI_OPSIG_3((A1), (A2), kphri_as_isa_operand_unused)
/**
 * Struct initializer that sets the first field of an operand signature
 * Given an operand type emit a struct initializer that sets a
 * phri_as_oprnd_sgntr_t accordingly.  Includes the reserved bits.
 */
#define PHRI_OPSIG_1(A1) \
            PHRI_OPSIG_3((A1), kphri_as_isa_operand_unused, kphri_as_isa_operand_unused)
/**
 * Struct initializer that sets a zero-operand signature
 * Emit a struct initializer that sets a phri_as_oprnd_sgntr_t for zero
 * operands.
 */
#define PHRI_OPSIG_0() \
            PHRI_OPSIG_3(kphri_as_isa_operand_unused, kphri_as_isa_operand_unused, kphri_as_isa_operand_unused)

/**
 * Generate an operand signature from an array of instruction arguments
 * An array of instruction arguments is inspected.  The number of arguments
 * is determined by the count of \ref kphri_as_token_sep_field tokens in the
 * list:
 *
 *      N_items | N_sep_field | N_arg
 *      ------- | ----------- | -----
 *            0 |           0 |     0
 *           >0 |           0 |     1
 *           >0 |           1 |     2
 *           >0 |           2 |     3
 *
 * By the time this function is called, the argument list should be consolidated
 * into tokens and expressions, leading with the instruction itself as item 0.
 *
 * ## Tokens
 *
 * Since registers will be parsed as identifier tokens with a reserved word type
 * of register, they are easily recognized.  One notable exception is the B
 * register, which is also a mnemonic for the branch instruction, and constitutes
 * a special check.  A single register token surrounded by square brackets
 * (\ref kphri_as_token_lbracket and \ref kphri_as_token_rbracket tokens) is a
 * register indirection argument.  If the brackets instead contain two register
 * tokens with a \ref kphri_as_token_plus token between them, the argument is
 * indexed register indirection.
 *
 * Bare tokens for the PC and SSR registers will be present as an identifier
 * token with the appropriate reserved word enumeration value.  They should always
 * occur in isolation.
 *
 * Any expression as an argument will be interpreted as being an immediate
 * value.
 *
 * The barrel-shift alteration of data in a MOV instruction uses an argument
 * consisting of the identifier token for reserved word \ref kphri_as_rsvdword_ror
 * or \ref kphri_as_rsvdword_rol followed by an expression.
 *
 * For status register modifications, the bitwise operation to be performed may
 * be an identifier token for reserved word \ref kphri_as_rsvdword_and,
 * \ref kphri_as_rsvdword_or, or \ref kphri_as_rsvdword_xor; or it may be an
 * expression.  The bitmask to apply can be an expression or an identifier, where
 * the identifier will be a combination of symbolic bit positions in upper- or
 * lowercase.  (This implies the SR instruction will have four different forms
 * for matching.)
 *
 * Any other ordering of tokens or expressions in an argument is a syntax error
 * and will be logged as such.
 * 
 * @param args          the array of instruction arguments
 * @param out_sgntr     if non-NULL, will be set to the signature for the items
 *                      in \p args if it is a recognizable argument list
 * @return              returns boolean true if \p args is a recognizable argument
 *                      list
 */
bool phri_as_oprnd_sgntr_with_arguments(phri_as_array_ref args, phri_as_oprnd_sgntr_t *out_sgntr);

/**
 * PHRI instruction descriptor
 * An instance of this data structure describes a single instruction in the PHRI
 * ISA.  Each record consists of a reserved word that the lexer/parser will
 * identify as the mnemonic for the instruction; an operand signature that identifies
 * the expected operand types as a 16-bit word; and up to three field descriptor
 * records for the operands that are expected for the instruction.  There may be
 * multiple records for the same reserved word that vary w.r.t. the operand count
 * and types.
 *
 * For an ISA-native instruction, the #opcode_base and #opcode_mask are used to
 * assemble the instruction from its operands.  First and foremost, the opcode
 * is the bitwise AND of those two fields.  From there, each of the #operands
 * is used to generate an integer value that is shifted and AND'ed with the
 * complement of #opcode_mask before being OR'ed into the opcode.  After repeating
 * for each operand the completed opcode word is assembled.  E.g. for
 * "ADDC R3, SP, #1" the procedure looks like:
 *
 *     opcode_base = 0b1000100001000000
 *     opcode_mask = 0b1111110001000000
 *     operand1    = (0b011 << 0)   [bits 0…2]
 *     operand2    = (0b111 << 3)   [bits 3…5]
 *     operand3    = (0b001 << 7)   [bits 7…9]
 *     opcode      = (opcode_base & opcode_mask) | ((operand1 | operand2 | operand3) & ~opcode_mask)
 *                 = 0b1000100001000000 | ((0b011 | 0b111000 | 0b0010000000) & 0b0000001110111111)
 *                 = 0b1000100001000000 | (0b0010111011 & 0b1110111111)
 *                 = 0b1000100001000000 | 0b0000000010111011
 *                 = 0b1000100011111011
 *                 = 0x88FB
 */
typedef struct phri_as_instr_desc {
    unsigned int            mnemonic;           /*!< the reserved word associated with this instruction */
    phri_word_t             opcode_base;        /*!< optional base opcode value for the instruction into which the operand
                                                     bitfields will be inserted; this will be unused for pseudo instructions */
    phri_word_t             opcode_mask;        /*!< optional base opcode mask for the instruction which identifies bits that are
                                                     invariant to the operands; this will be unused for pseudo instructions */
    phri_as_oprnd_sgntr_t   operands_sgntr;     /*!< the shorthand introspective tag for the expected operand types */
    unsigned int            n_operands;         /*!< the number of operands expected */
    phri_as_field_desc_t    operands[3];        /*!< the operand descriptors for the instruction */
} phri_as_instr_desc_t;





#endif /* __PHRI_AS_ISA_H__ */

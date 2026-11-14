
#ifndef __PHRI_AS_INSTRSIG_H__
#define __PHRI_AS_INSTRSIG_H__

#include "phri-as-rsvdword.h"
#include "phri-as-range.h"

/**
 * An instruction signature
 * Every instruction boils down to a reserved word acting as the
 * command (opcode) and zero or more fields as arguments (operands)
 * to that command.
 *
 * A range is used for the number of fields so that this struct can
 * do double-duty matching lexed instructions.  E.g. a single genrator
 * may handle all three modes of the ADD instruction, accepting 2 to
 * 3 fields in the instruction.  The signature for a lexed instruction
 * will be a length-one range at the number of fields present:  if
 * that range is contained within the generator's range, a match has
 * been made.
 */
typedef struct {
    unsigned int        command;
    phri_as_range_t     n_field_range;
} phri_as_instr_sig_t;

#endif /* __PHRI_AS_INSTRSIG_H__ */


#include "phri-as-isa.h"
#include "phri-as-token.h"
#include "phri-as-rsvdword.h"

bool
phri_as_oprnd_sgntr_with_arguments(
    phri_as_array_ref       args,
    phri_as_oprnd_sgntr_t   *out_sgntr
)
{
    phri_as_oprnd_sgntr_t   sgntr = PHRI_OPSIG_0();
    unsigned int            i, i_max = phri_as_array_length(args),
                            operand_type = kphri_as_isa_operand_unused;
                            
    /* If there are no items in the array, it's an empty argument list; otherwise
       we actually need to identify what's in the list */
    if ( i_max > 0 ) {
        i = 0;
        while ( i < i_max ) {
            unsigned int    cur_operand_type = kphri_as_isa_operand_unused;
            
            phri_as_obj_ref item = phri_as_array_item_at_index(args, i);
            
            /* What kind of object is it? */
            if ( phri_as_obj_is_instance(item, phri_as_token_class_id()) ) {
                phri_as_token_ref   t = (phri_as_token_ref)item;
                
                switch ( phri_as_token_enum_id(t) ) {
                
                    case kphri_as_token_identifier: {
                        /* Reserved word? */
                        unsigned int    rsvdword = phri_as_token_get_rsvdword_value(t);
                        
                        /* Special case, if it's a "B" then we map that to R4: */
                        if ( rsvdword == kphri_as_rsvdword_b ) rsvdword = kphri_as_rsvdword_r4;
                        if ( rsvdword & kphri_as_rsvdword_type_register ) {
                            if ( rsvdword < kphri_as_rsvdword_pc ) {
                                cur_operand_type = kphri_as_isa_operand_gpr;
                            } else if ( rsvdword == kphri_as_rsvdword_pc ) {
                                cur_operand_type = kphri_as_isa_operand_pc;
                            } else if ( rsvdword == kphri_as_rsvdword_ssr ) {
                                cur_operand_type = kphri_as_isa_operand_ssr;
                            }
                        }
                        break;
                    }
                
                }
            }
        }
    }
    if ( out_sgntr ) *out_sgntr = sgntr;
    return true;
}

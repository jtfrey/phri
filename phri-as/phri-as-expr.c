
#include "phri-as-expr.h"
#include "phri-as-class-private.h"
#include "phri-as-logging.h"

//

static phri_as_class_id_t __phri_as_expr_class_id = 0;

phri_as_class_id_t
phri_as_expr_get_type_id(void)
{
    return __phri_as_expr_class_id;
}

//

enum {
    kphri_as_expr_flag_is_resolved = 1 << 0
};

//

typedef struct phri_as_expr {
    phri_as_obj_t           base;
    union {
        phri_as_obj_ref     object;
        phri_as_array_ref   components;
        phri_as_number_ref  value;
    };
} phri_as_expr_t;

//

phri_as_obj_ref
__phri_as_expr_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_expr_t      *expr_obj = (phri_as_expr_t*)an_obj;
    
    expr_obj->object = NULL;
    return an_obj;
}

//

void
__phri_as_expr_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_expr_t      *expr_obj = (phri_as_expr_t*)an_obj;
    
    if ( expr_obj->object ) phri_as_obj_release(expr_obj->object);
}

//

phri_as_obj_ref
__phri_as_expr_copy(
    phri_as_obj_ref     an_obj
)
{
    phri_as_expr_t      *expr_obj = (phri_as_expr_t*)an_obj;
    phri_as_expr_t      *new_expr = (phri_as_expr_t*)phri_as_class_alloc(__phri_as_expr_class_id, 0);;
    
    if ( new_expr ) {
        if ( phri_as_obj_get_flag(an_obj, kphri_as_expr_flag_is_resolved) ) {
            /* Duplicate with the value */
            new_expr->value = (phri_as_number_ref)phri_as_obj_copy(expr_obj->value);
            phri_as_obj_set_flag(new_expr, kphri_as_expr_flag_is_resolved);
        } else {
            new_expr->components = (phri_as_array_ref)phri_as_obj_copy(expr_obj->components);
            phri_as_obj_clear_flag(new_expr, kphri_as_expr_flag_is_resolved);
        }
    }
    return (phri_as_obj_ref)new_expr;
}

//

bool
__phri_as_expr_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_expr_t      *expr_obj = (phri_as_expr_t*)an_obj,
                        *other_expr_obj = (phri_as_expr_t*)other_obj;
                        
    return phri_as_obj_equal(expr_obj->object, other_expr_obj->object);
}

//

void
__phri_as_expr_print(
    phri_as_expr_ref    the_expr,
    FILE                *stream
)
{
    if ( phri_as_obj_get_flag(the_expr, kphri_as_expr_flag_is_resolved) ) {
        fprintf(stream, "%s", phri_as_number_to_cstr_const(the_expr->value));
    } else {
        phri_as_array_iter_t    components;
        phri_as_obj_ref         component;
        
        phri_as_array_init_iter_range(the_expr->components, phri_as_range_make(0, phri_as_array_length(the_expr->components)), &components);
        while ( (component = phri_as_array_iter_next(components, phri_as_obj_ref)) ) {
            if ( phri_as_obj_is_instance(component, __phri_as_expr_class_id) ) {
                fprintf(stream, "(");
                __phri_as_expr_print((phri_as_expr_ref)component, stream);
                fprintf(stream, ")");
            }
            else if ( phri_as_obj_is_instance(component, phri_as_str_get_type_id()) ) {
                fprintf(stream, "%.*s",
                    phri_as_str_length((phri_as_str_ref)component),
                    phri_as_str_charptr((phri_as_str_ref)component));
            }
            else if ( phri_as_obj_is_instance(component, phri_as_number_get_type_id()) ) {
                fprintf(stream, "(%s)", phri_as_number_to_cstr_const((phri_as_number_ref)component));
            } else {
                phri_as_token_ref   t = (phri_as_token_ref)component;
                
                fprintf(stream, "%s", phri_as_token_get_constant_symbol(t));
            }
        }
    }
}

void
__phri_as_expr_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_expr_t      *expr_obj = (phri_as_expr_t*)an_obj;
    
    __phri_as_expr_print(expr_obj, stream);
}

//

phri_as_class_t __phri_as_class_expr = {
        .version = 0,
        .name = "expression",
        .base_addl_bytes = sizeof(phri_as_expr_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_expr_init,
            .finalize = __phri_as_expr_finalize,
            .copy = __phri_as_expr_copy,
            .equal = __phri_as_expr_equal,
            .hashcode = NULL,
            .summary = __phri_as_expr_summary
        }
    };

//

__attribute__((constructor))
void
__phri_as_expr_class_init(void)
{
    __phri_as_expr_class_id = phri_as_class_register(&__phri_as_class_expr);
    fprintf(stderr, "INFO:  Registered expression class = %u.\n", __phri_as_expr_class_id);
}

//

phri_as_expr_ref
__phri_as_expr_create_from_token_array(
    phri_as_array_ref   tokens,
    phri_as_range_t     scan_range,
    bool                should_delete
)
{
    phri_as_expr_t      *new_expr = NULL;
    unsigned int        n_tokens = phri_as_array_length(tokens),
                        i, real_start = scan_range.location, real_end;
    bool                is_real_end_set = false;
    
retry:
    i = scan_range.location;
    if ( i < n_tokens ) {
        phri_as_array_iter_t    t_iter;
        phri_as_token_ref       t, t_prev = NULL;
        unsigned int            n_paren = 0, n_components = 0, n_repeat,
                                o_paren_idx, e_paren_idx,
                                o_paren_len, e_paren_len;
        bool                    keep_scanning = true;
        
        phri_as_array_init_iter_range(tokens, scan_range, &t_iter);
        while ( keep_scanning && (t = phri_as_array_iter_next(t_iter, phri_as_token_ref)) ) {
            unsigned int        t_kind = phri_as_token_get_kind(t);
            
            switch ( t_kind & kphri_as_token_kind_mask ) {
                case kphri_as_token_kind_identifier: {
                    if ( n_paren == 0 ) {
                        if ( ! phri_as_token_is_valid_label(t) ) {
                            phri_as_str_ref     label = phri_as_token_get_string_value(t);
                            
                            CRITICALS(kphri_as_msg_source_expression, 10105, "Illegal label '%.*s' in expression", 
                                phri_as_str_length(label), phri_as_str_charptr(label));
                        }
                        n_components++;
                    }
                    break;
                }
                case kphri_as_token_kind_number: {
                    if ( n_paren == 0 ) n_components++;
                    break;
                }
                case kphri_as_token_kind_string: {
                    /* Not part of the expression, time to kick-out: */
                    keep_scanning = false;
                    /* i will = the index of this token */
                    break;
                }
                case kphri_as_token_kind_const: {
                    switch ( t_kind & kphri_as_token_kind_const_mask ) {
                        case kphri_as_token_kind_const_punct:
                            /* Not part of the expression, time to kick-out: */
                            keep_scanning = false;
                            break;
                        case kphri_as_token_kind_const_operator:
                            if ( n_paren == 0 ) {
                                /* Resolve multiple +, - into a single token */
                                if ( (t == T_PLUS || t == T_MINUS) && (t_prev == T_PLUS || t_prev == T_MINUS) ) {
                                    /* No op at this stage */
                                }
                                /* Resolve multiple ~ into a single (or no) token */
                                else if ( t == T_NOT && t_prev == T_NOT ) {
                                    if ( (n_repeat += 1) % 2 ) {
                                        /* Even number of NOT = none of them */
                                        n_components--;
                                    } else {
                                        /* Odd number of NOT = one of them */
                                        n_components++;
                                    }
                                }
                                else
                                    n_repeat = 0, n_components++;
                            }
                            break;
                        case kphri_as_token_kind_const_lrpair:
                            if ( t == T_LPAREN ) {
                                if ( n_paren == 0 ) {
                                    o_paren_idx = i;
                                    o_paren_len = 1;
                                } else if ( t_prev == T_LPAREN ) {
                                    o_paren_len++;
                                }
                                n_paren++;
                            } else if ( t == T_RPAREN ) {
                                if ( n_paren > 0 ) {
                                    n_paren--;
                                    if ( t_prev == T_RPAREN ) {
                                        e_paren_len++;
                                    } else {
                                        e_paren_len = 1;
                                        e_paren_idx = i;
                                    }
                                    if ( n_paren == 0 ) n_components++;
                                } else {
                                    /* ERROR:  unbalanced parentheses */
                                    keep_scanning = false;
                                }
                            }
                            break;
                    }
                    break;
                }
            }
            t_prev = t;
            if ( keep_scanning ) i++;
        }
        /* i holds the index beyond the end of the expression */
        
        if ( n_paren ) {
            /* ERROR: unbalanced parentheses */
            return NULL;
        }
        /* n_paren is zero, no need to set it */
        
        /* Save the true end index... */
        if ( ! is_real_end_set ) real_end = i, is_real_end_set = true;
        
        if ( (n_components == 1) && (t_prev == T_RPAREN) ) {
            /* If we got a single component and ended with a right parenthesis, check if there
               were balanced parentheses around the whole thing: */
            if ( o_paren_len && (o_paren_len <= e_paren_len) ) {
                scan_range.location += o_paren_len;
                scan_range.length -= 2 * o_paren_len;
                goto retry;
            }
        } else {
            /* Adjust the scan range according to the index, i: */
            scan_range.length = (i - scan_range.location);
        }
        
        /* Was it just a number? */
        if ( (n_components == 1) && phri_as_token_is_of_kind(t_prev, kphri_as_token_kind_mask, kphri_as_token_kind_number) ) {               
            new_expr = (phri_as_expr_t*)phri_as_class_alloc(__phri_as_expr_class_id, 0);
            if ( new_expr ) {
                phri_as_obj_set_flag(new_expr, kphri_as_expr_flag_is_resolved);
                new_expr->value = (phri_as_number_ref)phri_as_obj_retain(phri_as_token_get_number_value(t_prev));
            }
        }
        /* Now we know how many components are present, we can allocate the array */
        else if ( n_components > 0 ) {
            phri_as_array_ref       expr_array = phri_as_array_create(
                                                        &phri_as_obj_array_item_fns,
                                                        n_components,
                                                        true);
            if ( expr_array ) {
                unsigned int        append_idx = 0;
                
                /* Prepare for a rescan */
                phri_as_array_init_iter_range(tokens, scan_range, &t_iter);
                t_prev = NULL;
                i = 0;
                
                while ( (t = phri_as_array_iter_next(t_iter, phri_as_token_ref)) ) {
                    unsigned int        t_kind = phri_as_token_get_kind(t);
                    
                    switch ( t_kind & kphri_as_token_kind_mask ) {
                        case kphri_as_token_kind_identifier: {
                            /* TO DO:  Lookup identifier in in-scope symbol table hierarchy */
                            if ( n_paren == 0 ) phri_as_array_append_item(expr_array, phri_as_token_get_string_value(t)), append_idx++;
                            break;
                        }
                        case kphri_as_token_kind_number: {
                            if ( n_paren == 0 ) phri_as_array_append_item(expr_array, phri_as_token_get_number_value(t)), append_idx++;
                            break;
                        }
                        case kphri_as_token_kind_string: {
                            /* Shouldn't get here... */
                            break;
                        }
                        case kphri_as_token_kind_const: {
                            switch ( t_kind & kphri_as_token_kind_const_mask ) {
                                case kphri_as_token_kind_const_punct:
                                    /* Shouldn't get here... */
                                    break;
                                case kphri_as_token_kind_const_operator: {
                                    if ( n_paren == 0 ) {
                                        /* Resolve multiple +, - into a single token */
                                        if ( (t == T_PLUS || t == T_MINUS) && (t_prev == T_PLUS || t_prev == T_MINUS) ) {
                                            if ( t_prev == T_PLUS ) {
                                                if ( t == T_MINUS ) {
                                                    phri_as_array_replace_item_at_index(expr_array, append_idx - 1, T_MINUS);
                                                    /* T_MINUS is the prev. value we want to remember */
                                                }
                                                /* Likewise for the currect op be +, since the prev was + that's what
                                                   we need to remember */
                                            }
                                            else if ( t_prev == T_MINUS ) {
                                                if  ( t == T_MINUS ) {
                                                    phri_as_array_replace_item_at_index(expr_array, append_idx - 1, T_PLUS);
                                                    /* Since the sign changed, make sure we remember that: */
                                                    t = T_PLUS;
                                                } else {
                                                    /* Prev was -, this is +, remember minus: */
                                                    t = T_MINUS;
                                                }
                                            }
                                        }
                                        /* Resolve multiple ~ into a single (or no) token */
                                        else if ( t == T_NOT && t_prev == T_NOT ) {
                                            if ( (++n_repeat) % 2 ) {
                                                /* Even number of NOT = none of them */
                                                phri_as_array_delete_item_at_index(expr_array, append_idx - 1);
                                                append_idx--;
                                            } else {
                                                /* Odd number of NOT = one of them */
                                                phri_as_array_append_item(expr_array, T_NOT), append_idx++;
                                            }
                                        }
                                        else {
                                            n_repeat = 0;
                                            phri_as_array_append_item(expr_array, t), append_idx++;
                                        }
                                    }
                                    break;
                                }
                                case kphri_as_token_kind_const_lrpair:
                                    if ( t == T_LPAREN ) {
                                        if ( n_paren == 0 ) {
                                            o_paren_idx = i;
                                            o_paren_len = 1;
                                            e_paren_len = 0;
                                            e_paren_idx = 0;
                                        } else if ( t_prev == T_LPAREN ) {
                                            o_paren_len++;
                                        }
                                        n_paren++;
                                    } else if ( t == T_RPAREN ) {
                                        n_paren--;
                                        if ( t_prev == T_RPAREN ) {
                                            e_paren_len++;
                                        } else {
                                            e_paren_len = 1;
                                            e_paren_idx = i;
                                        }
                                        if ( n_paren == 0 ) {
                                            /* We've isolated a parenthetical sub-expression, which the first
                                               loop has validated for us */
                                            phri_as_expr_ref    sub_expr = __phri_as_expr_create_from_token_array(
                                                                                tokens,
                                                                                phri_as_range_make(
                                                                                    scan_range.location + o_paren_idx + o_paren_len,
                                                                                    e_paren_idx - o_paren_idx - o_paren_len),
                                                                                false);
                                            phri_as_array_append_item(expr_array, sub_expr), append_idx++;
                                            phri_as_obj_release(sub_expr);
                                        }
                                    }
                                    break;
                            }
                            break;
                        }
                    }
                    t_prev = t;
                    i++;
                }
                
                new_expr = (phri_as_expr_t*)phri_as_class_alloc(__phri_as_expr_class_id, 0);
                if ( new_expr ) {
                    new_expr->components = expr_array;
                } else {
                    phri_as_obj_release(expr_array);
                }
            }
        }
        if ( should_delete ) {
            /* Remove all items from the token array that we covered: */
            phri_as_array_delete_items_in_range(tokens, phri_as_range_make(real_start, (real_end - real_start)));
        }
    }
    return (phri_as_expr_ref)new_expr;   
}

phri_as_expr_ref
phri_as_expr_create_from_token_array(
    phri_as_array_ref   tokens,
    phri_as_range_t     scan_range
)
{
    return __phri_as_expr_create_from_token_array(tokens, scan_range, true);
}

//

bool
phri_as_expr_is_resolved(
    phri_as_expr_ref    an_expr
)
{
    return phri_as_obj_get_flag(an_expr, kphri_as_expr_flag_is_resolved) ? true : false;
}

//

static phri_as_number_op_t phri_as_expr_number_binary_op_map[] = {
            kphri_as_number_op_add,
            kphri_as_number_op_sub,
            kphri_as_number_op_mul,
            kphri_as_number_op_div,
            kphri_as_number_op_mod,
            kphri_as_number_op_and,
            kphri_as_number_op_or,
            kphri_as_number_op_xor,
            kphri_as_number_op_bshl,
            kphri_as_number_op_bshr };

bool
phri_as_expr_evaluate(
    phri_as_expr_ref        an_expr,
    phri_as_scope_ref       context, 
    phri_as_number_ref      *out_value
)
{
    unsigned int            i, i_max;
    phri_as_obj_ref         p_cmpnt, n_cmpnt;
    
    if ( phri_as_obj_get_flag(an_expr, kphri_as_expr_flag_is_resolved) ) {
        /* Fully resolved, just return the number! */
        if ( out_value ) *out_value = an_expr->value;
        return true;
    }
    
    /* If any sub-expressions evaluate fully, replace that sub-expression with its
       value in this expression.  Likewise for symbols in need of a value. */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        
        if ( phri_as_obj_is_instance(cmpnt, __phri_as_expr_class_id) ) {
            phri_as_number_ref  value;
            
            if ( phri_as_expr_evaluate((phri_as_expr_ref)cmpnt, context, &value) ) {
                phri_as_array_replace_item_at_index(an_expr->components, i, value);
            }
        } else {
            phri_as_str_ref     symname = NULL;
            
            if ( phri_as_obj_is_instance(cmpnt, phri_as_str_get_type_id()) ) {
                symname = (phri_as_str_ref)cmpnt;
            }
            else if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
                symname = phri_as_token_get_string_value((phri_as_token_ref)cmpnt);
            }
            if ( symname ) {
                if ( context ) {
                    phri_as_number_ref  symvalue = phri_as_scope_number_for_symbol(context, symname, false);
                    
                    if ( symvalue ) {
                        phri_as_array_replace_item_at_index(an_expr->components, i, symvalue);
                    } else {
                        return false;
                    }
                } else {
                    return false;
                }
            }
        }
        i++;
    }
    
    //printf("0. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 1. Check for unary operators */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            if ( cmpnt == (phri_as_obj_ref)T_NOT ) {
                if ( i + 1 < i_max ) {
                    n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                    if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                        /* Yes, unary NOT followed by a number! */
                        phri_as_number_apply_op_to_self((phri_as_number_ref)n_cmpnt, kphri_as_number_op_not, NULL);
                        /* Delete the NOT, leaving the number at i, so that the i++ will
                           move on to the component following the NOT'ed value */
                        phri_as_array_delete_item_at_index(an_expr->components, i);
                        /* And make sure the previous component remembered will be the number
                           and not the (now-removed) NOT token */
                        cmpnt = n_cmpnt;
                        /* Decrease the length, too: */
                        i_max--;
                    }
                } else {
                    /* ERROR:  trailing unary NOT */
                    ERRORS(kphri_as_msg_source_expression, 10100, "Trailing unary NOT in expression");
                    return false;
                }
            }
            else if ( (cmpnt == (phri_as_obj_ref)T_PLUS) || (cmpnt == (phri_as_obj_ref)T_MINUS) ) {
                if ( i + 1 < i_max ) {
                    n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                    if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                        /* A number DOES follow this +/-, so it could be unary; we need to
                           check if the preceding component was NULL or an operator token
                           other than +/-/~: */
                        if ( (p_cmpnt == NULL) || phri_as_obj_is_instance(p_cmpnt, phri_as_token_get_type_id()) ) {
                            bool                do_it = true;
                            
                            if ( p_cmpnt ) {
                                unsigned int        t_enum_id = phri_as_token_enum_id((phri_as_token_ref)p_cmpnt);
                                if ( t_enum_id < kphri_as_token_mul || t_enum_id > kphri_as_token_bshr ) do_it = false;
                            }
                            if ( do_it ) {
                                /* Ignore a unary +, apply the unary - */
                                if ( cmpnt == (phri_as_obj_ref)T_MINUS )
                                    phri_as_number_apply_op_to_self((phri_as_number_ref)n_cmpnt, kphri_as_number_op_neg, NULL);
                                /* Delete the +/-, leaving the number at i, so that the i++ will
                                   move on to the component following the NOT'ed value */
                                phri_as_array_delete_item_at_index(an_expr->components, i);
                                /* And make sure the previous component remembered will be the number
                                   and not the (now-removed) NOT token */
                                cmpnt = n_cmpnt;
                                /* Decrease the length, too: */
                                i_max--;
                            } else {
                                /* ERROR:  unexpected token preceding +/- */
                                ERRORS(kphri_as_msg_source_expression, 10101, "Unexpected token preceding %c", (cmpnt == (phri_as_obj_ref)T_PLUS) ? '+' : '-');
                                return false;
                            }
                        }
                    }
                } else {
                    /* ERROR:  trailing unary +/- */
                    ERRORS(kphri_as_msg_source_expression, 10102, "Trailing unary %c", (cmpnt == (phri_as_obj_ref)T_PLUS) ? '+' : '-');
                    printf("trailing unary +/-\n");
                    return false;
                }     
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("1. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 2. Do a pass for mul, div, and mod operators: */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        unsigned int        t_enum_id;
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            switch ( (t_enum_id = phri_as_token_enum_id((phri_as_token_ref)cmpnt)) ) {
                case kphri_as_token_mul:
                case kphri_as_token_div:
                case kphri_as_token_mod: {
                    if ( ! p_cmpnt ) {
                        /* ERROR:  leading mul/div/mod */
                        ERRORS(kphri_as_msg_source_expression, 10103, "Illegal %s leading expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( i + 1 == i_max ) {
                        /* ERROR:  trailing mul/div/mod */
                        ERRORS(kphri_as_msg_source_expression, 10104, "Illegal %s trailing expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( phri_as_obj_is_instance(p_cmpnt, phri_as_number_get_type_id()) ) {
                        n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                                        
                        if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                            /* We have a valid operation! */
                            phri_as_number_apply_op_to_self(
                                    (phri_as_number_ref)p_cmpnt,
                                    phri_as_expr_number_binary_op_map[t_enum_id - kphri_as_token_plus],
                                    (phri_as_number_ref)n_cmpnt);
                            /* Since we applied the operation to p_cmpnt, we need to delete the
                               cmpnt and n_cmpnt indices: */
                            phri_as_array_delete_items_in_range(an_expr->components, phri_as_range_make(i, 2));
                            /* And make sure the previous component remembered will be the same previous
                               component not the (now-removed) NOT token */
                            cmpnt = p_cmpnt;
                            /* Decrease the length by 2, too: */
                            i_max -= 2;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("2. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 3. Do a pass for add, sub operators: */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        unsigned int        t_enum_id;
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            switch ( (t_enum_id = phri_as_token_enum_id((phri_as_token_ref)cmpnt)) ) {
                case kphri_as_token_plus:
                case kphri_as_token_minus: {
                    if ( ! p_cmpnt ) {
                        /* ERROR:  leading add/sub */
                        ERRORS(kphri_as_msg_source_expression, 10103, "Illegal %s leading expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( i + 1 == i_max ) {
                        /* ERROR:  trailing add/sub */
                        ERRORS(kphri_as_msg_source_expression, 10104, "Illegal %s trailing expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( phri_as_obj_is_instance(p_cmpnt, phri_as_number_get_type_id()) ) {
                        n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                                        
                        if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                            /* We have a valid operation! */
                            phri_as_number_apply_op_to_self(
                                    (phri_as_number_ref)p_cmpnt,
                                    phri_as_expr_number_binary_op_map[t_enum_id - kphri_as_token_plus],
                                    (phri_as_number_ref)n_cmpnt);
                            /* Since we applied the operation to p_cmpnt, we need to delete the
                               cmpnt and n_cmpnt indices: */
                            phri_as_array_delete_items_in_range(an_expr->components, phri_as_range_make(i, 2));
                            /* And make sure the previous component remembered will be the same previous
                               component not the (now-removed) NOT token */
                            cmpnt = p_cmpnt;
                            /* Decrease the length by 2, too: */
                            i_max -= 2;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("3. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 4. Do a pass for bshl, bshr operators: */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        unsigned int        t_enum_id;
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            switch ( (t_enum_id = phri_as_token_enum_id((phri_as_token_ref)cmpnt)) ) {
                case kphri_as_token_bshl:
                case kphri_as_token_bshr: {
                    if ( ! p_cmpnt ) {
                        /* ERROR:  leading bshl/bshr */
                        ERRORS(kphri_as_msg_source_expression, 10103, "Illegal %s leading expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( i + 1 == i_max ) {
                        /* ERROR:  trailing bshl/bshr */
                        ERRORS(kphri_as_msg_source_expression, 10104, "Illegal %s trailing expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( phri_as_obj_is_instance(p_cmpnt, phri_as_number_get_type_id()) ) {
                        n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                                        
                        if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                            /* We have a valid operation! */
                            phri_as_number_apply_op_to_self(
                                    (phri_as_number_ref)p_cmpnt,
                                    phri_as_expr_number_binary_op_map[t_enum_id - kphri_as_token_plus],
                                    (phri_as_number_ref)n_cmpnt);
                            /* Since we applied the operation to p_cmpnt, we need to delete the
                               cmpnt and n_cmpnt indices: */
                            phri_as_array_delete_items_in_range(an_expr->components, phri_as_range_make(i, 2));
                            /* And make sure the previous component remembered will be the same previous
                               component not the (now-removed) NOT token */
                            cmpnt = p_cmpnt;
                            /* Decrease the length by 2, too: */
                            i_max -= 2;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("4. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 5. Do a pass for and operator: */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        unsigned int        t_enum_id;
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            switch ( (t_enum_id = phri_as_token_enum_id((phri_as_token_ref)cmpnt)) ) {
                case kphri_as_token_and: {
                    if ( ! p_cmpnt ) {
                        /* ERROR:  leading and */
                        ERRORS(kphri_as_msg_source_expression, 10103, "Illegal %s leading expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( i + 1 == i_max ) {
                        /* ERROR:  trailing and */
                        ERRORS(kphri_as_msg_source_expression, 10104, "Illegal %s trailing expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( phri_as_obj_is_instance(p_cmpnt, phri_as_number_get_type_id()) ) {
                        n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                                        
                        if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                            /* We have a valid operation! */
                            phri_as_number_apply_op_to_self(
                                    (phri_as_number_ref)p_cmpnt,
                                    phri_as_expr_number_binary_op_map[t_enum_id - kphri_as_token_plus],
                                    (phri_as_number_ref)n_cmpnt);
                            /* Since we applied the operation to p_cmpnt, we need to delete the
                               cmpnt and n_cmpnt indices: */
                            phri_as_array_delete_items_in_range(an_expr->components, phri_as_range_make(i, 2));
                            /* And make sure the previous component remembered will be the same previous
                               component not the (now-removed) NOT token */
                            cmpnt = p_cmpnt;
                            /* Decrease the length by 2, too: */
                            i_max -= 2;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("5. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 6. Do a pass for xor operator: */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        unsigned int        t_enum_id;
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            switch ( (t_enum_id = phri_as_token_enum_id((phri_as_token_ref)cmpnt)) ) {
                case kphri_as_token_xor: {
                    if ( ! p_cmpnt ) {
                        /* ERROR:  leading xor */
                        ERRORS(kphri_as_msg_source_expression, 10103, "Illegal %s leading expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( i + 1 == i_max ) {
                        /* ERROR:  trailing xor */
                        ERRORS(kphri_as_msg_source_expression, 10104, "Illegal %s trailing expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( phri_as_obj_is_instance(p_cmpnt, phri_as_number_get_type_id()) ) {
                        n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                                        
                        if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                            /* We have a valid operation! */
                            phri_as_number_apply_op_to_self(
                                    (phri_as_number_ref)p_cmpnt,
                                    phri_as_expr_number_binary_op_map[t_enum_id - kphri_as_token_plus],
                                    (phri_as_number_ref)n_cmpnt);
                            /* Since we applied the operation to p_cmpnt, we need to delete the
                               cmpnt and n_cmpnt indices: */
                            phri_as_array_delete_items_in_range(an_expr->components, phri_as_range_make(i, 2));
                            /* And make sure the previous component remembered will be the same previous
                               component not the (now-removed) NOT token */
                            cmpnt = p_cmpnt;
                            /* Decrease the length by 2, too: */
                            i_max -= 2;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("6. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 7. Do a pass for or operator: */
    i = 0, i_max = phri_as_array_length(an_expr->components);
    p_cmpnt = NULL;
    while ( i < i_max ) {
        phri_as_obj_ref     cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i);
        unsigned int        t_enum_id;
        
        if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
            switch ( (t_enum_id = phri_as_token_enum_id((phri_as_token_ref)cmpnt)) ) {
                case kphri_as_token_or: {
                    if ( ! p_cmpnt ) {
                        /* ERROR:  leading or */
                        ERRORS(kphri_as_msg_source_expression, 10103, "Illegal %s leading expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( i + 1 == i_max ) {
                        /* ERROR:  trailing or */
                        ERRORS(kphri_as_msg_source_expression, 10104, "Illegal %s trailing expression", phri_as_token_get_constant_symbol((phri_as_token_ref)cmpnt));
                        return false;
                    }
                    if ( phri_as_obj_is_instance(p_cmpnt, phri_as_number_get_type_id()) ) {
                        n_cmpnt = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, i + 1);
                                        
                        if ( phri_as_obj_is_instance(n_cmpnt, phri_as_number_get_type_id()) ) {
                            /* We have a valid operation! */
                            phri_as_number_apply_op_to_self(
                                    (phri_as_number_ref)p_cmpnt,
                                    phri_as_expr_number_binary_op_map[t_enum_id - kphri_as_token_plus],
                                    (phri_as_number_ref)n_cmpnt);
                            /* Since we applied the operation to p_cmpnt, we need to delete the
                               cmpnt and n_cmpnt indices: */
                            phri_as_array_delete_items_in_range(an_expr->components, phri_as_range_make(i, 2));
                            /* And make sure the previous component remembered will be the same previous
                               component not the (now-removed) NOT token */
                            cmpnt = p_cmpnt;
                            /* Decrease the length by 2, too: */
                            i_max -= 2;
                        }
                    }
                    break;
                }
                default:
                    break;
            }
        }
        p_cmpnt = cmpnt;
        i++;
    }
    
    //printf("7. "); phri_as_obj_summary(an_expr, stdout); fputc('\n', stdout);
    
    /* 8. Check if we are now fully resolved. */
    if ( phri_as_array_length(an_expr->components) == 1 ) {
        phri_as_obj_ref     item = (phri_as_obj_ref)phri_as_array_item_at_index(an_expr->components, 0);
        
        if ( phri_as_obj_is_instance(item, phri_as_number_get_type_id()) ) {
            item = phri_as_obj_retain(item);
            phri_as_obj_release(an_expr->components);
            an_expr->value = (phri_as_number_ref)item;
            phri_as_obj_set_flag(an_expr, kphri_as_expr_flag_is_resolved);
            if ( out_value ) *out_value = an_expr->value;
            return true;
        }
    }
    
    if ( phri_as_obj_get_flag(an_expr, kphri_as_expr_flag_is_resolved) ) {
        if ( out_value ) *out_value = an_expr->value;
        return true;
    }
    return false;
}

//

void
__phri_as_expr_to_string(
    phri_as_expr_ref    an_expr,
    phri_as_str_ref     in_str_buffer
)
{
    
    if ( phri_as_obj_get_flag(an_expr, kphri_as_expr_flag_is_resolved) ) {
        /* Fully resolved, just add the number! */
        phri_as_mutable_str_append_cstr(in_str_buffer, phri_as_number_to_cstr_const(an_expr->value));
    } else {
        phri_as_array_iter_t    cmpnt_iter;
        phri_as_obj_ref         cmpnt;
        
        phri_as_array_init_iter(an_expr->components, &cmpnt_iter);
        while ( (cmpnt = phri_as_array_iter_next(cmpnt_iter, phri_as_obj_ref)) ) {
            if ( phri_as_obj_is_instance(cmpnt, __phri_as_expr_class_id) ) {
                phri_as_mutable_str_append_chars(in_str_buffer, "(", 1);
                __phri_as_expr_to_string((phri_as_expr_ref)cmpnt, in_str_buffer);
                phri_as_mutable_str_append_chars(in_str_buffer, ")", 1);
            }
            else if ( phri_as_obj_is_instance(cmpnt, phri_as_str_get_type_id()) ) {
                phri_as_mutable_str_append_str(in_str_buffer, (phri_as_str_ref)cmpnt);
            }
            else if ( phri_as_obj_is_instance(cmpnt, phri_as_token_get_type_id()) ) {
                phri_as_token_ref       t = (phri_as_token_ref)cmpnt;
                phri_as_token_kind_t    t_kind = phri_as_token_get_kind(t);
                
                /* For tokens, we have the different types: */
                switch ( t_kind & kphri_as_token_kind_mask ) {
                    case kphri_as_token_kind_identifier:
                        phri_as_mutable_str_append_str(in_str_buffer, phri_as_token_get_string_value(t));
                        break;
                    case kphri_as_token_kind_number:
                        phri_as_mutable_str_append_cstr(in_str_buffer,
                                phri_as_number_to_cstr_const(phri_as_token_get_number_value(t)));
                        break;
                    case kphri_as_token_kind_const:
                        phri_as_mutable_str_append_cstr(in_str_buffer, phri_as_token_get_constant_symbol(t));
                        break;
                }       
            }
        }
    }
}

phri_as_str_ref
phri_as_expr_to_string(
    phri_as_expr_ref    an_expr,
    phri_as_str_ref     in_str_buffer
)
{
    if ( in_str_buffer ) {
        phri_as_mutable_str_delete_all(in_str_buffer);
    } else {
        in_str_buffer = phri_as_str_create_mutable();
    }
    __phri_as_expr_to_string(an_expr, in_str_buffer);
    return in_str_buffer;
}

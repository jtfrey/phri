
#ifndef __PHRI_AS_EXPR_H__
#define __PHRI_AS_EXPR_H__

#include "phri-as-token.h"
#include "phri-as-array.h"
#include "phri-as-str.h"
#include "phri-as-scope.h"

typedef struct phri_as_expr * phri_as_expr_ref;

/**
 * Get the class id used by expression objects
 */
phri_as_class_id_t phri_as_expr_get_type_id(void);


phri_as_expr_ref phri_as_expr_create_from_token_array(phri_as_array_ref tokens, phri_as_range_t scan_range);

bool phri_as_expr_is_resolved(phri_as_expr_ref an_expr);

bool phri_as_expr_evaluate(phri_as_expr_ref an_expr, phri_as_scope_ref context, phri_as_number_ref *out_value);

phri_as_str_ref phri_as_expr_to_string(phri_as_expr_ref an_expr, phri_as_str_ref in_str_buffer);

#endif /* __PHRI_AS_EXPR_H__ */

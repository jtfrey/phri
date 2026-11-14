
#ifndef __PHRI_AS_ARRAY_H__
#define __PHRI_AS_ARRAY_H__

#include "phri-as-class.h"
#include "phri-as-range.h"

typedef struct phri_as_array * phri_as_array_ref;

phri_as_class_id_t phri_as_array_get_type_id(void);


typedef const void* (*phri_as_array_item_retain_fn)(const void *v);
typedef void (*phri_as_array_item_release_fn)(const void *v);
typedef const void* (*phri_as_array_item_copy_fn)(const void *v);
typedef bool (*phri_as_array_item_equal_fn)(const void *v1, const void *v2);
typedef phri_as_hashcode_t (*phri_as_array_item_hashcode_fn)(const void *v);
typedef void (*phri_as_array_item_summary_fn)(const void *v, FILE *stream);

typedef struct {
    phri_as_array_item_retain_fn    retain;
    phri_as_array_item_release_fn   release;
    phri_as_array_item_equal_fn     equal;
    phri_as_array_item_hashcode_fn  hashcode;
    phri_as_array_item_summary_fn   summary;
} phri_as_array_item_fns_t;

extern const phri_as_array_item_fns_t phri_as_obj_array_item_fns;
extern const phri_as_array_item_fns_t phri_as_cstr_array_item_fns;
extern const phri_as_array_item_fns_t phri_as_cstr_dup_array_item_fns;


phri_as_array_ref phri_as_array_create(const phri_as_array_item_fns_t *fns, unsigned int capacity, bool is_fixed_capacity);
phri_as_array_ref phri_as_array_create_with_items(const phri_as_array_item_fns_t *fns, const void* *items, unsigned int n_items, bool is_fixed_capacity);

unsigned int phri_as_array_length(phri_as_array_ref the_array);
const void* phri_as_array_item_at_index(phri_as_array_ref the_array, unsigned int idx);

bool phri_as_array_contains_item(phri_as_array_ref the_array, const void *item);
bool phri_as_array_contains_item_in_range(phri_as_array_ref the_array, const void *item, phri_as_range_t range);
unsigned int phri_as_array_first_index_of_item(phri_as_array_ref the_array, const void *item);
unsigned int phri_as_array_first_index_of_item_in_range(phri_as_array_ref the_array, const void *item, phri_as_range_t range);
unsigned int phri_as_array_last_index_of_item(phri_as_array_ref the_array, const void *item);
unsigned int phri_as_array_last_index_of_item_in_range(phri_as_array_ref the_array, const void *item, phri_as_range_t range);

bool phri_as_array_append_item(phri_as_array_ref the_array, const void *the_item);
unsigned int phri_as_array_append_items(phri_as_array_ref the_array, const void* *items, unsigned int n_items);

bool phri_as_array_delete_item_at_index(phri_as_array_ref the_array, unsigned int idx);
unsigned int phri_as_array_delete_items_in_range(phri_as_array_ref the_array, phri_as_range_t range);
void phri_as_array_delete_all_items(phri_as_array_ref the_array);

const void* phri_as_array_pop_item(phri_as_array_ref the_array);
const void* phri_as_array_pop_item_at_index(phri_as_array_ref the_array, unsigned int idx);

bool phri_as_array_replace_item_at_index(phri_as_array_ref the_array, unsigned int idx, const void *item);

bool phri_as_array_insert_item_at_index(phri_as_array_ref the_array, unsigned int idx, const void *item);
unsigned int phri_as_array_insert_items_at_index(phri_as_array_ref the_array, unsigned int idx, const void* *items, unsigned int n_items);


typedef bool (*phri_as_array_applier_fn)(unsigned int idx, const void *item, const void *context);

void phri_as_array_apply(phri_as_array_ref the_array, phri_as_array_applier_fn applier_fn, const void *context);
void phri_as_array_apply_to_range(phri_as_array_ref the_array, phri_as_range_t range, phri_as_array_applier_fn applier_fn, const void *context);


typedef phri_comparison_result_t (*phri_as_array_compare_fn)(const void *A, const void *B, const void *context);

void phri_as_array_sort(phri_as_array_ref the_array, phri_as_array_compare_fn cmp_fn, const void *context);
void phri_as_array_sort_range(phri_as_array_ref the_array, phri_as_range_t range, phri_as_array_compare_fn cmp_fn, const void *context);


typedef struct {
    unsigned int        length;
    unsigned int        n_scanned;
    const void          *prev_item;
    const void          *cur_item;
    const void*         *items;
} phri_as_array_iter_t;

void phri_as_array_init_iter(phri_as_array_ref the_array, phri_as_array_iter_t *array_iter);
void phri_as_array_init_iter_range(phri_as_array_ref the_array, phri_as_range_t range, phri_as_array_iter_t *array_iter);

#define phri_as_array_iter_next(A_ITER, TYPE)   ((TYPE)( (A_ITER).length ? \
                                                   ( (A_ITER).length--, (A_ITER).n_scanned++, (A_ITER).prev_item = (A_ITER).cur_item, \
                                                   (A_ITER).cur_item = *((A_ITER).items++) ) : \
                                                 ( NULL )))

#define phri_as_array_iter_peek(A_ITER, TYPE)   ((TYPE)( (A_ITER).length ? \
                                                   ( *((A_ITER).items + 1) ) : \
                                                 ( NULL ))

#define phri_as_array_iter_peek_n(S_ITER, N)    ((TYPE)( (A_ITER).length >= (N) ? \
                                                   ( *((A_ITER).items + (N)) ) : \
                                                 ( NULL ))


#endif /* __PHRI_AS_ARRAY_H__ */

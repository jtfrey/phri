
#include "phri-as-class-private.h"
#include "phri-as-array.h"

//

static phri_as_class_id_t __phri_as_array_class_id = -1;

phri_as_class_id_t
phri_as_array_get_type_id(void)
{   return __phri_as_array_class_id;

}

//

enum {
    kphri_as_array_is_fixed_capacity    = 0b1
};

//

typedef struct phri_as_array {
    phri_as_obj_t                   base;
    unsigned int                    capacity;
    unsigned int                    length;
    const phri_as_array_item_fns_t  *item_fns;
    const void*                     *items;
} phri_as_array_t;

//

phri_as_obj_ref
__phri_as_array_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_array_t     *array_obj = (phri_as_array_t*)an_obj;
    
    array_obj->capacity = array_obj->length = 0;
    array_obj->items = (const void**)((void*)an_obj + \
                            phri_as_class_addl_bytes_offset(__phri_as_array_class_id));
    return an_obj;
}

//

void
__phri_as_array_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_array_t     *array_obj = (phri_as_array_t*)an_obj;
    
    if ( array_obj->item_fns && array_obj->item_fns->release ) {
        const void*     *items = array_obj->items;
        
        while ( array_obj->length-- ) array_obj->item_fns->release(*items++);
    }
    if ( ! phri_as_obj_get_flag(an_obj, kphri_as_array_is_fixed_capacity) ) {
        if ( array_obj->items ) free((void*)array_obj->items);
    }
}

//

phri_as_obj_ref
__phri_as_array_copy(
    phri_as_obj_ref     an_obj
)
{
    phri_as_array_t     *array_obj = (phri_as_array_t*)an_obj;
    
    return (phri_as_obj_ref)phri_as_array_create_with_items(
                    array_obj->item_fns,
                    array_obj->items,
                    array_obj->length,
                    phri_as_obj_get_flag(array_obj, kphri_as_array_is_fixed_capacity) ? true : false);
}

//

bool
__phri_as_array_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_array_t     *array_obj = (phri_as_array_t*)an_obj,
                        *other_array_obj = (phri_as_array_t*)other_obj;
    
    if ( array_obj->length == other_array_obj->length ) {
        const void*     *A = array_obj->items;
        const void*     *B = other_array_obj->items;
        unsigned int    l = array_obj->length;
        
        if ( array_obj->item_fns && array_obj->item_fns->equal ) {
            while ( l-- ) if ( ! array_obj->item_fns->equal(*A++, *B++) ) return false;
        } else {
            while ( l-- ) if ( *A++ != *B++ ) return false;
        }
        return true;
    }
    return false;
}

//

phri_as_hashcode_t
__phri_as_array_hashcode(
    phri_as_obj_ref     an_obj
)
{
    phri_as_array_t     *array_obj = (phri_as_array_t*)an_obj;
    phri_as_hashcode_t  hc = FNV_OFFSET_BASIS_64;
    const void*         *items = array_obj->items;
    unsigned int        l = array_obj->length;
    
    if ( array_obj->item_fns && array_obj->item_fns->hashcode ) {
        while ( l-- ) hc ^= array_obj->item_fns->hashcode(*items++), hc *= FNV_PRIME_64;
    } else {
        while ( l-- ) hc ^= (uint64_t)*items++, hc *= FNV_PRIME_64;
    }
    return hc;
}

//

void
__phri_as_array_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_array_t     *array_obj = (phri_as_array_t*)an_obj;
    const void*         *items = array_obj->items;
    unsigned int        i = 0;
    
    if ( array_obj->length ) {
        fputc('\n', stream);
        if ( array_obj->item_fns && array_obj->item_fns->summary ) {
            while ( i < array_obj->length ) {
                fprintf(stream, "  %5u: ", i++);
                array_obj->item_fns->summary(*items++, stream);
                fputc('\n', stream);
            }
        } else {
            while ( i < array_obj->length ) fprintf(stream, "  %5u: %p\n", i++, *items++);
        }
    }
}

//

static unsigned int __phri_as_array_capacities[] = {
            8,
            16,
            32,
            48,
            64,
            96,
            128,
            164,
            192,
            256,
            512,
            1024,
            2048,
            4096,
            8192,
            0 };

bool
__phri_as_array_grow(
    phri_as_array_t     *array_obj,
    unsigned int        delta
)
{
    const void*         *new_items;
    int                 i = 0;
    
    delta += array_obj->capacity;
    
    while ( __phri_as_array_capacities[i] && (delta > __phri_as_array_capacities[i]) ) i++;
    if ( __phri_as_array_capacities[i] ) delta = __phri_as_array_capacities[i];
    
    new_items = (const void**)realloc(array_obj->items, delta * sizeof(const void*));
    if ( new_items ) {
        array_obj->items = new_items;
        array_obj->capacity = delta;
        return true;
    }
    return false;
}

//

static phri_as_class_t __phri_as_class_array = {
        .version = 0,
        .name = "array",
        .base_addl_bytes = sizeof(phri_as_array_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_array_init,
            .finalize = __phri_as_array_finalize,
            .copy = __phri_as_array_copy,
            .equal = __phri_as_array_equal,
            .hashcode = __phri_as_array_hashcode,
            .summary = __phri_as_array_summary
        }
    };

//

const void* __phri_as_obj_array_item_retain(const void *v)
{ return phri_as_obj_retain((phri_as_obj_ref)v); }

void __phri_as_obj_array_item_release(const void *v)
{ phri_as_obj_release((phri_as_obj_ref)v); }

bool __phri_as_obj_array_item_equal(const void *v1, const void *v2)
{ return phri_as_obj_equal((phri_as_obj_ref)v1, (phri_as_obj_ref)v2); }

phri_as_hashcode_t __phri_as_obj_array_item_hashcode(const void *v)
{ return phri_as_obj_hashcode((phri_as_obj_ref)v); }

void __phri_as_obj_array_item_summary(const void *v, FILE *stream)
{ phri_as_obj_summary((phri_as_obj_ref)v, stream); }

const phri_as_array_item_fns_t phri_as_obj_array_item_fns = {
            .retain = __phri_as_obj_array_item_retain,
            .release = __phri_as_obj_array_item_release,
            .equal = __phri_as_obj_array_item_equal,
            .hashcode = __phri_as_obj_array_item_hashcode,
            .summary = __phri_as_obj_array_item_summary
        };

//

const void* __phri_as_cstr_dup_array_item_retain(const void *v)
{ return strdup((const char*)v); }

void __phri_as_cstr_dup_item_release(const void *v)
{ free((void*)v); }

bool __phri_as_cstr_array_item_equal(const void *v1, const void *v2)
{ return (strcmp((const char*)v1, (const char*)v2) == 0) ? true : false; }

phri_as_hashcode_t __phri_as_cstr_array_item_hashcode(const void *v)
{ return phri_as_hash_bytes(v, strlen((const char*)v)); }

void __phri_as_cstr_array_item_summary(const void *v, FILE *stream)
{ fprintf(stream, "\"%s\"", (const char*)v); }

const phri_as_array_item_fns_t phri_as_cstr_array_item_fns = {
            .retain = NULL,
            .release = NULL,
            .equal = __phri_as_cstr_array_item_equal,
            .hashcode = __phri_as_cstr_array_item_hashcode,
            .summary = __phri_as_cstr_array_item_summary
        };
const phri_as_array_item_fns_t phri_as_cstr_dup_array_item_fns = {
            .retain = __phri_as_cstr_dup_array_item_retain,
            .release = __phri_as_cstr_dup_item_release,
            .equal = __phri_as_cstr_array_item_equal,
            .hashcode = __phri_as_cstr_array_item_hashcode,
            .summary = __phri_as_cstr_array_item_summary
        };
//

static phri_as_array_t __phri_as_null_array = {
        .base.class_id = -1,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_array_is_fixed_capacity,
        .base.refcount = 1,
        .capacity = 0,
        .length = 0,
        .item_fns = (phri_as_array_item_fns_t*)&phri_as_obj_array_item_fns,
        .items = NULL };

//

__attribute__((constructor))
void
__phri_as_array_class_init(void)
{
    __phri_as_array_class_id = phri_as_class_register(&__phri_as_class_array);
    __phri_as_null_array.base.class_id = __phri_as_array_class_id;
    fprintf(stderr, "INFO:  Registered array class = %u.\n", __phri_as_array_class_id);
}

//
////
//

phri_as_array_ref
phri_as_array_create(
    const phri_as_array_item_fns_t  *fns,
    unsigned int                    capacity,
    bool                            is_fixed_capacity
)
{
    phri_as_array_t     *new_array = &__phri_as_null_array;
    
    if ( is_fixed_capacity ) {
        if ( capacity ) {
            new_array = (phri_as_array_t*)phri_as_class_alloc(__phri_as_array_class_id, capacity * sizeof(const void*));
            
            if ( new_array ) {
                new_array->item_fns = fns;
                phri_as_obj_set_flag((phri_as_obj_ref)new_array, kphri_as_array_is_fixed_capacity);
                new_array->length = 0;
                new_array->capacity = capacity;
            }
        }
    } else {
        new_array = (phri_as_array_t*)phri_as_class_alloc(__phri_as_array_class_id, 0);
        
        if ( new_array ) {
            new_array->item_fns = fns;
            new_array->items = (const void**)malloc(capacity * sizeof(const void*));
            if ( ! new_array->items ) {
                phri_as_obj_release(new_array);
                new_array = NULL;
            } else {
                new_array->length = 0;
                new_array->capacity = capacity;
            }
        }
    }
    return new_array;
}

//

phri_as_array_ref
phri_as_array_create_with_items(
    const phri_as_array_item_fns_t  *fns,
    const void*                     *items,
    unsigned int                    n_items,
    bool                            is_fixed_capacity
)
{
    phri_as_array_t     *new_array = phri_as_array_create(fns, n_items, is_fixed_capacity);
    
    if ( new_array ) {
        while ( n_items-- ) phri_as_array_append_item(new_array, *items++);
    }
    return new_array;
}

//

unsigned int
phri_as_array_length(
    phri_as_array_ref   the_array
)
{
    return the_array->length;
}

//

const void*
phri_as_array_item_at_index(
    phri_as_array_ref   the_array,
    unsigned int        idx
)
{
    return the_array->items[idx];
}

//

bool
phri_as_array_contains_item(
    phri_as_array_ref   the_array,
    const void          *item
)
{
    if ( the_array->length && (phri_as_array_first_index_of_item_in_range(the_array, item, phri_as_range_make(0, the_array->length)) != PHRI_AS_INVALID_INDEX) ) return true;
    return false;
}

//

bool
phri_as_array_contains_item_in_range(
    phri_as_array_ref   the_array,
    const void          *item,
    phri_as_range_t     range
)
{
    if ( the_array->length && (phri_as_array_first_index_of_item_in_range(the_array, item, range) != PHRI_AS_INVALID_INDEX) ) return true;
    return false;
}

//

unsigned int
phri_as_array_first_index_of_item(
    phri_as_array_ref   the_array,
    const void          *item
)
{
    if ( the_array->length )
        return phri_as_array_first_index_of_item_in_range(the_array, item, phri_as_range_make(0, the_array->length));
    return PHRI_AS_INVALID_INDEX;
}

//

unsigned int
phri_as_array_first_index_of_item_in_range(
    phri_as_array_ref   the_array,
    const void          *item,
    phri_as_range_t     range
)
{
    if ( the_array->length ) {
        const void*         *items = the_array->items;
        unsigned int        i = range.location,
                            iMax = phri_as_range_max(range);
                            
        if ( i < the_array->length ) {
            if ( iMax > the_array->length ) iMax = the_array->length;
            if ( the_array->item_fns && the_array->item_fns->equal ) {
                while ( i < the_array->length ) {
                    if ( the_array->item_fns->equal(item, *items) ) return i;
                    i++, items++;
                }
            } else {
                while ( i < the_array->length ) {
                    if ( item == *items ) return i;
                    i++, items++;
                }
            }
        }
    }
    return PHRI_AS_INVALID_INDEX;
}

//

unsigned int
phri_as_array_last_index_of_item(
    phri_as_array_ref   the_array,
    const void          *item
)
{
    if ( the_array->length )
        return phri_as_array_last_index_of_item_in_range(the_array, item, phri_as_range_make(0, the_array->length));
    return PHRI_AS_INVALID_INDEX;
}

//

unsigned int
phri_as_array_last_index_of_item_in_range(
    phri_as_array_ref   the_array,
    const void          *item,
    phri_as_range_t     range
)
{
    if ( the_array->length ) {
        const void*         *items = the_array->items;
        unsigned int        i = range.location,
                            iMax = phri_as_range_max(range);
                            
        if ( i < the_array->length ) {
            if ( iMax > the_array->length ) iMax = the_array->length;
            items += iMax;
            if ( the_array->item_fns && the_array->item_fns->equal ) {
                while ( iMax-- > i ) {
                    if ( the_array->item_fns->equal(item, *--items) ) return iMax;
                }
            } else {
                while ( iMax-- > i ) if ( item == *--items ) return i;
            }
        }
    }
    return PHRI_AS_INVALID_INDEX;
}

//

bool
phri_as_array_append_item(
    phri_as_array_ref       the_array,
    const void              *the_item
)
{
    return (phri_as_array_append_items(the_array, &the_item, 1) == 1) ? true : false;
}

//

unsigned int
phri_as_array_append_items(
    phri_as_array_ref       the_array,
    const void*             *items,
    unsigned int            n_items
)
{
    unsigned int            new_length;
    
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return 0;
    
    new_length = the_array->length + n_items;
        
    if ( new_length > the_array->capacity ) {
        if ( phri_as_obj_get_flag(the_array, kphri_as_array_is_fixed_capacity) ) {
            n_items = the_array->capacity - the_array->length;
        } else if ( ! __phri_as_array_grow(the_array, n_items) ) {
            return 0;
        }
    }
    if ( the_array->item_fns && the_array->item_fns->retain ) {
        const void*     *slots = the_array->items + the_array->length;
        unsigned int    n = n_items;
        
        while ( n-- ) *slots++ = the_array->item_fns->retain(*items++);
    } else {
        memcpy(the_array->items + the_array->length, items, n_items * sizeof(const void*));
    }
    the_array->length += n_items;
    return n_items;
}

//

bool
phri_as_array_delete_item_at_index(
    phri_as_array_ref   the_array,
    unsigned int        idx
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return 0;
    if ( idx < the_array->length ) {
        unsigned int    n_copy = the_array->length - idx - 1;
        
        if ( the_array->item_fns && the_array->item_fns->release ) the_array->item_fns->release(the_array->items[idx]);
        if ( n_copy ) memmove(the_array->items + idx, the_array->items + idx + 1, n_copy * sizeof(const void*));
        the_array->length--;
        return true;
    }
    return false;
}

//

unsigned int
phri_as_array_delete_items_in_range(
    phri_as_array_ref   the_array,
    phri_as_range_t     range
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return 0;
    if ( range.location < the_array->length ) {
        unsigned int    i = range.location, iMax = phri_as_range_max(range);
        unsigned int    n_copy, n_del;
        
        if ( iMax > the_array->length ) iMax = the_array->length;
        n_del = iMax - i;
        n_copy = the_array->length - iMax;
        if ( the_array->item_fns && the_array->item_fns->release ) {
            while ( i < iMax ) the_array->item_fns->release(the_array->items[i++]);
        }
        if ( n_copy ) {
            memmove(the_array->items + range.location, the_array->items + iMax, n_copy * sizeof(const void*));
        }
        the_array->length -= n_del;
        return n_del;
    }
    return 0;
}

//

void
phri_as_array_delete_all_items(
    phri_as_array_ref   the_array
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return;
    if ( the_array->item_fns && the_array->item_fns->release ) {        
        unsigned int    l = the_array->length;
        const void*     *a = the_array->items;
        
        while ( l-- ) the_array->item_fns->release(*a++);
    }
    the_array->length = 0;
}

//

const void*
phri_as_array_pop_item(
    phri_as_array_ref   the_array
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return NULL;
    return the_array->length ? the_array->items[--the_array->length] : NULL;
}

//

const void*
phri_as_array_pop_item_at_index(
    phri_as_array_ref   the_array,
    unsigned int        idx
)
{
    const void*         item = NULL;
    
    if ( ! phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) && (idx < the_array->length) ) {
        unsigned int    n_copy = the_array->length - idx - 1;
        
        item = the_array->items[idx];
        if ( n_copy ) {
            memmove(the_array->items + idx, the_array->items + idx + 1, n_copy * sizeof(const void*));
        }
        the_array->length--;
    }
    return item;
}

//

bool
phri_as_array_replace_item_at_index(
    phri_as_array_ref   the_array,
    unsigned int        idx,
    const void          *item
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return 0;
    if ( idx < the_array->length ) {
        /* Retain first, in case it's something that will be deallocated when the item
           in the slot if released: */
        item = (the_array->item_fns->retain) ? the_array->item_fns->retain(item) : item;
        if ( the_array->item_fns && the_array->item_fns->release ) the_array->item_fns->release(the_array->items[idx]);
        the_array->items[idx] = item;
        return true;
    }
    return false;
}

//

bool
phri_as_array_insert_item_at_index(
    phri_as_array_ref   the_array,
    unsigned int        idx,
    const void          *item
)
{
    return (phri_as_array_insert_items_at_index(the_array, idx, &item, 1) == 1) ? true : false;
}

//

unsigned int
phri_as_array_insert_items_at_index(
    phri_as_array_ref   the_array,
    unsigned int        idx,
    const void*         *items,
    unsigned int        n_items
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) ) return 0;
    if ( idx <= the_array->length ) {
        unsigned int    new_length = the_array->length + n_items;
        
        if ( new_length > the_array->capacity ) {
            if ( phri_as_obj_get_flag(the_array, kphri_as_array_is_fixed_capacity) ) {
                n_items = the_array->capacity - the_array->length;
                new_length = the_array->capacity;
            } else if ( ! __phri_as_array_grow(the_array, n_items) ) {
                return 0;
            }
        }
        if ( idx < the_array->length ) {
            memmove(the_array->items + idx + n_items, the_array->items + idx, n_items * sizeof(const void*));
        }
        if ( the_array->item_fns && the_array->item_fns->retain ) {
            unsigned int    n_set = n_items;
            while ( n_set-- ) the_array->items[idx++] = the_array->item_fns->retain(*items++);  
        } else {
            unsigned int    n_set = n_items;
            while ( n_set-- ) the_array->items[idx++] = *items++;  
        }
        the_array->length = new_length;
        return n_items;
    }
    return 0;
}

//

void
phri_as_array_apply(
    phri_as_array_ref           the_array,
    phri_as_array_applier_fn    applier_fn,
    const void                  *context
)
{
    if ( the_array->length ) phri_as_array_apply_to_range(the_array, phri_as_range_make(0, the_array->length), applier_fn, context);
}

//

void
phri_as_array_apply_to_range(
    phri_as_array_ref           the_array,
    phri_as_range_t             range,
    phri_as_array_applier_fn    applier_fn,
    const void                  *context
)
{
    if ( range.location < the_array->length ) {
        unsigned int            i = range.location, iMax = phri_as_range_max(range);
        const void*             *items = the_array->items + i;
        
        if ( iMax > the_array->length ) iMax = the_array->length;
        while ( i < iMax ) if ( ! applier_fn(i++, *items++, context) ) break;
    }
}

//



typedef phri_comparison_result_t (*phri_as_array_compare_fn)(const void *A, const void *B, const void *context);

void
phri_as_array_sort(
    phri_as_array_ref           the_array,
    phri_as_array_compare_fn    cmp_fn,
    const void                  *context
)
{
    if ( the_array->length ) phri_as_array_sort_range(the_array, phri_as_range_make(0, the_array->length), cmp_fn, context);
}

//

void
phri_as_array_sort_range(
    phri_as_array_ref           the_array,
    phri_as_range_t             range,
    phri_as_array_compare_fn    cmp_fn,
    const void                  *context
)
{
    if ( phri_as_obj_get_flag(the_array, kphi_as_obj_flag_is_constant) && the_array->length ) {
    
    }
}

//

void
phri_as_array_init_iter(
    phri_as_array_ref       the_array,
    phri_as_array_iter_t    *array_iter
)
{
    array_iter->items = the_array->items;
    array_iter->prev_item = array_iter->cur_item = NULL;
    array_iter->length = the_array->length;
    array_iter->n_scanned = 0;
}

//

void
phri_as_array_init_iter_range(
    phri_as_array_ref       the_array,
    phri_as_range_t         range,
    phri_as_array_iter_t    *array_iter
)
{
    unsigned int            i = range.location,
                            iMax = phri_as_range_max(range);
    
    if ( i >= the_array->length ) i = the_array->length;
    if ( iMax > the_array->length ) iMax = the_array->length;
    
    array_iter->items = the_array->items + i;
    array_iter->prev_item = array_iter->cur_item = NULL;
    array_iter->length = iMax - i;
    array_iter->n_scanned = 0;
}

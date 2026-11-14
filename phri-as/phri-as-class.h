
#ifndef __PHRI_AS_CLASS_H__
#define __PHRI_AS_CLASS_H__

#include "phri.h"

//

typedef enum {
    kphri_integer_base_binary       = 2,
    kphri_integer_base_octal        = 8,
    kphri_integer_base_decimal      = 10,
    kphri_integer_base_hexadecimal  = 16
} phri_integer_base_t;

//

typedef enum {
    kphri_ordered_descending = -1,
    kphri_ordered_same = 0,
    kphri_ordered_ascending = +1
} phri_comparison_result_t;

//

// 64-bit FNV-1a constants
#define FNV_OFFSET_BASIS_64 14695981039346656037ULL
#define FNV_PRIME_64        1099511628211ULL

typedef uint64_t phri_as_hashcode_t;

phri_as_hashcode_t phri_as_hash_bytes(const void *p, size_t p_len);
phri_as_hashcode_t phri_as_hash_bytes_cont(phri_as_hashcode_t hc, const void *p, size_t p_len);
phri_as_hashcode_t phri_as_hash_byte(uint8_t byte, size_t count);
phri_as_hashcode_t phri_as_hash_word(uint16_t word, size_t count);

#define PHRI_AS_INVALID_INDEX ((unsigned int)-1)

typedef uint8_t phri_as_class_id_t;

enum {
    phri_as_invalid_class_id = 16
};

typedef struct phri_as_obj * phri_as_obj_ref;


typedef phri_as_obj_ref (*phri_as_obj_init_fn)(phri_as_obj_ref an_obj);
typedef void (*phri_as_obj_finalize_fn)(phri_as_obj_ref an_obj);
typedef phri_as_obj_ref (*phri_as_obj_copy_fn)(phri_as_obj_ref an_obj);
typedef bool (*phri_as_obj_equal_fn)(phri_as_obj_ref an_obj, phri_as_obj_ref other_obj);
typedef phri_as_hashcode_t (*phri_as_obj_hashcode_fn)(phri_as_obj_ref an_obj);
typedef void (*phri_as_obj_summary_fn)(phri_as_obj_ref an_obj, FILE *stream);


typedef struct {
    struct {
        uint32_t                    class_id :  8;
        uint32_t                    version  : 16;
        uint32_t                             :  0;
    };
    const char                      *name;
    size_t                          base_addl_bytes;
    struct {
        phri_as_obj_init_fn         init;
        phri_as_obj_finalize_fn     finalize;
        phri_as_obj_copy_fn         copy;
        phri_as_obj_equal_fn        equal;
        phri_as_obj_hashcode_fn     hashcode;
        phri_as_obj_summary_fn      summary;
    } callbacks;
} phri_as_class_t;

phri_as_class_id_t phri_as_class_register(phri_as_class_t *the_class);

phri_as_obj_ref phri_as_class_alloc(phri_as_class_id_t the_class, size_t addl_bytes);

size_t phri_as_class_addl_bytes_offset(phri_as_class_id_t the_class);

extern phri_as_class_id_t __phri_as_obj_class_id(phri_as_obj_ref an_obj); 
#define phri_as_obj_class_id(O) (__phri_as_obj_class_id((phri_as_obj_ref)(O)))

extern bool __phri_as_obj_is_instance(phri_as_obj_ref an_obj, phri_as_class_id_t class_id);
#define phri_as_obj_is_instance(O, C) (__phri_as_obj_is_instance((phri_as_obj_ref)(O), \
                                                            (phri_as_class_id_t)(C)))
                                                            
extern unsigned int __phri_as_obj_refcount(phri_as_obj_ref an_obj);
#define phri_as_obj_refcount(O) (__phri_as_obj_refcount((phri_as_obj_ref)(O)))
                                                            
extern phri_as_obj_ref __phri_as_obj_retain(phri_as_obj_ref an_obj);
#define phri_as_obj_retain(O) (__phri_as_obj_retain((phri_as_obj_ref)(O)))

extern void __phri_as_obj_release(phri_as_obj_ref an_obj);
#define phri_as_obj_release(O) (__phri_as_obj_release((phri_as_obj_ref)(O)))

extern phri_as_obj_ref __phri_as_obj_copy(phri_as_obj_ref an_obj);
#define phri_as_obj_copy(O) (__phri_as_obj_copy((phri_as_obj_ref)(O)))

extern bool __phri_as_obj_equal(phri_as_obj_ref an_obj, phri_as_obj_ref other_obj);
#define phri_as_obj_equal(O1, O2) (__phri_as_obj_equal((phri_as_obj_ref)(O1), \
                                                            (phri_as_obj_ref)(O2)))
                                                            
extern phri_as_hashcode_t __phri_as_obj_hashcode(phri_as_obj_ref an_obj);
#define phri_as_obj_hashcode(O) (__phri_as_obj_hashcode((phri_as_obj_ref)(O)))

extern void __phri_as_obj_summary(phri_as_obj_ref an_obj, FILE *stream);
#define phri_as_obj_summary(O, F) (__phri_as_obj_summary((phri_as_obj_ref)(O), (F)))


#endif /* __PHRI_AS_CLASS_H__ */

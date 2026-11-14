
#ifndef __PHRI_AS_HASHTABLE_H__
#define __PHRI_AS_HASHTABLE_H__

#include "phri-as-class.h"

typedef struct phri_as_hashtable * phri_as_hashtable_ref;

phri_as_class_id_t phri_as_hashtable_get_type_id(void);


typedef const void* (*phri_as_hashtable_key_retain_fn)(const void *key);
typedef void (*phri_as_hashtable_key_release_fn)(const void *key);
typedef phri_as_hashcode_t (*phri_as_hashtable_key_hashcode_fn)(const void *key);
typedef bool (*phri_as_hashtable_key_equal_fn)(const void *key1, const void *key2);
typedef void (*phri_as_hashtable_key_summary_fn)(const void *key, FILE *stream);

typedef struct {
    phri_as_hashtable_key_retain_fn     retain;
    phri_as_hashtable_key_release_fn    release;
    phri_as_hashtable_key_equal_fn      equal;
    phri_as_hashtable_key_hashcode_fn   hashcode;
    phri_as_hashtable_key_summary_fn    summary;
} phri_as_hashtable_key_fns_t;

extern const phri_as_hashtable_key_fns_t phri_as_obj_hashtable_key_fns;
extern const phri_as_hashtable_key_fns_t phri_as_str_nocase_hashtable_key_fns;
extern const phri_as_hashtable_key_fns_t phri_as_cstr_hashtable_key_fns;
extern const phri_as_hashtable_key_fns_t phri_as_cstr_nocopy_hashtable_key_fns;


typedef const void* (*phri_as_hashtable_value_retain_fn)(const void *value);
typedef void (*phri_as_hashtable_value_release_fn)(const void *value);
typedef bool (*phri_as_hashtable_value_equal_fn)(const void *value1, const void *value2);
typedef void (*phri_as_hashtable_value_summary_fn)(const void *value, FILE *stream);

typedef struct {
    phri_as_hashtable_value_retain_fn   retain;
    phri_as_hashtable_value_release_fn  release;
    phri_as_hashtable_value_equal_fn    equal;
    phri_as_hashtable_value_summary_fn  summary;
} phri_as_hashtable_value_fns_t;

extern const phri_as_hashtable_value_fns_t phri_as_obj_hashtable_value_fns;
extern const phri_as_hashtable_value_fns_t phri_as_cstr_hashtable_value_fns;
extern const phri_as_hashtable_value_fns_t phri_as_cstr_nocopy_hashtable_value_fns;
extern const phri_as_hashtable_value_fns_t phri_as_int64_hashtable_value_fns;


phri_as_hashtable_ref phri_as_hashtable_create(const phri_as_hashtable_key_fns_t *key_fns, const phri_as_hashtable_value_fns_t *value_fns, unsigned int capacity);


unsigned int phri_as_hashtable_length(phri_as_hashtable_ref hashtable);
bool phri_as_hashtable_has_key(phri_as_hashtable_ref hashtable, const void *key);
const void* phri_as_hashtable_value_for_key(phri_as_hashtable_ref hashtable, const void *key);
void phri_as_hashtable_delete_value_for_key(phri_as_hashtable_ref hashtable, const void *key);
bool phri_as_hashtable_set_value_for_key(phri_as_hashtable_ref hashtable, const void *key, const void *value);


typedef bool (*phri_as_hashtable_applier_fn)(const void *key, const void *value, const void *context);

void phri_as_hashtable_apply(phri_as_hashtable_ref hashtable, phri_as_hashtable_applier_fn applier_fn, const void *context);


typedef struct {
    unsigned int        length;
    unsigned int        n_scanned;
    const void          *bucket;
    unsigned int        n_recs;
    const void          *rec;
} phri_as_hashtable_iter_t;

void phri_as_hashtable_init_iter(phri_as_hashtable_ref hashtable, phri_as_hashtable_iter_t *hash_iter);

const void* phri_as_hashtable_iter_next_key(phri_as_hashtable_iter_t *hash_iter);
bool phri_as_hashtable_iter_next_key_and_value(phri_as_hashtable_iter_t *hash_iter, const void* *key, const void* *value);

#endif /* __PHRI_AS_HASHTABLE_H__ */

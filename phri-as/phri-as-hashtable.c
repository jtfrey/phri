

#include "phri-as-class-private.h"
#include "phri-as-hashtable.h"
#include "phri-as-str.h"

//

static phri_as_class_id_t __phri_as_hashtable_class_id = -1;

phri_as_class_id_t
phri_as_hashtable_get_type_id(void)
{   return __phri_as_hashtable_class_id;

}

//

typedef struct phri_as_hashrec {
    const void                  *key;       /*  8 bytes */
    const void                  *value;     /*  8 bytes */
    struct phri_as_hashrec      *link;      /*  8 bytes */
} phri_as_hashrec_t;                        /* 24 bytes */

//

typedef struct phri_as_hashbucket {
    struct phri_as_hashbucket   *link;      /*  8 bytes */
    unsigned int                n_slots;    /*  4 bytes */
    unsigned int                n_recs;     /*  4 bytes */
    /*
        phri_as_hashrec_t*      slots[]     // n_slots * 8
        phri_as_hashrec_t       recs[]      // n_recs * 24
    */
} phri_as_hashbucket_t;

static inline
phri_as_hashrec_t**
__phri_as_hashbucket_slots(
    phri_as_hashbucket_t        *bucket
)
{
    return (phri_as_hashrec_t**)((void*)bucket + sizeof(phri_as_hashbucket_t*) + 2 * sizeof(unsigned int));
}

static inline
phri_as_hashrec_t*
__phri_as_hashbucket_slot_at_idx(
    phri_as_hashbucket_t        *bucket,
    unsigned int                idx
)
{
    phri_as_hashrec_t**         recs = __phri_as_hashbucket_slots(bucket);
    
    return recs[idx];
}

static inline
void
__phri_as_hashbucket_set_slot_at_idx(
    phri_as_hashbucket_t        *bucket,
    unsigned int                idx,
    phri_as_hashrec_t*          slot_value
)
{
    phri_as_hashrec_t**         recs = __phri_as_hashbucket_slots(bucket);
    
    recs[idx] = slot_value;
}

static inline
phri_as_hashrec_t*
__phri_as_hashbucket_recs(
    phri_as_hashbucket_t        *bucket
)
{
    return (phri_as_hashrec_t*)((void*)__phri_as_hashbucket_slots(bucket) + sizeof(phri_as_hashrec_t*) * bucket->n_slots);
}

static inline
phri_as_hashbucket_t*
__phri_as_hashbucket_at_index(
    phri_as_hashbucket_t        *bucket,
    unsigned int                *idx
)
{
    unsigned int                i = *idx;
    
    while ( bucket ) {
        if ( i < bucket->n_slots ) break;
        i -= bucket->n_slots;
        bucket = bucket->link;
    }
    *idx = i;
    return bucket;
}

//

typedef struct phri_as_hashtable {
    phri_as_obj_t                       base;
    const phri_as_hashtable_key_fns_t   *key_fns;
    const phri_as_hashtable_value_fns_t *value_fns;
    unsigned int                        length;
    unsigned int                        n_slots;
    unsigned int                        n_recs;
    unsigned int                        n_collisions;
    phri_as_hashbucket_t                *buckets;
    phri_as_hashrec_t                   *avail;
} phri_as_hashtable_t;

//

phri_as_obj_ref
__phri_as_hashtable_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_hashtable_t *hashtable_obj = (phri_as_hashtable_t*)an_obj;
    
    hashtable_obj->length = hashtable_obj->n_slots = hashtable_obj->n_recs = hashtable_obj->n_collisions = 0;
    hashtable_obj->buckets = NULL, hashtable_obj->avail = NULL;
    
    return an_obj;
}

//

void
__phri_as_hashtable_purge(
    phri_as_hashtable_t     *hashtable,
    bool                    dealloc_buckets
)
{
    phri_as_hashbucket_t    *buckets = hashtable->buckets;
    
    while ( buckets ) {
        phri_as_hashbucket_t    *next = buckets->link;
        phri_as_hashrec_t*      *slots = __phri_as_hashbucket_slots(buckets);
        unsigned int            n_slots = buckets->n_slots;
        
        if ( hashtable->key_fns && hashtable->key_fns->release ) {
            if ( hashtable->value_fns && hashtable->value_fns->release ) {
                while ( n_slots-- ) {
                    if ( *slots ) {
                        hashtable->key_fns->release((*slots)->key);
                        hashtable->value_fns->release((*slots)->value);
                        if ( ! dealloc_buckets ) {
                            (*slots)->link = hashtable->avail;
                            hashtable->avail = (*slots);
                        }
                        *slots = NULL;
                    }
                    slots++;
                }
            } else {
                while ( n_slots-- ) {
                    if ( *slots ) {
                        hashtable->key_fns->release((*slots)->key);
                        if ( ! dealloc_buckets ) {
                            (*slots)->link = hashtable->avail;
                            hashtable->avail = (*slots);
                        }
                        *slots = NULL;
                    }
                    slots++;
                }
            }
        }
        else if ( hashtable->value_fns && hashtable->value_fns->release ) {
            while ( n_slots-- ) {
                if ( *slots ) {
                    hashtable->value_fns->release((*slots)->value);
                    if ( ! dealloc_buckets ) {
                        (*slots)->link = hashtable->avail;
                        hashtable->avail = (*slots);
                    }
                    *slots = NULL;
                }
                slots++;
                }
        }
        if ( dealloc_buckets ) free((void*)buckets);
        buckets = next;
    }
}

void
__phri_as_hashtable_finalize(
    phri_as_obj_ref         an_obj
)
{
    phri_as_hashtable_t     *hashtable_obj = (phri_as_hashtable_t*)an_obj;
    
    __phri_as_hashtable_purge(hashtable_obj, true);
}

//

phri_as_obj_ref
__phri_as_hashtable_copy(
    phri_as_obj_ref         an_obj
)
{
    phri_as_hashtable_t     *hashtable_obj = (phri_as_hashtable_t*)an_obj;
    phri_as_hashtable_t     *new_hashtable = phri_as_hashtable_create(
                                                    hashtable_obj->key_fns,
                                                    hashtable_obj->value_fns,
                                                    hashtable_obj->length);
    
    return (phri_as_obj_ref)new_hashtable;
}

//

bool
__phri_as_hashtable_equal(
    phri_as_obj_ref         an_obj,
    phri_as_obj_ref         other_obj
)
{
    phri_as_hashtable_t     *hashtable_obj = (phri_as_hashtable_t*)an_obj,
                            *other_hashtable_obj = (phri_as_hashtable_t*)other_obj;

    return false;
}

//

phri_as_hashcode_t
__phri_as_hashtable_hashcode(
    phri_as_obj_ref         an_obj
)
{
    phri_as_hashtable_t     *hashtable_obj = (phri_as_hashtable_t*)an_obj;
    
    return 0ULL;
}

//

#define PHRI_AS_HASHTABLE_K_SUMMARY     1 << 0
#define PHRI_AS_HASHTABLE_V_SUMMARY     1 << 1
#define PHRI_AS_HASHTABLE_KV_SUMMARY    PHRI_AS_HASHTABLE_K_SUMMARY | PHRI_AS_HASHTABLE_V_SUMMARY

void
__phri_as_hashtable_summary(
    phri_as_obj_ref         an_obj,
    FILE                    *stream
)
{
    phri_as_hashtable_t     *hashtable_obj = (phri_as_hashtable_t*)an_obj;
    phri_as_hashbucket_t    *buckets = hashtable_obj->buckets;
    unsigned int            bucket_idx = 0, summary = 0;
    
    fprintf(stream, " [l=%u|s=%u|r=%u|c=%u]\n",
        hashtable_obj->length, hashtable_obj->n_slots, hashtable_obj->n_recs, hashtable_obj->n_collisions);
    
    if ( hashtable_obj->key_fns && hashtable_obj->key_fns->summary ) {
        summary = (hashtable_obj->value_fns && hashtable_obj->value_fns->summary) ?
                        PHRI_AS_HASHTABLE_KV_SUMMARY : PHRI_AS_HASHTABLE_K_SUMMARY;
    }
    else if ( hashtable_obj->value_fns && hashtable_obj->value_fns->summary ) {
        summary = PHRI_AS_HASHTABLE_V_SUMMARY;
    }
    while ( buckets ) {
        phri_as_hashrec_t*  *slots = __phri_as_hashbucket_slots(buckets);
        unsigned int        slot_idx = 0;
        
        while ( slot_idx < buckets->n_slots ) {
            if ( *slots ) {
                phri_as_hashrec_t*  rec = *slots;
                unsigned int        rec_idx = 0;
                
                while ( rec ) {
                    fprintf(stream, "    (%u,%u,%u) ", bucket_idx, slot_idx, rec_idx);
                    if (summary & PHRI_AS_HASHTABLE_K_SUMMARY)
                        hashtable_obj->key_fns->summary(rec->key, stream);
                    else
                        fprintf(stream, "%p", rec->key);
                    fprintf(stream, " : ");
                    if (summary & PHRI_AS_HASHTABLE_V_SUMMARY)
                        hashtable_obj->value_fns->summary(rec->value, stream);
                    else
                        fprintf(stream, "%p", rec->value);
                    fputc('\n', stream);
                    rec = rec->link, rec_idx++;
                }
            }
            slots++, slot_idx++;
        }
        buckets = buckets->link, bucket_idx++;
    }
}

//

typedef struct {
    size_t              bytesize;
    unsigned int        n_recs;
    unsigned int        n_slots;
} phri_as_hashbucket_sizing_t;

const phri_as_hashbucket_sizing_t __phri_as_hashbucket_sizes[] = {
            { .bytesize = 128, .n_recs = 4, .n_slots = 2 },
            { .bytesize = 256, .n_recs = 8, .n_slots = 6 },
            { .bytesize = 512, .n_recs = 17, .n_slots = 10 },
            { .bytesize = 768, .n_recs = 26, .n_slots = 16 },
            { .bytesize = 1024, .n_recs = 36, .n_slots = 18 },
            { .bytesize = 2048, .n_recs = 72, .n_slots = 38 },
            { .bytesize = 4096, .n_recs = 145, .n_slots = 74 },
            { .bytesize = 8192, .n_recs = 292, .n_slots = 146 },
            { .bytesize = 16384, .n_recs = 584, .n_slots = 294 },
            { .bytesize = 20480, .n_recs = 730, .n_slots = 368 },
            { .bytesize = 49152, .n_recs = 1754, .n_slots = 880 },
            { .bytesize = 65536, .n_recs = 2340, .n_slots = 1170 },
            { .bytesize = 0, .n_recs = 0, .n_slots = 0 } };

//

void
__phri_as_hashtable_resize(
    phri_as_hashtable_t     *hash_table,
    unsigned int            n_recs
)
{
    const phri_as_hashbucket_sizing_t   *sizing = __phri_as_hashbucket_sizes;
    phri_as_hashbucket_t                *last_bucket = hash_table->buckets, *bucket;

next_bucket:
    while ( sizing->n_recs < n_recs ) {
        sizing++;
        if ( sizing->n_recs == 0 ) {
            sizing--;
            break;
        }
    }
    bucket = (phri_as_hashbucket_t*)calloc(1, sizing->bytesize);
    if ( bucket ) {
        phri_as_hashrec_t*      new_recs;
        unsigned int            n_new_recs = sizing->n_recs;
        
        bucket->link = hash_table->buckets, hash_table->buckets = bucket;
        bucket->n_slots = sizing->n_slots, hash_table->n_slots += sizing->n_slots;
        bucket->n_recs = n_new_recs, hash_table->n_recs += n_new_recs;
        
        /* Link all the new records into the available list: */
        new_recs = __phri_as_hashbucket_recs(bucket);
        while ( n_new_recs-- ) {
            new_recs->link = hash_table->avail;
            hash_table->avail = new_recs;
            new_recs++;
        }
        
        if ( sizing->n_recs < n_recs ) {
            n_recs -= sizing->n_recs;
            goto next_bucket;
        }
    }
    
    /* Clear the slots in the existing buckets: */
    bucket = last_bucket;
    while ( bucket ) {
        memset(__phri_as_hashbucket_slots(bucket), 0, sizeof(phri_as_hashrec_t*) * bucket->n_slots);
        bucket = bucket->link;
    }
    
    /* Walk through all records in existing buckets, remapping into the new table */
    bucket = last_bucket;
    hash_table->n_collisions = 0;
    while ( bucket ) {
        phri_as_hashrec_t*      recs = __phri_as_hashbucket_recs(bucket);
        unsigned int            n_recs = bucket->n_recs;
        
        while ( n_recs-- ) {
            if ( recs->key ) {
                phri_as_hashcode_t      hc = (hash_table->key_fns && hash_table->key_fns->hashcode) ? \
                                                hash_table->key_fns->hashcode(recs->key) :
                                                (phri_as_hashcode_t)recs->key;
                unsigned int            idx = hc % hash_table->n_slots;
                phri_as_hashrec_t**     slots;
                
                slots = __phri_as_hashbucket_slots(
                                __phri_as_hashbucket_at_index(hash_table->buckets, &idx));
                if ( (recs->link = slots[idx]) ) hash_table->n_collisions++;
                slots[idx] = recs;
            }
            recs++;
        }
        bucket = bucket->link;
    }
    
}

//

static phri_as_class_t __phri_as_class_hashtable = {
        .version = 0,
        .name = "hashtable",
        .base_addl_bytes = sizeof(phri_as_hashtable_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_hashtable_init,
            .finalize = __phri_as_hashtable_finalize,
            .copy = __phri_as_hashtable_copy,
            .equal = __phri_as_hashtable_equal,
            .hashcode = __phri_as_hashtable_hashcode,
            .summary = __phri_as_hashtable_summary
        }
    };

//

const void* __phri_as_obj_hashtable_item_retain(const void *v)
{ return phri_as_obj_retain((phri_as_obj_ref)v); }

void __phri_as_obj_hashtable_item_release(const void *v)
{ phri_as_obj_release((phri_as_obj_ref)v); }

bool __phri_as_obj_hashtable_item_equal(const void *v1, const void *v2)
{ return phri_as_obj_equal((phri_as_obj_ref)v1, (phri_as_obj_ref)v2); }

phri_as_hashcode_t __phri_as_obj_hashtable_item_hashcode(const void *v)
{ return phri_as_obj_hashcode((phri_as_obj_ref)v); }

void __phri_as_obj_hashtable_item_summary(const void *v, FILE *stream)
{ phri_as_obj_summary((phri_as_obj_ref)v, stream); }

const phri_as_hashtable_key_fns_t phri_as_obj_hashtable_key_fns = {
            .retain = __phri_as_obj_hashtable_item_retain,
            .release = __phri_as_obj_hashtable_item_release,
            .equal = __phri_as_obj_hashtable_item_equal,
            .hashcode = __phri_as_obj_hashtable_item_hashcode,
            .summary = __phri_as_obj_hashtable_item_summary
        };

const phri_as_hashtable_value_fns_t phri_as_obj_hashtable_value_fns = {
            .retain = __phri_as_obj_hashtable_item_retain,
            .release = __phri_as_obj_hashtable_item_release,
            .equal = __phri_as_obj_hashtable_item_equal,
            .summary = __phri_as_obj_hashtable_item_summary
        };

//

const void* __phri_as_str_nocase_hashtable_item_retain(const void *v)
{
    return phri_as_str_create_with_xform((phri_as_str_ref)v, toupper);
}

bool __phri_as_str_nocase_hashtable_item_equal(const void *v1, const void *v2)
{
    phri_as_str_ref     s1 = (phri_as_str_ref)v1;
    phri_as_str_ref     s2 = (phri_as_str_ref)v2;

    return (phri_as_str_compare(s1, true, s2) == kphri_ordered_same) ? true : false;
}

phri_as_hashcode_t __phri_as_str_nocase_hashtable_item_hashcode(const void *v)
{
    return phri_as_str_hash_with_xform((phri_as_str_ref)v, toupper);
}

const phri_as_hashtable_key_fns_t phri_as_str_nocase_hashtable_key_fns = {
            .retain = __phri_as_str_nocase_hashtable_item_retain,
            .release = __phri_as_obj_hashtable_item_release,
            .equal = __phri_as_str_nocase_hashtable_item_equal,
            .hashcode = __phri_as_str_nocase_hashtable_item_hashcode,
            .summary = __phri_as_obj_hashtable_item_summary
        };

//

static const char *__phri_as_hashtable_empty_cstr = "";

const void* __phri_as_cstr_hashtable_item_retain(const void *v)
{ return v ? (const void*)strdup((const char*)v) : __phri_as_hashtable_empty_cstr; }

void __phri_as_cstr_hashtable_item_release(const void *v)
{ if ( v != __phri_as_hashtable_empty_cstr ) free((void*)v); }

bool __phri_as_cstr_hashtable_item_equal(const void *v1, const void *v2)
{ return (strcmp((char*)v1, (char*)v2) == 0) ? true : false; }

phri_as_hashcode_t __phri_as_cstr_hashtable_item_hashcode(const void *v)
{ return phri_as_hash_bytes(v, strlen((const char*)v)); }

void __phri_as_cstr_hashtable_item_summary(const void *v, FILE *stream)
{ fprintf(stream, "\"%s\"", (const char*)v); }

const phri_as_hashtable_key_fns_t phri_as_cstr_hashtable_key_fns = {
            .retain = __phri_as_cstr_hashtable_item_retain,
            .release = __phri_as_cstr_hashtable_item_release,
            .equal = __phri_as_cstr_hashtable_item_equal,
            .hashcode = __phri_as_cstr_hashtable_item_hashcode,
            .summary = __phri_as_cstr_hashtable_item_summary
        };

const phri_as_hashtable_value_fns_t phri_as_cstr_hashtable_value_fns = {
            .retain = __phri_as_cstr_hashtable_item_retain,
            .release = __phri_as_cstr_hashtable_item_release,
            .equal = __phri_as_cstr_hashtable_item_equal,
            .summary = __phri_as_cstr_hashtable_item_summary
        };

//

const phri_as_hashtable_key_fns_t phri_as_cstr_nocopy_hashtable_key_fns = {
            .retain = NULL,
            .release = NULL,
            .equal = __phri_as_cstr_hashtable_item_equal,
            .hashcode = __phri_as_cstr_hashtable_item_hashcode,
            .summary = __phri_as_cstr_hashtable_item_summary
        };

const phri_as_hashtable_value_fns_t phri_as_cstr_nocopy_hashtable_value_fns = {
            .retain = NULL,
            .release = NULL,
            .equal = __phri_as_cstr_hashtable_item_equal,
            .summary = __phri_as_cstr_hashtable_item_summary
        };

//

bool __phri_as_int64_hashtable_item_equal(const void *v1, const void *v2)
{ return (*((uint64_t*)&v1) == *((uint64_t*)&v2)) ? true : false; }

phri_as_hashcode_t __phri_as_int64_hashtable_item_hashcode(const void *v)
{ return (phri_as_hashcode_t)(*((uint64_t*)&v)); }

void __phri_as_int64_hashtable_item_summary(const void *v, FILE *stream)
{ fprintf(stream, "%lld", *((int64_t*)&v)); }

const phri_as_hashtable_value_fns_t phri_as_int64_hashtable_value_fns = {
            .retain = NULL,
            .release = NULL,
            .equal = __phri_as_int64_hashtable_item_equal,
            .summary = __phri_as_int64_hashtable_item_summary
        };

//

static phri_as_hashtable_ref __phri_as_str_const = NULL;

#include "phri-as-str-private.h"

phri_as_str_ref
__phri_as_str_const_get(
    const char  *cstr
)
{
    phri_as_str_ref     the_const;
    
    if ( ! __phri_as_str_const ) {
        __phri_as_str_const = phri_as_hashtable_create(
                                    &phri_as_cstr_hashtable_key_fns,
                                    &phri_as_obj_hashtable_value_fns,
                                    0);
        if ( ! __phri_as_str_const ) {
            fprintf(stderr, "FATAL ERROR:  unable to allocate string constants table\n");
            exit(ENOMEM);
        }
    }
    the_const = (phri_as_str_ref)phri_as_hashtable_value_for_key(__phri_as_str_const, cstr);
    if ( ! the_const ) {
        the_const = __phri_as_str_create_cstr_wrapper(cstr);
        if ( the_const ) {
            phri_as_hashtable_set_value_for_key(__phri_as_str_const, cstr, (const void*)the_const);
        }
    }
    return the_const;
}

//

__attribute__((constructor))
void
__phri_as_hashtable_class_init(void)
{
    __phri_as_hashtable_class_id = phri_as_class_register(&__phri_as_class_hashtable);
    fprintf(stderr, "INFO:  Registered hashtable class = %u.\n", __phri_as_hashtable_class_id);
}

//
////
//

phri_as_hashtable_ref
phri_as_hashtable_create(
    const phri_as_hashtable_key_fns_t   *key_fns,
    const phri_as_hashtable_value_fns_t *value_fns,
    unsigned int                        capacity
)
{
    phri_as_hashtable_t             *new_hashtable = (phri_as_hashtable_t*)phri_as_class_alloc(__phri_as_hashtable_class_id, 0);
    
    if ( new_hashtable ) {
        new_hashtable->key_fns = key_fns;
        new_hashtable->value_fns = value_fns;
        
        if ( capacity ) __phri_as_hashtable_resize(new_hashtable, capacity);
    }
    return new_hashtable;
}

//

unsigned int
phri_as_hashtable_length(
    phri_as_hashtable_ref   hashtable
)
{
    return hashtable->length;
}

//

bool
phri_as_hashtable_has_key(
    phri_as_hashtable_ref   hashtable,
    const void              *key
)
{
    return (phri_as_hashtable_value_for_key(hashtable, key) != NULL) ? true : false;
}

//

const void*
phri_as_hashtable_value_for_key(
    phri_as_hashtable_ref   hashtable,
    const void              *key
)
{
    if ( hashtable->length ) {
        phri_as_hashcode_t      hc = (hashtable->key_fns && hashtable->key_fns->hashcode) ?
                                        hashtable->key_fns->hashcode(key) :
                                        (phri_as_hashcode_t)key;
        unsigned int            idx = hc % hashtable->n_slots;
        
        phri_as_hashbucket_t*   bucket = __phri_as_hashbucket_at_index(hashtable->buckets, &idx);
        
        if ( bucket ) {
            phri_as_hashrec_t*  rec = __phri_as_hashbucket_slot_at_idx(bucket, idx);
            
            if ( hashtable->key_fns && hashtable->key_fns->equal ) {
                while ( rec ) {
                    if ( hashtable->key_fns->equal(key, rec->key) ) return rec->value;
                    rec = rec->link;
                }
            } else {
                while ( rec ) {
                    if ( key == rec->key ) return rec->value;
                    rec = rec->link;
                }
            }
        }
    }
    return NULL;
}

//

void
phri_as_hashtable_delete_value_for_key(
    phri_as_hashtable_ref   hashtable,
    const void              *key
)
{
    if ( hashtable->length ) {
        phri_as_hashcode_t      hc = (hashtable->key_fns && hashtable->key_fns->hashcode) ?
                                        hashtable->key_fns->hashcode(key) :
                                        (phri_as_hashcode_t)key;
        unsigned int            idx = hc % hashtable->n_slots;
        
        phri_as_hashbucket_t*   bucket = __phri_as_hashbucket_at_index(hashtable->buckets, &idx);
        
        if ( bucket ) {
            phri_as_hashrec_t   *rec, *p_rec, *slot = __phri_as_hashbucket_slot_at_idx(bucket, idx);
            
            rec = slot, p_rec = NULL;
            if ( hashtable->key_fns && hashtable->key_fns->equal ) {
                while ( rec ) {
                    if ( hashtable->key_fns->equal(key, rec->key) ) {
                        /* Remove this rec */
                        if ( rec == slot ) {
                            /* Head of chain: */
                            __phri_as_hashbucket_set_slot_at_idx(bucket, idx, rec->link);
                        } else {
                            /* Unlink rec from p_rec: */
                            if ( p_rec ) {
                                p_rec->link = rec->link;
                            } else {
                                __phri_as_hashbucket_set_slot_at_idx(bucket, idx, NULL);
                            }
                        }
                        /* By breaking out of the loop with rec non-NULL, we signal that
                           it should be zeroed and put back into the available record pool */
                        break;
                    }
                    p_rec = rec, rec = rec->link;
                }
            } else {
                while ( rec ) {
                    if ( key == rec->key ) {
                        /* Remove this rec */
                        if ( rec == slot ) {
                            /* Head of chain: */
                            __phri_as_hashbucket_set_slot_at_idx(bucket, idx, rec->link);
                        } else {
                            /* Unlink rec from p_rec: */
                            if ( p_rec ) {
                                p_rec->link = rec->link;
                            } else {
                                __phri_as_hashbucket_set_slot_at_idx(bucket, idx, NULL);
                            }
                        }
                        /* By breaking out of the loop with rec non-NULL, we signal that
                           it should be zeroed and put back into the available record pool */
                        break;
                    }
                    p_rec = rec, rec = rec->link;
                }
            }
            if ( rec ) {
                /* Release resource in rec: */
                if ( hashtable->key_fns->release ) hashtable->key_fns->release(rec->key);
                if ( hashtable->value_fns->release ) hashtable->value_fns->release(rec->value);
                rec->key = rec->value = NULL;
                rec->link = hashtable->avail;
                hashtable->avail = rec;
            }
        }
    }
}

//

bool
phri_as_hashtable_set_value_for_key(
    phri_as_hashtable_ref   hashtable,
    const void              *key,
    const void              *value
)
{
    phri_as_hashcode_t      hc;
    unsigned int            idx;
    phri_as_hashbucket_t*   bucket;
    
    if ( key == NULL ) return false;
    hc = (hashtable->key_fns && hashtable->key_fns->hashcode) ?
                                    hashtable->key_fns->hashcode(key) :
                                    (phri_as_hashcode_t)key;
                                    
    /* If the key is already present we will replace the existing value with the new value */
    if ( hashtable->length ) {
        idx = hc % hashtable->n_slots;
        bucket = __phri_as_hashbucket_at_index(hashtable->buckets, &idx);
        if ( bucket ) {
            phri_as_hashrec_t*  rec = __phri_as_hashbucket_slot_at_idx(bucket, idx);
            
            if ( hashtable->key_fns && hashtable->key_fns->equal ) {
                while ( rec ) {
                    if ( hashtable->key_fns->equal(key, rec->key) ) {
                        if ( hashtable->value_fns->release ) hashtable->value_fns->release(rec->value);
                        rec->value = (hashtable->value_fns && hashtable->value_fns->retain) ?
                                            hashtable->value_fns->retain(value) :
                                            value;
                        return true;
                    }
                    rec = rec->link;
                }
            } else {
                while ( rec ) {
                    if ( key == rec->key ) {
                        if ( hashtable->key_fns && hashtable->value_fns->release ) hashtable->value_fns->release(rec->value);
                        rec->value = (hashtable->value_fns && hashtable->value_fns->retain) ?
                                            hashtable->value_fns->retain(value) :
                                            value;
                        return true;
                    }
                    rec = rec->link;
                }
            }
        }
    }
    
    /* Key was not found, add a new record to the table */
    if ( hashtable->length == hashtable->n_recs ) {
        __phri_as_hashtable_resize(hashtable, hashtable->n_recs * 2);
        if ( hashtable->length == hashtable->n_recs ) return false;
    }
    
    /* Find the slot index for key */
    idx = hc % hashtable->n_slots;
    bucket = __phri_as_hashbucket_at_index(hashtable->buckets, &idx);
    if ( bucket ) {
        phri_as_hashrec_t*      *slots = __phri_as_hashbucket_slots(bucket);
        phri_as_hashrec_t*      rec = hashtable->avail;
        
        hashtable->avail = rec->link;
        
        rec->key = (hashtable->key_fns && hashtable->key_fns->retain) ?
                            hashtable->key_fns->retain(key) :
                            key;
        rec->value = (hashtable->value_fns && hashtable->value_fns->retain) ? 
                            hashtable->value_fns->retain(value) :
                            value;
        if ( (rec->link = slots[idx]) ) hashtable->n_collisions++;
        slots[idx] = rec;
        hashtable->length++;
        return true;
    }
    
    return false;
}

//

void
phri_as_hashtable_apply(
    phri_as_hashtable_ref           hashtable,
    phri_as_hashtable_applier_fn    applier_fn,
    const void                      *context
)
{
    if ( hashtable->length ) {
        phri_as_hashbucket_t        *bucket = hashtable->buckets;
        
        while ( bucket ) {
            phri_as_hashrec_t       *recs = __phri_as_hashbucket_recs(bucket);
            unsigned int            n_recs = bucket->n_recs;
            
            while ( n_recs-- ) {
                if ( recs->key && ! applier_fn(recs->key, recs->value, context) ) break;
                recs++;
            }
            bucket = bucket->link;
        }
    }
}

//

void
phri_as_hashtable_init_iter(
    phri_as_hashtable_ref       hashtable,
    phri_as_hashtable_iter_t    *hash_iter
)
{
    hash_iter->rec = NULL;
    hash_iter->n_scanned = hash_iter->n_recs = 0;
    if ( (hash_iter->length = hashtable->length) ) {
        hash_iter->bucket = (const void*)hashtable->buckets;
    } else {
        hash_iter->bucket = NULL;
    }
}

//

const void*
phri_as_hashtable_iter_next_key(
    phri_as_hashtable_iter_t    *hash_iter
)
{
    const void              *key = NULL;
    
    if ( hash_iter->n_scanned < hash_iter->length ) {
retry:
        if ( ! hash_iter->n_recs && hash_iter->bucket ) {
            hash_iter->n_recs = ((phri_as_hashbucket_t*)hash_iter->bucket)->n_recs;
            hash_iter->rec = (const void*)__phri_as_hashbucket_recs((phri_as_hashbucket_t*)hash_iter->bucket);
            hash_iter->bucket = (const void*)((phri_as_hashbucket_t*)hash_iter->bucket)->link;
        }
        if ( hash_iter->n_recs ) {
            while ( hash_iter->n_recs ) {
                key = ((phri_as_hashrec_t*)hash_iter->rec)->key;
                
                hash_iter->n_recs--;
                hash_iter->rec += sizeof(phri_as_hashrec_t);
                if ( key ) {
                    hash_iter->n_scanned++;
                    return key;
                }
            }
            goto retry;
        }
    }
    return key;
}

//

bool
phri_as_hashtable_iter_next_key_and_value(
    phri_as_hashtable_iter_t    *hash_iter,
    const void*                 *key,
    const void*                 *value
)
{   
    if ( hash_iter->n_scanned < hash_iter->length ) {
retry:
        if ( ! hash_iter->n_recs && hash_iter->bucket ) {
            hash_iter->n_recs = ((phri_as_hashbucket_t*)hash_iter->bucket)->n_recs;
            hash_iter->rec = (const void*)__phri_as_hashbucket_recs((phri_as_hashbucket_t*)hash_iter->bucket);
            hash_iter->bucket = (const void*)((phri_as_hashbucket_t*)hash_iter->bucket)->link;
        }
        if ( hash_iter->n_recs ) {
            while ( hash_iter->n_recs ) {
                const void      *rec_key = ((phri_as_hashrec_t*)hash_iter->rec)->key;
                const void  *rec_value = ((phri_as_hashrec_t*)hash_iter->rec)->value;
                
                hash_iter->n_recs--;
                hash_iter->rec += sizeof(phri_as_hashrec_t);
                if ( rec_key ) {                    
                    if ( key ) *key = rec_key;
                    if ( value ) *value = rec_value;
                    hash_iter->n_scanned++;
                    return true;
                }
            }
            goto retry;
        }
    }
    return false;
}

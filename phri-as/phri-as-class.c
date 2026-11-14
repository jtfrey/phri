
#include "phri-as-class-private.h"

//

extern phri_as_class_t __phri_as_class_str;

static phri_as_class_t*     __phri_as_class_registry[phri_as_invalid_class_id] = {
                                    &__phri_as_class_str };
static phri_as_class_id_t   __phri_as_class_next_id = 1;

//

phri_as_class_id_t
phri_as_class_register(
    phri_as_class_t     *the_class
)
{
    if ( __phri_as_class_next_id == phri_as_invalid_class_id ) return phri_as_invalid_class_id;
    
    the_class->class_id = __phri_as_class_next_id;
    __phri_as_class_registry[__phri_as_class_next_id] = the_class;
    
    return __phri_as_class_next_id++;
}

//

phri_as_obj_ref
phri_as_class_alloc(
    phri_as_class_id_t  the_class,
    size_t              addl_bytes
)
{
    phri_as_obj_t       *new_obj;
    
    addl_bytes += phri_as_class_addl_bytes_offset(the_class);
    new_obj = (phri_as_obj_t*)malloc(addl_bytes);
    if ( new_obj ) new_obj = phri_as_obj_init(the_class, new_obj);
    return new_obj;
}

//

size_t
phri_as_class_addl_bytes_offset(
    phri_as_class_id_t  the_class
)
{
    return __phri_as_class_registry[the_class]->base_addl_bytes + sizeof(phri_as_obj_t);
}

//

phri_as_class_id_t
__phri_as_obj_class_id(
    phri_as_obj_ref     an_obj
)
{
    return an_obj->class_id;
}

//

bool
__phri_as_obj_is_instance(
    phri_as_obj_ref     an_obj,
    phri_as_class_id_t  class_id
)
{
    return (an_obj->class_id == class_id) ? true : false;
}

//


phri_as_obj_ref
__phri_as_obj_init(
    phri_as_class_id_t  the_class,
    phri_as_obj_ref     an_obj
)
{
    an_obj->class_id = the_class;
    an_obj->refcount = 1;
    an_obj->flags = 0;
    
    if ( __phri_as_class_registry[the_class]->callbacks.init )
        an_obj = __phri_as_class_registry[the_class]->callbacks.init(an_obj);
    return an_obj;
}

//

unsigned int
__phri_as_obj_refcount(
    phri_as_obj_ref     an_obj
)
{
    return an_obj->refcount;
}

//

phri_as_obj_ref
__phri_as_obj_retain(
    phri_as_obj_ref     an_obj
)
{
    if ( ! phri_as_obj_get_flag(an_obj, kphi_as_obj_flag_is_constant) ) an_obj->refcount++;
    return an_obj;
}

//

void
__phri_as_obj_release(
    phri_as_obj_ref     an_obj
)
{
    if ( ! phri_as_obj_get_flag(an_obj, kphi_as_obj_flag_is_constant) ) {
        if ( --an_obj->refcount == 0 ) {
            if ( __phri_as_class_registry[an_obj->class_id]->callbacks.finalize )
                __phri_as_class_registry[an_obj->class_id]->callbacks.finalize(an_obj);
            if ( ! phri_as_obj_get_flag(an_obj, kphi_as_obj_flag_is_not_alloced) ) {
                free((void*)an_obj);
            }
        }
    }
}

//

phri_as_obj_ref
__phri_as_obj_copy(
    phri_as_obj_ref     an_obj
)
{
    if ( __phri_as_class_registry[an_obj->class_id]->callbacks.copy )
        return __phri_as_class_registry[an_obj->class_id]->callbacks.copy(an_obj);
    return phri_as_obj_retain(an_obj);
}

//

bool
__phri_as_obj_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    if ( an_obj == other_obj ) return true;
    if ( (an_obj->class_id == other_obj->class_id) && __phri_as_class_registry[an_obj->class_id]->callbacks.equal )
        return __phri_as_class_registry[an_obj->class_id]->callbacks.equal(an_obj, other_obj);
    return false;
}

//

phri_as_hashcode_t
__phri_as_obj_hashcode(
    phri_as_obj_ref     an_obj
)
{
    if ( __phri_as_class_registry[an_obj->class_id]->callbacks.hashcode )
        return __phri_as_class_registry[an_obj->class_id]->callbacks.hashcode(an_obj);
    return (phri_as_hashcode_t)an_obj;
}

//

void
__phri_as_obj_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_class_t*    class_def = __phri_as_class_registry[an_obj->class_id];
    
    fprintf(stream, "%s@%p<%u|%X>", class_def->name, an_obj, an_obj->refcount, an_obj->flags);
    if ( class_def->callbacks.summary ) {
        fprintf(stream, " { ");
        class_def->callbacks.summary(an_obj, stream);
        fprintf(stream, " } ");
    }
}

//

phri_as_hashcode_t
phri_as_hash_bytes_cont(
    phri_as_hashcode_t  hc,
    const void          *p,
    size_t              p_len
)
{
    if ( p_len >= 8 ) {
        const uint64_t  *lwords = (const uint64_t*)p;
        
        while ( p_len >= 8 ) hc ^= *lwords++, hc *= FNV_PRIME_64, p_len -= 8;
        p = (const void*)lwords;
    }
    if ( p_len >= 4 ) {
        const uint32_t  *words = (const uint32_t*)p;
        
        while ( p_len >= 4 ) hc ^= *words++, hc *= FNV_PRIME_64, p_len -= 4;
        p = (const void*)words;
    }
    if ( p_len >= 2 ) {
        const uint16_t  *hwords = (const uint16_t*)p;
        
        while ( p_len >= 2 ) hc ^= *hwords++, hc *= FNV_PRIME_64, p_len -= 2;
        p = (const void*)hwords;
    }
    if ( p_len ) {
        const uint8_t   *bytes = (const uint8_t*)p;
        
        while ( p_len-- ) hc ^= *bytes++, hc *= FNV_PRIME_64;
    }
    return hc;
}

phri_as_hashcode_t
phri_as_hash_bytes(
    const void          *p,
    size_t              p_len
)
{
    return phri_as_hash_bytes_cont(FNV_OFFSET_BASIS_64, p, p_len);
}

//

phri_as_hashcode_t
phri_as_hash_byte(
    uint8_t         byte,
    size_t          count
)
{
    phri_as_hashcode_t  hc = FNV_OFFSET_BASIS_64;
    
    if ( count >= 8 ) {
        const uint64_t  b = byte;
        const uint64_t  W = b | (b << 8) | (b << 16) | (b << 24) | 
                        (b << 32) | (b << 40) | (b << 48) | (b << 56);
        while ( count >= 8 ) hc ^= W, hc *= FNV_PRIME_64, count -= 8;
    }
    if ( count >= 4 ) {
        const uint32_t  b = byte;
        const uint32_t  W = b | (b << 8) | (b << 16) | (b << 24);
        while ( count >= 4 ) hc ^= W, hc *= FNV_PRIME_64, count -= 4;
    }
    if ( count >= 2 ) {
        const uint16_t  b = byte;
        const uint16_t  W = b | (b << 8);
        while ( count >= 2 ) hc ^= W, hc *= FNV_PRIME_64, count -= 2;
    }
    while ( count ) hc ^= byte, hc *= FNV_PRIME_64, count--;
    return hc;
}

//

phri_as_hashcode_t
phri_as_hash_word(
    uint16_t        word,
    size_t          count
)
{
    phri_as_hashcode_t  hc = FNV_OFFSET_BASIS_64;
    
    count *= 2;
    if ( count >= 8 ) {
        const uint64_t  w = word;
        const uint64_t  W = w | (w << 16) | (w << 32) | (w << 48);
        while ( count >= 8 ) hc ^= W, hc *= FNV_PRIME_64, count -= 8;
    }
    if ( count >= 4 ) {
        const uint32_t  w = word;
        const uint32_t  W = w | (w << 16);
        while ( count >= 4 ) hc ^= W, hc *= FNV_PRIME_64, count -= 4;
    }
    while ( count >= 2 ) hc ^= word, hc *= FNV_PRIME_64, count -= 2;
    return hc;
}

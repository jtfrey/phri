
#include "phri-as-class-private.h"
#include "phri-as-data.h"

//

static phri_as_class_id_t __phri_as_data_class_id = -1;

phri_as_class_id_t
phri_as_data_get_type_id(void)
{   return __phri_as_data_class_id;

}

//

enum {
    kphri_as_data_subtype_mask          = 0b11,
    kphri_as_data_subtype_fill_mask     = 0b10,
    kphri_as_data_subtype_buffer        = 0b00,
    kphri_as_data_subtype_byte_fill     = 0b10,
    kphri_as_data_subtype_word_fill     = 0b11,
    kphri_as_data_is_fixed_capacity     = 0b100
};

//

typedef struct phri_as_data {
    phri_as_obj_t           base;
    unsigned int            capacity;
    unsigned int            length;
    union {
        uint8_t             *buffer;
        uint8_t             byte;
        uint16_t            word;
    };
} phri_as_data_t;

//

phri_as_obj_ref
__phri_as_data_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_data_t      *data_obj = (phri_as_data_t*)an_obj;
    
    data_obj->capacity = data_obj->length = 0;
    data_obj->buffer = (uint8_t*)((void*)an_obj + \
                            phri_as_class_addl_bytes_offset(__phri_as_data_class_id));
    return an_obj;
}

//

void
__phri_as_data_finalize(
    phri_as_obj_ref     an_obj
)
{
    if ( ! phri_as_obj_get_flag(an_obj, kphri_as_data_is_fixed_capacity) ) {
        phri_as_data_t  *data_obj = (phri_as_data_t*)an_obj;
        if ( data_obj->buffer ) free((void*)data_obj->buffer);
    }
}

//

phri_as_obj_ref
__phri_as_data_copy(
    phri_as_obj_ref     an_obj
)
{
    phri_as_data_t      *data_obj = (phri_as_data_t*)an_obj;
    
    if ( data_obj && data_obj->length ) {
        return (phri_as_obj_ref)phri_as_data_create_with_bytes(data_obj->buffer, data_obj->length, false);
    }
    return (phri_as_obj_ref)phri_as_data_create(0, false);
}

//

static
bool
__phri_as_data_buffer_cmp_buffer(
    uint8_t         *buffer1,
    unsigned long   buffer_len,
    uint8_t         *buffer2
)
{
    return (memcmp(buffer1, buffer2, buffer_len) == 0) ? true : false;
}

static
bool
__phri_as_data_buffer_cmp_byte(
    uint8_t         *buffer,
    unsigned long   buffer_len,
    uint8_t         u8
)
{
    while ( buffer_len-- ) if ( *buffer++ != u8 ) return false;
    return true;
}

static
bool
__phri_as_data_buffer_cmp_word(
    uint8_t         *buffer,
    unsigned long   buffer_len,
    uint16_t        u16
)
{
    uint16_t        *buffer16 = (uint16_t*)buffer;
    
    if ( buffer_len % 2 ) return false;
    while ( buffer_len ) {
        if ( *buffer++ != u16 ) return false;
        buffer_len -= 2;
    }
    return true;
}

static
bool
__phri_as_data_byte_cmp_word(
    unsigned long   buffer_len,
    uint8_t         u8,
    uint16_t        u16
)
{
    if ( buffer_len % 2 ) return false;
    if ( u16 != (u8 | (u8 << 8)) ) return false;
    return true;
}

bool
__phri_as_data_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_data_t      *data_obj = (phri_as_data_t*)an_obj,
                        *other_data_obj = (phri_as_data_t*)other_obj;
                        
    if ( data_obj->length == other_data_obj->length ) {
        switch ( phri_as_obj_get_flag(an_obj, kphri_as_data_subtype_mask) ) {
            case kphri_as_data_subtype_buffer: {
                switch ( phri_as_obj_get_flag(other_obj, kphri_as_data_subtype_mask) ) {
                    case kphri_as_data_subtype_buffer:
                        return __phri_as_data_buffer_cmp_buffer(data_obj->buffer, data_obj->length, other_data_obj->buffer);
                    case kphri_as_data_subtype_byte_fill:
                        return __phri_as_data_buffer_cmp_byte(data_obj->buffer, data_obj->length, other_data_obj->byte);
                    case kphri_as_data_subtype_word_fill:
                        return __phri_as_data_buffer_cmp_word(data_obj->buffer, data_obj->length, other_data_obj->word);
                }
                break;
            }
            case kphri_as_data_subtype_byte_fill: {
                switch ( phri_as_obj_get_flag(other_obj, kphri_as_data_subtype_mask) ) {
                    case kphri_as_data_subtype_buffer:
                        return __phri_as_data_buffer_cmp_byte(other_data_obj->buffer, data_obj->length, data_obj->byte);
                    case kphri_as_data_subtype_byte_fill:
                        return (data_obj->byte == other_data_obj->byte) ? true : false;
                    case kphri_as_data_subtype_word_fill:
                        return __phri_as_data_byte_cmp_word(data_obj->length, data_obj->byte, other_data_obj->word);
                }
                break;
            }
            case kphri_as_data_subtype_word_fill: {
                switch ( phri_as_obj_get_flag(other_obj, kphri_as_data_subtype_mask) ) {
                    case kphri_as_data_subtype_buffer:
                        return __phri_as_data_buffer_cmp_word(other_data_obj->buffer, data_obj->length, data_obj->word);
                    case kphri_as_data_subtype_byte_fill:
                        return __phri_as_data_byte_cmp_word(data_obj->length, other_data_obj->byte, data_obj->word);
                    case kphri_as_data_subtype_word_fill:
                        return (data_obj->word == other_data_obj->word) ? true : false;
                }
                break;
            }
        
        }
    }
    return false;
}

//

phri_as_hashcode_t
__phri_as_data_hashcode(
    phri_as_obj_ref     an_obj
)
{
    phri_as_data_t     *data_obj = (phri_as_data_t*)an_obj;
    
    switch ( phri_as_obj_get_flag(an_obj, kphri_as_data_subtype_mask) ) {
        case kphri_as_data_subtype_buffer:
            return phri_as_hash_bytes(data_obj->buffer, data_obj->length);
        case kphri_as_data_subtype_byte_fill:
            return (phri_as_hashcode_t)phri_as_hash_byte(data_obj->byte, data_obj->length);
        case kphri_as_data_subtype_word_fill:
            return (phri_as_hashcode_t)phri_as_hash_word(data_obj->word, data_obj->length / 2);
    }
    return 0ULL;
}

//

void
__phri_as_data_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_data_t      *data_obj = (phri_as_data_t*)an_obj;
    
    fprintf(stream, "[l=%u|c=%u] ", data_obj->length, data_obj->capacity);
    switch ( phri_as_obj_get_flag(an_obj, kphri_as_data_subtype_mask) ) {
        case kphri_as_data_subtype_buffer: {
            unsigned int    a = 0, l = data_obj->length;
            uint8_t         *b = data_obj->buffer;
            
            fputc('\n', stream);
            while ( l >= 16 ) {
                fprintf(stream, "    %08X:  %02hhX %02hhX %02hhX %02hhX %02hhX %02hhX %02hhX %02hhX    "
                                           "%02hhX %02hhX %02hhX %02hhX %02hhX %02hhX %02hhX %02hhX\n",
                    a, *b, *(b+1), *(b+2), *(b+3), *(b+4), *(b+5), *(b+6), *(b+7),
                    *(b+8), *(b+9), *(b+10), *(b+11), *(b+12), *(b+13), *(b+14), *(b+15));
                a += 16, b += 16, l -= 16;
            }
            if ( l-- ) {
                fprintf(stream, "    %08X:  %02hhX", a, *b++);
                a = 1;
                while ( l-- ) fprintf(stream, "%s%02hhX", (a++ == 8) ? "    " : " ", *b++);
                fputc('\n', stream);
            }
            break;
        }
        case kphri_as_data_subtype_byte_fill:
            fprintf(stream, "0x%02hhX * %u", data_obj->byte, data_obj->length);
            break;
        case kphri_as_data_subtype_word_fill:
            fprintf(stream, "0x%04hX * %u", data_obj->word, data_obj->length / 2);
            break;
    }
}

//

static unsigned int __phri_as_data_capacities[] = {
            8,
            16,
            32,
            48,
            64,
            96,
            128,
            192,
            256,
            384,
            512,
            1024,
            2048,
            4096,
            8192,
            0 };

bool
__phri_as_data_grow(
    phri_as_data_t      *data_obj,
    unsigned int        delta
)
{
    uint8_t         *new_buffer;
    int             i = 0;
    
    delta += data_obj->capacity;
    
    while ( __phri_as_data_capacities[i] && (delta > __phri_as_data_capacities[i]) ) i++;
    if ( __phri_as_data_capacities[i] ) delta = __phri_as_data_capacities[i];
    
    new_buffer = (uint8_t*)realloc(data_obj->buffer, delta);
    if ( new_buffer ) {
        data_obj->buffer = new_buffer;
        data_obj->capacity = delta;
        return true;
    }
    return false;
}

//

static phri_as_class_t __phri_as_class_data = {
        .version = 0,
        .name = "data",
        .base_addl_bytes = sizeof(phri_as_data_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_data_init,
            .finalize = __phri_as_data_finalize,
            .copy = __phri_as_data_copy,
            .equal = __phri_as_data_equal,
            .hashcode = __phri_as_data_hashcode,
            .summary = __phri_as_data_summary
        }
    };

//

static phri_as_data_t __phri_as_null_data = {
        .base.class_id = -1,
        .base.flags = kphi_as_obj_flag_is_constant | kphri_as_data_is_fixed_capacity,
        .base.refcount = 1,
        .capacity = 0,
        .length = 0,
        .buffer = NULL };

//

__attribute__((constructor))
void
__phri_as_data_class_init(void)
{
    __phri_as_data_class_id = phri_as_class_register(&__phri_as_class_data);
    __phri_as_null_data.base.class_id = __phri_as_data_class_id;
    fprintf(stderr, "INFO:  Registered data class = %u.\n", __phri_as_data_class_id);
}

//
////
//

phri_as_data_ref
phri_as_data_create(
    unsigned int    capacity,
    bool            is_fixed_capacity
)
{
    phri_as_data_t  *new_data = &__phri_as_null_data;
    
    if ( is_fixed_capacity ) {
        if ( capacity ) {
            new_data = (phri_as_data_t*)phri_as_class_alloc(__phri_as_data_class_id, capacity);
            
            if ( new_data ) {
                phri_as_obj_set_flag((phri_as_obj_ref)new_data, kphri_as_data_is_fixed_capacity);
                new_data->length = 0;
                new_data->capacity = capacity;
            }
        }
    } else {
        new_data = (phri_as_data_t*)phri_as_class_alloc(__phri_as_data_class_id, 0);
        
        if ( new_data ) {
            new_data->buffer = (uint8_t*)malloc(capacity);
            if ( ! new_data->buffer ) {
                phri_as_obj_release(new_data);
                new_data = NULL;
            } else {
                new_data->length = 0;
                new_data->capacity = capacity;
            }
        }
    }
    return new_data;
}

//

phri_as_data_ref
phri_as_data_create_with_bytes(
    const uint8_t   *bytes_ptr,
    unsigned int    n_bytes,
    bool            is_fixed_capacity
)
{
    phri_as_data_t  *new_data = phri_as_data_create(n_bytes, is_fixed_capacity);
    
    if ( new_data ) phri_as_data_append_bytes(new_data, bytes_ptr, n_bytes);
    return new_data;
}

//

phri_as_data_ref
phri_as_data_create_byte_fill(
    uint8_t         byte,
    unsigned int    n_bytes
)
{
    phri_as_data_t  *new_data = &__phri_as_null_data;
    
    if ( n_bytes ) {
        new_data = (phri_as_data_t*)phri_as_class_alloc(__phri_as_data_class_id, 0);
        
        if ( new_data ) {
            phri_as_obj_set_flag((phri_as_obj_ref)new_data, \
                            kphri_as_data_is_fixed_capacity | kphri_as_data_subtype_byte_fill);
            new_data->length = new_data->capacity = n_bytes;
            new_data->byte = byte;
        }
    }
    return new_data;
}

//

phri_as_data_ref
phri_as_data_create_word_fill(
    uint16_t        word,
    unsigned int    n_words
)
{
    phri_as_data_t  *new_data = &__phri_as_null_data;
    
    if ( n_words ) {
        new_data = (phri_as_data_t*)phri_as_class_alloc(__phri_as_data_class_id, 0);
        
        if ( new_data ) {
            phri_as_obj_set_flag((phri_as_obj_ref)new_data, \
                            kphri_as_data_is_fixed_capacity | kphri_as_data_subtype_word_fill);
            new_data->length = new_data->capacity = n_words * sizeof(uint16_t);
            new_data->word = word;
        }
    }
    return new_data;
}

//

phri_as_data_ref
phri_as_data_create_merged(
    bool                is_fixed_capacity,
    uint8_t             pad_byte,
    phri_as_data_ref    data1,
    unsigned int        alignment,
    ...
)
{
    phri_as_data_t      *new_data = &__phri_as_null_data;
    va_list             argv;
    size_t              total_length = 0;
    phri_as_data_ref    d = data1;
    unsigned int        a = alignment;
    
    va_start(argv, alignment);
    while ( d ) {
        unsigned int    l = d->length;
        
        if ( a < 2 ) a = 1;
        if ( l % a ) {
            l = (l + a) / a;
            l *= a;
        }
        total_length += l;
        d = va_arg(argv, phri_as_data_ref);
        if ( d ) a = va_arg(argv, unsigned int);
    }
    va_end(argv);
    
    if ( total_length ) {
        new_data = phri_as_data_create(total_length, is_fixed_capacity);
        
        if ( new_data ) {
            uint8_t         *dst = new_data->buffer;
            unsigned int    src_len;
                        
            new_data->length = total_length;
            d = data1, a = alignment;
            va_start(argv, alignment);
            while ( d ) {
                src_len = d->length;                
                if ( a < 2 ) a = 1;
                if ( src_len % a ) {
                    a = a - (src_len % a);
                } else {
                    a = 0;
                }
                switch ( phri_as_obj_get_flag(d, kphri_as_data_subtype_mask) ) {
                    case kphri_as_data_subtype_buffer: {
                        uint8_t     *src = d->buffer;
                        
                        while ( src_len-- ) *dst++ = *src++;
                        break;
                    }
                    case kphri_as_data_subtype_byte_fill: {
                        while ( src_len-- ) *dst++ = d->byte;
                        break;
                    }
                    case kphri_as_data_subtype_word_fill: {
                        uint16_t    *wdst = (uint16_t*)dst;
                        while ( src_len ) {
                            *wdst++ = d->word;
                            src_len -= 2;
                        }
                        dst = (uint8_t*)wdst;
                        break;
                    }
                }
                while ( a-- ) *dst++ = pad_byte;
                d = va_arg(argv, phri_as_data_ref);
                if ( d ) a = va_arg(argv, unsigned int);
            }
            va_end(argv);
        }
    }
    return new_data;
}

//

unsigned int
phri_as_data_length(
    phri_as_data_ref    the_data
)
{
    return the_data->length;
}

//

bool
phri_as_data_set_length(
    phri_as_data_ref    the_data,
    unsigned int        length
)
{
    if ( ! phri_as_obj_get_flag(the_data, kphi_as_obj_flag_is_constant) &&
         (phri_as_obj_get_flag(the_data, kphri_as_data_subtype_mask) == kphri_as_data_subtype_buffer) )
    {
        if ( length > the_data->capacity ) {
            if ( phri_as_obj_get_flag(the_data, kphri_as_data_is_fixed_capacity) ) {
                length = the_data->capacity;
            } else if ( ! __phri_as_data_grow(the_data, length) ) {
                return false;
            }
        }
        if ( length > the_data->length ) memset(the_data->buffer + the_data->length, 0, (length - the_data->length));
        the_data->length = length;
        return true;
    }
    return false;
}

//

const void*
phri_as_data_pointer(
    phri_as_data_ref    the_data
)
{
    return (const void*)the_data->buffer;
}

//

bool
phri_as_data_append_bytes(
    phri_as_data_ref    the_data,
    const uint8_t       *bytes_ptr,
    unsigned int        n_bytes
)
{
    if ( phri_as_obj_get_flag(the_data, kphi_as_obj_flag_is_constant) ) return false;
    
    if ( phri_as_obj_get_flag(the_data, kphri_as_data_subtype_mask) == kphri_as_data_subtype_buffer ) {
        unsigned int    new_length = the_data->length + n_bytes;
        
        if ( new_length > the_data->capacity ) {
            if ( phri_as_obj_get_flag(the_data, kphri_as_data_is_fixed_capacity) ) {
                n_bytes = the_data->capacity - the_data->length;
            } else if ( ! __phri_as_data_grow(the_data, new_length) ) {
                return false;
            }
        }
        memcpy(the_data->buffer + the_data->length, bytes_ptr, n_bytes);
        the_data->length += n_bytes;
    }
    return false;
}

//

bool
phri_as_data_append_words(
    phri_as_data_ref    the_data,
    const uint16_t      *words_ptr,
    unsigned int        n_words
)
{
    if ( phri_as_obj_get_flag(the_data, kphi_as_obj_flag_is_constant) ) return false;
    
    if ( phri_as_obj_get_flag(the_data, kphri_as_data_subtype_mask) == kphri_as_data_subtype_buffer ) {
        unsigned int    new_length = the_data->length + n_words * sizeof(uint16_t);
        
        if ( new_length > the_data->capacity ) {
            if ( phri_as_obj_get_flag(the_data, kphri_as_data_is_fixed_capacity) ) {
                n_words = (the_data->capacity - the_data->length) / sizeof(uint16_t);
            } else if ( ! __phri_as_data_grow(the_data, new_length) ) {
                return false;
            }
        }
        memcpy(the_data->buffer + the_data->length, words_ptr, n_words * sizeof(uint16_t));
        the_data->length += n_words * sizeof(uint16_t);
    }
    return false;
}

//

unsigned int
phri_as_data_append_line_from_file(
    phri_as_data_ref    the_data,
    FILE                *fptr
)
{
    unsigned int        n_char = 0;
    
    if ( phri_as_obj_get_flag(the_data, kphi_as_obj_flag_is_constant) &&
        (phri_as_obj_get_flag(the_data, kphri_as_data_subtype_mask) == kphri_as_data_subtype_buffer) &&
        ! feof(fptr) )
    {
        uint8_t         *buffer = the_data->buffer + the_data->length;
        unsigned int    buffer_len = the_data->capacity - the_data->length;
        int             c;
        
fill_buffer:
        while ( buffer_len ) {
            c = fgetc(fptr);
            if ( (c == '\n') || (c <= 0) ) break;
            *buffer++ = c, buffer_len--, n_char++, the_data->length++;
        }
        if ( (buffer_len == 0) && (c != '\n' && c > 0)  ) {
            if ( phri_as_obj_get_flag(the_data, kphri_as_data_is_fixed_capacity) ) return n_char;
            if ( ! __phri_as_data_grow(the_data, the_data->capacity + 128) ) return n_char;
            buffer = the_data->buffer + the_data->length;
            buffer_len = the_data->capacity - the_data->length;
            goto fill_buffer;
        }
    }
    return n_char;
}

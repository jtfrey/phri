
#include "phri-as-class-private.h"
#include "phri-as-str.h"
#include "phri-as-logging.h"

//

static phri_as_class_id_t __phri_as_str_class_id = 0;

phri_as_class_id_t
phri_as_str_get_type_id(void)
{
    return __phri_as_str_class_id;
}

//

enum {
    kphri_as_str_flag_is_substr = 1 << 0,
    kphri_as_str_flag_is_mutable = 1 << 1
};

//

/**
 * The baseline string type
 * At its most fundamental, a string is an array of characters of a certain length.
 * The array should not contain NUL bytes, as they signify the end of string in C.
 * The nature of the array of characters will vary:  it could be a C string constant
 * compiled into the program; or additional bytes allocated as part of the object; or
 * a reference to the array associated with another string object; or a mutable
 * array elsewhere in memory.  In all cases, the object is structured with the same
 * baseline fields.
 */
typedef struct phri_as_str {
    phri_as_obj_t       base;           /*!< base object fields */
    unsigned int        length;         /*!< the number of characters in the string */
    const char          *text;          /*!< pointer to the array of characters */
} phri_as_str_t;

//

/**
 * A range of characters from a parent string object
 * Rather than duplicate the character data, substrings exist as a reference to the
 * original string object and a pointer to the first character in the desired range
 * with the length of the range.
 *
 * Since substring objects are all the same byte size — and the likely end use in
 * this project is short-lived fragments of a line of test — they are allocated in
 * groups (e.g. of 32) and recycled without returning them with free().  This limits
 * fragmentation, at least where substring objects are concerned.
 *
 * Substring objects set the \ref kphri_as_str_flag_is_substr flag in their flag bits.
 */
typedef struct {
    phri_as_obj_t       base;           /*!< base object fields */
    unsigned int        length;         /*!< the number of characters in the substring run */
    const char          *text;          /*!< this pointer will be reused as the linking pointer
                                             for the pool of pre-allocated instances; for allocated
                                             objects it points to the starting character position in
                                             the parent string */
    phri_as_obj_ref     parent_str;     /*!< retained copy of the parent string */
} phri_as_substr_t;

static phri_as_substr_t *__phri_as_substr_pool = NULL;

static
phri_as_substr_t*
__phri_as_substr_alloc(void)
{
    phri_as_substr_t    *new_substr;
    
    if ( __phri_as_substr_pool == NULL ) {
        unsigned int    n_objs;
        /*
         * Each pool of substring objects is 768 bytes.  For 64-bit
         * architectures, that's 24 bytes times 32 objects; for 32-bit
         * architectures, it's 16 bytes times 48 objects.
         */
#if INTPTR_MAX == INT64_MAX
        n_objs = 32;
#elif INTPTR_MAX == INT32_MAX
        n_objs = 48;
#else
#   error Unsupported architecture (neither 64- nor 32-bit)
#endif
        new_substr = (phri_as_substr_t*)malloc(n_objs * sizeof(phri_as_substr_t));
        if ( ! new_substr ) CRITICAL(ENOMEM, "Failed to allocate substring pool");
        
        /* Link all the objects via the text field */
        while ( n_objs-- ) {
            new_substr->text = (const char*)__phri_as_substr_pool;
            __phri_as_substr_pool = new_substr;
            new_substr++;
        }
        /* __phri_as_substr_pool points to the last substr object we just
           allocated, and its text field links to the rest of them */
    }
    
    /* Pop the head of the list as our next-allocated substr object: */
    new_substr = __phri_as_substr_pool;
    __phri_as_substr_pool = (phri_as_substr_t*)__phri_as_substr_pool->text;
    return new_substr;
}

static
void
__phri_as_substr_dealloc(
    phri_as_substr_t    *the_substr
)
{
    the_substr->text = (const char*)__phri_as_substr_pool;
    __phri_as_substr_pool = the_substr;
}

//

/**
 * A mutable sequence of characters
 * Mutable strings can be modified.  Additional API entries are present to facilitate these
 * changes — changes should never be made to immutable strings' character arrays from outside!
 *
 * Mutable string objects set the \ref kphri_as_str_flag_is_mutable flag in their flag bits.
 */
typedef struct {
    phri_as_obj_t       base;           /*!< base object fields */
    unsigned int        length;         /*!< the number of characters in the string */
    char                *text;          /*!< pointer to the externally-allocated array of characters */
    unsigned int        capacity;       /*!< the size of the allocated region of memory for character data */
} phri_as_mutable_str_t;

//

phri_as_obj_ref
__phri_as_str_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_str_t       *str_obj = (phri_as_str_t*)an_obj;
    
    str_obj->length = 0;
    str_obj->text = (const char*)((void*)an_obj + phri_as_class_addl_bytes_offset(__phri_as_str_class_id));
    return an_obj;
}

//

void
__phri_as_str_finalize(
    phri_as_obj_ref     an_obj
)
{
    if ( phri_as_obj_get_flag(an_obj, kphri_as_str_flag_is_substr) ) {
        phri_as_substr_t    *substr_obj = (phri_as_substr_t*)an_obj;
        
        phri_as_obj_release(substr_obj->parent_str);
        __phri_as_substr_dealloc(substr_obj);
    }
    else if ( phri_as_obj_get_flag(an_obj, kphri_as_str_flag_is_mutable) ) {
        phri_as_mutable_str_t   *mstr_obj = (phri_as_mutable_str_t*)an_obj;
        
        if ( mstr_obj->text ) free((void*)mstr_obj->text);
    }
}

//

phri_as_obj_ref
__phri_as_str_copy(
    phri_as_obj_ref     an_obj
)
{
    phri_as_str_t       *str_obj = (phri_as_str_t*)an_obj;
    
    return (phri_as_obj_ref)phri_as_str_create_with_chars(str_obj->text, str_obj->length);
}

//

bool
__phri_as_str_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_str_t       *str_obj = (phri_as_str_t*)an_obj,
                        *other_str_obj = (phri_as_str_t*)other_obj;
    
    if ( str_obj->length == other_str_obj->length ) {
        return (memcmp(str_obj->text, other_str_obj->text, str_obj->length) == 0) ? true : false;
    }
    return false;
}

//

phri_as_hashcode_t
__phri_as_str_hashcode(
    phri_as_obj_ref     an_obj
)
{
    phri_as_str_t       *str_obj = (phri_as_str_t*)an_obj;
    
    if ( str_obj->length ) return phri_as_hash_bytes(str_obj->text, str_obj->length);
    return (phri_as_hashcode_t)0ULL;
}

//

void
__phri_as_str_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_str_t       *str_obj = (phri_as_str_t*)an_obj;
    
    fprintf(stream, "\"%.*s\"", str_obj->length, str_obj->length ? str_obj->text : "");
}

//

phri_as_class_t __phri_as_class_str = {
        .version = 0,
        .name = "string",
        .base_addl_bytes = sizeof(phri_as_str_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_str_init,
            .finalize = __phri_as_str_finalize,
            .copy = __phri_as_str_copy,
            .equal = __phri_as_str_equal,
            .hashcode = __phri_as_str_hashcode,
            .summary = __phri_as_str_summary
        }
    };

//

static phri_as_str_t __phri_as_null_str = {
        .base.class_id = 0,
        .base.flags = kphi_as_obj_flag_is_constant,
        .base.refcount = 1,
        .text = "",
        .length = 0 };

//

__attribute__((constructor))
void
__phri_as_str_class_init(void)
{
}

//
////
//

phri_as_str_ref
phri_as_str_create_mutable(void)
{
    phri_as_mutable_str_t   *new_str = (phri_as_mutable_str_t*)phri_as_class_alloc(__phri_as_str_class_id,
                                            sizeof(phri_as_mutable_str_t) - sizeof(phri_as_str_t));
    if ( new_str ) {
        new_str->text = NULL;
        new_str->length = new_str->capacity = 0;
        phri_as_obj_set_flag(new_str, kphri_as_str_flag_is_mutable);
    }
    return (phri_as_str_ref)new_str;
}

//

phri_as_str_ref
__phri_as_str_create_cstr_wrapper(
    const char      *cstr
)
{
    unsigned int    cstr_len = strlen(cstr);
    phri_as_str_t   *new_str = &__phri_as_null_str;
    
    if ( cstr_len ) {
        new_str = (phri_as_str_t*)phri_as_class_alloc(__phri_as_str_class_id, 0);
        if ( new_str ) {
            new_str->text = cstr;
            new_str->length = cstr_len;
            phri_as_obj_set_flag(new_str, kphi_as_obj_flag_is_constant);
        }
    }
    return new_str;
}

//

phri_as_str_ref
phri_as_str_create_with_cstr(
    const char      *cstr
)
{
    return phri_as_str_create_with_chars(cstr, strlen(cstr));
}

//

phri_as_str_ref
phri_as_str_create_with_chars(
    const char      *chars,
    unsigned int    n_chars
)
{
    if ( n_chars ) {
        phri_as_str_t   *new_str = (phri_as_str_t*)phri_as_class_alloc(__phri_as_str_class_id, n_chars);
        
        if ( new_str ) {
            memcpy((char*)new_str->text, chars, n_chars);
            new_str->length = n_chars;
        }
        return new_str;
    }
    return &__phri_as_null_str;
}

//

phri_as_str_ref
phri_as_str_create_with_format(
    const char * restrict   fmt,
    ...
)
{
    phri_as_str_t           *new_str;
    va_list                 argv;
    
    va_start(argv, fmt);
    new_str = phri_as_str_create_with_vformat(fmt, argv);
    va_end(argv);
    return new_str;
}

//

phri_as_str_ref
phri_as_str_create_with_vformat(
    const char * restrict   fmt,
    va_list                 argv
)
{
    va_list                 argv_copy;
    unsigned int            n_chars;
    
    va_copy(argv_copy, argv);
    n_chars = vsnprintf(NULL, 0, fmt, argv_copy);
    va_end(argv_copy);
    
    if ( n_chars ) {
        phri_as_str_t   *new_str = (phri_as_str_t*)phri_as_class_alloc(__phri_as_str_class_id, n_chars);
        
        if ( new_str ) new_str->length = vsnprintf((char*)new_str->text, n_chars, fmt, argv);
        return new_str;
    }
    return &__phri_as_null_str;
}

//

phri_as_str_ref
phri_as_str_create_substr(
    phri_as_str_ref     str,
    phri_as_range_t     range
)
{
    if ( range.length && (range.location < str->length) ) {
        phri_as_substr_t    *new_substr;
        
        if ( phri_as_range_max(range) > str->length ) range.length = str->length - range.location;
        new_substr = __phri_as_substr_alloc();
        if ( new_substr ) {
            new_substr = (phri_as_substr_t*)phri_as_obj_init(__phri_as_str_class_id, new_substr);
            phri_as_obj_set_flag(new_substr, kphi_as_obj_flag_is_not_alloced);
            new_substr->parent_str = phri_as_obj_retain((phri_as_obj_ref)str);
            new_substr->text = str->text + range.location;
            new_substr->length = range.length;
        }
        return (phri_as_str_ref)new_substr;
    }
    return &__phri_as_null_str;

}

//

unsigned int
phri_as_str_length(
    phri_as_str_ref     str
)
{
    return str->length;
}

//

char
phri_as_str_char_at_index(
    phri_as_str_ref     str,
    unsigned int        idx
)
{
    return str->text[idx];
}

//

const char*
phri_as_str_charptr(
    phri_as_str_ref     str
)
{
    return str->text;
}

//

unsigned int
phri_as_str_get_chars(
    phri_as_str_ref     str,
    char                *extbuffer,
    unsigned int        extbuffer_len
)
{
    return phri_as_str_get_chars_in_range(str, extbuffer, extbuffer_len, phri_as_range_make(0, str->length));
}

//

unsigned int
phri_as_str_get_chars_in_range(
    phri_as_str_ref     str,
    char                *extbuffer,
    unsigned int        extbuffer_len,
    phri_as_range_t     range
)
{
    unsigned int        n_copied = 0;
    
    if ( range.length && (range.location < str->length) ) {
        if ( phri_as_range_max(range) > str->length ) range.length = str->length - range.location;
        n_copied = ( range.length > extbuffer_len ) ? extbuffer_len : range.length;
        
        memcpy(extbuffer, str->text + range.location, n_copied);
        if ( n_copied < extbuffer_len ) extbuffer[n_copied] = '\0';
    }
    return n_copied;
}

//

phri_as_str_ref
phri_as_str_copy(
    phri_as_str_ref     str
)
{
    return (phri_as_str_ref)phri_as_obj_copy((phri_as_obj_ref)str);
}

//

phri_as_str_ref
phri_as_str_copy_range(
    phri_as_str_ref     str,
    phri_as_range_t     range
)
{
    if ( range.length && (range.location < str->length) ) {
        if ( phri_as_range_max(range) > str->length ) range.length = str->length - range.location;
        return phri_as_str_create_with_chars(str->text + range.location, range.length);
    }
    return &__phri_as_null_str;
}

//

phri_comparison_result_t
phri_as_str_compare(
    phri_as_str_ref     str,
    bool                no_case,
    phri_as_str_ref     other_str
)
{
    return phri_as_str_compare_chars(str, no_case, other_str->text, other_str->length);
}

//

phri_comparison_result_t
phri_as_str_compare_cstr(
    phri_as_str_ref     str,
    bool                no_case,
    const char          *cstr
)
{
    return phri_as_str_compare_chars(str, no_case, cstr, cstr ? strlen(cstr) : 0);
}

//

phri_comparison_result_t
phri_as_str_compare_chars(
    phri_as_str_ref     str,
    bool                no_case,
    const char          *chars,
    unsigned int        n_chars
)
{
    unsigned int        min_len = (str->length <= n_chars) ? str->length : n_chars;
    
    if ( min_len == 0 ) {
        if ( str->length ) return kphri_ordered_descending;
        if ( n_chars ) return kphri_ordered_ascending;
    } else {
        int                 cmp_result = no_case ? 
                                            strncasecmp(str->text, chars, min_len) :
                                            strncmp(str->text, chars, min_len);
    
        if ( cmp_result == 0 ) {
            if ( str->length < n_chars ) return kphri_ordered_ascending;
            if ( str->length > n_chars ) return kphri_ordered_descending;
        } else {
            return (cmp_result > 0) ? kphri_ordered_descending : kphri_ordered_ascending;
        }
    }
    return kphri_ordered_same;
}

//

phri_comparison_result_t
phri_as_str_range_compare(
    phri_as_str_ref     str,
    phri_as_range_t     range,
    bool                no_case,
    phri_as_str_ref     other_str
)
{
    return phri_as_str_range_compare_chars(str, range, no_case, other_str->text, other_str->length);
}

//

phri_comparison_result_t
phri_as_str_range_compare_cstr(
    phri_as_str_ref     str,
    phri_as_range_t     range,
    bool                no_case,
    const char          *cstr
)
{
    return phri_as_str_range_compare_chars(str, range, no_case, cstr, cstr ? strlen(cstr) : 0);
}

//

phri_comparison_result_t
phri_as_str_range_compare_chars(
    phri_as_str_ref     str,
    phri_as_range_t     range,
    bool                no_case,
    const char          *chars,
    unsigned int        n_chars
)
{
    unsigned int        min_len;
    int                 cmp_result;
    
    if ( range.length == 0 ) return false;
    if ( range.location + range.length > str->length )
        range.length = str->length - range.location;
        
    min_len = (range.length <= n_chars) ? range.length : n_chars;
    cmp_result = no_case ?
                    strncasecmp(str->text + range.location, chars, min_len) :
                    strncmp(str->text + range.location, chars, min_len);
    
    if ( cmp_result == 0 ) {
        if ( range.length < n_chars ) return kphri_ordered_ascending;
        if ( range.length > n_chars ) return kphri_ordered_descending;
    } else {
        return (cmp_result > 0) ? kphri_ordered_descending : kphri_ordered_ascending;
    
    }
    return kphri_ordered_same;
}

//

phri_as_range_t
phri_as_str_range_of_charset(
    phri_as_str_ref     str,
    const char          *charset,
    phri_as_range_t     range
)
{
    if ( range.length && range.location < str->length ) {
        const char      *s = str->text + range.location;
        unsigned int    i = range.location, i_max = range.location + range.length;
        
        if ( i_max > str->length ) i_max = str->length;
        
        while ( i < i_max ) {
            if ( ! strchr(charset, *s) ) break;
            i++, s++;
        }
        if ( i > range.location )
            return phri_as_range_make(range.location, i_max - range.location);
    }
    return phri_as_empty_range;
}

//

phri_as_range_t
phri_as_str_range_of_ctype(
    phri_as_str_ref         str,
    phri_as_str_ctype_fn    test_fn,
    phri_as_range_t         range
)
{
    if ( range.length && range.location < str->length ) {
        const char      *s = str->text + range.location;
        unsigned int    i = range.location, i_max = range.location + range.length;
        
        if ( i_max > str->length ) i_max = str->length;
        
        while ( i < i_max ) {
            if ( ! test_fn(*s) ) break;
            i++, s++;
        }
        if ( i > range.location )
            return phri_as_range_make(range.location, i - range.location);
    }
    return phri_as_empty_range;
}

//

phri_as_str_ref
phri_as_str_create_with_xform(
    phri_as_str_ref         str,
    phri_as_str_xform_fn    xform
)
{
    if ( str->length ) {
        phri_as_str_t   *new_str = (phri_as_str_t*)phri_as_class_alloc(__phri_as_str_class_id, str->length);
        
        if ( new_str ) {
            unsigned int    n = str->length;
            const char      *s = str->text;
            char            *d = (char*)new_str->text;
            
            new_str->length = n;
            while ( n-- ) *d++ = xform(*s++);
        }
        return new_str;
    }
    return &__phri_as_null_str;
}

//

static unsigned int __phri_as_mutable_capacities[] = {
                                23,
                                43,
                                67,
                                89,
                                109,
                                139,
                                167,
                                193,
                                227,
                                251,
                                277,
                                311,
                                347,
                                373,
                                401,
                                433,
                                461,
                                491,
                                523,
                                569,
                                599,
                                619,
                                653,
                                683,
                                727,
                                757,
                                797,
                                827,
                                859,
                                887,
                                937,
                                971,
                                1009,
                                1033,
                                1063,
                                1097,
                                1129,
                                1181,
                                1217,
                                1249,
                                1289,
                                1307,
                                1367,
                                1423,
                                1447,
                                1481,
                                1499,
                                1549,
                                1579,
                                1609,
                                1637,
                                1693,
                                1723,
                                1759,
                                1801,
                                1861,
                                1879,
                                1931,
                                1979,
                                2003,
                                2039,
                                2083,
                                2113,
                                2143,
                                2207,
                                2243,
                                2281,
                                2311,
                                2351,
                                2383,
                                2417,
                                2459,
                                2521,
                                2551,
                                2609,
                                2657,
                                2683,
                                2707,
                                2731,
                                2777,
                                2803,
                                2851,
                                2897,
                                2939,
                                2971,
                                3023,
                                3067,
                                3119,
                                3169,
                                3209,
                                3253,
                                3301,
                                3329,
                                3361,
                                3407,
                                3461,
                                3499,
                                3533,
                                3559,
                                3607,
                                3637,
                                3677,
                                3719,
                                3767,
                                3803,
                                3851,
                                3889,
                                3923,
                                3967,
                                4013,
                                4051,
                                4096,
                                0 };
                            

static
bool
__phri_as_mutable_grow(
    phri_as_mutable_str_t   *mstr,
    unsigned int            delta
)
{
    unsigned int            new_capacity = mstr->capacity + delta;
    unsigned int            i = 0;
    char                    *newptr;
    
    while ( __phri_as_mutable_capacities[i] && __phri_as_mutable_capacities[i] < new_capacity ) i++;
    if ( ! __phri_as_mutable_capacities[i] ) {
        new_capacity = (new_capacity + 4096) / 4096;
        new_capacity *= 4096;
    } else {
        new_capacity = __phri_as_mutable_capacities[i];
    }
    
    newptr = (char*)realloc((void*)mstr->text, new_capacity);
    if ( newptr ) {
        mstr->text = newptr;
        mstr->capacity = new_capacity;
        return true;
    }
    return false;
}

//

unsigned int
phri_as_mutable_str_append_str(
    phri_as_str_ref     str,
    phri_as_str_ref     other_str
)
{
    return phri_as_mutable_str_append_chars(str, other_str->text, other_str->length);
}

//

unsigned int
phri_as_mutable_str_append_cstr(
    phri_as_str_ref     str,
    const char          *cstr
)
{
    return phri_as_mutable_str_append_chars(str, cstr, strlen(cstr));
}

//

unsigned int
phri_as_mutable_str_append_chars(
    phri_as_str_ref     str,
    const char          *chars,
    unsigned int        n_chars
)
{
    if ( phri_as_obj_get_flag(str, kphri_as_str_flag_is_mutable) && n_chars ) {
        phri_as_mutable_str_t   *mstr = (phri_as_mutable_str_t*)str;
        
        if ( mstr->length + n_chars > mstr->capacity ) {
            if ( ! __phri_as_mutable_grow(mstr, mstr->length + n_chars) ) return 0UL;
        }
        memcpy(mstr->text + str->length, chars, n_chars);
        mstr->length += n_chars;
        return n_chars;
    }
    return 0UL;
}

//

bool
phri_as_mutable_str_append_lines_from_file(
    phri_as_str_ref     str,
    FILE                *fptr,
    unsigned int        *out_n_chars,
    unsigned int        *out_n_lines
)
{
    bool                rc = false;
    
    if ( phri_as_obj_get_flag(str, kphri_as_str_flag_is_mutable) ) {
        phri_as_mutable_str_t   *mstr = (phri_as_mutable_str_t*)str;
        char                    *s = mstr->text + mstr->length;
        unsigned int            n_chars = 0, n_lines = 0,
                                l = mstr->capacity - mstr->length;
        int                     c = '!';
        
fill_buffer:
        while ( l && ! feof(fptr) ) {
            c = fgetc(fptr);
            if ( (c == '\n') || (c == EOF) ) {
                n_lines++;
                break;
            }
            *s++ = c, l--, n_chars++, mstr->length++;
        }
        if ( (l == 0) && (! feof(fptr) && (c != '\n') && (c != EOF)) ) {
            if ( ! __phri_as_mutable_grow(mstr, mstr->capacity + 64) ) {
                if ( out_n_chars ) *out_n_chars = n_chars;
                if ( out_n_lines ) *out_n_lines = n_lines;
                return true;
            }
            s = mstr->text + mstr->length;
            l = mstr->capacity - mstr->length;
            goto fill_buffer;
        }
        
        /* Check the end of the line for a continuation character: */
        l = mstr->length;
        while ( l && isspace(*--s) ) l--, n_chars--;
        if ( *s == '\\' ) {
            /* Adjust and go back for another line: */
            mstr->length = l - 1;
            n_chars--;
            if ( ! feof(fptr) ) {
                l = mstr->capacity - l;
                goto fill_buffer;
            }
        }
        
        if ( out_n_chars ) *out_n_chars = n_chars;
        if ( out_n_lines ) *out_n_lines = n_lines;
        return true;
    }
    return rc;
}

//

void
phri_as_mutable_str_delete_all(
    phri_as_str_ref     str
)
{
    if ( phri_as_obj_get_flag(str, kphri_as_str_flag_is_mutable) && str->length ) str->length = 0;
}

//

void
phri_as_mutable_str_delete_range(
    phri_as_str_ref     str,
    phri_as_range_t     range
)
{
    if ( phri_as_obj_get_flag(str, kphri_as_str_flag_is_mutable) && (range.location < str->length) ) {
        phri_as_mutable_str_t   *mstr = (phri_as_mutable_str_t*)str;
        unsigned int            l = phri_as_range_max(range);
        
        if ( l >= mstr->length ) {
            mstr->length = range.location;
        } else {
            char            *s = mstr->text + range.location;
            
            memmove(s, s + l, (mstr->length - l));
            mstr->length -= range.length;
        }
    }
}

//

void
phri_as_mutable_str_trim_ctype(
    phri_as_str_ref         str,
    phri_as_str_ctype_fn    test_fn
)
{
    if ( phri_as_obj_get_flag(str, kphri_as_str_flag_is_mutable) ) {
        phri_as_mutable_str_t   *mstr = (phri_as_mutable_str_t*)str;
        char                    *s = mstr->text + str->length;
        unsigned int            l = str->length;
        
        /* Trim matching characters off the end of the string: */
        while ( l-- ) {
            if ( ! test_fn(*s--) ) break;
            mstr->length--;
        }
        
        /* Now locate the first non-matching character from the start: */
        s = mstr->text, l = 0;
        while ( l < mstr->length ) {
            if ( ! test_fn(*s) ) break;
            s++, l++;
        }
        
        /* If l == 0, we're done; otherwise, shift the existing characters
           down: */
        if ( l > 0 ) {
            if ( l < mstr->length ) memmove(mstr->text, (void*)s, (mstr->length - l));
            mstr->length -= l;
        }
    }
}

//

void
phri_as_mutable_str_apply_xform(
    phri_as_str_ref         str,
    phri_as_str_xform_fn    xform
)
{
    if ( phri_as_obj_get_flag(str, kphri_as_str_flag_is_mutable) ) {
        phri_as_mutable_str_t   *mstr = (phri_as_mutable_str_t*)str;
        char                    *s = mstr->text;
        unsigned int            l = mstr->length;
        
        while ( l-- ) {
            *s = xform(*s);
            s++;
        }
    }
}

//

phri_as_hashcode_t
phri_as_str_hash_with_xform(
    phri_as_str_ref         str,
    phri_as_str_xform_fn    xform
)
{
    if ( str->length ) {
        char                buffer[8];
        const char          *s = str->text;
        unsigned int        n = str->length;
        
        /* Returns the basis value for hashing: */
        phri_as_hashcode_t  hc = phri_as_hash_bytes(NULL, 0);
        
        while ( n > 8 ) {
            buffer[0] = xform(*s++), buffer[1] = xform(*s++), buffer[2] = xform(*s++), buffer[3] = xform(*s++),
            buffer[4] = xform(*s++), buffer[5] = xform(*s++), buffer[6] = xform(*s++), buffer[7] = xform(*s++);
            hc = phri_as_hash_bytes_cont(hc, buffer, 8), n-= 8;
        }
        while ( n > 4 ) {
            buffer[0] = xform(*s++), buffer[1] = xform(*s++), buffer[2] = xform(*s++), buffer[3] = xform(*s++);
            hc = phri_as_hash_bytes_cont(hc, buffer, 4), n-= 4;
        }
        while ( n > 2 ) {
            buffer[0] = xform(*s++), buffer[1] = xform(*s++);
            hc = phri_as_hash_bytes_cont(hc, buffer, 2), n-= 2;
        }
        while ( n ) {
            buffer[0] = xform(*s++);
            hc = phri_as_hash_bytes_cont(hc, buffer, 1), n--;
        }
        return hc;
    }
    return (phri_as_hashcode_t)0ULL;
}

//

void
phri_as_str_init_iter(
    phri_as_str_ref     str,
    phri_as_range_t     range,
    phri_as_str_iter_t  *str_iter
)
{
    if ( range.location > str->length ) range.location = str->length;
    if ( phri_as_range_max(range) > str->length ) range.length = str->length - range.location;
    
    str_iter->text_ptr = str->text + range.location;
    str_iter->length = range.length;
    str_iter->n_scanned = 0;
    if ( range.length ) {
        str_iter->prev_char = '\0';
        str_iter->cur_char = *str_iter->text_ptr++;
        str_iter->length--, str_iter->n_scanned++;
    } else {
        str_iter->prev_char = str_iter->cur_char = '\0';
    }
}

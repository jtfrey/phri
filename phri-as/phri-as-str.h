
#ifndef __PHRI_AS_STR_H__
#define __PHRI_AS_STR_H__

#include "phri-as-range.h"
#include "phri-as-class.h"

/**
 * Type of a reference to a string
 */
typedef struct phri_as_str * phri_as_str_ref;

/**
 * Get the class id used by string objects
 */
phri_as_class_id_t phri_as_str_get_type_id(void);

/**
 * Create a string object that copies a C string
 * A new string object is created matching the length of \p cstr and the contents of
 * \p cstr are copied into it.
 * @param cstr          A NUL-terminated C string
 * @return              A string object containing a copy of \p cstr, or NULL on error.
 */
phri_as_str_ref phri_as_str_create_with_cstr(const char *cstr);

/**
 * Create a string object that copies a sequence of characters
 * A new string object is created matching the \p n_chars argument and that many bytes
 * at \p chars are copied into it -- even if the sequence at \p chars contains NUL
 * characters.
 * @param chars         A sequence of characters (bytes)
 * @param n_chars       The number of characters in the sequence at \p chars
 * @return              A string object containing a copy of the character data, or
 *                      NULL on error.
 */
phri_as_str_ref phri_as_str_create_with_chars(const char *chars, unsigned int n_chars);

/**
 * Create a string object using a printf-style format string
 * A new string object is created using the \p fmt string to convert additional arguments
 * to character data.
 *
 * This is a convenience function that calls \ref phri_as_str_create_with_vformat() with
 * a va_list of arguments passed to it.
 * @param fmt           A NUL-terminated C string containing a printf-style format
 * @return              A string object containing a copy of \p cstr, or NULL on error.
 */
phri_as_str_ref phri_as_str_create_with_format(const char * restrict fmt, ...);
phri_as_str_ref phri_as_str_create_with_vformat(const char * restrict fmt, va_list argv);

phri_as_str_ref phri_as_str_create_substr(phri_as_str_ref str, phri_as_range_t range);

phri_as_str_ref phri_as_str_copy(phri_as_str_ref str);
phri_as_str_ref phri_as_str_copy_range(phri_as_str_ref str, phri_as_range_t range);

unsigned int phri_as_str_length(phri_as_str_ref str);
char phri_as_str_char_at_index(phri_as_str_ref str, unsigned int idx);
const char* phri_as_str_charptr(phri_as_str_ref str);

unsigned int phri_as_str_get_chars(phri_as_str_ref str, char *extbuffer, unsigned int extbuffer_len);
unsigned int phri_as_str_get_chars_in_range(phri_as_str_ref str, char *extbuffer, unsigned int extbuffer_len, phri_as_range_t range);

phri_comparison_result_t phri_as_str_compare(phri_as_str_ref str, bool no_case, phri_as_str_ref other_str);
phri_comparison_result_t phri_as_str_compare_cstr(phri_as_str_ref str, bool no_case, const char *cstr);
phri_comparison_result_t phri_as_str_compare_chars(phri_as_str_ref str, bool no_case, const char *chars, unsigned int n_chars);

phri_comparison_result_t phri_as_str_range_compare(phri_as_str_ref str, phri_as_range_t range, bool no_case, phri_as_str_ref other_str);
phri_comparison_result_t phri_as_str_range_compare_cstr(phri_as_str_ref str, phri_as_range_t range, bool no_case, const char *cstr);
phri_comparison_result_t phri_as_str_range_compare_chars(phri_as_str_ref str, phri_as_range_t range, bool no_case, const char *chars, unsigned int n_chars);

phri_as_range_t phri_as_str_range_of_charset(phri_as_str_ref str, const char *charset, phri_as_range_t range);

typedef int (*phri_as_str_ctype_fn)(int c);

phri_as_range_t phri_as_str_range_of_ctype(phri_as_str_ref str, phri_as_str_ctype_fn test_fn, phri_as_range_t in_range);

typedef int (*phri_as_str_xform_fn)(int c);

phri_as_str_ref phri_as_str_create_with_xform(phri_as_str_ref str, phri_as_str_xform_fn xform);
phri_as_hashcode_t phri_as_str_hash_with_xform(phri_as_str_ref str, phri_as_str_xform_fn xform);


phri_as_str_ref phri_as_str_create_mutable(void);

unsigned int phri_as_mutable_str_append_str(phri_as_str_ref str, phri_as_str_ref other_str);
unsigned int phri_as_mutable_str_append_cstr(phri_as_str_ref str, const char *cstr);
unsigned int phri_as_mutable_str_append_chars(phri_as_str_ref str, const char *chars, unsigned int n_chars);

bool phri_as_mutable_str_append_lines_from_file(phri_as_str_ref str, FILE *fptr, unsigned int *out_n_chars, unsigned int *out_n_lines);

void phri_as_mutable_str_delete_all(phri_as_str_ref str);
void phri_as_mutable_str_delete_range(phri_as_str_ref str, phri_as_range_t range);

void phri_as_mutable_str_trim_ctype(phri_as_str_ref str, phri_as_str_ctype_fn test_fn);

void phri_as_mutable_str_apply_xform(phri_as_str_ref str, phri_as_str_xform_fn xform);


typedef struct {
    char            prev_char;
    char            cur_char;
    const char      *text_ptr;
    unsigned int    length;
    unsigned int    n_scanned;
} phri_as_str_iter_t;


void phri_as_str_init_iter(phri_as_str_ref str, phri_as_range_t range, phri_as_str_iter_t *str_iter);


#define phri_as_str_iter_next(S_ITER)     ( (S_ITER).length ? \
                                            ( (S_ITER).length--, (S_ITER).n_scanned++, (S_ITER).prev_char = (S_ITER).cur_char, \
                                              (S_ITER).cur_char = *((S_ITER).text_ptr++) ) : \
                                            ( (S_ITER).cur_char = '\0' ))

#define phri_as_str_iter_peek(S_ITER)     ( (S_ITER).length ? \
                                            ( *((S_ITER).text_ptr) ) : \
                                            ( '\0' ))

#define phri_as_str_iter_peek_n(S_ITER, N) ((S_ITER).length >= (N) ? \
                                            ( *((S_ITER).text_ptr + (N) - 1) ) : \
                                            ( '\0' ))
                                            

typedef struct { 
    uint32_t            base;
    unsigned int        length;
    const char          *cstr_const;
} phri_as_str_onstack_t;


#define PHRI_AS_STR_STATICINIT(S)   { .base = 0b10000000000000000000000100000000, .length = sizeof((S)) - 1, .cstr_const = (S) }
#define PHRI_AS_STR_ONSTACK(V, S)   phri_as_str_const_t __ ## V = PHRI_AS_STR_STATICINIT(S); phri_as_str_ref V = (phri_as_str_ref)&__ ## V

#include "phri-as-hashtable-private.h"
#define PHRI_AS_STR_CONST(S)     __phri_as_str_const_get(S)

#endif /* __PHRI_AS_STR_H__ */

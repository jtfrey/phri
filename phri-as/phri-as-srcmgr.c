
#include "phri-as-srcmgr.h"
#include "phri-as-class-private.h"
#include "phri-as-number.h"
#include "phri-as-token.h"
#include "phri-as-expr.h"
#include "phri-as-rsvdword.h"
#include "phri-as-logging.h"

//

static phri_as_class_id_t __phri_as_srcline_class_id = -1;

phri_as_class_id_t
phri_as_srcline_get_type_id(void)
{   return __phri_as_srcline_class_id;

}

//

static phri_as_class_id_t __phri_as_srcmgr_class_id = -1;

phri_as_class_id_t
phri_as_srcmgr_get_type_id(void)
{   return __phri_as_srcmgr_class_id;

}

//

enum {
    kphri_as_srcline_flag_is_memaddr_set    = 1 << 0,
    kphri_as_srcline_flag_is_resolved       = 1 << 1
};

//

/**
 * A single tokenized instruction
 * On a 64-bit architecture this struct is 40 bytes in size, so a 4 KiB
 * chunk of memory contains 102 of them plus 16 bytes.
 *
 * On a 32-bit architecture this struct is 28 bytes in size, so a 4 KiB
 * chunk of memory contains 146 of them plus 8 bytes.
 *
 * Since we will need many of these objects when tokenizing and parsing
 * source files, they will be allocated as a large group — a page of them.
 */
typedef struct phri_as_srcline {
    phri_as_obj_t           base;           /*!< baseline object fields */
    uint32_t                lineno;         /*!< line in the source file */
    uint32_t                memaddr;        /*!< base address at which this source line will
                                                 assemble */
    uint32_t                size;           /*!< size in bytes of the binary code produced by this
                                                 source line */
    unsigned int            n_fields;       /*!< number of field separators in the instruction array
                                                 plus 1 -- unless there are no operands, then 0 */
    phri_as_str_ref         label;          /*!< if the source line has a label, it appears here
                                                 rather than as an instruction token */
    phri_as_array_ref       instruction;    /*!< array of tokens appearing after label */
    phri_as_str_ref         srcfile;        /*!< name of the source file */
} phri_as_srcline_t;

//

phri_as_obj_ref
__phri_as_srcline_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_srcline_t   *srcline_obj = (phri_as_srcline_t*)an_obj;
    
    phri_as_obj_set_flag(an_obj, kphi_as_obj_flag_is_not_alloced);
    srcline_obj->lineno = srcline_obj->memaddr = srcline_obj->size = 0UL;
    srcline_obj->label = NULL;
    srcline_obj->instruction = phri_as_array_create(&phri_as_obj_array_item_fns, 3, false);
    srcline_obj->srcfile = NULL;
    return an_obj;
}

//

void
__phri_as_srcline_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_srcline_t   *srcline_obj = (phri_as_srcline_t*)an_obj;
    
    if ( srcline_obj->instruction ) phri_as_obj_release(srcline_obj->instruction);
}

//

phri_as_obj_ref
__phri_as_srcline_copy(
    phri_as_obj_ref     an_obj
)
{
    return NULL;
}

//

bool
__phri_as_srcline_equal(
    phri_as_obj_ref     an_obj,
    phri_as_obj_ref     other_obj
)
{
    phri_as_srcline_t   *srcline_obj = (phri_as_srcline_t*)an_obj;
    phri_as_srcline_t   *other_srcline_obj = (phri_as_srcline_t*)other_obj;
    
    /* Same file, same line? */
    if ( phri_as_obj_equal(srcline_obj->srcfile, other_srcline_obj->srcfile) && (srcline_obj->lineno == other_srcline_obj->lineno) ) return true;
    
    return false;
}

//

void
__phri_as_srcline_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_srcline_t   *srcline_obj = (phri_as_srcline_t*)an_obj;
    
    if ( srcline_obj->srcfile ) {
        fprintf(stream, " [%.*s:%u]",
                phri_as_str_length(srcline_obj->srcfile),
                phri_as_str_charptr(srcline_obj->srcfile),
                srcline_obj->lineno);
    }
    if ( phri_as_obj_get_flag(an_obj, kphri_as_srcline_flag_is_memaddr_set) ) {
        fprintf(stream, " @0x%X", srcline_obj->memaddr);
        if ( phri_as_obj_get_flag(an_obj, kphri_as_srcline_flag_is_resolved) ) {
            fprintf(stream, ":0x%X", srcline_obj->memaddr + srcline_obj->size - 1);
        }
    }
    if ( srcline_obj->label ) {
        fprintf(stream, " %.*s",
                phri_as_str_length(srcline_obj->label),
                phri_as_str_charptr(srcline_obj->label));
    }
    fprintf(stream, " [n_fields=%u] ", srcline_obj->n_fields);
    if ( phri_as_array_length(srcline_obj->instruction) ) {
        phri_as_obj_summary(srcline_obj->instruction, stream);
    }
}

//

static phri_as_class_t __phri_as_class_srcline = {
        .version = -1,
        .name = "srcline",
        .base_addl_bytes = sizeof(phri_as_srcline_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_srcline_init,
            .finalize = __phri_as_srcline_finalize,
            .copy = __phri_as_srcline_copy,
            .equal = __phri_as_srcline_equal,
            .hashcode = NULL,
            .summary = __phri_as_srcline_summary
        }
    };

//

__attribute__((constructor))
void
__phri_as_srcline_class_init(void)
{
    __phri_as_srcline_class_id = phri_as_class_register(&__phri_as_class_srcline);
    fprintf(stderr, "INFO:  Registered srcline class = %u.\n", __phri_as_srcline_class_id);
}

//
////
//

#if INTPTR_MAX == INT64_MAX

    #define PHRI_AS_N_SRCLINE_PER_CHUNK      102
    
    typedef struct phri_as_srcline_chunk {
        struct phri_as_srcline_chunk    *link;
        uint32_t                        page_no;
        uint32_t                        n_avail;
        phri_as_srcline_t               lines[PHRI_AS_N_SRCLINE_PER_CHUNK];
    } phri_as_srcline_chunk_t;

#elif INTPTR_MAX == INT32_MAX

    #define PHRI_AS_N_SRCLINE_PER_CHUNK      146
    typedef struct phri_as_srcline_chunk {
        struct phri_as_srcline_chunk    *link;
        uint16_t                        page_no;
        uint16_t                        n_avail;
        phri_as_srcline_t               lines[PHRI_AS_N_SRCLINE_PER_CHUNK];
    } phri_as_srcline_chunk_t;

#else
#   error Unsupported architecture (neither 64- nor 32-bit)
#endif

//

phri_as_srcline_chunk_t*
__phri_as_srcline_chunk_alloc(
    phri_as_srcline_chunk_t *cur_head
)
{
    phri_as_srcline_chunk_t *new_chunk = (phri_as_srcline_chunk_t*)malloc(sizeof(phri_as_srcline_chunk_t));
    
    if ( new_chunk ) {
        new_chunk->link = cur_head;
        new_chunk->page_no = cur_head ? (cur_head->page_no + 1) : 0;
        new_chunk->n_avail = PHRI_AS_N_SRCLINE_PER_CHUNK;
    }
    return new_chunk;
}

//
////
//

typedef struct phri_as_srcmgr {
    phri_as_obj_t           base;           /*!< baseline object fields */
    phri_as_array_ref       srcfiles;       /*!< list of all source filenames */
    phri_as_scope_ref       global;         /*!< the global scoping context for the code */
    phri_as_srcline_chunk_t *chunks;        /*!< chunks from which we'll allocate srcline
                                                 instances */
} phri_as_srcmgr_t;

//

static
phri_as_srcline_t*
__phri_as_srcmgr_alloc_srcline(
    phri_as_srcmgr_t    *the_srcmgr
)
{
    phri_as_srcline_t   *next_line;
    
    if ( the_srcmgr->chunks->n_avail == 0 ) {
        phri_as_srcline_chunk_t *next_chunk = __phri_as_srcline_chunk_alloc(the_srcmgr->chunks);
        
        if ( ! next_chunk ) {
            CRITICAL(ENOMEM, "Failed to allocate additional source line structs");
        }
        the_srcmgr->chunks = next_chunk;
    }
    
    return (phri_as_srcline_t*)phri_as_obj_init(__phri_as_srcline_class_id, &the_srcmgr->chunks->lines[--the_srcmgr->chunks->n_avail]);
}

//

static
void
__phri_as_srcmgr_dealloc_srcline(
    phri_as_srcmgr_t    *the_srcmgr,
    phri_as_srcline_t   *the_srcline
)
{
    if ( the_srcline == &the_srcmgr->chunks->lines[the_srcmgr->chunks->n_avail] ) {
        phri_as_obj_release(the_srcline);
        the_srcmgr->chunks->n_avail++;
    }
}

//

phri_as_obj_ref
__phri_as_srcmgr_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_srcmgr_t    *srcmgr_obj = (phri_as_srcmgr_t*)an_obj;
    
    srcmgr_obj->srcfiles = phri_as_array_create(&phri_as_obj_array_item_fns, 0, false);
    srcmgr_obj->chunks = __phri_as_srcline_chunk_alloc(NULL);
    
    /* Let the *_create_* function allocate the global scope since it will know
       what flags to use */
    srcmgr_obj->global = NULL;
    return an_obj;
}

//

void
__phri_as_srcmgr_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_srcmgr_t    *srcmgr_obj = (phri_as_srcmgr_t*)an_obj;
    phri_as_srcline_chunk_t *chunks = srcmgr_obj->chunks;
    
    while ( chunks ) {
        phri_as_srcline_chunk_t *next = chunks->link;
        
        while ( chunks->n_avail < PHRI_AS_N_SRCLINE_PER_CHUNK ) {
            phri_as_obj_release((phri_as_obj_ref)&chunks->lines[chunks->n_avail++]);
        }
        free((void*)chunks);
        chunks = next;
    }
    if ( srcmgr_obj->srcfiles ) phri_as_obj_release(srcmgr_obj->srcfiles);
    if ( srcmgr_obj->global ) phri_as_obj_release(srcmgr_obj->global);
}

//

phri_as_obj_ref
__phri_as_srcmgr_copy(
    phri_as_obj_ref     an_obj
)
{
    return NULL;
}

//

void
__phri_as_srcmgr_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_srcmgr_t    *srcmgr_obj = (phri_as_srcmgr_t*)an_obj;
    phri_as_srcline_chunk_t *chunks = srcmgr_obj->chunks;
    
    if ( phri_as_array_length(srcmgr_obj->srcfiles) ) {
        fprintf(stream, "\n    srcfiles : ");
        phri_as_obj_summary(srcmgr_obj->srcfiles, stream);
    }
    if ( srcmgr_obj->global ) {
        fprintf(stream, "\n    global scope : ");
        phri_as_obj_summary(srcmgr_obj->global, stream);
    }
    while ( chunks ) {
        unsigned int        i = chunks->n_avail, n_used = PHRI_AS_N_SRCLINE_PER_CHUNK - i;
        
        fprintf(stream, "\n    page %u [%u/%u] : {", chunks->page_no, n_used, (unsigned int)PHRI_AS_N_SRCLINE_PER_CHUNK);
        while ( i < PHRI_AS_N_SRCLINE_PER_CHUNK ) {
            fprintf(stream, "\n        %5u : ", i);
            phri_as_obj_summary((phri_as_obj_ref)&chunks->lines[i++], stream);\
        }
        fprintf(stream, "    }");
        chunks = chunks->link;
    }
}

//

static phri_as_class_t __phri_as_class_srcmgr = {
        .version = -1,
        .name = "srcmgr",
        .base_addl_bytes = sizeof(phri_as_srcmgr_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_srcmgr_init,
            .finalize = __phri_as_srcmgr_finalize,
            .copy = __phri_as_srcmgr_copy,
            .equal = NULL,
            .hashcode = NULL,
            .summary = __phri_as_srcmgr_summary
        }
    };

//

__attribute__((constructor))
void
__phri_as_srcmgr_class_init(void)
{
    __phri_as_srcmgr_class_id = phri_as_class_register(&__phri_as_class_srcmgr);
    fprintf(stderr, "INFO:  Registered srcmgr class = %u.\n", __phri_as_srcmgr_class_id);
}

//
////
//

static
int
__phri_as_srcmgr_section_ctest(
    int     c
)
{
    return ((c == '.') || (c == '_') || isalnum(c)) ? true : false;
}

static inline
bool
__phri_as_srcmgr_is_valid_section_name(
    phri_as_str_ref     section_name
)
{
    unsigned int        section_name_len = phri_as_str_length(section_name);
    
    if ( section_name_len ) {
        char            c = phri_as_str_char_at_index(section_name, 0);
        
        if ( (c == '.') || isalpha(c) ) {
            phri_as_range_t     full_r = phri_as_range_make(1, section_name_len - 1),
                                matched_r = phri_as_str_range_of_ctype(section_name, __phri_as_srcmgr_section_ctest, full_r);
            return phri_as_range_equal(full_r, matched_r);
        }
    }
    return false;
}

//
////
//

phri_as_srcmgr_ref
phri_as_srcmgr_create(
    unsigned int        global_scope_flags
)
{
    phri_as_srcmgr_t    *new_srcmgr = (phri_as_srcmgr_t*)phri_as_class_alloc(__phri_as_srcmgr_class_id, 0);
    
    if ( new_srcmgr ) {
        new_srcmgr->global = phri_as_scope_create_global(global_scope_flags);
    }
    return new_srcmgr;
}

//

static
bool
__phri_as_srcmgr_lexer_str_literal(
    phri_as_str_ref         linebuffer,
    const char              *filename,
    uint32_t                lineno,
    phri_as_range_t         *range
)
{
    unsigned int            idx = range->location, idx_max = phri_as_range_max(*range);
    char                    prev_char = '\0', cur_char = -1,
                            delimiter = phri_as_str_char_at_index(linebuffer, idx++);
    
    /* On entry the delimiter character is at start_idx; we start consuming characters right
       after that. */
    while ( idx < idx_max ) {
        cur_char = phri_as_str_char_at_index(linebuffer, idx);
        if ( cur_char == delimiter ) {
            if ( prev_char != '\\' ) break;
        }
        prev_char = cur_char;
        idx++;
    }
    if ( cur_char != delimiter ) {
        ERRORS(kphri_as_msg_source_lexer, EINVAL, "Unterminated string literal %c %c (%s:%u.%u)", delimiter, cur_char, filename, lineno, idx);
        return false;
    }
    *range = phri_as_range_adjust(*range, (idx - range->location));
    return true;
}

static
bool
__phri_as_srcmgr_lexer_try_number(
    phri_as_str_ref         linebuffer,
    const char              *filename,
    uint32_t                lineno,
    phri_as_range_t         *range
)
{
    unsigned int            idx = range->location, idx_max = phri_as_range_max(*range);
    phri_as_range_t         R = *range, r;
    char                    cur_char;
    bool                    found_base = false;
    
    /* Skip leading whitespace: */
    r = phri_as_str_range_of_ctype(linebuffer, isspace, R);
    if ( ! phri_as_range_is_empty(r) ) {
        R = phri_as_range_adjust(R, (r.location - R.location));
        if ( R.length == 0 ) return false;
    }
    idx = R.location;
    
    /* Is the next character unary +/-? */
    cur_char = phri_as_str_char_at_index(linebuffer, idx);
    if ( cur_char == '+' || cur_char == '-' ) {
        if ( ++idx == idx_max ) return false;
        cur_char = phri_as_str_char_at_index(linebuffer, idx);
    }
    
    /* Leading '$' implies hex, '%' implies binary: */
    if ( cur_char == '$' || cur_char == '%' ) {
        if ( ++idx == idx_max ) return false;
        found_base = true;
    }
    else if ( cur_char == '0' ) {
        /* Which base? */
        if ( ++idx == idx_max ) return false;
        switch ( (cur_char = phri_as_str_char_at_index(linebuffer, idx)) ) {
            case 'b':
            case 'B':
            case 'o':
            case 'O':
            case 'd':
            case 'D':
            case 'x':
            case 'X':
                if ( ++idx == idx_max ) return false;
                found_base = true;
                break;
            
            default:
                if ( isdigit(cur_char) || isspace(cur_char) ) {
                    /* This is acceptable */
                    found_base = true;
                }
                break;
        }
    }
    else if ( isdigit(cur_char) ) {
        /* This is acceptable (decimal number) */
        found_base = true;
    }
    if ( found_base ) {
        /* Find the range that the numerical value sits across: */
        r = phri_as_str_range_of_number(linebuffer, R);
        if ( ! phri_as_range_is_invalid(r) ) {
            /* phri_as_str_range_of_number() returns the remainder of the range that was
               unscanned, or phri_as_invalid_range on error.  So r will either have a non-zero
               length or zero-length at some location other than (-1). */
            *range = phri_as_range_adjust(R, r.location - R.location);
            return true;
        }
    }
    return false;
}

static inline
void
__phri_as_srcmgr_instruction_add_identifier(
    phri_as_srcline_t       *the_srcline,
    phri_as_str_ref         the_identifier
)
{
    phri_as_token_ref       t = phri_as_token_create_identifier(the_identifier);
    
    if ( t ) {
        phri_as_array_append_item(the_srcline->instruction, t);
        phri_as_obj_release(t);
    }
    phri_as_obj_release(the_identifier);
}

static inline
void
__phri_as_srcmgr_instruction_add_number(
    phri_as_srcline_t       *the_srcline,
    phri_as_number_ref      the_number
)
{
    phri_as_token_ref       t = phri_as_token_create_number(the_number);
    
    if ( t ) {
        phri_as_array_append_item(the_srcline->instruction, t);
        phri_as_obj_release(t);
    }
    phri_as_obj_release(the_number);
}

static inline
void
__phri_as_srcmgr_instruction_add_string(
    phri_as_srcline_t       *the_srcline,
    phri_as_str_ref         the_string
)
{
    phri_as_token_ref       t = phri_as_token_create_string_const(the_string);
    
    if ( t ) {
        phri_as_array_append_item(the_srcline->instruction, t);
        phri_as_obj_release(t);
    }
    phri_as_obj_release(the_string);
}

static
bool
__phri_as_srcmgr_create_accum(
    phri_as_srcline_t       *the_srcline,
    phri_as_str_ref         linebuffer,
    const char              *filename,
    uint32_t                lineno,
    phri_as_range_t         range
)
{
    phri_as_token_ref       new_token = NULL;
    phri_as_range_t         R = range;
    bool                    rc = false;
    
    if ( __phri_as_srcmgr_lexer_try_number(linebuffer, filename, lineno, &R) ) {
        phri_as_number_ref  n;
        
        R.length = R.location - range.location, R.location = range.location;
        n = phri_as_number_create_from_str(linebuffer, range, &R);
        if ( n ) {
            if ( phri_as_range_is_empty(R) ) {
                __phri_as_srcmgr_instruction_add_number(the_srcline, n);
                rc = true;
            } else {
                phri_as_obj_release(n);
            }
        }
    } 
    if ( ! rc ) {
        /* Try to turn the string into an identifier: */
        phri_as_str_ref     identifier = phri_as_str_create_substr(linebuffer, range);
        
        if ( identifier ) {
            __phri_as_srcmgr_instruction_add_identifier(the_srcline, identifier);
            rc = true;
        }
    }
    return rc;
}

static inline
unsigned int
__phri_as_srcmgr_count_fields(
    phri_as_array_ref   instruction
)
{
    phri_as_range_t     r = phri_as_range_make(0, phri_as_array_length(instruction));
    unsigned int        n_fields = r.length ? 1 : 0, i;
    
    while ( (i = phri_as_array_first_index_of_item_in_range(instruction, T_SEP_FIELD, r)) != PHRI_AS_INVALID_INDEX ) {
        n_fields++;
        r = phri_as_range_adjust(r, i - r.location);
    }
    return n_fields;
}

static inline
void
__phri_as_srcmgr_cleanup_srcline(
    phri_as_srcline_t   *srcline
)
{
    phri_as_array_delete_all_items(srcline->instruction);
    if ( srcline->label ) phri_as_obj_release(srcline->label), srcline->label = NULL;
    srcline->srcfile = NULL;
}

bool
__phri_as_srcmgr_add_srcfile(
    phri_as_srcmgr_ref      the_srcmgr,
    const char              *filepath,
    phri_as_str_ref         linebuffer
)
{
    FILE                    *fptr = fopen(filepath, "r");
    bool                    rc = false;
    
    if ( fptr ) {
        phri_as_str_ref     fname = phri_as_str_create_with_cstr(filepath);
        
        if ( phri_as_array_contains_item(the_srcmgr->srcfiles, fname) ) {
            ERRORS(kphri_as_msg_source_lexer, EINVAL, "Source file `%s` encountered again", filepath);
            phri_as_obj_summary(the_srcmgr->srcfiles, stdout);
        } else {
            phri_as_srcline_t   *srcline = __phri_as_srcmgr_alloc_srcline(the_srcmgr);
            unsigned int        n_chars, n_lines;
            uint32_t            lineno = 1;
            
            /* Start with everything A-okay at this point: */
            rc = true;
            
            /* Add the filename to the list of files encountered: */
            phri_as_array_append_item(the_srcmgr->srcfiles, fname);
            
            /* Ensure the buffer is empty: */
            phri_as_mutable_str_delete_all(linebuffer);
            
            /* Read lines until EOF is reached or the line-reading function fails: */
            while ( ! feof(fptr) && 
                    phri_as_mutable_str_append_lines_from_file(linebuffer, fptr, &n_chars, &n_lines) )
            {
                phri_as_range_t     R, r;
                int                 paren_open = 0, bracket_open = 0;
                unsigned int        seq_start = PHRI_AS_INVALID_INDEX, n_items;
                char                cur_char, prev_char;
                bool                check_whitespace = true;
                
                /*
                 * R will represent the unscanned range of the line:
                 */
                R = phri_as_range_make(0, phri_as_str_length(linebuffer));
                printf("[%04u]:: %.*s\n", lineno, R.length, phri_as_str_charptr(linebuffer));
                /*
                 * Scan until the range is empty
                 */
                prev_char = '\0';
                while ( ! phri_as_range_is_empty(R) ) {
                    unsigned int    dR = 1;
                
                    /* Get next character */
                    cur_char = phri_as_str_char_at_index(linebuffer, R.location);
                    if ( check_whitespace && isspace(cur_char) ) {
                        if ( seq_start != PHRI_AS_INVALID_INDEX ) {
                            if ( ! __phri_as_srcmgr_create_accum(srcline, linebuffer, filepath, lineno, phri_as_range_make(seq_start, R.location - seq_start)) ) break;
                            seq_start = PHRI_AS_INVALID_INDEX;
                        }
                        /* Find all leading whitespace… */
                        r = phri_as_str_range_of_ctype(linebuffer, isspace, R);
                        
                        /* …and advance past it. */
                        R = phri_as_range_adjust(R, phri_as_range_max(r) - R.location);
                            
                        /* Skip-out now if there's nothing left: */
                        if ( ! R.length ) break;
                        
                        /* Replace with the character subsequent to the whitespace: */
                        cur_char = phri_as_str_char_at_index(linebuffer, R.location);
                    }                    
                    check_whitespace = true;
                    
                    /* Is it a character we will react to? */
                    if ( strchr(";:,+-~*/%&|^<>'\"#$()[]", cur_char) && (seq_start != PHRI_AS_INVALID_INDEX) ) {
                        if ( ! __phri_as_srcmgr_create_accum(srcline, linebuffer, filepath, lineno, phri_as_range_make(seq_start, R.location - seq_start)) ) {
                            dR = PHRI_AS_INVALID_INDEX;
                            break;
                        }
                        seq_start = PHRI_AS_INVALID_INDEX;
                    }
                    switch ( cur_char ) {
                        /* Comment delimiter: */
                        case ';': {
                            /* Skip the rest of the line: */
                            R = phri_as_range_make(phri_as_range_max(R), 0);
                            dR = 0;
                            break;
                        }
                        
                        /* Label separator: */
                        case ':': {
                            phri_as_array_append_item(srcline->instruction, T_SEP_LABEL);
                            break;
                        }
                        
                        /* Field separator: */
                        case ',': {
                            phri_as_array_append_item(srcline->instruction, T_SEP_FIELD);
                            break;
                        }
                        
                        /* Unary NOT: */
                        case '~': {
                            phri_as_array_append_item(srcline->instruction, T_NOT);
                            break;
                        }
                        
                        /* Unary or binary +: */
                        case '+': {
                            bool        was_numeric = false;
                            
                            if ( strchr("+-*/%&|^", prev_char) != NULL ) {
                                r = R;
                                if ( __phri_as_srcmgr_lexer_try_number(linebuffer, filepath, lineno, &r) ) {
                                    phri_as_number_ref  n = phri_as_number_create_from_str(linebuffer, R, &r);
                                    if ( n ) {
                                        __phri_as_srcmgr_instruction_add_number(srcline, n);
                                        dR = r.location - R.location;
                                        was_numeric = true;
                                    } else {
                                        CRITICALS(kphri_as_msg_source_lexer, ENOMEM, "Unable to allocate parsed positive numerical constant (%s:%u.%u)", filepath, lineno, R.location);
                                    }
                                }
                            }
                            if ( ! was_numeric ) phri_as_array_append_item(srcline->instruction, T_PLUS);
                            break;
                        }
                        
                        /* Unary or binary -: */
                        case '-': {
                            bool        was_numeric = false;
                            
                            if ( strchr("+-*/%&|^", prev_char) != NULL ) {
                                r = R;
                                if ( __phri_as_srcmgr_lexer_try_number(linebuffer, filepath, lineno, &r) ) {
                                    phri_as_number_ref  n = phri_as_number_create_from_str(linebuffer, R, &r);
                                    if ( n ) {
                                        phri_as_number_apply_op_to_self(n, kphri_as_number_op_neg, NULL);
                                        __phri_as_srcmgr_instruction_add_number(srcline, n);
                                        dR = r.location - R.location;
                                        was_numeric = true;
                                    } else {
                                        CRITICALS(kphri_as_msg_source_lexer, ENOMEM, "Unable to allocate parsed negative numerical constant (%s:%u.%u)", filepath, lineno, R.location);
                                    }
                                }
                            }
                            if ( ! was_numeric ) phri_as_array_append_item(srcline->instruction, T_MINUS);
                            break;
                        }
                        
                        /* Binary operators: */
                        case '*': {
                            phri_as_array_append_item(srcline->instruction, T_MUL);
                            break;
                        }
                        case '/': {
                            phri_as_array_append_item(srcline->instruction, T_DIV);
                            break;
                        }
                        case '%': {
                            phri_as_array_append_item(srcline->instruction, T_MOD);
                            break;
                        }
                        case '&': {
                            phri_as_array_append_item(srcline->instruction, T_AND);
                            break;
                        }
                        case '|': {
                            phri_as_array_append_item(srcline->instruction, T_OR);
                            break;
                        }
                        case '^': {
                            phri_as_array_append_item(srcline->instruction, T_XOR);
                            break;
                        }
                        
                        /* Bit shifts */
                        case '<': {
                            if ( prev_char == '<' ) {
                                phri_as_array_append_item(srcline->instruction, T_BSHL);
                            } else {
                                check_whitespace = false;
                            }
                            break;
                        }
                        case '>': {
                            if ( prev_char == '>' ) {
                                phri_as_array_append_item(srcline->instruction, T_BSHR);
                            } else {
                                check_whitespace = false;
                            }
                            break;
                        }
                        
                        /* String constant: */
                        case '"':
                        case '\'': {
                            r = R;
                            if ( __phri_as_srcmgr_lexer_str_literal(
                                        linebuffer,
                                        filepath,
                                        lineno,
                                        &r) )
                            {
                                phri_as_str_ref     strconst;
                                
                                /* r.location is the position of the terminating quote; we want to
                                   create the string literal that sits between the current
                                   location + 1 (R.location + 1) and that end location.  We want to
                                   shift dR to be the length of the region: */
                                strconst = phri_as_str_copy_range(linebuffer,
                                                    phri_as_range_make(R.location + 1, r.location - R.location - 1));
                                
                                if ( strconst ) {
                                    __phri_as_srcmgr_instruction_add_string(srcline, strconst);
                                    dR = (r.location + 1) - R.location;
                                } else {
                                    CRITICALS(kphri_as_msg_source_lexer, ENOMEM, "Unable to allocate string constant (%s:%u.%u)", filepath, lineno, R.location);
                                    dR = PHRI_AS_INVALID_INDEX;
                                }
                            } else {
                                ERRORS(kphri_as_msg_source_lexer, ENOMEM, "Failed to isolate string literal (%s:%u.%u)", filepath, lineno, R.location);
                                dR = PHRI_AS_INVALID_INDEX;
                            }
                            break;
                        }
                        
                        /* Leading # on numeric constant (or hex $): */
                        case '#':
                        case '$': {
                            if ( cur_char == '#' ) R = phri_as_range_adjust(R, 1);
                            r = R;
                            if ( __phri_as_srcmgr_lexer_try_number(linebuffer, filepath, lineno, &r) ) {
                            
                                phri_as_number_ref  n = phri_as_number_create_from_str(linebuffer, R, &r);
                                if ( n ) {
                                    __phri_as_srcmgr_instruction_add_number(srcline, n);
                                    dR = r.location - R.location;
                                } else {
                                    CRITICALS(kphri_as_msg_source_lexer, ENOMEM, "Unable to allocate parsed numerical constant (%s:%u.%u)", filepath, lineno, R.location);
                                }
                            } else {
                                ERRORS(kphri_as_msg_source_lexer, EINVAL, "Invalid numerical constant (%s:%u.%u)", filepath, lineno, R.location);
                            }
                            break;
                        }
                        
                        /* Left-right pairs: */
                        case '(': {
                            phri_as_array_append_item(srcline->instruction, T_LPAREN);
                            paren_open++;
                            break;
                        }
                        case ')': {
                            phri_as_array_append_item(srcline->instruction, T_RPAREN);
                            if ( paren_open == 0 ) {
                                ERRORS(kphri_as_msg_source_lexer, EINVAL, "Mismatched right parenthesis (%s:%u.%u)", filepath, lineno, R.location);
                                dR = PHRI_AS_INVALID_INDEX;
                            } else {
                                paren_open--;
                            }
                            break;
                        }
                        case '[': {
                            phri_as_array_append_item(srcline->instruction, T_LBRACKET);
                            bracket_open++;
                            break;
                        }
                        case ']': {
                            phri_as_array_append_item(srcline->instruction, T_RBRACKET);
                            if ( bracket_open == 0 ) {
                                ERRORS(kphri_as_msg_source_lexer, EINVAL, "Mismatched right bracket (%s:%u.%u)", filepath, lineno, R.location);
                            } else {
                                bracket_open--;
                            }
                            break;
                        }
                        default: {
                            if ( seq_start == PHRI_AS_INVALID_INDEX ) seq_start = R.location;
                            break;
                        }
                    }
                    if ( dR == PHRI_AS_INVALID_INDEX ) break;
                    prev_char = cur_char;
                    if ( dR ) R = phri_as_range_adjust(R, dR);
                }
                
                /* Consume any trailing characters that were not handled: */
                if ( seq_start != PHRI_AS_INVALID_INDEX ) {
                    __phri_as_srcmgr_create_accum(srcline, linebuffer, filepath, lineno, phri_as_range_make(seq_start, R.location - seq_start));
                }
                
                if ( paren_open ) {
                    ERRORS(kphri_as_msg_source_lexer, EINVAL, "%d unmatched parenthes%s (%s:%u.%u)",
                                    paren_open, (paren_open == 1) ? "is" : "es", filepath, lineno, R.location);
                    __phri_as_srcmgr_cleanup_srcline(srcline);
                }
                else if ( bracket_open ) {
                    ERRORS(kphri_as_msg_source_lexer, EINVAL, "%d unmatched bracket%s (%s:%u.%u)",
                                    bracket_open, (bracket_open == 1) ? "" : "s", filepath, lineno, R.location);
                    __phri_as_srcmgr_cleanup_srcline(srcline);
                }
                else if ( (n_items = phri_as_array_length(srcline->instruction)) ) {
                    unsigned int        item_idx = 0;
                    phri_as_str_ref     label = NULL;
                    phri_as_token_ref   token;
                    bool                does_pass = true, should_add_instr = true;
                    
                    /* Is the line labeled? */
                    token = (phri_as_token_ref)phri_as_array_item_at_index(srcline->instruction, 0);
                    if ( phri_as_token_is_valid_label(token) ) {
                        if ( n_items >= 2 ) {
                            phri_as_token_ref   after_token = (phri_as_token_ref)phri_as_array_item_at_index(srcline->instruction, 1);
                            if ( after_token == T_SEP_LABEL ) {
                                /* Is it a reserved word? */
                                if ( phri_as_token_get_rsvdword_value(token) == kphri_as_not_rsvdword ) {
                                    label = phri_as_token_get_string_value(token);
                                    if ( label ) {
                                        label = (phri_as_str_ref)phri_as_obj_retain(label);
                                        /* With label now non-NULL, we are primed to modify this instruction to remove
                                           the label components and set the instruction label accordingly -- after the
                                           instruction has been successfully added to the scope.  Move to the next
                                           token in the instruction */
                                        item_idx = 2;
                                        token = ( n_items >= 3 ) ? (phri_as_token_ref)phri_as_array_item_at_index(srcline->instruction, 2) : NULL;
                                    }
                                } else {
                                    label = phri_as_token_get_string_value(token);
                                    ERRORS(kphri_as_msg_source_lexer, 10008, "Reserved word '%.*s' used as a label (%s:%u)", 
                                                phri_as_str_length(label), phri_as_str_charptr(label), filepath, lineno);
                                    label = NULL;
                                    does_pass = false;
                                }
                            }
                        } else {
                            ERRORS(kphri_as_msg_source_lexer, EINVAL, "Bare labels are not allowed (%s:%u)", filepath, lineno);
                            does_pass = false;
                        }
                    }
                    
                    /* Whatever is the leading token MUST be a reserved word: */
                    if ( token ) {
                        unsigned int        rsvdword = phri_as_token_get_rsvdword_value(token);
                        
                        switch ( rsvdword ) {
                            
                            case kphri_as_not_rsvdword: {
                                phri_as_str_ref instr_str = phri_as_token_get_string_value(token);
                                
                                ERRORS(kphri_as_msg_source_lexer, EINVAL, "Unknown instruction '%.*s' (%s:%u)",
                                    phri_as_str_length(instr_str), phri_as_str_charptr(instr_str), filepath, lineno);
                                does_pass = false;
                                break;
                            }
                            
                            case kphri_as_rsvdword_origin: {
                                /* No labels allowed: */
                                if ( label ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10000, "A .org directive cannot include a label (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items < 2 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10001, "Missing address expression on .org directive (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else {
                                    /* Whatever is left in the instruction after the directive should be
                                       an expression */
                                    phri_as_expr_ref    expr;
                                    
                                    expr = phri_as_expr_create_from_token_array(srcline->instruction,
                                                                            phri_as_range_make(1, n_items - 1));
                                    if ( expr ) {
                                        /* Try an evaluation now: */
                                        phri_as_number_ref                  addrnum = NULL;
                                        
                                        if ( phri_as_expr_evaluate(expr, phri_as_scope_current_scope(the_srcmgr->global), &addrnum) ) {
                                            /* It evaluated to a number, so we can set the origin on the current scoping
                                               context, too */
                                            if ( phri_as_scope_set_origin_with_number(phri_as_scope_current_scope(the_srcmgr->global), addrnum) ) {
                                                /* Omit this, we already handled it */
                                                should_add_instr = false;
                                            } else {
                                                CRITICALS(kphri_as_msg_source_lexer, 10004, "Attempt to reset code origin (%s:%u)", filepath,lineno); 
                                            }
                                        }
                                        phri_as_array_delete_items_in_range(srcline->instruction, phri_as_range_make(1, n_items - 1));
                                        phri_as_array_append_item(srcline->instruction, expr);
                                        phri_as_obj_release(expr);
                                    }
                                }
                                break;
                            }
                            
                            case kphri_as_rsvdword_section: {
                                /* No labels allowed: */
                                if ( label ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10000, "A .section directive cannot include a label (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items < 2 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10001, "Missing name on .section directive (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items > 2 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10002, "Too many arguments (%d) to .section directive (%s:%u)", n_items - 1, filepath, lineno);
                                    does_pass = false;
                                }
                                else {
                                    phri_as_str_ref     section_name;
                                    
                                    section_name = phri_as_token_get_string_value(
                                        (phri_as_token_ref)phri_as_array_item_at_index(srcline->instruction, item_idx + 1));
                                    if ( section_name ) {
                                        if ( __phri_as_srcmgr_is_valid_section_name(section_name) ) {
                                            phri_as_scope_ref   the_section = phri_as_scope_create_section(the_srcmgr->global, section_name, false, true);
                                            
                                            if ( ! the_section ) {
                                                CRITICALS(kphri_as_msg_source_lexer, 10005, "Unable to create new section '%.*s' (%s:%u)", 
                                                        phri_as_str_length(section_name), phri_as_str_charptr(section_name), filepath, lineno);
                                            } else {
                                                /* Omit this, we already handled it */
                                                should_add_instr = false;
                                            }
                                        } else {
                                            ERRORS(kphri_as_msg_source_lexer, 10006, "Invalid section name '%.*s' (%s:%u)", 
                                                    phri_as_str_length(section_name), phri_as_str_charptr(section_name), filepath, lineno);
                                        }
                                    } else {
                                        CRITICALS(kphri_as_msg_source_lexer, 10001, "Missing name on .section directive (%s:%u)", filepath, lineno);
                                    }
                                }
                                break;
                            }
                            
                            case kphri_as_rsvdword_block: {
                                /* No labels allowed: */
                                printf("%p  ", phri_as_scope_current_scope(the_srcmgr->global));
                                if ( label ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10000, "A .block directive cannot include a label (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items > 1 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10002, "Too many arguments (%d) to .block directive (%s:%u)", n_items - 1, filepath, lineno);
                                    does_pass = false;
                                }
                                else {
                                    phri_as_scope_ref   the_block = phri_as_scope_create_block(
                                                                            phri_as_scope_current_scope(the_srcmgr->global),
                                                                            true);
                                    
                                    if ( ! the_block ) {
                                        CRITICALS(kphri_as_msg_source_lexer, 10005, "Unable to create new block (%s:%u)", filepath, lineno);
                                    } else {
                                        /* Add it to the instruction stream for positional purposes: */
                                        printf("Enter block %p\n", phri_as_scope_current_scope(the_srcmgr->global));
                                    }
                                }
                                break;
                            }
                            
                            case kphri_as_rsvdword_endblock: {
                                /* No labels allowed: */
                                if ( label ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10000, "A .endblock directive cannot include a label (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items > 1 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10002, "Too many arguments (%d) to .endblock directive (%s:%u)", n_items - 1, filepath, lineno);
                                    does_pass = false;
                                }
                                else {
                                    phri_as_scope_ref       cur_scope = phri_as_scope_current_scope(the_srcmgr->global);
                                    
                                    if ( phri_as_scope_kind(cur_scope) & kphri_as_scope_kind_block ) {
                                        phri_as_scope_set_current_scope(phri_as_scope_parent(cur_scope));   
                                        should_add_instr = false;
                                        printf("Exit block\n");    
                                    } else {
                                        ERRORS(kphri_as_msg_source_lexer, 10007, "Extraneous .endblock directive (%s:%u)", filepath, lineno);
                                        does_pass = false;
                                    }
                                }
                                break;
                            }
                            
                            case kphri_as_rsvdword_include: {
                                /* No labels allowed: */
                                if ( label ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10000, "A .include directive cannot include a label (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items < 2 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10001, "Missing path on .include directive (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                else if ( n_items > 2 ) {
                                    ERRORS(kphri_as_msg_source_lexer, 10002, "Too many arguments (%d) to .include directive (%s:%u)", n_items - 1, filepath, lineno);
                                    does_pass = false;
                                }
                                else {
                                    phri_as_str_ref     incpath;
                                    
                                    incpath = phri_as_token_get_string_value(
                                        (phri_as_token_ref)phri_as_array_item_at_index(srcline->instruction, item_idx + 1));
                                    if ( incpath ) {
                                        char            pathcstr[phri_as_str_length(incpath) + 1];
                                        
                                        phri_as_str_get_chars(incpath, pathcstr, sizeof(pathcstr));
                                        if ( ! __phri_as_srcmgr_add_srcfile(the_srcmgr, pathcstr, linebuffer) ) {
                                            CRITICALS(kphri_as_msg_source_lexer, 10003, "Failed to include '%s' (%s:%u)", pathcstr, filepath, lineno);
                                        }
                                        /* Omit this, we already handled it */
                                        should_add_instr = false;
                                    } else {
                                        CRITICALS(kphri_as_msg_source_lexer, 10001, "Missing path value on .include directive (%s:%u)", filepath, lineno);
                                    }
                                }
                                break;
                            }
                            
                            case kphri_as_rsvdword_equate: {
                                /* There had better have been a label: */
                                if ( label ) {
                                    if ( n_items > 3 ) {
                                        /* Whatever is left in the instruction after the directive should be
                                           an expression */
                                        phri_as_expr_ref    expr;
                                        
                                        expr = phri_as_expr_create_from_token_array(srcline->instruction,
                                                                                phri_as_range_make(3, n_items - 3));
                                        if ( expr ) {
                                            /* Try an evaluation now: */
                                            phri_as_expr_evaluate(expr, phri_as_scope_current_scope(the_srcmgr->global), NULL);
                                            phri_as_scope_set_value_for_symbol(
                                                phri_as_scope_current_scope(the_srcmgr->global),
                                                label,
                                                (phri_as_obj_ref)expr,
                                                false);
                                        }
                                        should_add_instr = false;
                                    } else {
                                        ERRORS(kphri_as_msg_source_lexer, EINVAL, "Constant missing a value (%s:%u)", filepath, lineno);
                                        does_pass = false;
                                    }
                                } else {
                                    ERRORS(kphri_as_msg_source_lexer, EINVAL, "Cannot set constant value that lacks a label (%s:%u)", filepath, lineno);
                                    does_pass = false;
                                }
                                break;
                            }
                            
                            default:
                                break;
                        }
                    }
                    if ( does_pass ) {
                        if ( should_add_instr ) {
                            if ( item_idx > 0 ) {
                                phri_as_array_delete_items_in_range(srcline->instruction, phri_as_range_make(0, item_idx));
                                n_items -= item_idx;
                            }
                            if ( n_items || label ) {
                                srcline->srcfile = fname;
                                srcline->lineno = lineno;
                                srcline->label = label;
                                srcline->n_fields = __phri_as_srcmgr_count_fields(srcline->instruction);
                                if ( phri_as_scope_append_source(
                                    phri_as_scope_current_scope(the_srcmgr->global),
                                    srcline) )
                                {
                                    srcline = __phri_as_srcmgr_alloc_srcline(the_srcmgr);
                                } else {
                                    CRITICALS(kphri_as_msg_source_lexer, ENOMEM, "Unable to add source line to scoping context (%s:%u)",
                                                    filepath, lineno);
                                    __phri_as_srcmgr_cleanup_srcline(srcline);
                                }
                            } else {
                                __phri_as_srcmgr_cleanup_srcline(srcline);
                            }
                        } else {
                            __phri_as_srcmgr_cleanup_srcline(srcline);
                        }
                    } else {
                        __phri_as_srcmgr_cleanup_srcline(srcline);
                    }
                } else {
                    __phri_as_srcmgr_cleanup_srcline(srcline);
                }
                
                /* Empty the line buffer: */
                phri_as_mutable_str_delete_all(linebuffer);
                
                lineno += n_lines;
            }
            
            
            /* Return the last-allocated srcline that is now unused: */
            __phri_as_srcmgr_dealloc_srcline(the_srcmgr, srcline);
        }
        phri_as_obj_release(fname);
        fclose(fptr);
    } else {
        CRITICAL(errno, "Unable to open source file `%s`", filepath);
    }
    return rc;
}

bool
phri_as_srcmgr_add_srcfile(
    phri_as_srcmgr_ref      the_srcmgr,
    const char              *filepath
)
{
    bool                    rc = false;
    static phri_as_str_ref  linebuffer = NULL;
    
    if ( ! linebuffer ) {
        linebuffer = phri_as_str_create_mutable();
    }
    
    if ( linebuffer ) {
        rc = __phri_as_srcmgr_add_srcfile(the_srcmgr, filepath, linebuffer);
    } else {
        CRITICAL(ENOMEM, "Unable to allocate character buffer for source file reading");
    }
    return rc;
}

//

#define LINE_LISTING_COMMENT(FMT, ...) \
            fprintf(out_stream, "%5u|%5s| %*s; " FMT "\n", line_no++, "", indent * 4, "", ##__VA_ARGS__)
#define LINE_LISTING_SOURCE_OPEN(SRCLN) \
            fprintf(out_stream, "%5u|%5u| %*s", line_no++, (SRCLN), indent * 4, "")
#define LINE_LISTING_SOURCE_CLOSE() \
            fprintf(out_stream, "\n")

unsigned int
__phri_as_srcmgr_listing(
    phri_as_scope_ref   the_scope,
    FILE                *out_stream,
    unsigned int        line_no,
    unsigned int        indent
)
{
    unsigned int        kind = phri_as_scope_kind(the_scope);
    phri_as_str_ref     str_buffer = phri_as_str_create_mutable();
    phri_as_array_ref   sections = NULL;
    
    switch ( kind ) {
        case kphri_as_scope_kind_global: {
            LINE_LISTING_COMMENT("G E N E R A T E D    C O D E    L I S T I N G");
            sections = phri_as_scope_sub_scopes(the_scope);
            break;
        }
        case kphri_as_scope_kind_section: {
            phri_as_str_ref     section_name = phri_as_scope_get_name(the_scope);
            
            LINE_LISTING_COMMENT("    .section %.*s", phri_as_str_length(section_name), phri_as_str_charptr(section_name));
            LINE_LISTING_COMMENT("    .origin  $%X", phri_as_scope_get_origin(the_scope));
            break;
        }
        
        case kphri_as_scope_kind_block: {
            LINE_LISTING_COMMENT("    .block");
            break;
        }
    }
    LINE_LISTING_COMMENT("");
    
    /* Output the symtab for this scope: */
    phri_as_hashtable_ref   symtab = phri_as_scope_symtab(the_scope);
    
    if ( symtab && phri_as_hashtable_length(symtab) ) {
        phri_as_hashtable_iter_t    symiter;
        phri_as_str_ref             k;
        phri_as_expr_ref            v;
        
        LINE_LISTING_COMMENT("S Y M B O L    T A B L E");
        LINE_LISTING_COMMENT("");
        phri_as_hashtable_init_iter(symtab, &symiter);
        while ( phri_as_hashtable_iter_next_key_and_value(&symiter, (const void**)&k, (const void**)&v) ) {
            if ( phri_as_str_char_at_index(k, 0) != '.' ) {
                if ( phri_as_obj_is_instance(v, phri_as_number_get_type_id()) ) {
                    phri_as_mutable_str_delete_all(str_buffer);
                    phri_as_mutable_str_append_cstr(str_buffer, phri_as_number_to_cstr_const((phri_as_number_ref)v));
                } else {
                    phri_as_expr_to_string(v, str_buffer);
                }
                LINE_LISTING_COMMENT("%.*s .equ %.*s", phri_as_str_length(k), phri_as_str_charptr(k),
                                phri_as_str_length(str_buffer), phri_as_str_charptr(str_buffer));
            }
        }
    }
    
    if ( sections ) {
        /* Walk the sections: */
        phri_as_array_iter_t        section_iter;
        phri_as_scope_ref           section;
        
        phri_as_array_init_iter(sections, &section_iter);
        while ( (section = phri_as_array_iter_next(section_iter, phri_as_scope_ref)) ) \
            line_no = __phri_as_srcmgr_listing(section, out_stream, line_no, indent + 1);
    } else {
        /* Walk the lines inside this scope: */
        phri_as_array_iter_t        instr_iter;
        
        if ( phri_as_scope_init_instr_iter(the_scope, &instr_iter) ) {
            phri_as_obj_ref             instr;
            phri_as_str_ref             srcfile = NULL;
            
            while ( (instr = phri_as_array_iter_next(instr_iter, phri_as_obj_ref)) ) {
                if ( phri_as_obj_is_instance(instr, __phri_as_srcline_class_id) ) {
                    phri_as_srcline_t       *srcline = (phri_as_srcline_t*)instr;
                    phri_as_array_iter_t    t_iter;
                    phri_as_token_ref       t;
                    
                    if ( srcline->srcfile != srcfile ) {
                        srcfile = srcline->srcfile;
                        LINE_LISTING_COMMENT("-- source file %.*s", phri_as_str_length(srcfile), phri_as_str_charptr(srcfile));
                    }
                    LINE_LISTING_SOURCE_OPEN(srcline->lineno);
                    if ( srcline->label ) {
                        int             n_char = fprintf(out_stream, "%.*s:", phri_as_str_length(srcline->label), phri_as_str_charptr(srcline->label));
                        
                        if ( n_char < 16 ) fprintf(out_stream, "%*s", (16 - n_char), "");
                    } else {
                        fprintf(out_stream, "%16s", "");
                    }
                    
                    phri_as_array_init_iter(srcline->instruction, &t_iter);
                    if ( (t = phri_as_array_iter_next(t_iter, phri_as_token_ref)) ) {
                        phri_as_str_ref opword = phri_as_token_get_string_value(t);
                        const char      *fieldsep = "";
                        
                        // It's guaranteed to be a reserved-word identifier: */
                        fprintf(out_stream, "    %-12.*s", phri_as_str_length(opword), phri_as_str_charptr(opword));
                        
                        // Loop over the rest of the items:
                        while ( (t = phri_as_array_iter_next(t_iter, phri_as_token_ref)) ) {
                            phri_as_token_kind_t    t_kind = phri_as_token_get_kind(t);
                            
                            switch ( t_kind & kphri_as_token_kind_mask ) {
                                case kphri_as_token_kind_identifier:
                                    opword = phri_as_token_get_string_value(t);
                                    fprintf(out_stream, "%.*s", phri_as_str_length(opword), phri_as_str_charptr(opword));
                                    break;
                                case kphri_as_token_kind_const:
                                    fprintf(out_stream, "%s", phri_as_token_get_constant_symbol(t));
                                    break;
                                case kphri_as_token_kind_number:
                                    fprintf(out_stream, "%s", phri_as_number_to_cstr_const(phri_as_token_get_number_value(t)));
                                    break;
                                case kphri_as_token_kind_string:
                                    opword = phri_as_token_get_string_value(t);
                                    fprintf(out_stream, "\"%.*s\"", phri_as_str_length(opword), phri_as_str_charptr(opword));
                                    break;
                            }
                        }
                    }
                    
                    LINE_LISTING_SOURCE_CLOSE();
                }
                else if ( phri_as_obj_is_instance(instr, phri_as_scope_get_type_id()) ) {
                    line_no = __phri_as_srcmgr_listing((phri_as_scope_ref)instr, out_stream, line_no, indent + 1);
                }
            }
        }
    }    
    phri_as_obj_release(str_buffer);
    
    return line_no;
}

void
phri_as_srcmgr_listing(
    phri_as_srcmgr_ref  the_srcmgr,
    FILE                *out_stream
)
{
    if ( the_srcmgr->global ) __phri_as_srcmgr_listing(the_srcmgr->global, out_stream, 1, 0);
}

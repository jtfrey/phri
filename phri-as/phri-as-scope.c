
#include "phri-as-class-private.h"
#include "phri-as-scope.h"
#include "phri-as-number.h"
#include "phri-as-array.h"
#include "phri-as-expr.h"
#include "phri-as-hashtable.h"

//

/**
 * Private scope flags
 */
enum {
    kphri_as_scope_flag_is_resolved   = 0b1000  /*!< all source in the scope has assembled */
};

//

static phri_as_str_onstack_t __phri_as_default_section_name = PHRI_AS_STR_STATICINIT("code");
static phri_as_str_onstack_t __phri_as_symbol_section_name = PHRI_AS_STR_STATICINIT(".section");
static phri_as_str_onstack_t __phri_as_symbol_origin = PHRI_AS_STR_STATICINIT(".origin");

phri_as_str_ref phri_as_default_section_name = (phri_as_str_ref)&__phri_as_default_section_name;
phri_as_str_ref phri_as_symbol_section_name = (phri_as_str_ref)&__phri_as_symbol_section_name;
phri_as_str_ref phri_as_symbol_origin = (phri_as_str_ref)&__phri_as_symbol_origin;

//

static phri_as_class_id_t __phri_as_scope_class_id = -1;

phri_as_class_id_t
phri_as_scope_get_type_id(void)
{   return __phri_as_scope_class_id;  }

//

/**
 * Common fields to all scope sub-classes
 * Global, section, and block scopes all share these fields, including
 * the baseline object fields.
 *
 * Polymorphism is achieved by casting all instances as pointers to this
 * type; the kind of scope determines what additional fields are
 * present in the instance.
 */
typedef struct phri_as_scope {
    phri_as_obj_t               base;           /*!< base object fields */
    phri_as_scope_ref           parent;         /*!< the parent scope for this scope */
    phri_as_hashtable_ref       symtab;         /*!< the symbol table for this scope */
#ifdef BITS_BIG_ENDIAN
    uint32_t                    reserved : 8;
    uint32_t                    align : 4;
    uint32_t                    pc : 20;
#else
    uint32_t                    pc : 20;        /*!< each scope has a program counter that tracks
                                                     address/offset as source is assembled; addresses
                                                     are 16-bit with a 4-bit segment */
    uint32_t                    align : 4;      /*!< alignment defaults to 16-bits (2 bytes) but
                                                     can be altered within a scope using .align
                                                     directives; the maximum is 16 bytes */
    uint32_t                    reserved : 8;   /*!< unused bits */
#endif
} phri_as_scope_t;

/**
 * A global (root) scope
 * Type of a global scope.  The global scope marshalls all source
 * sections and the code contained within them.  It has an origin address
 * at which assembly begins for any section that does not define its own
 * origin, stored as a phri_as_number keyed by ".origin" in its symbol
 * table.
 *
 * A global scope is the only scope that has a NULL parent.
 *
 * The kind associated with this scope struct is
 * kphri_as_scope_kind_global.
 */
typedef struct {
    phri_as_scope_t             common;         /*!< fields common to each scope subtype */
    phri_as_array_ref           sections;       /*!< array of scoping scopes of type section */
    phri_as_scope_t             *cur_scope;     /*!< the in-focus scoping scope */
} phri_as_scope_global_t;

/**
 * A code-scoping scope
 * Type of a scope that includes source code and optionally inline block
 * sub-scopes.  
 *
 * If the instance is a section scope, then it CAN have an origin address
 * at which assembly begins for code or blocks contained within it (stored as
 * a phri_as_number keyed by ".origin" in its symbol table).  If no origin
 * is defined, the section scope will use the current PC of its parent
 * the global scope as its origin when assembled.  A section scope MUST
 * have a phri_as_str keyed by ".section" that provides the unique name
 * used to identify it.
 *
 * Block scopes can be nested, in the same way that C programs nest
 * curly braces to limit scope.  Their primary purpose is to isolate a
 * subroutine so that labels declared within the subroutine are not visible
 * elsewhere — usually with the exception of the entry point label that
 * gets promoted via an ".export" or ".global" directive.
 *
 * The kind associated with this scope struct is
 * kphri_as_scope_kind_section or kphri_as_scope_kind_block.
 */
typedef struct {
    phri_as_scope_t             common;         /*!< fields common to each scope subtype */
    phri_as_array_ref           source;         /*!< array of source elements, which can include
                                                     lines or sub-scopes */
    phri_as_array_ref           blocks;         /*!< array of scopes of type block */
} phri_as_scope_code_t;

//

static inline
phri_as_scope_global_t*
__phri_as_scope_walk_to_global(
    phri_as_scope_t *a_scope
)
{
    while ( a_scope && a_scope->parent ) a_scope = a_scope->parent;
    return (phri_as_scope_global_t*)a_scope;
}

//

static
bool
__phri_as_scope_add_child(
    phri_as_scope_t *the_child
)
{
    if ( the_child && the_child->parent ) {
        if ( the_child->parent->parent ) {
            phri_as_scope_code_t    *code = (phri_as_scope_code_t*)the_child->parent;
            
            if ( phri_as_array_append_item(code->blocks, the_child) ) {
                return phri_as_array_append_item(code->source, the_child);
            }
        } else {
            phri_as_scope_global_t  *global = (phri_as_scope_global_t*)the_child->parent;
            
            return phri_as_array_append_item(global->sections, the_child);
        }
    }
    return false;
}

//

bool
__phri_as_scope_set_value_for_symbol(
    phri_as_scope_ref   a_scope,
    phri_as_str_ref     symbol,
    phri_as_obj_ref     value,
    bool                should_allow_overwrite
)
{
    if ( a_scope->symtab ) {
        if ( phri_as_hashtable_has_key(a_scope->symtab, symbol) && ! should_allow_overwrite ) return false;
    } else {
        a_scope->symtab = phri_as_hashtable_create(
                                phri_as_obj_get_flag(a_scope, kphri_as_scope_flag_use_case) ?
                                        &phri_as_obj_hashtable_key_fns :
                                        &phri_as_str_nocase_hashtable_key_fns,
                                &phri_as_obj_hashtable_value_fns,
                                1);
        if ( ! a_scope->symtab ) return false;
    }
    return phri_as_hashtable_set_value_for_key(a_scope->symtab, symbol, value);
}

//

phri_as_obj_ref
__phri_as_scope_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_scope_t     *scope_obj = (phri_as_scope_t*)an_obj;
    
    scope_obj->parent = NULL;
    scope_obj->symtab = NULL;
    scope_obj->align = 1;
    scope_obj->pc = 0UL;
    return an_obj;
}

//

void
__phri_as_scope_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_scope_t     *scope_obj = (phri_as_scope_t*)an_obj;
    
    /* The parent retains the child scope */
    if ( scope_obj->symtab ) phri_as_obj_release(scope_obj->symtab);
    
    switch ( phri_as_obj_get_flag(an_obj, kphri_as_scope_kind_mask) ) {
        case kphri_as_scope_kind_global: {
            phri_as_scope_global_t  *global = (phri_as_scope_global_t*)scope_obj;
            
            if ( global->sections ) phri_as_obj_release(global->sections);
            break;
        }
        case kphri_as_scope_kind_section:
        case kphri_as_scope_kind_block: {
            phri_as_scope_code_t    *code = (phri_as_scope_code_t*)scope_obj;
            
            if ( code->source ) phri_as_obj_release(code->source);
            if ( code->blocks ) phri_as_obj_release(code->blocks);
            break;
        }
            
    }
}

//

void
__phri_as_scope_block_summary(
    phri_as_scope_code_t    *block,
    FILE                    *stream,
    unsigned int            indent
)
{
    unsigned int            i = 0, i_max = phri_as_array_length(block->blocks);
    
    fprintf(stream, "[block:in-focus=%c|align=%u|origin=$%08X|pc=$%08X|source=%u|blocks=%u]\n",
                ((void*)phri_as_scope_current_scope((phri_as_scope_ref)block) == (void*)block) ? 't' : 'f',
                block->common.align,
                phri_as_scope_get_origin((phri_as_scope_ref)block),
                block->common.pc,
                phri_as_array_length(block->source),
                phri_as_array_length(block->blocks));
    if ( block->common.symtab ) {
        fprintf(stream, "%*ssymtab = ", indent + 8, "");
        phri_as_obj_summary(block->common.symtab, stream);
        fprintf(stream, "\n");
    }
    while ( i < i_max ) {
        fprintf(stream, "%*s%-2u : ", indent + 4, "", i);
        __phri_as_scope_block_summary(
                (phri_as_scope_code_t*)phri_as_array_item_at_index(block->blocks, i),
                stream,
                indent + 8);
        i++;
    }
}

void
__phri_as_scope_section_summary(
    phri_as_scope_code_t    *section,
    FILE                    *stream,
    unsigned int            indent
)
{
    phri_as_str_ref         name = phri_as_scope_get_name((phri_as_scope_ref)section);
    unsigned int            i = 0, i_max = phri_as_array_length(section->blocks);
    
    fprintf(stream, "[section:in-focus=%c|align=%u|origin=$%08X|pc=$%08X|name=%.*s|source=%u|blocks=%u]\n",
                ((void*)phri_as_scope_current_scope((phri_as_scope_ref)section) == (void*)section) ? 't' : 'f',
                section->common.align,
                phri_as_scope_get_origin((phri_as_scope_ref)section),
                section->common.pc,
                phri_as_str_length(name), phri_as_str_charptr(name),
                phri_as_array_length(section->source),
                phri_as_array_length(section->blocks));
    if ( section->common.symtab ) {
        fprintf(stream, "%*ssymtab = ", indent + 8, "");
        phri_as_obj_summary(section->common.symtab, stream);
        fprintf(stream, "\n");
    }
    while ( i < i_max ) {
        fprintf(stream, "%*s%-2u : ", indent + 4, "", i);
        __phri_as_scope_block_summary(
                (phri_as_scope_code_t*)phri_as_array_item_at_index(section->blocks, i),
                stream,
                indent + 8);
        i++;
    }
}

void
__phri_as_scope_global_summary(
    phri_as_scope_global_t  *global,
    FILE                    *stream
)
{
    unsigned int            i = 0, i_max = phri_as_array_length(global->sections);
    
    fprintf(stream, "[global:align=%u|origin=$%08X|pc=$%08X|sections=%u]\n",
                global->common.align,
                phri_as_scope_get_origin((phri_as_scope_ref)global),
                global->common.pc,
                phri_as_array_length(global->sections));
    if ( global->common.symtab ) {
        fprintf(stream, "        symtab = ");
        phri_as_obj_summary(global->common.symtab, stream);
        fprintf(stream, "\n");
    }
    while ( i < i_max ) {
        fprintf(stream, "    %-2u : ", i);
        __phri_as_scope_section_summary(
                (phri_as_scope_code_t*)phri_as_array_item_at_index(global->sections, i),
                stream,
                0);
        i++;
    }
}

void
__phri_as_scope_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    switch ( phri_as_obj_get_flag(an_obj, kphri_as_scope_kind_mask) ) {
        case kphri_as_scope_kind_global:
            __phri_as_scope_global_summary((phri_as_scope_global_t*)an_obj, stream);
            break;
        case kphri_as_scope_kind_section:
            __phri_as_scope_section_summary((phri_as_scope_code_t*)an_obj, stream, 0);
            break;
        case kphri_as_scope_kind_block:
            __phri_as_scope_block_summary((phri_as_scope_code_t*)an_obj, stream, 0);
            break;
    }
}

//

static phri_as_class_t __phri_as_class_scope = {
        .version = 0,
        .name = "scope",
        .base_addl_bytes = sizeof(phri_as_scope_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_scope_init,
            .finalize = __phri_as_scope_finalize,
            .copy = NULL,
            .equal = NULL,
            .hashcode = NULL,
            .summary = __phri_as_scope_summary
        }
    };

//

__attribute__((constructor))
void
__phri_as_scope_class_init(void)
{
    __phri_as_scope_class_id = phri_as_class_register(&__phri_as_class_scope);
    fprintf(stderr, "INFO:  Registered scope class = %u.\n", __phri_as_scope_class_id);
}

//
////
//

phri_as_scope_ref
phri_as_scope_create_global(
    unsigned int    flags
)
{
    phri_as_scope_global_t  *global = (phri_as_scope_global_t*)phri_as_class_alloc(
                                                    __phri_as_scope_class_id, 
                                                    sizeof(phri_as_scope_global_t) - sizeof(phri_as_scope_t));
    if ( global ) {
        phri_as_obj_set_flag(global, kphri_as_scope_kind_global | (flags & kphri_as_scope_flag_use_case));
        global->sections = phri_as_array_create(&phri_as_obj_array_item_fns, 1, false);
        if ( ! global->sections ) {
            phri_as_obj_release((phri_as_obj_ref)global);
            global = NULL;
        }
    }
    return (phri_as_scope_ref)global;
}

//

phri_as_scope_ref
phri_as_scope_create_section(
    phri_as_scope_ref   a_scope,
    phri_as_str_ref     name,
    bool                is_lookup_only,
    bool                should_set_focus
)
{
    phri_as_scope_global_t      *global = __phri_as_scope_walk_to_global(a_scope);
    phri_as_scope_code_t        *the_section = NULL;
    unsigned int                i, i_max;
    
    /* This shouldn't be possible... */
    if ( ! global ) return NULL;
    
    /* Does a section with that name exist? */
    i = 0, i_max = phri_as_array_length(global->sections);
    while ( i < i_max ) {
        the_section = (phri_as_scope_code_t*)phri_as_array_item_at_index(global->sections, i++);
        if ( phri_as_str_compare(name, true, phri_as_scope_get_name((phri_as_scope_ref)the_section)) == kphri_ordered_same ) {
            if ( should_set_focus ) global->cur_scope = (phri_as_scope_ref)the_section;
            return (phri_as_scope_ref)the_section;
        }
    }
    
    /* No such section, let's create it! */
    the_section = (phri_as_scope_code_t*)phri_as_class_alloc(
                                                    __phri_as_scope_class_id, 
                                                    sizeof(phri_as_scope_code_t) - sizeof(phri_as_scope_t));
    if ( the_section ) {
        /* Set the global scope as our parent: */
        the_section->common.parent = (phri_as_scope_ref)global;
        
        /* Copy the parent's flags and add our own: */
        phri_as_obj_set_flag(the_section,
                kphri_as_scope_kind_section | phri_as_obj_get_flag(global, kphri_as_scope_flag_use_case));
                
        /* Create source and sub-scope arrays, set the name: */
        the_section->source = NULL, the_section->blocks = NULL;
        if ( ! (the_section->source = phri_as_array_create(&phri_as_obj_array_item_fns, 0, false)) ||
             ! (the_section->blocks = phri_as_array_create(&phri_as_obj_array_item_fns, 0, false)) ||
             ! __phri_as_scope_set_value_for_symbol((phri_as_scope_ref)the_section, phri_as_symbol_section_name, (phri_as_obj_ref)name, true) ||
             ! __phri_as_scope_add_child((phri_as_scope_t*)the_section) )
        {
            phri_as_obj_release(the_section);
            the_section = NULL;
        } else {
            phri_as_obj_release(the_section);
            if ( should_set_focus ) global->cur_scope = (phri_as_scope_ref)the_section;
        }
    }
    return (phri_as_scope_ref)the_section;
}

//

phri_as_scope_ref
phri_as_scope_create_block(
    phri_as_scope_ref   a_scope,
    bool                should_set_focus
)
{
    phri_as_scope_global_t      *global = __phri_as_scope_walk_to_global(a_scope);
    phri_as_scope_code_t        *the_block = NULL;
    
    /* This shouldn't be possible... */
    if ( ! global ) return NULL;
    
    if ( phri_as_scope_kind(a_scope) & kphri_as_scope_kind_has_code ) {
        the_block = (phri_as_scope_code_t*)phri_as_class_alloc(
                                                    __phri_as_scope_class_id, 
                                                    sizeof(phri_as_scope_code_t) - sizeof(phri_as_scope_t));
        
        if ( the_block ) {
            /* Set the global scope as our parent: */
            the_block->common.parent = a_scope;
            
            /* Copy the parent's flags and add our own: */
            phri_as_obj_set_flag(the_block,
                    kphri_as_scope_kind_block | phri_as_obj_get_flag(a_scope, kphri_as_scope_flag_use_case));
                    
            /* Create source and sub-scope arrays: */
            the_block->source = NULL, the_block->blocks = NULL;
            if ( ! (the_block->source = phri_as_array_create(&phri_as_obj_array_item_fns, 0, false)) ||
                 ! (the_block->blocks = phri_as_array_create(&phri_as_obj_array_item_fns, 0, false)) ||
                 ! __phri_as_scope_add_child((phri_as_scope_t*)the_block) )
            {
                phri_as_obj_release(the_block);
                the_block = NULL;
            } else {
                phri_as_obj_release(the_block);
                if ( should_set_focus ) global->cur_scope = (phri_as_scope_ref)the_block;
            }
        }
    }
    return (phri_as_scope_ref)the_block;
}

//

unsigned int
phri_as_scope_kind(
    phri_as_scope_ref   a_scope
)
{
    return phri_as_obj_get_flag(a_scope, kphri_as_scope_kind_mask);
}

//

phri_as_scope_ref
phri_as_scope_parent(
    phri_as_scope_ref   a_scope
)
{
    return a_scope->parent;
}

//

phri_as_scope_ref
phri_as_scope_global(
    phri_as_scope_ref   a_scope
)
{
    return (phri_as_scope_ref)__phri_as_scope_walk_to_global(a_scope);
}

//

phri_as_scope_ref
phri_as_scope_current_scope(
    phri_as_scope_ref   a_scope
)
{
    phri_as_scope_global_t *global = __phri_as_scope_walk_to_global(a_scope);
    
    if ( ! global ) return NULL;
    return global->cur_scope ? (phri_as_scope_ref)global->cur_scope : (phri_as_scope_ref)global;
}

//

void
phri_as_scope_set_current_scope(
    phri_as_scope_ref   a_scope
)
{
    phri_as_scope_global_t *global = __phri_as_scope_walk_to_global(a_scope);
    
    if ( global ) global->cur_scope = a_scope;
}

//

phri_as_obj_ref
phri_as_scope_value_for_symbol(
    phri_as_scope_ref   a_scope,
    phri_as_str_ref     symbol,
    bool                is_local_only
)
{
    phri_as_obj_ref     value = NULL;
    
    if ( a_scope->symtab ) {
        value = (phri_as_obj_ref)phri_as_hashtable_value_for_key(a_scope->symtab, symbol);
    }
    if ( ! value && ! is_local_only ) {
        while ( (a_scope = a_scope->parent) ) {
            value = (phri_as_obj_ref)phri_as_hashtable_value_for_key(a_scope->symtab, symbol);
        }
    }
    return value;
}

//

phri_as_number_ref
phri_as_scope_number_for_symbol(
    phri_as_scope_ref   a_scope,
    phri_as_str_ref     symbol,
    bool                is_local_only
)
{
    phri_as_obj_ref     value = phri_as_scope_value_for_symbol(a_scope, symbol, is_local_only);
    
    if ( value ) {
        if ( phri_as_obj_is_instance(value, phri_as_number_get_type_id()) ) return (phri_as_number_ref)value;
        if ( phri_as_obj_is_instance(value, phri_as_expr_get_type_id()) ) {
            phri_as_expr_ref    expr = (phri_as_expr_ref)value;
            phri_as_number_ref  N;
            
            if ( phri_as_expr_evaluate(expr, a_scope, &N) ) return N;
        }
    }
    return NULL;
}

//

bool
phri_as_scope_set_value_for_symbol(
    phri_as_scope_ref   a_scope,
    phri_as_str_ref     symbol,
    phri_as_obj_ref     value,
    bool                should_allow_overwrite
)
{
    char                prefix = phri_as_str_char_at_index(symbol, 0);
    
    if ( isalnum(prefix) ) return __phri_as_scope_set_value_for_symbol(a_scope, symbol, value, should_allow_overwrite);
    return false;
}

//

phri_as_hashtable_ref
phri_as_scope_symtab(
    phri_as_scope_ref   a_scope
)
{
    return a_scope->symtab;
}

//

phri_as_array_ref
phri_as_scope_sub_scopes(
    phri_as_scope_ref   a_scope
)
{
    if ( phri_as_obj_get_flag(a_scope, kphri_as_scope_kind_mask) == kphri_as_scope_kind_global ) {
        phri_as_scope_global_t *global = (phri_as_scope_global_t*)a_scope;
        
        return global->sections;
    } else {
        phri_as_scope_code_t    *code = (phri_as_scope_code_t*)a_scope;
        
        return code->blocks;
    }
}


//

uint32_t
phri_as_scope_get_origin(
    phri_as_scope_ref   a_scope
)
{
    phri_as_number_ref  origin = NULL;
    
    if ( a_scope->symtab ) origin = (phri_as_number_ref)phri_as_hashtable_value_for_key(a_scope->symtab, phri_as_symbol_origin);
    if ( ! origin && a_scope->parent ) return a_scope->parent->pc;
    return origin ? phri_as_number_value_u32(origin) : 0UL;
}

void
phri_as_scope_clear_origin(
    phri_as_scope_ref   a_scope
)
{
    phri_as_number_ref  origin = NULL;
    
    if ( a_scope->symtab && phri_as_hashtable_has_key(a_scope->symtab, phri_as_symbol_origin) )
        phri_as_hashtable_delete_value_for_key(a_scope->symtab, phri_as_symbol_origin);
}

bool
phri_as_scope_set_origin(
    phri_as_scope_ref   a_scope,
    uint32_t            origin
)
{
    bool                rc = false;
    
    if ( phri_as_obj_get_flag(a_scope, kphri_as_scope_kind_mask) != kphri_as_scope_kind_block ) {
        phri_as_number_ref  origin_as_num = phri_as_number_create_unsigned(origin);
        
        rc = __phri_as_scope_set_value_for_symbol(a_scope, phri_as_symbol_origin, (phri_as_obj_ref)origin_as_num, false);
        phri_as_obj_release(origin_as_num);
    }
    return rc;
}

bool
phri_as_scope_set_origin_with_number(
    phri_as_scope_ref   a_scope,
    phri_as_number_ref  origin
)
{
    bool                rc = false;
    
    if ( phri_as_obj_get_flag(a_scope, kphri_as_scope_kind_mask) != kphri_as_scope_kind_block ) {
        rc = __phri_as_scope_set_value_for_symbol(a_scope, phri_as_symbol_origin, (phri_as_obj_ref)origin, false);
    }
    return rc;
}

//

phri_as_str_ref
phri_as_scope_get_name(
    phri_as_scope_ref   a_scope
)
{
    if ( phri_as_obj_get_flag(a_scope, kphri_as_scope_kind_mask) == kphri_as_scope_kind_section ) {
        if ( a_scope->symtab ) return (phri_as_str_ref)phri_as_hashtable_value_for_key(a_scope->symtab, phri_as_symbol_section_name);
    }
    return NULL;
}

//

unsigned int
phri_as_scope_source_count(
    phri_as_scope_ref   a_scope
)
{
    return (phri_as_scope_kind(a_scope) & kphri_as_scope_kind_has_code) ?
                phri_as_array_length(((phri_as_scope_code_t*)a_scope)->source) :
                0UL;
}

//


bool
phri_as_scope_append_source(
    phri_as_scope_ref       a_scope,
    phri_as_srcline_ref     srcline
)
{
    /* If the scope is global and there are no sections yet, create the default
       section: */
    if ( (phri_as_scope_kind(a_scope) & kphri_as_scope_kind_mask) == kphri_as_scope_kind_global ) {
        phri_as_scope_global_t *global = (phri_as_scope_global_t*)a_scope;
        
        if ( ! global->cur_scope ) {
            /* Add the default section: */
            a_scope = phri_as_scope_create_section(a_scope, phri_as_default_section_name, false, true);
            if ( ! a_scope ) return false;
        }
    }
    if ( phri_as_scope_kind(a_scope) & kphri_as_scope_kind_has_code ) {
        return phri_as_array_append_item(((phri_as_scope_code_t*)a_scope)->source, (const void*)srcline);
    }
    return false;
}

//

bool
phri_as_scope_init_instr_iter(
    phri_as_scope_ref       a_scope,
    phri_as_array_iter_t    *instr_iter

)
{
    if ( (phri_as_scope_kind(a_scope) & kphri_as_scope_kind_mask) == kphri_as_scope_kind_global ) {
        return false;
    } else {
        phri_as_scope_code_t    *this_scope = (phri_as_scope_code_t*)a_scope;
        
        phri_as_array_init_iter(this_scope->source, instr_iter);
        return true;
    }
}

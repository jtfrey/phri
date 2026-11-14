
#ifndef __PHRI_AS_SCOPE_H__
#define __PHRI_AS_SCOPE_H__

#include "phri-as-class.h"
#include "phri-as-str.h"
#include "phri-as-number.h"
#include "phri-as-array.h"
#include "phri-as-hashtable.h"

/* Forward declare the srcline type: */
typedef struct phri_as_srcline * phri_as_srcline_ref;

typedef struct phri_as_scope * phri_as_scope_ref;

/**
 * Get the class id used by source-scooping objects
 */
phri_as_class_id_t phri_as_scope_get_type_id(void);

/**
 * The variety of scope that an instance embodies
 * The scope kind is a bitfield stored in the object's flags.
 */
enum {
    kphri_as_scope_kind_global        = 0b00,     /*!< the root of a scope hierarchy */
    kphri_as_scope_kind_reserved      = 0b01,     /*!< an unused scope type */
    kphri_as_scope_kind_section       = 0b10,     /*!< a top-level named code container */
    kphri_as_scope_kind_block         = 0b11,     /*!< an anonymous sub-scope */
    kphri_as_scope_kind_mask          = 0b11,      /*!< bitmask for the scope kind field */
    kphri_as_scope_kind_has_code      = 0b10      /*!< bit that is set on all scope kinds that can
                                                       contain source code */
};

/**
 * Additional scope flags
 */
enum {
    kphri_as_scope_flag_use_case      = 0b100,  /*!< symbol tables should honor case */
};

extern phri_as_str_ref phri_as_default_section_name;
extern phri_as_str_ref phri_as_symbol_section_name;
extern phri_as_str_ref phri_as_symbol_origin;

/**
 * Create a new global scope
 * Creates a global scope object that acts as the root of a hierarchy
 * of source sections and blocks.
 * @return                  NULL on error, a global \ref phri_as_scope object
 */
phri_as_scope_ref phri_as_scope_create_global(unsigned int flags);

/**
 * Create a new section scope
 * The global scope associated with \p a_scope is found and a new section scope
 * is created — if one with the given \p name does not already exist.
 * @param a_scope           scope into whose global parent the new section will
 *                          be added (can be global, section, or a block)
 * @param name              name of the section
 * @param is_lookup_only    if true, only return an existing section scope with
 *                          the given name, do not allocate if it does not exist
 * @param should_set_focus  if true, make the new section the in-focus scope for
 *                          this hierarchy
 * @return                  NULL on error, a \ref phri_as_scope object otherwise
 */
phri_as_scope_ref phri_as_scope_create_section(phri_as_scope_ref a_scope, phri_as_str_ref name, bool is_lookup_only, bool should_set_focus);

/**
 * Create a new child block scope
 * If \p a_scope is a section or block, this function creates a new child
 * scope of the block kind.
 * @param a_scope           scope that will be the parent of the new block
 * @param should_set_focus  if true, make the new block the in-focus scope for
 *                          this hierarchy
 * @return                  NULL on error, the new \ref phri_as_scope otherwise
 */
phri_as_scope_ref phri_as_scope_create_block(phri_as_scope_ref a_scope, bool should_set_focus);

/**
 * Get the kind of a scope
 * Returns the kind of scope that \p a_scope is.
 */
unsigned int phri_as_scope_kind(phri_as_scope_ref a_scope);

/**
 * Get the parent scope in which a scope exists
 * Returns the parent scope of \p a_scope.  If \p a_scope is a global
 * scope, the result will be NULL.
 */
phri_as_scope_ref phri_as_scope_parent(phri_as_scope_ref a_scope);

/**
 * Get the global scope in which a scope exists
 * Backtrack the parent chain of \p a_scope and return the global scope
 * at the tree's root.
 */
phri_as_scope_ref phri_as_scope_global(phri_as_scope_ref a_scope);

/**
 * Get the in-focus scope for a scoping hierarchy
 * Returns the current in-focus scope in the global (root) scope of \p a_scope.
 */
phri_as_scope_ref phri_as_scope_current_scope(phri_as_scope_ref a_scope);

/**
 * Make a_scope the in-focus scope for its hierarchy
 * Set the current scope in the global (root) scope of \p a_scope to
 * \p a_scope.  Subsequent code additions will tareget \p a_scope until
 * a different scope is given focus.
 */
void phri_as_scope_set_current_scope(phri_as_scope_ref a_scope);

/**
 * Lookup a symbol in the context of a scope
 * If a symbol is defined in \p a_scope with the given name, the value associated
 * with that symbol is returned.  Otherwise, if \p is_local_only is false all parent
 * scopes will be checked for a value.  Ultimately, failure will return NULL.
 * @param a_scope       the (starting) scope to check for \p symbol
 * @param symbol        the symbol name to lookup
 * @param is_local_only if true, do NOT check parent scopes when the symbol is not
 *                      defined in \p a_scope
 * @return              the value associated with \p symbol, or NULL
 */
phri_as_obj_ref phri_as_scope_value_for_symbol(phri_as_scope_ref a_scope, phri_as_str_ref symbol, bool is_local_only);

/**
 * Lookup (resolved) numerical value of a symbol in the context of a scope
 * If a symbol is defined in \p a_scope with the given name, the value associated
 * with that symbol the number value is returned if when evaluated the value can
 * be fully resolved.  Otherwise, if \p is_local_only is false all parent
 * scopes will be checked in like fashion.  Ultimately, failure will return NULL.
 * @param a_scope       the (starting) scope to check for \p symbol
 * @param symbol        the symbol name to lookup
 * @param is_local_only if true, do NOT check parent scopes when the symbol is not
 *                      defined in \p a_scope
 * @return              the number associated with \p symbol, or NULL
 */
phri_as_number_ref phri_as_scope_number_for_symbol(phri_as_scope_ref a_scope, phri_as_str_ref symbol, bool is_local_only);

/**
 * Set the value of a symbol in the given scope
 * In the context of \p a_scope, set the named \p symbol to have the provided
 * \p value.  The \p symbol and \p value are in-general retained and not copied when
 * added to the symbol table.  It's also typically an error to redefine an existing
 * symbol; that behavior can be overridden by passing true for \p should_allow_overwrite.
 * @param a_scope                   the scope to which \p symbol is to be added
 * @param symbol                    the symbol name to add
 * @param value                     the value of the symbol
 * @param should_allow_overwrite    if the symbol exists in the context of \p a_scope,
 *                                  allow the value to be changed
 * @return                          boolean true if successful, otherwise false
 */
bool phri_as_scope_set_value_for_symbol(phri_as_scope_ref a_scope, phri_as_str_ref symbol, phri_as_obj_ref value, bool should_allow_overwrite);

phri_as_hashtable_ref phri_as_scope_symtab(phri_as_scope_ref a_scope);

phri_as_array_ref phri_as_scope_sub_scopes(phri_as_scope_ref a_scope);

uint32_t phri_as_scope_get_origin(phri_as_scope_ref a_scope);
void phri_as_scope_clear_origin(phri_as_scope_ref a_scope);
bool phri_as_scope_set_origin(phri_as_scope_ref a_scope, uint32_t origin);
bool phri_as_scope_set_origin_with_number(phri_as_scope_ref a_scope, phri_as_number_ref origin);

phri_as_str_ref phri_as_scope_get_name(phri_as_scope_ref a_scope);

unsigned int phri_as_scope_source_count(phri_as_scope_ref a_scope);
bool phri_as_scope_append_source(phri_as_scope_ref a_scope, phri_as_srcline_ref srcline);

bool phri_as_scope_init_instr_iter(phri_as_scope_ref a_scope, phri_as_array_iter_t *instr_iter);

#endif /* __PHRI_AS_SCOPE_H__ */

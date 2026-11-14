

#include "phri-as-class-private.h"
#include "phri-as-str.h"
#include "phri-as-number.h"
#include "phri-as-data.h"
#include "phri-as-array.h"
#include "phri-as-hashtable.h"
#include "phri-as-token.h"
#include "phri-as-expr.h"
#include "phri-as-rsvdword.h"
#include "phri-as-scope.h"
#include "phri-as-logging.h"
#include "phri-as-srcmgr.h"

//

bool
print_dict(
    const void  *key,
    const void  *value,
    const void  *context
)
{
    const char  *KEY = (const char*)key;
    int64_t     VALUE = (int64_t)value;
    FILE        *stream = (FILE*)context;
    
    fprintf(stream, "'%s' => %lld\n", KEY, VALUE);
    return true;
}

//

int
main(
    int         argc,
    const char* argv[]
)
{    
    phri_as_str_ref         mstr = phri_as_str_create_mutable();
    unsigned int            n_chars, n_lines;
    
    while ( ! feof(stdin) && phri_as_mutable_str_append_lines_from_file(mstr, stdin, &n_chars, &n_lines) ) {
        printf("[%u/%u] %.*s\n", n_chars, n_lines, phri_as_str_length(mstr), phri_as_str_charptr(mstr));
        phri_as_mutable_str_delete_all(mstr);
    }
    phri_as_obj_release(mstr);
    
    phri_as_srcmgr_ref      srcmgr = phri_as_srcmgr_create(kphri_as_scope_flag_use_case);
    
    phri_as_srcmgr_add_srcfile(srcmgr, "test.asm");
    
    phri_as_srcmgr_listing(srcmgr, stdout);
    
    phri_as_obj_release(srcmgr);
    
    return 0;
}
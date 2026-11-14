
#ifndef __PHRI_AS_SRCMGR_H__
#define __PHRI_AS_SRCMGR_H__

#include "phri-as-class.h"
#include "phri-as-str.h"
#include "phri-as-array.h"
#include "phri-as-scope.h"

typedef struct phri_as_srcline * phri_as_srcline_ref;

typedef struct phri_as_srcmgr * phri_as_srcmgr_ref;

phri_as_srcmgr_ref phri_as_srcmgr_create(unsigned int global_scope_flags);

bool phri_as_srcmgr_add_srcfile(phri_as_srcmgr_ref the_srcmgr, const char *filepath);

void phri_as_srcmgr_listing(phri_as_srcmgr_ref the_srcmgr, FILE *out_stream);

#endif /* __PHRI_AS_SRCMGR_H__ */

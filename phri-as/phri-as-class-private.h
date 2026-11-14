
#ifndef __PHRI_AS_CLASS_PRIVATE_H__
#define __PHRI_AS_CLASS_PRIVATE_H__

#include "phri-as-class.h"

typedef struct phri_as_obj {
    struct {
#ifdef BITS_BIG_ENDIAN
        uint32_t            flags    : 12;
        uint32_t            refcount : 12;
        uint32_t            class_id :  8;
#else
        uint32_t            class_id :  8;
        uint32_t            refcount : 12;
        uint32_t            flags    : 12;
#endif
    };
} phri_as_obj_t;


enum {
    kphi_as_obj_flag_is_constant        = 1 << 11,
    kphi_as_obj_flag_is_not_alloced     = 1 << 10
};

#define phri_as_obj_init(C, O) __phri_as_obj_init((C), (phri_as_obj_t*)(O))
phri_as_obj_ref __phri_as_obj_init(phri_as_class_id_t the_class, phri_as_obj_ref obj);

#define phri_as_obj_get_flag(O, F)      (((phri_as_obj_t*)(O))->flags & (F))
#define phri_as_obj_clear_flag(O, F)    (((phri_as_obj_t*)(O))->flags &= ~(F))
#define phri_as_obj_set_flag(O, F)      (((phri_as_obj_t*)(O))->flags |= (F))
#define phri_as_obj_set_mflag(O, M, F)  (((phri_as_obj_t*)(O))->flags = \
                                            (((phri_as_obj_t*)(O))->flags & ~(M)) | \
                                            ((F) & (M)))

#endif /* __PHRI_AS_CLASS_PRIVATE_H__ */

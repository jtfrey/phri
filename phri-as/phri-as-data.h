
#ifndef __PHRI_AS_DATA_H__
#define __PHRI_AS_DATA_H__

#include "phri-as-class.h"

typedef struct phri_as_data * phri_as_data_ref;

phri_as_class_id_t phri_as_data_get_type_id(void);


phri_as_data_ref phri_as_data_create(unsigned int capacity, bool is_fixed_capacity);
phri_as_data_ref phri_as_data_create_with_bytes(const uint8_t *bytes_ptr, unsigned int n_bytes, bool is_fixed_capacity);
phri_as_data_ref phri_as_data_create_byte_fill(uint8_t byte, unsigned int n_bytes);
phri_as_data_ref phri_as_data_create_word_fill(uint16_t word, unsigned int n_words);
phri_as_data_ref phri_as_data_create_merged(bool is_fixed_capacity, uint8_t pad_byte, phri_as_data_ref data1, unsigned int alignment, ...);

unsigned int phri_as_data_length(phri_as_data_ref the_data);
bool phri_as_data_set_length(phri_as_data_ref the_data, unsigned int length);

const void* phri_as_data_pointer(phri_as_data_ref the_data);

bool phri_as_data_append_bytes(phri_as_data_ref the_data, const uint8_t *bytes_ptr, unsigned int n_bytes);
bool phri_as_data_append_words(phri_as_data_ref the_data, const uint16_t *words_ptr, unsigned int n_words);

unsigned int phri_as_data_append_line_from_file(phri_as_data_ref the_data, FILE *fptr);

#endif /* __PHRI_AS_DATA_H__ */

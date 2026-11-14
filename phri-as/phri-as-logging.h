
#ifndef __PHRI_AS_LOGGING_H__
#define __PHRI_AS_LOGGING_H__

#include "phri-as-class.h"

/**
 * Type of a reference to a logger
 */
typedef struct phri_as_logger * phri_as_logger_ref;

/**
 * Get the class id used by logger objects
 */
phri_as_class_id_t phri_as_logger_get_type_id(void);

enum {
    kphri_as_loglevel_critical      = -10,
    kphri_as_loglevel_error         =   0,
    kphri_as_loglevel_warning       =  10,
    kphri_as_loglevel_info          =  20,
    kphri_as_loglevel_debug         =  30
};

typedef enum {
    kphri_as_msg_source_none        = 0,
    kphri_as_msg_source_lexer,
    kphri_as_msg_source_parser,
    kphri_as_msg_source_expression,
    kphri_as_msg_source_generator
} phri_as_msg_source_t;

extern phri_as_logger_ref phri_as_logger_default;

phri_as_logger_ref phri_as_logger_create(int maxlevel);

int phri_as_logger_level(phri_as_logger_ref the_logger);
int phri_as_logger_inc_level(phri_as_logger_ref the_logger, int delta_level);
int phri_as_logger_set_level(phri_as_logger_ref the_logger, int loglevel);

unsigned int phri_as_logger_msgcount(phri_as_logger_ref the_logger);

unsigned int phri_as_logger_count_at_level(phri_as_logger_ref the_logger, int loglevel);

void phri_as_logger_purge(phri_as_logger_ref the_logger);
void phri_as_logger_writeout(phri_as_logger_ref the_logger, FILE *stream, bool should_purge);

void phri_as_logger_logmsg(
        phri_as_logger_ref      the_logger,
        int                     level,
        phri_as_msg_source_t    source,
        const char              *debug_src_file,
        int                     debug_src_line,
        int                     err_code,
        const char              *fmt,
        ...);

void phri_as_logger_vlogmsg(
        phri_as_logger_ref      the_logger,
        int                     level,
        phri_as_msg_source_t    source,
        const char              *debug_src_file,
        int                     debug_src_line,
        int                     err_code,
        const char              *fmt,
        va_list                 argv);


#define CRITICAL(E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_critical, \
                kphri_as_msg_source_none, __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)
#define CRITICALS(S, E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_critical, (S), \
                __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)

#define ERROR(E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_error, \
                kphri_as_msg_source_none, __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)
#define ERRORS(S, E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_error, (S), \
                __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)

#define WARNING(E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_warning, \
                kphri_as_msg_source_none, __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)
#define WARNINGS(S, E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_warning, (S), \
                __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)

#define INFO(E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_info, \
                kphri_as_msg_source_none, __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)
#define INFOS(S, E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_info, (S), \
                __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)

#define DEBUG(E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_debug, \
                kphri_as_msg_source_none, __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)
#define DEBUGS(S, E, F, ...) \
            phri_as_logger_logmsg(phri_as_logger_default, kphri_as_loglevel_debug, (S), \
                __FILE__, __LINE__, (int)(E), (F), ##__VA_ARGS__)


#endif /* __PHRI_AS_LOGGING_H__ */

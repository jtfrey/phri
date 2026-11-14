
#include "phri-as-logging.h"
#include "phri-as-class-private.h"
#include "phri-as-str.h"
#include "phri-as-array.h"

//

static const char* __phri_as_logger_source_names[] = {
            "GENERAL",
            "LEXER",
            "PARSER",
            "EXPRESSION",
            "GENERATOR" };

//

static phri_as_class_id_t __phri_as_logger_class_id = -1;

phri_as_class_id_t
phri_as_logger_get_type_id(void)
{
    return __phri_as_logger_class_id;
}

//

typedef struct phri_as_logger {
    phri_as_obj_t       base;       /*!< base object fields */
    int                 maxlevel;   /*!< retain all logged lines of AT LEAST this level */
    unsigned int        counts[5];  /*!< we will only ever get one critical, but count it anyway */
    phri_as_array_ref   loglines;   /*!< array of logged information */
} phri_as_logger_t;

//

static inline
phri_as_array_ref
__phri_as_logger_loglines(
    phri_as_logger_t    *the_logger
)
{
    if ( ! the_logger->loglines ) the_logger->loglines = phri_as_array_create(&phri_as_cstr_dup_array_item_fns, 0, false);
    return the_logger->loglines;
}

//

static
const char*
__phri_as_logger_level_to_cstr(
    int     level
)
{
    if ( level < kphri_as_loglevel_error ) return "CRITICAL";
    if ( level < kphri_as_loglevel_warning ) return "ERROR";
    if ( level < kphri_as_loglevel_info ) return "WARNING";
    if ( level < kphri_as_loglevel_debug ) return "INFO";
    return "DEBUG";
}

//

phri_as_obj_ref
__phri_as_logger_init(
    phri_as_obj_ref     an_obj
)
{
    phri_as_logger_t    *logger_obj = (phri_as_logger_t*)an_obj;
    
    logger_obj->maxlevel = kphri_as_loglevel_error;
    logger_obj->loglines = NULL;
    return an_obj;
}

//

void
__phri_as_logger_finalize(
    phri_as_obj_ref     an_obj
)
{
    phri_as_logger_t    *logger_obj = (phri_as_logger_t*)an_obj;
    
    if ( logger_obj->loglines ) phri_as_obj_release(logger_obj->loglines);
}

//

void
__phri_as_logger_summary(
    phri_as_obj_ref     an_obj,
    FILE                *stream
)
{
    phri_as_logger_t    *logger_obj = (phri_as_logger_t*)an_obj;
    
    fprintf(stream, "[maxlevel=%s|n_msg=%u] ",
            __phri_as_logger_level_to_cstr(logger_obj->maxlevel),
            phri_as_array_length(logger_obj->loglines));
}

//

phri_as_class_t __phri_as_class_logger = {
        .version = -1,
        .name = "logger",
        .base_addl_bytes = sizeof(phri_as_logger_t) - sizeof(phri_as_obj_t),
        .callbacks = {
            .init = __phri_as_logger_init,
            .finalize = __phri_as_logger_finalize,
            .copy = NULL,
            .equal = NULL,
            .hashcode = NULL,
            .summary = __phri_as_logger_summary
        }
    };

//

static phri_as_logger_t __phri_as_logger_default = {
        .base.class_id = -1,
        .base.flags = kphi_as_obj_flag_is_constant,
        .base.refcount = 1,
        .maxlevel = kphri_as_loglevel_error,
        .loglines = NULL };

phri_as_logger_ref phri_as_logger_default = &__phri_as_logger_default;

//

__attribute__((constructor))
void
__phri_as_logger_class_init(void)
{
    __phri_as_logger_class_id = phri_as_class_register(&__phri_as_class_logger);
    __phri_as_logger_default.base.class_id = __phri_as_logger_class_id;
    fprintf(stderr, "INFO:  Registered logger class = %u.\n", __phri_as_logger_class_id);
}

__attribute__((destructor))
void
__phri_as_logger_class_uninit(void)
{
    phri_as_logger_writeout(phri_as_logger_default, stderr, false);
}

//
////
//

phri_as_logger_ref
phri_as_logger_create(
    int         maxlevel
)
{
    phri_as_logger_t    *new_logger = (phri_as_logger_t*)phri_as_class_alloc(__phri_as_logger_class_id, 0);  
    
    if ( new_logger ) phri_as_logger_set_level(new_logger, maxlevel);
    return new_logger;
}

//

int
phri_as_logger_level(
    phri_as_logger_ref  the_logger
)
{
    return the_logger->maxlevel;
}

//

int
phri_as_logger_inc_level(
    phri_as_logger_ref  the_logger,
    int                 delta_level
)
{
    return phri_as_logger_set_level(the_logger, the_logger->maxlevel + delta_level);
}

//

int
phri_as_logger_set_level(
    phri_as_logger_ref  the_logger,
    int                 loglevel
)
{
    if ( loglevel < kphri_as_loglevel_critical ) loglevel = kphri_as_loglevel_critical;
    else if ( loglevel > kphri_as_loglevel_debug ) loglevel = kphri_as_loglevel_debug;
    return (the_logger->maxlevel = loglevel);
}

//

unsigned int
phri_as_logger_msgcount(
    phri_as_logger_ref  the_logger
)
{
    return the_logger->loglines ? phri_as_array_length(the_logger->loglines) : 0UL;
}

//

unsigned int
phri_as_logger_count_at_level(
    phri_as_logger_ref  the_logger,
    int                 loglevel
)
{
    if ( loglevel <= kphri_as_loglevel_critical ) return the_logger->counts[0];
    else if ( loglevel <= kphri_as_loglevel_error ) return the_logger->counts[1];
    else if ( loglevel <= kphri_as_loglevel_warning ) return the_logger->counts[2];
    else if ( loglevel <= kphri_as_loglevel_info ) return the_logger->counts[3];
    return the_logger->counts[4];
}

//

void
phri_as_logger_purge(
    phri_as_logger_ref  the_logger
)
{
    if ( the_logger->loglines ) phri_as_array_delete_all_items(the_logger->loglines);
}

//

void
phri_as_logger_writeout(
    phri_as_logger_ref  the_logger,
    FILE                *stream,
    bool                should_purge
)
{
    if ( the_logger->loglines ) {
        phri_as_array_iter_t    line_iter;
        const char              *log_line;
        
        phri_as_array_init_iter(the_logger->loglines, &line_iter);
        while ( (log_line = phri_as_array_iter_next(line_iter, const char*)) ) {
            fprintf(stream, "%s\n", log_line);
        }
        if ( should_purge ) phri_as_array_delete_all_items(the_logger->loglines);
    }
}

//

void
phri_as_logger_logmsg(
    phri_as_logger_ref      the_logger,
    int                     level,
    phri_as_msg_source_t    source,
    const char              *debug_src_file,
    int                     debug_src_line,
    int                     err_code,
    const char              *fmt,
    ...
)
{
    va_list                 argv;
    
    va_start(argv, fmt);
    phri_as_logger_vlogmsg(the_logger, level, source, debug_src_file, debug_src_line, err_code, fmt, argv);
    va_end(argv);
}

//

void
phri_as_logger_vlogmsg(
    phri_as_logger_ref      the_logger,
    int                     level,
    phri_as_msg_source_t    source,
    const char              *debug_src_file,
    int                     debug_src_line,
    int                     err_code,
    const char              *fmt,
    va_list                 argv
)
{
    static char             static_strbuffer[128];
    static char             *strbuffer = static_strbuffer;
    static unsigned int     strbuffer_len = sizeof(static_strbuffer);

    /* Update the tally */
    if ( level <= kphri_as_loglevel_critical ) the_logger->counts[0]++;
    else if ( level <= kphri_as_loglevel_error ) the_logger->counts[1]++;
    else if ( level <= kphri_as_loglevel_warning ) the_logger->counts[2]++;
    else if ( level <= kphri_as_loglevel_info ) the_logger->counts[3]++;
    else the_logger->counts[4]++;

    if ( level <= the_logger->maxlevel ) {
        phri_as_array_ref       loglines;
        va_list                 argv_copy;
        int                     n_char = 1, log_line_len;
        const char              *err_code_fmt = NULL,
                                *level_cstr = __phri_as_logger_level_to_cstr(level),
                                *suffix_fmt = NULL;
        char                    *log_line = NULL;
        
        /* Calculate line length: */
        if ( err_code != 0 ) {
            err_code_fmt = " (err = %d)";
            n_char += snprintf(NULL, 0, err_code_fmt, err_code);
        }
        
        n_char += snprintf(NULL, 0,
                    "%s %s: ",
                    __phri_as_logger_source_names[source], level_cstr);
                    
        va_copy(argv_copy, argv);
        n_char += vsnprintf(NULL, 0, fmt, argv_copy);
        va_end(argv_copy);
        
        if ( the_logger->maxlevel >= kphri_as_loglevel_info && debug_src_file ) {
            suffix_fmt = " [%s:%d]";
            n_char += snprintf(NULL, 0, suffix_fmt, debug_src_file, debug_src_line);
        }
        
        if ( n_char >= strbuffer_len ) {
            size_t      new_bufferlen = (n_char + 1024) / 1024;
            
            strbuffer = (char*)malloc(new_bufferlen * 1024);
            if ( ! strbuffer ) {
                strbuffer = static_strbuffer;
                return;
            }
            strbuffer_len = new_bufferlen * 1024;
        }
        
        /* Write the string: */
        log_line = strbuffer, log_line_len = n_char;
        n_char = snprintf(log_line, log_line_len, "%s %s: ",
                            __phri_as_logger_source_names[source], level_cstr);
        log_line += n_char, log_line_len -= n_char;
        
        va_copy(argv_copy, argv);
        n_char += vsnprintf(log_line, log_line_len, fmt, argv_copy);
        log_line += n_char, log_line_len -= n_char;
        va_end(argv_copy);
        
        if ( err_code_fmt ) {
            n_char += snprintf(log_line, log_line_len, err_code_fmt, err_code);
            log_line += n_char, log_line_len -= n_char;
        }
        
        if ( suffix_fmt ) {
            n_char += snprintf(log_line, log_line_len, suffix_fmt, debug_src_file, debug_src_line);
            log_line += n_char, log_line_len -= n_char;
        }
        
        /* If this is a critical error, dump the rest of what's in the array, then this
           error, then cleanup and exit. */
        if ( level <= kphri_as_loglevel_critical ) {
            phri_as_logger_writeout(the_logger, stderr, false);
            fprintf(stderr, "%s\n", strbuffer);
            exit(err_code);
        }
        
        /* Add to the line array: */
        if ( (loglines = __phri_as_logger_loglines(the_logger)) ) {
            phri_as_array_append_item(loglines, strbuffer);
        }
    }    
}

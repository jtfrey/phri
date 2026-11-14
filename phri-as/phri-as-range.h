
#ifndef __PHRI_AS_RANGE_H__
#define __PHRI_AS_RANGE_H__

#include "phri.h"

/**
 * A range of positive integer values (and possibly zero)
 * The range of integers includes the \p length values starting with
 * \p location.
 */
typedef struct {
    unsigned int        location;   /*!< start of the range */
    unsigned int        length;     /*!< count of integers in the range */
} phri_as_range_t;

/**
 * Constant containing an empty range
 * A range with length of zero and a location other than max integer.
 */
extern const phri_as_range_t phri_as_empty_range;

/**
 * Constant containing an invalid range
 * A range with length of zero and max integer as the location.
 */
extern const phri_as_range_t phri_as_invalid_range;

/**
 * Is a range empty?
 * A range with a length of zero is an empty range, regardless of what
 * the location might be.
 * @param R     the range to test
 * @return      boolean true if \p R is empty, false otherwise
 */
#define phri_as_range_is_empty(R)   ((R).length == 0)

/**
 * Is a range empty with location of (-1)?
 * A range with a length of zero and its location at the maximum integer
 * value is an invalid range.
 * @param R     the range to test
 * @return      boolean true if \p R is invalid, false otherwise
 */
#define phri_as_range_is_invalid(R) (((R).length == 0) && ((R).location == (unsigned int)-1))

/**
 * Create a range with a location and length
 * Initializes and returns a \ref phri_as_range_t starting at \p location
 * and running through \p length integers.
 */
static inline
phri_as_range_t
phri_as_range_make(
    unsigned int        location,
    unsigned int        length
)
{
    phri_as_range_t     r = { .location = location, .length = length };
    return r;
}

/**
 * Calculates the integer just beyond the end of the range
 */
static inline
unsigned int
phri_as_range_max(
    phri_as_range_t     r
)
{
    return r.location + r.length;
}

static inline
phri_as_range_t
phri_as_range_adjust(
    phri_as_range_t     r,
    int                 dloc
)
{
    phri_as_range_t     rprime = { .location = r.location + dloc,
                                   .length = r.length - dloc };
    return rprime;
}

/**
 * Are two ranges equivalent?
 * @param r1        first range
 * @param r2        second range
 * @return          boolean true if the ranges cover the same integer
 *                  values
 */
static inline
bool
phri_as_range_equal(
    phri_as_range_t     r1,
    phri_as_range_t     r2
)
{
    return (r1.location == r2.location) && (r1.length == r2.length);
}

/**
 * Does a range contain a specific integer value?
 * @param r         range
 * @param i         integer value to check
 * @return          boolean true if \p i is within range \p r
 */
static inline
bool
phri_as_range_contains(
    phri_as_range_t     r,
    unsigned int        i
)
{
    return ((i >= r.location) && (i - r.location < r.length));
}

/**
 * Find the range of integers that occur in both ranges
 * @param r1        first range
 * @param r2        second range
 * @return          the range of integers in common between \p r1 and \p r2
 *                  or the \ref phri_as_empty_range value if the two ranges
 *                  do not intersect
 */
static inline
phri_as_range_t
phri_as_range_intersect(
    phri_as_range_t     r1,
    phri_as_range_t     r2
)
{
    phri_as_range_t     out_r;
    
    if ( phri_as_range_contains(r1, r2.location) ) {
        return ( phri_as_range_max(r2) > phri_as_range_max(r1) ) ?
                        phri_as_range_make(r1.location, phri_as_range_max(r2) - r1.location) :
                        r1;
    }
    else if ( phri_as_range_contains(r2, r1.location) ) {
        return ( phri_as_range_max(r1) > phri_as_range_max(r2) ) ?
                        phri_as_range_make(r2.location, phri_as_range_max(r1) - r2.location) :
                        r2;
    }
    return phri_as_empty_range;
}

/**
 * Does a range fully contain another range?
 * @param r_super   superior range
 * @param r_sub     subordinate range
 * @return          boolean true if \p r_super fully contains \p r_sub
 */
static inline
bool
phri_as_range_is_subrange(
    phri_as_range_t     r_super,
    phri_as_range_t     r_sub
)
{
    unsigned int        r_super_max = phri_as_range_max(r_super),
                        r_sub_max = phri_as_range_max(r_sub);
                        
    return (((r_sub.location >= r_super.location) && (r_sub.location < r_super_max)) &&
            (r_sub_max <= r_super_max)) ? true : false;
}

#endif /* __PHRI_AS_RANGE_H__ */

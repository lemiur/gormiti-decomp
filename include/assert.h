/*
 * assert.h: MSL C's assert. Minimal: release builds (NDEBUG) compile it to nothing.
 */
#ifndef _MSL_ASSERT_H
#define _MSL_ASSERT_H

#ifdef __cplusplus
extern "C" {
#endif

void __msl_assertion_failed(const char* condition, const char* filename, const char* funcname, int lineno);

#ifdef __cplusplus
}
#endif

#ifdef NDEBUG
#define assert(condition) ((void)0)
#else
#define assert(condition) \
    ((condition) ? ((void)0) : __msl_assertion_failed(#condition, __FILE__, __func__, __LINE__))
#endif

#endif

#ifndef C_MINI__CTLS
#define C_MINI__CTLS

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common_base/log.h"

#ifdef C_MINI__TESTS

#	define C_MINI__CTLS_EARG     C_MINI__LOG_EARG
#	define C_MINI__CTLS_EALLOC   C_MINI__LOG_EALLOC
#	define C_MINI__CTLS_SUCCESS  C_MINI__LOG_SUCCESS
#	define C_MINI__CTLS_FAILLURE C_MINI__LOG_FAIL

#endif

/**
 * \defgroup ctls C-types Thread Local Storage
**/

/**
 * \defgroup ctls_internals C-types TLS internals
 * \brief internal storage and key, not part of the public API
**/

#ifndef C_MINI__CTLS_CAP
#	ifdef C_MINI__TESTS
#		define C_MINI__CTLS_CAP 16
#	else
#		define C_MINI__CTLS_CAP 256
#	endif // !C_MINI__TESTS
#endif     // !C_MINI__CTLS_CAP

#ifdef C_MINI__CTLS_INTERNAL
/**
 * \var ctls_key tls key used by the ctls system
 * \ingroup ctls_internals
**/
extern pthread_key_t ctls_key;
#endif // C_MINI__CTLS_INTERNAL

/**
 * \brief enum to typedef the ctls encapsulated types
 * \param CTLS_CHAR char representation value
 * \param CTLS_INT int representation value
 * \param CTLS_LONG long representation value
 * \param CTLS_PTR pointer representation value
 * \ingroup ctls
**/
enum e_cm_ctls_type {
	CTLS_CHAR = 0,
	CTLS_INT,
	CTLS_LONG,
	CTLS_PTR,
};

/**
 * \brief type-safe abstraction of base c types for ctls system.
 * \param type enum of c types.
 * \param value union of different possible interpretation of data.
 * \ingroup ctls
**/
typedef struct {
	enum e_cm_ctls_type type;
	union {
		char  c;
		int   i;
		long  l;
		void *p;
	} value;
} t_cm_ctls_typewrap;

#ifdef C_MINI__CTLS_INTERNAL
/**
 * \brief the array of Thread Local Storage for C-type. Fast but limited to
 * c-types.
 * \param v_name array of names for the different entries.
 * \param vals array of values for the different entries.
 * \param len length of the array currently being used.
 * \note if you want to increase the CTLS_CAP it's STRONGLY recommended to not
 * go over 256
 * \ingroup ctls_internals
**/
typedef struct s_cm_ctlsv {
	const char        *v_name[C_MINI__CTLS_CAP];
	t_cm_ctls_typewrap vals[C_MINI__CTLS_CAP];
	size_t             len;
} t_cm_ctlsv;

#endif // C_MINI__CTLS_INTERNAL

/**
 * \name Entries
 * Insert, look up, test and remove named C-type values.
 * @{
**/
/**
 * \brief remove the named value from the current thread's storage
 * \ingroup ctls
**/
bool                ctls_rm(const char *name);
/**
 * \brief check whether the current thread stores a value under name
 * \ingroup ctls
**/
bool                ctls_has(const char *name);
/**
 * \brief store a wrapped C-type value under name in the current thread
 * \ingroup ctls
**/
bool                ctls_set(const char *name, t_cm_ctls_typewrap init_val);
/**
 * \brief return the wrapped value stored under name, or NULL
 * \ingroup ctls
**/
t_cm_ctls_typewrap *ctls_get(const char *name);
/**
 * \brief return the number of values stored by the current thread
 * \ingroup ctls
**/
size_t              ctls_len(void);
/** @} **/

/**
 * \name Dump
 * Print stored values for diagnostics.
 * @{
**/
/**
 * \brief write a human-readable representation of a wrapped value to fd
 * \ingroup ctls
**/
bool    ctls_dump_typewrap(t_cm_ctls_typewrap t, int fd);
/**
 * \brief write every value stored by the current thread to fd
 * \ingroup ctls
**/
ssize_t ctls_dump_all(int fd);
/** @} **/

#endif // !C_MINI__CTLS

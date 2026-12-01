#ifndef C_MINI__VTLS
#define C_MINI__VTLS

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "common_base/log.h"

#ifdef C_MINI__TESTS

#	define C_MINI__VTLS_EARG     C_MINI__LOG_EARG
#	define C_MINI__VTLS_EALLOC   C_MINI__LOG_EALLOC
#	define C_MINI__VTLS_SUCCESS  C_MINI__LOG_SUCCESS
#	define C_MINI__VTLS_FAILLURE C_MINI__LOG_FAIL

#endif

/**
 * \defgroup vtls Voided-type Thread Local Storage
**/

/**
 * \defgroup vtls_internals Voided-type TLS internals
 * \brief internal storage types and key, not part of the public API
**/

#ifdef C_MINI__VTLS_INTERNAL
#	ifndef C_MINI__VTLS_START_SIZE

#		ifdef C_MINI__TESTS
#			define C_MINI__VTLS_START_SIZE 4
#		else // || C_MINI__TESTS
#			define C_MINI__VTLS_START_SIZE 16
#		endif // !C_MINI__TESTS

#	endif // !C_MINI__VTLS_START_SIZE

/**
 * \typedef t_cm_vtls
 * \brief the vtls key-value structure
 * \var v_name the name of the variable
 * \var var the value to associate the name with, (memory ptr)
 * \var size_e the size of the data to save
 * \ingroup vtls_internals
**/
typedef struct s_cm_vtls {
	const char *v_name;
	void       *var;
	size_t      size_e;
} t_cm_vtls_key;

/**
 * \typedef t_cm_vtls_array
 * \brief the vtls key-value holder structure
 * \var data the array of key-values
 * \var len the length of current key-value
 * \var cap maximum number of elements
 * \ingroup vtls_internals
**/
typedef struct s_cm_tlsv_array {
	t_cm_vtls_key *data;
	size_t         len;
	size_t         cap;
} t_cm_vtls;

/**
 * \var vtls_key tls key for the vtls system
 * \ingroup vtls_internals
**/
extern pthread_key_t vtls_key;
#endif // C_MINI__VTLS_INTERNAL

/**
 * \name Entries
 * Insert, look up, test, measure and remove named values.
 * @{
**/
/**
 * \brief remove the named value from the current thread's storage
 * \ingroup vtls
**/
bool vtls_rm(const char *v_name);

/**
 * \brief return a pointer to the named value, or NULL
 * \ingroup vtls
**/
void  *vtls_get(const char *v_name);
/**
 * \brief return the byte size of the named value, or 0
 * \ingroup vtls
**/
size_t vtls_sizeof(const char *v_name);
/**
 * \brief copy the named value into out
 * \ingroup vtls
**/
bool   vtls_getout(const char *v_name, void *out);
/**
 * \brief return the number of values stored by the current thread
 * \ingroup vtls
**/
size_t vtls_len(void);

/**
 * \brief check whether the current thread stores a value under v_name
 * \ingroup vtls
**/
bool vtls_has(const char *v_name);

/**
 * \brief copy v_size bytes from v_val into the named slot
 * \ingroup vtls
**/
bool vtls_set(const char *v_name, void *v_val, size_t v_size);
/** @} **/

/**
 * \name Dump
 * Print stored values for diagnostics.
 * @{
**/
/**
 * \brief write the named value to fd
 * \ingroup vtls
**/
bool    vtls_dump(const char *v_name, int fd);
/**
 * \brief write every value stored by the current thread to fd
 * \ingroup vtls
**/
ssize_t vtls_dump_all(int fd);
/** @} **/

#endif // C_MINI__VTLS

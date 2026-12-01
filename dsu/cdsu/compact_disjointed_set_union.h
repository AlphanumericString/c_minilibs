#ifndef C_MINI__CDSU
#define C_MINI__CDSU

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common_base/log.h"
#ifdef C_MINI__TESTS

#	define C_MINI__CDSU_LOG_EARG   C_MINI__LOG_EARG
#	define C_MINI__CDSU_LOG_EALLOC C_MINI__LOG_EALLOC
#	define C_MINI__CDSU_LOG_FAIL   C_MINI__LOG_FAIL

#	define C_MINI__CDSU_LOG_SUCCESS C_MINI__LOG_SUCCESS

#endif // !C_MINI__TESTS

/**
 * \defgroup cdsu Compact DSU (disjointed set union)
**/

/**
 * \typedef t_cm_cdsu
 * \brief cdsu struct represents a compact dsu (disjointed set union)
 * \param parent list of ids for the parent of nodes
 * \param rank   rank of a node, closer to 0 = closer to the source
 * \param size number of nodes the dsu can hold
 * \param components number of different sets present in the DSU
 * \param rp_single_alloc boolean on whether the rank and parent were allocated
 * from a single contiguous allocation
 * \ingroup cdsu
**/
typedef struct s_cm_compact_disjointed_set_union {
	uint16_t *parent;
	uint16_t *rank;

	size_t size;
	size_t components;
	bool   rp_single_alloc;
} t_cm_cdsu;

/**
 * \name Lifecycle
 * Create, initialize, grow, clear and release a compact DSU.
 * @{
**/
/**
 * \brief allocate and initialize a compact DSU with n nodes
 * \ingroup cdsu
**/
t_cm_cdsu *cdsu_new(size_t n);
/**
 * \brief initialize a compact DSU from caller-owned parent and rank arrays
 * \ingroup cdsu
**/
t_cm_cdsu *cdsu_new_from_arrays(size_t n, uint16_t *parents, uint16_t *rank);
/**
 * \brief initialize a caller-owned compact DSU with n nodes
 * \ingroup cdsu
**/
t_cm_cdsu *cdsu_init(t_cm_cdsu *to_init, size_t n);
/**
 * \brief initialize a caller-owned compact DSU from existing arrays
 * \ingroup cdsu
**/
t_cm_cdsu *cdsu_init_from_arrays(t_cm_cdsu *to_init, size_t size,
                                 uint16_t *parent, uint16_t *rank);
/**
 * \brief grow the DSU so that it can hold n nodes
 * \ingroup cdsu
**/
bool       cdsu_grow(t_cm_cdsu *to_init, size_t n);
/**
 * \brief reset the DSU to n independent single-node sets
 * \ingroup cdsu
**/
bool       cdsu_clr(t_cm_cdsu *dsu);
/**
 * \brief release the storage owned by the DSU
 * \ingroup cdsu
**/
void       cdsu_destroy(t_cm_cdsu *ds);
/**
 * \brief release the storage owned by the DSU and free the struct itself
 * \ingroup cdsu
**/
void       cdsu_free(t_cm_cdsu **ds);
/** @} **/

/**
 * \name State and capacity
 * Inspect the size, connectivity and structural integrity of the DSU.
 * @{
**/
/**
 * \brief return the maximum tree depth in the DSU
 * \ingroup cdsu
**/
int    cdsu_max_depth(const t_cm_cdsu *dsu);
/**
 * \brief return the number of nodes the DSU can hold
 * \ingroup cdsu
**/
size_t cdsu_size(const t_cm_cdsu *dsu);
/**
 * \brief return the number of disjoint sets currently in the DSU
 * \ingroup cdsu
**/
size_t cdsu_nb_components(const t_cm_cdsu *dsu);
/**
 * \brief check the internal consistency of the DSU
 * \ingroup cdsu
**/
bool   cdsu_validate(const t_cm_cdsu *dsu);
/** @} **/

/**
 * \name Set operations
 * Query membership, union sets, find roots and compress paths.
 * @{
**/
/**
 * \brief check whether x and y belong to the same set, with path compression
 * \ingroup cdsu
**/
bool   cdsu_is_related(t_cm_cdsu *ds, size_t x, size_t y);
/**
 * \brief check whether x and y belong to the same set without mutating the DSU
 * \ingroup cdsu
**/
bool   cdsu_strict_is_related(const t_cm_cdsu *ds, size_t x, size_t y);
/**
 * \brief merge the sets containing x and y
 * \ingroup cdsu
**/
bool   cdsu_union(t_cm_cdsu *ds, size_t x, size_t y);
/**
 * \brief return the root of x, compressing the path along the way
 * \ingroup cdsu
**/
size_t cdsu_find(t_cm_cdsu *ds, size_t x);
/**
 * \brief return the root of x without mutating the DSU
 * \ingroup cdsu
**/
size_t cdsu_strict_find(const t_cm_cdsu *ds, size_t x);
/**
 * \brief compress every node to point directly at its root and return the
 * number of components
 * \ingroup cdsu
**/
size_t cdsu_compress_all(t_cm_cdsu *ds);
/** @} **/

#endif // !C_MINI__CDSU

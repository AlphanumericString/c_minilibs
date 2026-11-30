#include <stdint.h>
#include <stdlib.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief duplicates the round buffer with nb_elem_added new empty slots
 * \param rb the old round buffer
 * \param nb_elem_added number of additional elements
 * \return newly allocated t_cm_rb or NULL if alloc fails
 * \note yields a newly grown rb to not invalidate i_pos and o_pos
 * \note a mirrored source keeps a mirrored destination; a plain source keeps
 * the rb_create fallback behaviour and may be upgraded to a magic buffer
 * \ingroup rb
**/
t_cm_rb *rb_grow(const t_cm_rb *rb, size_t nb_elem_added) {
	t_cm_rb *new_rb;
	size_t   new_cap;
	size_t   count;

	if (!rb_is_valid(rb) || nb_elem_added > SIZE_MAX - rb->nb_max) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return NULL;
	}
	new_cap = rb->nb_max + nb_elem_added;
	new_rb  = malloc(sizeof(t_cm_rb));
	if (!new_rb) {
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
		return NULL;
	}
	*new_rb = (t_cm_rb){0};
	if (rb->mirrored) {
		if (!rb_create_magic(new_rb, rb->sz_e, new_cap)) {
			free(new_rb);
			CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
			return NULL;
		}
	} else if (!rb_create(new_rb, rb->sz_e, new_cap)) {
		free(new_rb);
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
		return NULL;
	}
	count = rbi_count_get(rb);
	if (count) rbi_copy_out(rb, rbi_opos_get(rb), count, new_rb->array);
	rbi_opos_set(new_rb, 0);
	rbi_count_set(new_rb, count);
	rbi_ipos_set(new_rb, rbi_wrap(new_rb, count));
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return new_rb;
}

/**
 * \brief grow the round buffer in place by nb_elem_added empty slots
 * \param rb the round buffer to grow
 * \param nb_elem_added number of additional elements
 * \return true on success, false on invalid arguments or allocation failure
 * \note the live elements are preserved in FIFO order and normalized so the
 * output head is 0
 * \note on failure rb is left untouched
 * \warning this is a structural mutation: it must only run while the buffer is
 * quiescent, or under rb_lock in the threaded build. A concurrent producer or
 * consumer may read the old storage while it is being released.
 * \ingroup rb
**/
bool rb_grow_in_place(t_cm_rb *rb, size_t nb_elem_added) {
	t_cm_rb *grown;

	if (!rb_is_valid(rb) || nb_elem_added > SIZE_MAX - rb->nb_max) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	grown = rb_grow(rb, nb_elem_added);
	if (!grown) return (false);
	rbi_adopt_storage(rb, grown);
	free(grown);
	RBI_WAKE_FULL(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

#include <stdlib.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief release the backing storage and zero the storage fields
 * \param rb the round buffer whose storage is released
 * \ingroup rb_internals
**/
static void rbi_release_storage(t_cm_rb *rb) {
	if (rb->array) {
		if (rb->mirrored) rbi_unmap_ring(rb->array, rb->map_size);
		else free(rb->array);
	}
	rb->array    = NULL;
	rb->nb_max   = 0;
	rb->sz_e     = 0;
	rb->map_size = 0;
	rb->mirrored = false;
	rbi_count_set(rb, 0);
	rbi_ipos_set(rb, 0);
	rbi_opos_set(rb, 0);
}

/**
 * \brief frees the inner buffer and resets all inner fields to 0. does not free
 * the rb struct itself
 * \param rb the round buffer to destroy
 * \note arrays given to rb_from_array are freed as well: the buffer owns them
 * \warning destruction must be quiescent: never call it while another thread is
 * blocked in rb_push_block / rb_pop_block or is using the buffer
 * \ingroup rb
**/
void rb_destroy(t_cm_rb *rb) {
	if (!rb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return;
	}
	rbi_release_storage(rb);
	rbi_sync_destroy(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
}

/**
 * \internal
 * \brief take ownership of src's backing storage and release rb's old storage
 * \param rb destination round buffer
 * \param src source round buffer, zeroed after the transfer
 * \note only the storage and position fields move: the destination mutex and
 * condition variables are preserved, and the source synchronization objects
 * are destroyed
 * \ingroup rb_internals
**/
void rbi_adopt_storage(t_cm_rb *rb, t_cm_rb *src) {
	void  *old_array;
	size_t old_map_size;
	bool   old_mirrored;

	if (!rb || !src || rb == src) return;
	old_array    = rb->array;
	old_map_size = rb->map_size;
	old_mirrored = rb->mirrored;

	rb->array    = src->array;
	rb->nb_max   = src->nb_max;
	rb->sz_e     = src->sz_e;
	rb->map_size = src->map_size;
	rb->mirrored = src->mirrored;
	rbi_count_set(rb, rbi_count_get(src));
	rbi_ipos_set(rb, rbi_ipos_get(src));
	rbi_opos_set(rb, rbi_opos_get(src));

	src->array    = NULL;
	src->nb_max   = 0;
	src->sz_e     = 0;
	src->map_size = 0;
	src->mirrored = false;
	rbi_count_set(src, 0);
	rbi_ipos_set(src, 0);
	rbi_opos_set(src, 0);
	rbi_sync_destroy(src);

	if (old_array) {
		if (old_mirrored) rbi_unmap_ring(old_array, old_map_size);
		else free(old_array);
	}
}

/**
 * \internal
 * \brief clear the buffer without taking the lock
 * \param rb the round buffer
 * \ingroup rb_internals
**/
void rbi_clr_locked(t_cm_rb *rb) {
	if (!rb) return;
	rbi_opos_set(rb, 0);
	rbi_ipos_set(rb, 0);
	rbi_count_set(rb, 0);
}

/**
 * \brief reset i_pos and o_pos, effectively setting the whole buffer as ok to
 * push to
 * \param rb the round buffer to clear
 * \ingroup rb
**/
void rb_clr(t_cm_rb *rb) {
	if (!rb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return;
	}
	RBI_LOCK(rb);
	rbi_clr_locked(rb);
	RBI_WAKE_FULL(rb);
	RBI_UNLOCK(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
}
/**
 * \brief frees the rb inner and outer
 * \param rb the round buffer to free
 * \ingroup rb
**/
void rb_free(t_cm_rb **rb) {
	if (!rb || !*rb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return;
	}
	rb_destroy(*rb);
	free(*rb);
	*rb = NULL;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
}

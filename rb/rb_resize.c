#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief move the live elements into a smaller buffer of target capacity
 * \param rb the round buffer
 * \param target requested element capacity, at least the live element count
 * and at least one element
 * \return true on success (including when no shrink is possible), false on
 * allocation or mapping failure
 * \note a mirrored buffer stays mirrored and page rounded; a plain buffer gets
 * an exact malloc capacity
 * \note the original buffer is left untouched on failure
 * \ingroup rb_internals
**/
static bool rbi_shrink_to(t_cm_rb *rb, size_t target) {
	t_cm_rb tmp = {0};
	void   *array;
	size_t  count;

	if (target >= rb->nb_max) return (true);
	count = rbi_count_get(rb);
	if (rb->mirrored) {
		if (!rb_create_magic(&tmp, rb->sz_e, target)) return (false);
		if (tmp.nb_max >= rb->nb_max) {
			// page rounding keeps the same window: no shrink is possible
			rb_destroy(&tmp);
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
			return (true);
		}
	} else {
		array = malloc(target * rb->sz_e);
		if (!array) {
			CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
			return (false);
		}
		if (!rb_from_array(&tmp, array, target, rb->sz_e)) {
			free(array);
			CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
			return (false);
		}
	}
	if (count) rbi_copy_out(rb, rbi_opos_get(rb), count, tmp.array);
	rbi_opos_set(&tmp, 0);
	rbi_count_set(&tmp, count);
	rbi_ipos_set(&tmp, rbi_wrap(&tmp, count));
	rbi_adopt_storage(rb, &tmp);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief resize the number of live elements, keeping the youngest elements
 * \param rb the round buffer
 * \param n new number of live elements
 * \param fill pointer to the value copied into every new element. Use NULL to
 * zero-fill them
 * \return true on success, false on invalid arguments or allocation failure
 * \note growing appends at the input head and grows the capacity in place when
 * needed
 * \note shrinking drops the oldest elements first, unlike rb_resize in the da
 * module: a ring buffer keeps its most recent data
 * \note n == 0 clears the buffer
 * \warning this is a structural mutation: it must only run while the buffer is
 * quiescent, or under rb_lock in the threaded build
 * \ingroup rb
**/
bool rb_resize(t_cm_rb *rb, size_t n, const void *fill) {
	size_t count;
	size_t i;
	size_t i_pos;

	if (!rb_is_valid(rb) || n > SIZE_MAX / rb->sz_e) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	if (n == count) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
		return (true);
	}
	if (n < count) {
		if (!n) {
			rbi_clr_locked(rb);
		} else {
			// keep the youngest n elements: advance the output head
			rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + (count - n)));
			rbi_count_set(rb, n);
		}
		RBI_WAKE_FULL(rb);
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
		return (true);
	}
	if (n > rb->nb_max && !rb_grow_in_place(rb, n - rb->nb_max)) return (false);
	i_pos = rbi_ipos_get(rb);
	for (i = count; i < n; i++) {
		if (fill) memcpy(rbi_get_pos(rb, i_pos), fill, rb->sz_e);
		else memset(rbi_get_pos(rb, i_pos), 0, rb->sz_e);
		i_pos = rbi_wrap(rb, i_pos + 1);
	}
	rbi_ipos_set(rb, i_pos);
	rbi_count_set(rb, n);
	RBI_WAKE_ALL(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief shrink the capacity of the round buffer to fit its live elements
 * \param rb the round buffer
 * \return true on success (or when no shrink is possible), false on allocation
 * or mapping failure
 * \note a mirrored buffer keeps one page as its minimum capacity and stays
 * mirrored; a plain buffer shrinks to the exact live element count
 * \note the capacity never goes below one element, so an empty plain buffer
 * shrinks to one slot
 * \note the live elements are copied in FIFO order and normalized so the output
 * head is 0
 * \warning this is a structural mutation: it must only run while the buffer is
 * quiescent, or under rb_lock in the threaded build
 * \ingroup rb
**/
bool rb_shrink(t_cm_rb *rb) {
	bool   ok;
	size_t target;

	if (!rb_is_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	target = rbi_count_get(rb);
	if (!target) target = 1;
	ok = rbi_shrink_to(rb, target);
	if (ok) RBI_WAKE_ALL(rb);
	return (ok);
}

/**
 * \brief shrink the capacity of the round buffer while keeping free slots
 * \param rb the round buffer
 * \param keep_n minimum number of free capacity elements to keep
 * \return true on success (or when no shrink is possible), false on allocation
 * or mapping failure
 * \note the target capacity is the live element count plus keep_n, with a
 * minimum of one element
 * \note a mirrored buffer keeps its page-rounded capacity and stays mirrored; a
 * plain buffer gets an exact capacity
 * \warning this is a structural mutation: it must only run while the buffer is
 * quiescent, or under rb_lock in the threaded build
 * \ingroup rb
**/
bool rb_shrink_min(t_cm_rb *rb, size_t keep_n) {
	bool   ok;
	size_t count;
	size_t target;

	if (!rb_is_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	if (keep_n > SIZE_MAX - count) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	target = count + keep_n;
	if (!target) target = 1;
	ok = rbi_shrink_to(rb, target);
	if (ok) RBI_WAKE_ALL(rb);
	return (ok);
}

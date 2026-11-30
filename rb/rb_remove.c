#include <string.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief pop the oldest element without taking the lock
 * \param rb the round buffer
 * \param elem_out optional copy destination
 * \return pointer to the popped slot, or NULL when empty
 * \note the caller must hold the buffer lock, or guarantee quiescence
 * \ingroup rb_internals
**/
static void *rbi_pop_locked(t_cm_rb *rb, void *elem_out) {
	void *return_val;

	return_val = rb_peek(*rb, elem_out);
	if (!return_val) return (NULL);
	rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + 1));
	rbi_count_dec(rb);
	return (return_val);
}

/**
 * \internal
 * \brief pop up to n elements without taking the lock
 * \param rb the round buffer
 * \param n number of elements to pop
 * \param elem_out optional copy destination
 * \return pointer to the first popped slot, or NULL when empty
 * \note the caller must hold the buffer lock, or guarantee quiescence
 * \ingroup rb_internals
**/
static void *rbi_npop_locked(t_cm_rb *rb, size_t n, void *elem_out) {
	void *return_val;

	if (!n) return (NULL);
	if (n > rb_size(*rb)) n = rb_size(*rb);
	return_val = rb_npeek(*rb, n, elem_out);
	if (!return_val) return (NULL);
	rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + n));
	rbi_count_set(rb, rbi_count_get(rb) - n);
	return (return_val);
}

/**
 * \brief removes n elements
 * \param rb the round buffer
 * \param n number of elements to drop
 * \return true if removes n elements, false otherwise
 * \ingroup rb
**/
bool rb_drop(t_cm_rb *rb, size_t n) {
	if (!rb || !n) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	RBI_LOCK(rb);
	if (n >= rbi_count_get(rb)) {
		rbi_clr_locked(rb);
	} else {
		rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + n));
		rbi_count_set(rb, rbi_count_get(rb) - n);
	}
	RBI_WAKE_FULL(rb);
	RBI_UNLOCK(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief return pointer to the next element, if elem_out is given copy the
 * value to it
 * \param rb the round buffer
 * \param elem_out pointer where the peeked element will be copied (optional)
 * \return pointer to the element in the buffer
 * \ingroup rb
**/
void *rb_peek(t_cm_rb rb, void *elem_out) {
	unsigned char *pos;

	pos = rb_at(rb, 0);
	if (elem_out) {
		if (pos) {
			memcpy(elem_out, pos, rb.sz_e);
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
		} else {
			memset(elem_out, 0, rb.sz_e);
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
		}
	}
	return (pos);
}

/**
 * \brief return pointer to the next n elements, if elem_out is given copy the
 * values to it
 * \param rb the round buffer
 * \param n number of elements to peek
 * \param elem_out pointer where the elements will be copied (optional)
 * \return pointer to the first element in the buffer
 * \ingroup rb
**/
void *rb_npeek(t_cm_rb rb, size_t n, void *elem_out) {
	unsigned char *pos;

	if (!rb.array) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	if (n > rb_size(rb)) n = rb_size(rb);
	if (!n) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
		return (NULL);
	}
	pos = rb_at(rb, 0);
	if (elem_out) rbi_copy_out(&rb, rbi_head_off(&rb, 0), n, elem_out);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (pos);
}

/**
 * \brief returns removed element position, if elem_out copy removed elem to it
 * \param rb the round buffer
 * \param elem_out pointer where the removed element will be copied (optional)
 * \return pointer to the removed element in the buffer
 * \note in the threaded build the returned pointer is only valid while no
 * other thread mutates the buffer after unlock; use elem_out for a safe copy
 * \ingroup rb
**/
void *rb_pop(t_cm_rb *rb, void *elem_out) {
	void *return_val;

	if (!rb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	RBI_LOCK(rb);
	return_val = rbi_pop_locked(rb, elem_out);
	if (return_val) RBI_SIGNAL_FULL(rb);
	RBI_UNLOCK(rb);
	if (!return_val) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_FAIL)
		return (return_val);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (return_val);
}

/**
 * \brief returns first removed element position, if elem_out copy values to it
 * \param rb the round buffer
 * \param n number of elements to pop
 * \param elem_out pointer where the elements will be copied (optional)
 * \return pointer to the first removed element in the buffer
 * \ingroup rb
**/
void *rb_npop(t_cm_rb *rb, size_t n, void *elem_out) {
	void *return_val;

	if (!rb || !n) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	RBI_LOCK(rb);
	return_val = rbi_npop_locked(rb, n, elem_out);
	if (return_val) RBI_WAKE_FULL(rb);
	RBI_UNLOCK(rb);
	if (!return_val) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_FAIL)
		return (return_val);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (return_val);
}

#ifdef C_MINI__RB_THREADED

/**
 * \brief pop the oldest element, blocking while the buffer is empty
 * \param rb the round buffer
 * \param elem_out pointer where the element is copied; may be NULL to discard
 * \return true on success, false on invalid arguments or pthread failure
 * \note the element is copied out under the lock; no internal pointer escapes
 * \ingroup rb
**/
bool rb_pop_block(t_cm_rb *rb, void *elem_out) {
	t_cm_rb_sync *sync;

	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max || !rb->sync) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	sync = rb->sync;
	pthread_mutex_lock(&sync->lock);
	while (rbi_count_get(rb) == 0) {
		if (pthread_cond_wait(&sync->not_empty, &sync->lock)) {
			pthread_mutex_unlock(&sync->lock);
			CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_FAIL)
			return (false);
		}
	}
	if (elem_out) memcpy(elem_out, rbi_get_pos(rb, rbi_opos_get(rb)), rb->sz_e);
	rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + 1));
	rbi_count_dec(rb);
	pthread_cond_signal(&sync->not_full);
	pthread_mutex_unlock(&sync->lock);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief pop the oldest element, blocking while empty, with a deadline
 * \param rb the round buffer
 * \param elem_out pointer where the element is copied; may be NULL to discard
 * \param abs_timeout absolute CLOCK_MONOTONIC deadline, or NULL to wait forever
 * \return true on success, false on timeout, invalid arguments or pthread error
 * \ingroup rb
**/
bool rb_pop_block_timed(t_cm_rb *rb, void *elem_out,
                        const struct timespec *abs_timeout) {
	t_cm_rb_sync *sync;
	int           rc;

	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max || !rb->sync) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	sync = rb->sync;
	pthread_mutex_lock(&sync->lock);
	while (rbi_count_get(rb) == 0) {
		if (abs_timeout)
			rc = pthread_cond_timedwait(&sync->not_empty, &sync->lock,
			                            abs_timeout);
		else rc = pthread_cond_wait(&sync->not_empty, &sync->lock);
		if (rc) {
			pthread_mutex_unlock(&sync->lock);
			CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_FAIL)
			return (false);
		}
	}
	if (elem_out) memcpy(elem_out, rbi_get_pos(rb, rbi_opos_get(rb)), rb->sz_e);
	rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + 1));
	rbi_count_dec(rb);
	pthread_cond_signal(&sync->not_full);
	pthread_mutex_unlock(&sync->lock);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

#endif // C_MINI__RB_THREADED

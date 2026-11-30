#include <stdint.h>
#include <string.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief true when rb can accept a push
 * \param rb the round buffer
 * \param data the element source
 * \return true when every field needed by the push path is set
 * \ingroup rb_internals
**/
static bool rbi_push_valid(const t_cm_rb *rb, const void *data) {
	return (rb && data && rb->array && rb->sz_e && rb->nb_max);
}

/**
 * \internal
 * \brief add a value to rb, overwriting the oldest element when full
 * \param rb the round buffer
 * \param data the element to push
 * \param out_count optional; receives the number of elements dropped
 * \return true on success
 * \note the caller must hold the buffer lock, or guarantee quiescence
 * \ingroup rb_internals
**/
static bool rbi_push_locked(t_cm_rb *rb, const void *data, size_t *out_count) {
	size_t i_pos;
	size_t count;

	if (out_count) *out_count = 0;
	count = rbi_count_get(rb);
	i_pos = rbi_ipos_get(rb);
	memcpy(rbi_get_pos(rb, i_pos), data, rb->sz_e);
	rbi_ipos_set(rb, rbi_wrap(rb, i_pos + 1));
	if (count == rb->nb_max) {
		rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + 1));
		if (out_count) *out_count = 1;
	} else {
		rbi_count_inc(rb);
	}
	return (true);
}

/**
 * \internal
 * \brief add values to rb, overwriting the oldest elements when full
 * \param rb the round buffer
 * \param data the elements to push
 * \param nb_elem number of elements to push
 * \param out_count optional; receives the number of elements dropped
 * \return true on success
 * \note the caller must hold the buffer lock, or guarantee quiescence
 * \ingroup rb_internals
**/
static bool rbi_npush_locked(t_cm_rb *rb, const void *data, size_t nb_elem,
                             size_t *out_count) {
	const unsigned char *sdata;
	size_t               cap;
	size_t               clipped = 0;
	size_t               count;
	size_t               drop;
	size_t               i_pos;
	size_t               orig_n;

	if (out_count) *out_count = 0;
	cap    = rb->nb_max;
	count  = rbi_count_get(rb);
	orig_n = nb_elem;
	sdata  = data;
	if (orig_n > cap) {
		clipped = orig_n - cap;
		if (clipped > SIZE_MAX / rb->sz_e) return (false);
		sdata  += rb->sz_e * clipped;
		nb_elem = cap;
	}
	if (!nb_elem) return (true);
	i_pos = rbi_ipos_get(rb);
	rbi_copy_in(rb, i_pos, sdata, nb_elem);
	if (orig_n >= cap) {
		// the whole buffer is replaced, oldest element is the old input head
		rbi_opos_set(rb, i_pos);
		rbi_count_set(rb, cap);
		drop = count + clipped;
	} else if (nb_elem > cap - count) {
		drop = nb_elem - (cap - count);
		rbi_opos_set(rb, rbi_wrap(rb, rbi_opos_get(rb) + drop));
		rbi_ipos_set(rb, rbi_wrap(rb, i_pos + nb_elem));
		rbi_count_set(rb, cap);
	} else {
		drop = 0;
		rbi_ipos_set(rb, rbi_wrap(rb, i_pos + nb_elem));
		rbi_count_set(rb, count + nb_elem);
	}
	if (out_count) *out_count = drop;
	return (true);
}

/**
 * \brief add a value to rb, overwriting the oldest element when full
 * \param rb the round buffer
 * \param data the element to push
 * \param out_count optional; receives the number of elements dropped by the
 * push: the overwritten live element plus any incoming element that did not fit
 * \return true on success, false on invalid arguments
 * \note out_count may be NULL
 * \ingroup rb
**/
bool rb_push(t_cm_rb *rb, const void *data, size_t *out_count) {
	bool ok;

	if (out_count) *out_count = 0;
	if (!rbi_push_valid(rb, data)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	RBI_LOCK(rb);
	ok = rbi_push_locked(rb, data, out_count);
	if (ok) RBI_SIGNAL_EMPTY(rb);
	RBI_UNLOCK(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (ok);
}

/**
 * \brief add values to rb, overwriting the oldest elements when full
 * \param rb the round buffer
 * \param data the elements to push
 * \param nb_elem number of elements to push
 * \param out_count optional; receives the number of elements dropped by the
 * push: live elements overwritten plus incoming elements that did not fit
 * \return true on success, false on invalid arguments
 * \note out_count may be NULL
 * \note when nb_elem exceeds the capacity only the last capacity elements are
 * kept
 * \ingroup rb
**/
bool rb_npush(t_cm_rb *rb, const void *data, size_t nb_elem,
              size_t *out_count) {
	bool ok;

	if (out_count) *out_count = 0;
	if (!rbi_push_valid(rb, data)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	RBI_LOCK(rb);
	ok = rbi_npush_locked(rb, data, nb_elem, out_count);
	if (ok) RBI_WAKE_EMPTY(rb);
	RBI_UNLOCK(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (ok);
}

/**
 * \brief add a value to rb, fails instead of overwriting
 * \param rb the round buffer
 * \param data the element to push
 * \return true on success, false if the buffer is full
 * \ingroup rb
**/
bool rb_push_safe(t_cm_rb *rb, const void *data) {
	if (!rbi_push_valid(rb, data)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	RBI_LOCK(rb);
	if (rbi_count_get(rb) == rb->nb_max) {
		RBI_UNLOCK(rb);
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_ESPACE)
		return (false);
	}
	(void)rbi_push_locked(rb, data, NULL);
	RBI_SIGNAL_EMPTY(rb);
	RBI_UNLOCK(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief add values to rb, fails instead of overwriting
 * \param rb the round buffer
 * \param data the elements to push
 * \param nb_elem number of elements to push
 * \return true on success, false if the elements would not fit
 * \ingroup rb
**/
bool rb_npush_safe(t_cm_rb *rb, const void *data, size_t nb_elem) {
	if (!rbi_push_valid(rb, data) || nb_elem > rb->nb_max) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	RBI_LOCK(rb);
	if (nb_elem > rb->nb_max - rbi_count_get(rb)) {
		RBI_UNLOCK(rb);
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_ESPACE)
		return (false);
	}
	(void)rbi_npush_locked(rb, data, nb_elem, NULL);
	RBI_WAKE_EMPTY(rb);
	RBI_UNLOCK(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

#ifdef C_MINI__RB_THREADED

/**
 * \brief add a value to rb, blocking while the buffer is full
 * \param rb the round buffer
 * \param data the element to push
 * \return true on success, false on invalid arguments or on a pthread failure
 * \note never overwrites: waits until a free slot is available
 * \ingroup rb
**/
bool rb_push_block(t_cm_rb *rb, const void *data) {
	t_cm_rb_sync *sync;

	if (!rbi_push_valid(rb, data) || !rb->sync) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	sync = rb->sync;
	pthread_mutex_lock(&sync->lock);
	while (rbi_count_get(rb) == rb->nb_max) {
		if (pthread_cond_wait(&sync->not_full, &sync->lock)) {
			pthread_mutex_unlock(&sync->lock);
			CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_FAIL)
			return (false);
		}
	}
	(void)rbi_push_locked(rb, data, NULL);
	pthread_cond_signal(&sync->not_empty);
	pthread_mutex_unlock(&sync->lock);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief add a value to rb, blocking while the buffer is full, with a deadline
 * \param rb the round buffer
 * \param data the element to push
 * \param abs_timeout absolute CLOCK_MONOTONIC deadline, or NULL to wait forever
 * \return true on success, false on timeout, invalid arguments or pthread error
 * \note never overwrites: waits until a free slot is available
 * \ingroup rb
**/
bool rb_push_block_timed(t_cm_rb *rb, const void *data,
                         const struct timespec *abs_timeout) {
	t_cm_rb_sync *sync;
	int           rc;

	if (!rbi_push_valid(rb, data) || !rb->sync) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	sync = rb->sync;
	pthread_mutex_lock(&sync->lock);
	while (rbi_count_get(rb) == rb->nb_max) {
		if (abs_timeout)
			rc = pthread_cond_timedwait(&sync->not_full, &sync->lock,
			                            abs_timeout);
		else rc = pthread_cond_wait(&sync->not_full, &sync->lock);
		if (rc) {
			pthread_mutex_unlock(&sync->lock);
			CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_FAIL)
			return (false);
		}
	}
	(void)rbi_push_locked(rb, data, NULL);
	pthread_cond_signal(&sync->not_empty);
	pthread_mutex_unlock(&sync->lock);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

#endif // C_MINI__RB_THREADED

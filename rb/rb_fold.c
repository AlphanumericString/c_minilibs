#include <stdlib.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief fold the elements of the round buffer into a single value
 * \param rb the round buffer
 * \param m merger function, called as m(element, accumulator)
 * \param start starting value (also the accumulator)
 * \return the folded value, or NULL on invalid arguments
 * \note the elements are folded from oldest to newest
 * \note an empty buffer returns start unchanged
 * \note this does not move the input or output heads
 * \note the walk uses rb_iter, so a merger that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. Removing the current
 * element stops the fold early.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are folded. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
void *rb_fold(const t_cm_rb *rb, t_cm_merger m, void *start) {
	return (rb_nfold(rb, (size_t)-1, m, start));
}

/**
 * \brief fold up to n elements of the round buffer into a single value
 * \param rb the round buffer
 * \param n maximum number of elements to fold. (size_t)-1 means all
 * \param m merger function, called as m(element, accumulator)
 * \param start starting value (also the accumulator)
 * \return the folded value, or NULL on invalid arguments
 * \note the elements are folded from oldest to newest
 * \note n is clipped to the number of live elements; n == 0 or an empty buffer
 * returns start unchanged
 * \note this does not move the input or output heads
 * \note the walk uses rb_iter, so a merger that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. Removing the current
 * element stops the fold early.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are folded. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
void *rb_nfold(const t_cm_rb *rb, size_t n, t_cm_merger m, void *start) {
	size_t i = 0;
	size_t count;
	void  *it = NULL;

	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max || !m || !start) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	count = rbi_count_get(rb);
	if (n > count) n = count;
	while (i < n && rb_iter(rb, 0, n, &it)) {
		start = m(it, start);
		i++;
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (start);
}

/**
 * \brief reduce the elements of the round buffer into a newly allocated value
 * \param rb the round buffer
 * \param m merger function, called as m(element, accumulator)
 * \return the reduced value, or NULL on invalid arguments or allocation failure
 * \note the returned value is allocated with calloc, zero initialized, and must
 * be freed by the caller
 * \note an empty buffer returns a zero initialized accumulator
 * \note the walk uses rb_iter, so a merger that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. Removing the current
 * element stops the reduce early.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are reduced. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
void *rb_reduce(const t_cm_rb *rb, t_cm_merger m) {
	return (rb_nreduce(rb, (size_t)-1, m));
}

/**
 * \brief reduce up to n elements of the round buffer into a newly allocated
 * value
 * \param rb the round buffer
 * \param n maximum number of elements to reduce. (size_t)-1 means all
 * \param m merger function, called as m(element, accumulator)
 * \return the reduced value, or NULL on invalid arguments or allocation failure
 * \note the returned value is allocated with calloc, zero initialized, and must
 * be freed by the caller
 * \note n is clipped to the number of live elements; n == 0 or an empty buffer
 * returns a zero initialized accumulator
 * \note the walk uses rb_iter, so a merger that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. Removing the current
 * element stops the reduce early.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are reduced. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
void *rb_nreduce(const t_cm_rb *rb, size_t n, t_cm_merger m) {
	void *acc;

	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max || !m) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	acc = calloc(1, rb->sz_e);
	if (!acc) {
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
		return (NULL);
	}
	return (rb_nfold(rb, n, m, acc));
}

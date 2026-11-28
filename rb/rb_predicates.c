#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief count the elements that satisfy a predicate
 * \param rb the round buffer
 * \param cb the predicate function
 * \param arg argument for the predicate
 * \return the number of matching elements, or 0 on invalid arguments
 * \note an empty buffer yields 0
 * \note the walk uses rb_iter, so a callback that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. The element count is
 * captured on entry: elements pushed during the walk are not visited.
 * \note removing the current element stops the walk early; the returned count
 * then only covers the elements visited before the stop.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are visited. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
size_t rb_count_if(const t_cm_rb *rb, t_cm_callback cb, const void *arg) {
	size_t i = 0;
	size_t count;
	size_t found = 0;
	void  *it    = NULL;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (0);
	}
	count = rbi_count_get(rb);
	while (i < count && rb_iter(rb, 0, count, &it)) {
		if (cb(it, (void *)arg)) found++;
		i++;
	}
	if (i < count) CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
	else CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (found);
}

/**
 * \brief true if at least one element satisfies a predicate
 * \param rb the round buffer
 * \param cb the predicate function
 * \param arg argument for the predicate
 * \return true on the first match, false when no element matches, the buffer
 * is empty, or the arguments are invalid
 * \note the walk uses rb_iter, so a callback that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. The element count is
 * captured on entry: elements pushed during the walk are not visited.
 * \note if the walk stops early because the current element was removed, a
 * false return only means that no match was found among the visited elements.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are visited. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
bool rb_any(const t_cm_rb *rb, t_cm_callback cb, const void *arg) {
	size_t i = 0;
	size_t count;
	void  *it = NULL;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	while (i < count && rb_iter(rb, 0, count, &it)) {
		if (cb(it, (void *)arg)) {
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
			return (true);
		}
		i++;
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
	return (false);
}

/**
 * \brief true if every element satisfies a predicate
 * \param rb the round buffer
 * \param cb the predicate function
 * \param arg argument for the predicate
 * \return true when all captured elements match or the buffer is empty, false
 * on the first miss, when the walk stops early, or on invalid arguments
 * \note an empty buffer is vacuously true
 * \note the walk uses rb_iter, so a callback that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. The element count is
 * captured on entry: elements pushed during the walk are not visited.
 * \note if the walk stops early, false is returned because the whole captured
 * range could not be checked.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are visited. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
bool rb_all(const t_cm_rb *rb, t_cm_callback cb, const void *arg) {
	size_t i = 0;
	size_t count;
	void  *it = NULL;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	while (i < count && rb_iter(rb, 0, count, &it)) {
		if (!cb(it, (void *)arg)) {
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
			return (false);
		}
		i++;
	}
	if (i < count) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
		return (false);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief true if no element satisfies a predicate
 * \param rb the round buffer
 * \param cb the predicate function
 * \param arg argument for the predicate
 * \return true when no captured element matches or the buffer is empty, false
 * on the first match, when the walk stops early, or on invalid arguments
 * \note an empty buffer is vacuously true
 * \note the walk uses rb_iter, so a callback that structurally modifies the
 * buffer is re-anchored instead of reading stale slots. The element count is
 * captured on entry: elements pushed during the walk are not visited.
 * \note if the walk stops early, false is returned because the whole captured
 * range could not be checked.
 * \warning this is not a snapshot: inserted or removed elements change which
 * elements are visited. Treat the buffer as read-only for a stable result.
 * \ingroup rb
**/
bool rb_none(const t_cm_rb *rb, t_cm_callback cb, const void *arg) {
	size_t i = 0;
	size_t count;
	void  *it = NULL;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	while (i < count && rb_iter(rb, 0, count, &it)) {
		if (cb(it, (void *)arg)) {
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
			return (false);
		}
		i++;
	}
	if (i < count) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
		return (false);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

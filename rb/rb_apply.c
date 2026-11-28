#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief apply callback to up to n elements
 * \param rb the round buffer
 * \param n the maximum number of elements to apply to
 * \param cb the callback function
 * \param arg argument for the callback
 * \return false if the callback returns false, true otherwise
 * \ingroup rb
**/
bool rb_napply(const t_cm_rb *rb, size_t n, t_cm_callback cb, const void *arg) {
	size_t i = 0;
	size_t base;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return false;
	}
	if (n > rb_size(*rb)) n = rb_size(*rb);
	base = rbi_opos_get(rb);
	while (i < n) {
		if (!cb(rbi_get_pos(rb, rbi_off_at(rb, base, i)), (void *)arg)) {
			CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_ECB)
			return false;
		}
		i++;
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return true;
}

/**
 * \brief apply callback to all elements
 * \param rb the round buffer
 * \param cb the callback function
 * \param arg argument for the callback
 * \return false if the callback returns false, true otherwise
 * \ingroup rb
**/
bool rb_apply(const t_cm_rb *rb, t_cm_callback cb, const void *arg) {
	bool r;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return false;
	}
	r = rb_napply(rb, (size_t)-1, cb, arg);
	if (!r) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
		return (r);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (r);
}

/**
 * \brief apply an iterator callback to up to n elements
 * \param rb the round buffer
 * \param n the maximum number of elements to apply to
 * \param cb the callback function, receives the logical position and whether
 * the element is the last one of the range
 * \param arg argument for the callback
 * \return false if the callback returns false or on invalid arguments, true
 * otherwise
 * \note the position is the logical index from o_pos, matching rb_at
 * \note n is clipped to the number of live elements; (size_t)-1 means all
 * \ingroup rb
**/
bool rb_napply_it(const t_cm_rb *rb, size_t n, t_cm_callback_it cb, void *arg) {
	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return false;
	}
	return (rb_iter_range(rb, 0, n, cb, arg));
}

/**
 * \brief apply an iterator callback to all elements
 * \param rb the round buffer
 * \param cb the callback function, receives the logical position and whether
 * the element is the last one
 * \param arg argument for the callback
 * \return false if the callback returns false or on invalid arguments, true
 * otherwise
 * \note the position is the logical index from o_pos, matching rb_at
 * \ingroup rb
**/
bool rb_apply_it(const t_cm_rb *rb, t_cm_callback_it cb, void *arg) {
	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return false;
	}
	return (rb_napply_it(rb, (size_t)-1, cb, arg));
}

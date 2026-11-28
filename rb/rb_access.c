#include <string.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief true when rb can be used as an element access source
 * \param rb the round buffer
 * \return true when the backing array, the element size and the capacity are
 * all set
 * \ingroup rb_internals
**/
static bool rbi_access_valid(const t_cm_rb *rb) {
	return (rb && rb->array && rb->sz_e && rb->nb_max);
}

/**
 * \brief pointer to the oldest live element
 * \param rb the round buffer
 * \return pointer to the element at the output head, or NULL when the buffer is
 * empty or invalid
 * \ingroup rb
**/
void *rb_front(const t_cm_rb *rb) {
	if (!rbi_access_valid(rb) || !rbi_count_get(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (rbi_get_pos(rb, rbi_head_off(rb, 0)));
}

/**
 * \brief pointer to the newest live element
 * \param rb the round buffer
 * \return pointer to the last element, or NULL when the buffer is empty or
 * invalid
 * \ingroup rb
**/
void *rb_back(const t_cm_rb *rb) {
	size_t count;

	if (!rbi_access_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	count = rbi_count_get(rb);
	if (!count) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (rbi_get_pos(rb, rbi_head_off(rb, count - 1)));
}

/**
 * \brief pointer to the newest live element, optionally copied out
 * \param rb the round buffer
 * \param elem_out pointer where the peeked element will be copied (optional)
 * \return pointer to the last element in the buffer, or NULL when the buffer is
 * empty or invalid
 * \note when elem_out is given and the buffer is empty, it is zero-filled
 * \ingroup rb
**/
void *rb_peek_back(const t_cm_rb *rb, void *elem_out) {
	size_t count;
	void  *pos;

	if (!rbi_access_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		if (elem_out && rb) memset(elem_out, 0, rb->sz_e);
		return (NULL);
	}
	count = rbi_count_get(rb);
	if (!count) {
		if (elem_out) memset(elem_out, 0, rb->sz_e);
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
		return (NULL);
	}
	pos = rbi_get_pos(rb, rbi_head_off(rb, count - 1));
	if (elem_out) memcpy(elem_out, pos, rb->sz_e);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (pos);
}

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief finds the first element that matches the comparator
 * \param rb the round buffer
 * \param c the comparator function
 * \param a argument for the comparator (nullable)
 * \return pointer to the element in the data array, or NULL if not found
 * \ingroup rb
**/
void *rb_find(const t_cm_rb *rb, t_cm_comparator c, const void *a) {
	size_t i = 0;
	size_t base;
	size_t count;
	void  *elem;

	if (!rb || !c) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	count = rb_size(*rb);
	base  = rbi_opos_get(rb);
	while (i < count) {
		elem = rbi_get_pos(rb, rbi_off_at(rb, base, i));
		if (c(elem, (void *)a) == 0) {
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
			return elem;
		}
		i++;
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
	return (NULL);
}

/**
 * \brief finds the last element that matches the comparator
 * \param rb the round buffer
 * \param c the comparator function
 * \param a argument for the comparator (nullable)
 * \return pointer to the element in the data array, or NULL if not found
 * \note the buffer is walked from newest to oldest, so the first match found
 * is the last one in logical (oldest to newest) order
 * \ingroup rb
**/
void *rb_find_rev(const t_cm_rb *rb, t_cm_comparator c, const void *a) {
	size_t i;
	size_t base;
	size_t count;
	void  *elem;

	if (!rb || !c) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	count = rb_size(*rb);
	base  = rbi_opos_get(rb);
	i     = count;
	while (i > 0) {
		i--;
		elem = rbi_get_pos(rb, rbi_off_at(rb, base, i));
		if (c(elem, (void *)a) == 0) {
			CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
			return elem;
		}
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
	return (NULL);
}

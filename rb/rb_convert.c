#include <stdint.h>
#include <stdlib.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief snapshot the live elements into a newly allocated array
 * \param rb the round buffer
 * \return a newly allocated array with the elements in oldest to newest order,
 * or NULL when the buffer is empty, invalid, or on allocation failure
 * \note the array is a shallow copy of the stored elements and must be freed
 * by the caller
 * \note an empty buffer returns NULL
 * \ingroup rb
**/
void *rb_to_array(const t_cm_rb *rb) {
	size_t count;
	void  *data;

	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	count = rbi_count_get(rb);
	if (!count) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_FAIL)
		return (NULL);
	}
	if (count > SIZE_MAX / rb->sz_e) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	data = malloc(count * rb->sz_e);
	if (!data) {
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
		return (NULL);
	}
	rbi_copy_out(rb, rbi_opos_get(rb), count, data);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (data);
}

/**
 * \brief snapshot the live elements into a caller-provided array
 * \param rb the round buffer
 * \param arr destination array, assumed correctly sized for the live elements
 * \return arr on success, or NULL on invalid arguments
 * \note the elements are copied in oldest to newest order
 * \note an empty buffer leaves arr untouched and returns it
 * \ingroup rb
**/
void *rb_to_loc_array(const t_cm_rb *rb, void *arr) {
	size_t count;

	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max || !arr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	count = rbi_count_get(rb);
	if (count) rbi_copy_out(rb, rbi_opos_get(rb), count, arr);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (arr);
}

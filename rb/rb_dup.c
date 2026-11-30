#include <stdint.h>
#include <stdlib.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief deep copy a round buffer
 * \param src the source round buffer
 * \return a newly allocated round buffer, or NULL on invalid arguments or
 * allocation failure
 * \note the copy keeps the source element size and capacity, and uses the same
 * backing strategy (magic mapping or plain array)
 * \note the live elements are copied in oldest to newest order and the result
 * is normalized: o_pos is 0 and i_pos is the live element count
 * \note an empty valid buffer is duplicated successfully
 * \note the returned buffer owns its storage, free it with rb_free
 * \ingroup rb
**/
t_cm_rb *rb_dup(const t_cm_rb *src) {
	t_cm_rb *dst;
	void    *array;
	size_t   count;

	if (!src || !src->array || !src->sz_e || !src->nb_max) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (NULL);
	}
	dst = malloc(sizeof(*dst));
	if (!dst) {
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
		return (NULL);
	}
	*dst = (t_cm_rb){0};
	if (src->mirrored) {
		if (!rb_create_magic(dst, src->sz_e, src->nb_max)) {
			free(dst);
			return (NULL);
		}
	} else {
		if (src->nb_max > SIZE_MAX / src->sz_e) {
			CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
			free(dst);
			return (NULL);
		}
		array = malloc(src->nb_max * src->sz_e);
		if (!array) {
			CM_LOG(C_MINI__LEVEL_ERR, C_MINI__RB_LOG_EALLOC)
			free(dst);
			return (NULL);
		}
		if (!rb_from_array(dst, array, src->nb_max, src->sz_e)) {
			free(array);
			free(dst);
			return (NULL);
		}
	}
	count = rbi_count_get(src);
	if (count) rbi_copy_out(src, rbi_opos_get(src), count, dst->array);
	rbi_opos_set(dst, 0);
	rbi_count_set(dst, count);
	rbi_ipos_set(dst, rbi_wrap(dst, count));
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (dst);
}

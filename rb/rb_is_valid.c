#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \brief check if a given rb is valid and usable
 * \param rb pointer to the round buffer to check
 * \return true when the backing array, element size, capacity, heads and
 * element count are consistent
 * \note a zeroed or destroyed buffer is invalid
 * \note the mirrored/map_size pair must agree: a magic buffer always has a
 * non-zero window size, a plain buffer never does
 * \note the reads are not a synchronization point: a concurrent structural
 * mutation can still invalidate the buffer right after the check
 * \ingroup rb
**/
bool rb_is_valid(const t_cm_rb *rb) {
	if (!rb || !rb->array || !rb->sz_e || !rb->nb_max) return (false);
	if (rb->mirrored != (rb->map_size != 0)) return (false);
	return (rbi_count_get(rb) <= rb->nb_max && rbi_ipos_get(rb) < rb->nb_max &&
	        rbi_opos_get(rb) < rb->nb_max);
}

#include <string.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief swap two live elements without allocating
 * \param rb the round buffer
 * \param i logical index of the first element, counted from o_pos
 * \param j logical index of the second element, counted from o_pos
 * \note the fixed stack scratch keeps the swap allocation free for any element
 * size; rbi_head_off handles the magic and the plain wrapping paths
 * \ingroup rb_internals
 **/
static void rbi_swap_elem(const t_cm_rb *rb, size_t i, size_t j) {
	unsigned char *a;
	unsigned char *b;
	unsigned char  tmp[64];
	size_t         left;
	size_t         chunk;

	a    = rbi_get_pos(rb, rbi_head_off(rb, i));
	b    = rbi_get_pos(rb, rbi_head_off(rb, j));
	left = rb->sz_e;
	while (left) {
		chunk = left < sizeof(tmp) ? left : sizeof(tmp);
		memcpy(tmp, a, chunk);
		memcpy(a, b, chunk);
		memcpy(b, tmp, chunk);
		a    += chunk;
		b    += chunk;
		left -= chunk;
	}
}

/**
 * \internal
 * \brief reverse the live elements in [first, last[
 * \param rb the round buffer
 * \param first first logical index of the range
 * \param last end logical index of the range, exclusive
 * \ingroup rb_internals
 **/
static void rbi_reverse_range(const t_cm_rb *rb, size_t first, size_t last) {
	size_t i;
	size_t j;

	if (last - first < 2) return;
	for (i = first, j = last - 1; i < j; i++, j--)
		rbi_swap_elem(rb, i, j);
}

/**
 * \internal
 * \brief rotate the live elements left by shift positions
 * \param rb the round buffer
 * \param count number of live elements
 * \param shift non-zero number of positions to rotate, smaller than count
 * \note triple reverse: O(count) swaps and O(1) extra memory
 * \ingroup rb_internals
 **/
static void rbi_rotate_left(const t_cm_rb *rb, size_t count, size_t shift) {
	rbi_reverse_range(rb, 0, shift);
	rbi_reverse_range(rb, shift, count);
	rbi_reverse_range(rb, 0, count);
}

/**
 * \brief rotate the live elements left by n positions
 * \param rb the round buffer
 * \param n number of positions to rotate, taken modulo the live element count
 * \return true on success, false on invalid arguments
 * \note the element at logical index n % count becomes the new front
 * \note the output and input heads and the live count are unchanged
 * \note O(count) element swaps, no allocation
 * \warning this mutates the element order: call it only while the buffer is
 * quiescent, or under rb_lock in the threaded build
 * \ingroup rb
 **/
bool rb_rotate(const t_cm_rb *rb, size_t n) {
	size_t count;
	size_t shift;

	if (!rb_is_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	shift = count ? n % count : 0;
	if (count < 2 || !shift) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
		return (true);
	}
	rbi_rotate_left(rb, count, shift);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief rotate the live elements right by n positions
 * \param rb the round buffer
 * \param n number of positions to rotate, taken modulo the live element count
 * \return true on success, false on invalid arguments
 * \note the element at logical index count - (n % count) becomes the new front
 * \note the output and input heads and the live count are unchanged
 * \note O(count) element swaps, no allocation
 * \warning this mutates the element order: call it only while the buffer is
 * quiescent, or under rb_lock in the threaded build
 * \ingroup rb
 **/
bool rb_rotate_right(const t_cm_rb *rb, size_t n) {
	size_t count;
	size_t shift;

	if (!rb_is_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	count = rbi_count_get(rb);
	shift = count ? n % count : 0;
	if (count < 2 || !shift) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
		return (true);
	}
	rbi_rotate_left(rb, count, count - shift);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

/**
 * \brief reverse the live elements in place
 * \param rb the round buffer
 * \return true on success, false on invalid arguments
 * \note the output and input heads and the live count are unchanged
 * \note O(count) element swaps, no allocation
 * \warning this mutates the element order: call it only while the buffer is
 * quiescent, or under rb_lock in the threaded build
 * \ingroup rb
 **/
bool rb_reverse(const t_cm_rb *rb) {
	if (!rb_is_valid(rb)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return (false);
	}
	rbi_reverse_range(rb, 0, rbi_count_get(rb));
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return (true);
}

#include <string.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

static void blank(void *a) {
	(void)a;
}

/**
 * \brief filter elements in the buffer, keeping those where cb returns true
 * \param rb the round buffer
 * \param cb the callback function, if false: remove, if true: keep
 * \param arg argument for the callback
 * \param destroyer optional function to destroy removed elements
 * \return true on success, false otherwise
 * \note in the threaded build, call this only while the buffer is quiescent or
 * while holding rb_lock
 * \ingroup rb
**/
bool rb_filter(t_cm_rb *rb, t_cm_callback cb, const void *arg,
               void (*destroyer)(void *elem)) {
	size_t read_pos;
	size_t write_pos;
	size_t count;
	size_t i = 0;
	void  *elem;

	if (!rb || !cb) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__RB_LOG_EARG)
		return false;
	}
	if (!destroyer) destroyer = blank;

	count     = rb_size(*rb);
	read_pos  = rbi_opos_get(rb);
	write_pos = rbi_opos_get(rb);

	while (i < count) {
		elem = rbi_get_pos(rb, read_pos);
		if (cb(elem, (void *)arg)) {
			if (read_pos != write_pos)
				memcpy(rbi_get_pos(rb, write_pos), elem, rb->sz_e);
			write_pos = rbi_wrap(rb, write_pos + 1);
		} else {
			destroyer(elem);
			rbi_count_dec(rb);
		}
		read_pos = rbi_wrap(rb, read_pos + 1);
		i++;
	}
	rbi_ipos_set(rb, write_pos);
	RBI_WAKE_FULL(rb);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__RB_LOG_SUCCESS)
	return true;
}

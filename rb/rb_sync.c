#include <stdlib.h>

#define C_MINI__RB_INTERNAL
#include "round_buffer.h"

/**
 * \internal
 * \brief initialize the mutex and condition variables used by the threaded
 * build. The condition variables use CLOCK_MONOTONIC so the timed push/pop
 * deadlines are immune to wall-clock changes.
 * \param rb the round buffer
 * \return true on success, false on any allocation or pthread failure (nothing
 * is leaked)
 * \ingroup rb_internals
**/
bool rbi_sync_init(t_cm_rb *rb) {
#ifdef C_MINI__RB_THREADED
	pthread_condattr_t attr;
	t_cm_rb_sync      *sync;
	bool               ok = false;

	if (!rb) return (false);
	rb->sync = NULL;
	sync     = malloc(sizeof(*sync));
	if (!sync) return (false);
	if (pthread_mutex_init(&sync->lock, NULL)) {
		free(sync);
		return (false);
	}
	if (pthread_condattr_init(&attr)) {
		pthread_mutex_destroy(&sync->lock);
		free(sync);
		return (false);
	}
	if (pthread_condattr_setclock(&attr, CLOCK_MONOTONIC)) goto done;
	if (pthread_cond_init(&sync->not_empty, &attr)) goto done;
	if (pthread_cond_init(&sync->not_full, &attr)) {
		pthread_cond_destroy(&sync->not_empty);
		goto done;
	}
	ok       = true;
	rb->sync = sync;
done:
	pthread_condattr_destroy(&attr);
	if (!ok) {
		pthread_mutex_destroy(&sync->lock);
		free(sync);
	}
	return (ok);
#else
	(void)rb;
	return (true);
#endif
}

/**
 * \internal
 * \brief destroy the mutex and condition variables used by the threaded build
 * \param rb the round buffer
 * \note safe on a zeroed or already-destroyed buffer
 * \ingroup rb_internals
**/
void rbi_sync_destroy(t_cm_rb *rb) {
#ifdef C_MINI__RB_THREADED
	t_cm_rb_sync *sync;

	if (!rb || !rb->sync) return;
	sync     = rb->sync;
	rb->sync = NULL;
	pthread_cond_destroy(&sync->not_empty);
	pthread_cond_destroy(&sync->not_full);
	pthread_mutex_destroy(&sync->lock);
	free(sync);
#else
	(void)rb;
#endif
}

/**
 * \brief acquire the buffer mutex (no-op in the single-threaded build)
 * \param rb the round buffer
 * \note non-recursive: do not call internally-locking functions while holding
 * the lock
 * \ingroup rb
**/
void rb_lock(t_cm_rb *rb) {
#ifdef C_MINI__RB_THREADED
	if (rb && rb->sync) pthread_mutex_lock(&rb->sync->lock);
#else
	(void)rb;
#endif
}

/**
 * \brief release the buffer mutex (no-op in the single-threaded build)
 * \param rb the round buffer
 * \ingroup rb
**/
void rb_unlock(t_cm_rb *rb) {
#ifdef C_MINI__RB_THREADED
	if (rb && rb->sync) pthread_mutex_unlock(&rb->sync->lock);
#else
	(void)rb;
#endif
}

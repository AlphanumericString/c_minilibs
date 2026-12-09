#define C_MINI__SPTR_INTERNAL
#include <assert.h>
#include <pthread.h>
#include <stdlib.h>

#include "sptr_tests.h"

#define SPTR_MT_THREADS 8
#define SPTR_MT_ITERS   2000

#define SPTR_MT_RACE_ITERS   200
#define SPTR_MT_FBOX_THREADS 4
#define SPTR_MT_FBOX_ITERS   2000

typedef struct s_sptr_mt_arg {
	t_cm_strong_ptr *shared;
} t_sptr_mt_arg;

typedef struct s_sptr_mt_weak_arg {
	t_cm_weak_ptr *weak;
} t_sptr_mt_weak_arg;

typedef struct s_sptr_mt_race_arg {
	t_cm_strong_ptr   *strong;
	t_cm_weak_ptr     *weak;
	pthread_barrier_t *barrier;
} t_sptr_mt_race_arg;

typedef struct s_sptr_mt_fbox_arg {
	t_cm_fbox *box;
} t_sptr_mt_fbox_arg;

static int  g_sptr_mt_dtor_calls = 0;
static void sptr_mt_dtor(void *p) {
	g_sptr_mt_dtor_calls++;
	free(p);
}

static void *mt_copy_delete(void *raw) {
	t_sptr_mt_arg *a = raw;

	for (int i = 0; i < SPTR_MT_ITERS; i++) {
		t_cm_strong_ptr local = sptr_make_shared_from_strong(a->shared, NULL);

		assert(local.meta == a->shared->meta);
		assert(local.data == a->shared->data);
		// main handle + this local one are always alive here
		assert(sptr_get_rc(&local) >= 2);
		assert(sptr_delete(&local) == true);
	}
	return (NULL);
}

static void *mt_weak_promote(void *raw) {
	t_sptr_mt_arg *a = raw;

	for (int i = 0; i < SPTR_MT_ITERS; i++) {
		t_cm_weak_ptr   w = sptr_make_weak_from_strong(a->shared);
		t_cm_strong_ptr s = sptr_make_shared_from_weak(&w, NULL);

		assert(w.meta != NULL);
		assert(s.meta == a->shared->meta);
		assert(sptr_delete(&s) == true);
		assert(sptr_delete(&w) == true);
	}
	return (NULL);
}

static void run_threads(void *(*fn)(void *), t_cm_strong_ptr *shared) {
	pthread_t     th[SPTR_MT_THREADS];
	t_sptr_mt_arg a = {.shared = shared};

	for (int i = 0; i < SPTR_MT_THREADS; i++)
		assert(pthread_create(&th[i], NULL, fn, &a) == 0);
	for (int i = 0; i < SPTR_MT_THREADS; i++)
		assert(pthread_join(th[i], NULL) == 0);
}

static t_cm_strong_ptr mt_make_shared(void) {
	int *data = malloc(sizeof(*data));

	assert(data != NULL);
	*data                  = 42;
	g_sptr_mt_dtor_calls   = 0;
	t_cm_strong_ptr shared = sptr_make_shared_from_raw(data, sptr_mt_dtor);

	assert(shared.meta != NULL && shared.data == data);
	return (shared);
}

static void mt_assert_balanced(t_cm_strong_ptr *shared) {
	assert(sptr_get_rc(shared) == 1);
	assert(sptr_get_wc(shared) == 0);
	assert(g_sptr_mt_dtor_calls == 0);
	assert(*(int *)sptr_get(shared) == 42);
}

NO_COV void test_sptr_threaded_refcount(void) {
	t_cm_strong_ptr shared = mt_make_shared();

	run_threads(mt_copy_delete, &shared);
	mt_assert_balanced(&shared);
	assert(sptr_delete(&shared) == true);
	assert(g_sptr_mt_dtor_calls == 1);
}

NO_COV void test_sptr_threaded_weak(void) {
	t_cm_strong_ptr shared = mt_make_shared();

	run_threads(mt_weak_promote, &shared);
	mt_assert_balanced(&shared);
	assert(sptr_delete(&shared) == true);
	assert(g_sptr_mt_dtor_calls == 1);
}

static void *mt_reject_after_release(void *raw) {
	t_sptr_mt_weak_arg *a = raw;

	for (int i = 0; i < SPTR_MT_ITERS; i++) {
		t_cm_strong_ptr s = sptr_make_shared_from_weak(a->weak, NULL);

		// once the last strong reference is gone promotion must always fail
		assert(!s.data && !s.meta);
		assert(sptr_get_rc(a->weak) == 0);
		assert(sptr_is_shared(a->weak) == false);
	}
	return (NULL);
}

NO_COV void test_sptr_threaded_last_release(void) {
	t_cm_strong_ptr    shared = mt_make_shared();
	t_cm_weak_ptr      weak[SPTR_MT_THREADS];
	pthread_t          th[SPTR_MT_THREADS];
	t_sptr_mt_weak_arg args[SPTR_MT_THREADS];

	for (int i = 0; i < SPTR_MT_THREADS; i++) {
		weak[i] = sptr_make_weak_from_strong(&shared);
		assert(weak[i].meta == shared.meta);
		args[i].weak = &weak[i];
	}

	assert(sptr_delete(&shared) == true);
	assert(g_sptr_mt_dtor_calls == 1);
	assert(sptr_get_rc(&weak[0]) == 0);

	for (int i = 0; i < SPTR_MT_THREADS; i++)
		assert(pthread_create(&th[i], NULL, mt_reject_after_release,
		                      &args[i]) == 0);
	for (int i = 0; i < SPTR_MT_THREADS; i++)
		assert(pthread_join(th[i], NULL) == 0);

	// the weak handles kept the box alive: no dtor runs again on release
	assert(g_sptr_mt_dtor_calls == 1);
	for (int i = 0; i < SPTR_MT_THREADS; i++) {
		assert(weak[i].meta != NULL);
		assert(sptr_deletew(&weak[i]) == true);
	}
	assert(g_sptr_mt_dtor_calls == 1);
}

static void mt_barrier_wait(pthread_barrier_t *barrier) {
	int rc = pthread_barrier_wait(barrier);

	assert(rc == 0 || rc == PTHREAD_BARRIER_SERIAL_THREAD);
}

static void *mt_release_strong(void *raw) {
	t_sptr_mt_race_arg *a = raw;

	mt_barrier_wait(a->barrier);
	assert(sptr_delete(a->strong) == true);
	return (NULL);
}

static void *mt_release_weak(void *raw) {
	t_sptr_mt_race_arg *a = raw;

	mt_barrier_wait(a->barrier);
	assert(sptr_deletew(a->weak) == true);
	return (NULL);
}

NO_COV void test_sptr_threaded_release_race(void) {
	pthread_t th[2];

	g_sptr_mt_dtor_calls = 0;
	for (int i = 0; i < SPTR_MT_RACE_ITERS; i++) {
		int *data = malloc(sizeof(*data));
		assert(data != NULL);
		*data = i;

		t_cm_strong_ptr strong = sptr_make_shared_from_raw(data, sptr_mt_dtor);
		t_cm_weak_ptr   weak   = sptr_make_weak_from_strong(&strong);
		pthread_barrier_t barrier;

		assert(strong.meta != NULL && weak.meta == strong.meta);
		assert(pthread_barrier_init(&barrier, NULL, 2) == 0);

		t_sptr_mt_race_arg a = {
		    .strong  = &strong,
		    .weak    = &weak,
		    .barrier = &barrier,
		};

		assert(pthread_create(&th[0], NULL, mt_release_strong, &a) == 0);
		assert(pthread_create(&th[1], NULL, mt_release_weak, &a) == 0);
		for (int j = 0; j < 2; j++)
			assert(pthread_join(th[j], NULL) == 0);
		assert(pthread_barrier_destroy(&barrier) == 0);

		// the concurrent last strong/weak release must run the dtor once
		assert(g_sptr_mt_dtor_calls == i + 1);
		assert(!strong.data && !strong.meta);
		assert(!weak.meta);
	}
}

static void *mt_into_weak_release(void *raw) {
	t_sptr_mt_race_arg *a = raw;

	mt_barrier_wait(a->barrier);
	t_cm_weak_ptr w = sptr_into_weak(a->strong);

	assert(w.meta != NULL);
	assert(!a->strong->data && !a->strong->meta);
	assert(sptr_deletew(&w) == true);
	return (NULL);
}

NO_COV void test_sptr_threaded_into_weak(void) {
	pthread_t th[2];

	g_sptr_mt_dtor_calls = 0;
	for (int i = 0; i < SPTR_MT_RACE_ITERS; i++) {
		int *data = malloc(sizeof(*data));
		assert(data != NULL);
		*data = i;

		t_cm_strong_ptr strong = sptr_make_shared_from_raw(data, sptr_mt_dtor);
		t_cm_weak_ptr   weak   = sptr_make_weak_from_strong(&strong);
		pthread_barrier_t barrier;

		assert(strong.meta != NULL && weak.meta == strong.meta);
		assert(pthread_barrier_init(&barrier, NULL, 2) == 0);

		t_sptr_mt_race_arg a = {
		    .strong  = &strong,
		    .weak    = &weak,
		    .barrier = &barrier,
		};

		assert(pthread_create(&th[0], NULL, mt_into_weak_release, &a) == 0);
		assert(pthread_create(&th[1], NULL, mt_release_weak, &a) == 0);
		for (int j = 0; j < 2; j++)
			assert(pthread_join(th[j], NULL) == 0);
		assert(pthread_barrier_destroy(&barrier) == 0);

		assert(g_sptr_mt_dtor_calls == i + 1);
		assert(!strong.data && !strong.meta);
		assert(!weak.meta);
	}
}

static void *mt_fbox_incdec(void *raw) {
	t_sptr_mt_fbox_arg *a = raw;

	for (int i = 0; i < SPTR_MT_FBOX_ITERS; i++) {
		assert(sptr_fb_increment(a->box) == true);
		assert(sptr_fb_decrement(a->box) == true);
	}
	return (NULL);
}

NO_COV void test_sptr_threaded_fbox(void) {
	pthread_t          th[SPTR_MT_FBOX_THREADS];
	t_sptr_mt_fbox_arg args[SPTR_MT_FBOX_THREADS];
	int               *data = malloc(sizeof(*data));

	assert(data != NULL);
	*data                = 42;
	g_sptr_mt_dtor_calls = 0;

	t_cm_fbox *box = sptr_fb_new(data, sptr_mt_dtor);

	assert(box != NULL);
	for (int i = 0; i < SPTR_MT_FBOX_THREADS; i++) {
		args[i].box = box;
		assert(pthread_create(&th[i], NULL, mt_fbox_incdec, &args[i]) == 0);
	}
	for (int i = 0; i < SPTR_MT_FBOX_THREADS; i++)
		assert(pthread_join(th[i], NULL) == 0);

	// the main handle kept the box alive: no dtor ran concurrently
	assert(sptr_fb_get_count(box) == 1);
	assert(g_sptr_mt_dtor_calls == 0);

	assert(sptr_fb_decrement(box) == true);
	assert(sptr_fb_get_count(box) == 0);
	assert(g_sptr_mt_dtor_calls == 1);
	free(box);
}

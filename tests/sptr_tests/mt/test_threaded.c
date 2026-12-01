#define C_MINI__SPTR_INTERNAL
#include <assert.h>
#include <pthread.h>
#include <stdlib.h>

#include "sptr_tests.h"

#define SPTR_MT_THREADS 8
#define SPTR_MT_ITERS   2000

typedef struct s_sptr_mt_arg {
	t_cm_strong_ptr *shared;
} t_sptr_mt_arg;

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

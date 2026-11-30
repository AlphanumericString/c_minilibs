#include <assert.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "rb_tests.h"

#define RB_BLOCK_MS 30000

static void rbi_test_deadline(struct timespec *ts, long ms) {
	clock_gettime(CLOCK_MONOTONIC, ts);
	ts->tv_sec  += ms / 1000;
	ts->tv_nsec += (ms % 1000) * 1000000L;
	if (ts->tv_nsec >= 1000000000L) {
		ts->tv_sec++;
		ts->tv_nsec -= 1000000000L;
	}
}

static void rbi_test_sleep(long ms) {
	struct timespec ts = {ms / 1000, (ms % 1000) * 1000000L};

	nanosleep(&ts, NULL);
}

typedef struct s_rb_push_arg {
	t_cm_rb        *rb;
	int             value;
	bool            ok;
	atomic_bool     done;
	struct timespec deadline;
} t_rb_push_arg;

typedef struct s_rb_pop_arg {
	t_cm_rb        *rb;
	int             value;
	bool            ok;
	atomic_bool     done;
	struct timespec deadline;
} t_rb_pop_arg;

static void *rbi_test_push_thread(void *arg) {
	t_rb_push_arg *a = arg;

	a->ok = rb_push_block_timed(a->rb, &a->value, &a->deadline);
	atomic_store_explicit(&a->done, true, memory_order_release);
	return (NULL);
}

static void *rbi_test_pop_thread(void *arg) {
	t_rb_pop_arg *a = arg;

	a->ok = rb_pop_block_timed(a->rb, &a->value, &a->deadline);
	atomic_store_explicit(&a->done, true, memory_order_release);
	return (NULL);
}

static void rbi_test_push_thread_run(t_cm_rb *rb, int value, bool wake_early,
                                     void (*wake)(t_cm_rb *, int *),
                                     int *wake_arg) {
	t_rb_push_arg a = {0};
	pthread_t     th;

	a.rb       = rb;
	a.value    = value;
	a.deadline = (struct timespec){0};
	rbi_test_deadline(&a.deadline, RB_BLOCK_MS);
	atomic_init(&a.done, false);
	assert(pthread_create(&th, NULL, rbi_test_push_thread, &a) == 0);
	if (wake_early) {
		rbi_test_sleep(100);
		assert(atomic_load_explicit(&a.done, memory_order_acquire) == false);
		wake(rb, wake_arg);
	}
	assert(pthread_join(th, NULL) == 0);
	assert(a.ok == true);
	assert(atomic_load_explicit(&a.done, memory_order_acquire) == true);
}

static void rbi_test_wake_clear(t_cm_rb *rb, int *arg) {
	(void)arg;
	rb_clr(rb);
}

static void rbi_test_wake_drop(t_cm_rb *rb, int *arg) {
	(void)arg;
	assert(rb_drop(rb, 1) == true);
}

static void rbi_test_wake_pop(t_cm_rb *rb, int *arg) {
	(void)arg;
	assert(rb_pop_block(rb, arg) == true);
}

static void rbi_test_wake_grow(t_cm_rb *rb, int *arg) {
	(void)arg;
	rb_lock(rb);
	assert(rb_grow_in_place(rb, 4) == true);
	rb_unlock(rb);
}

static void *rbi_test_stress_producer(void *arg);
static void *rbi_test_stress_consumer(void *arg);

typedef struct s_rb_stress_arg {
	t_cm_rb           *rb;
	pthread_barrier_t *barrier;
	atomic_int        *seen;
	int                id;
	int                nb;
	bool               ok;
} t_rb_stress_arg;

NO_COV void test_cm_rb_block(void) {
	t_cm_rb rb = {0};
	int    *heap;
	int     out = 0;
	int     val = 7;

	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);

	// push on a non-full buffer must not wait
	assert(rb_push_block(&rb, &val) == true);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == val);
	assert(rb_empty(rb) == true);

	// invalid arguments
	assert(rb_push_block(NULL, &val) == false);
	assert(rb_push_block(&rb, NULL) == false);
	assert(rb_pop_block(NULL, &out) == false);

	// a producer blocks while the buffer is full, and a pop wakes it
	assert(rb_push_block(&rb, &val) == true);
	rbi_test_push_thread_run(&rb, 42, true, rbi_test_wake_pop, &out);
	assert(out == val);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == 42);
	assert(rb_empty(rb) == true);

	// a consumer blocks while empty, a push wakes it
	{
		t_rb_pop_arg a = {0};
		pthread_t    th;

		a.rb       = &rb;
		a.deadline = (struct timespec){0};
		rbi_test_deadline(&a.deadline, RB_BLOCK_MS);
		atomic_init(&a.done, false);
		assert(pthread_create(&th, NULL, rbi_test_pop_thread, &a) == 0);
		rbi_test_sleep(100);
		assert(atomic_load_explicit(&a.done, memory_order_acquire) == false);
		assert(rb_push_block(&rb, &val) == true);
		assert(pthread_join(th, NULL) == 0);
		assert(a.ok == true && a.value == val);
	}

	// rb_clr frees space and wakes a blocked producer
	assert(rb_push_block(&rb, &val) == true);
	rbi_test_push_thread_run(&rb, 11, true, rbi_test_wake_clear, &out);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == 11);

	// rb_drop frees space and wakes a blocked producer
	assert(rb_push_block(&rb, &val) == true);
	rbi_test_push_thread_run(&rb, 12, true, rbi_test_wake_drop, NULL);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == 12);

	// destruction is safe to repeat on an initialized buffer
	rb_destroy(&rb);
	rb_destroy(&rb);
	assert(rb_is_valid(&rb) == false);
}

NO_COV void test_cm_rb_block_timed(void) {
	t_cm_rb         rb = {0};
	struct timespec deadline;
	int            *heap;
	int             out = 0;
	int             val = 3;

	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);

	// pop timeout on an empty buffer
	rbi_test_deadline(&deadline, 30);
	assert(rb_pop_block_timed(&rb, &out, &deadline) == false);

	// push succeeds immediately when there is room, even with a past deadline
	deadline = (struct timespec){0};
	assert(rb_push_block_timed(&rb, &val, &deadline) == true);

	// push timeout on a full buffer
	rbi_test_deadline(&deadline, 30);
	assert(rb_push_block_timed(&rb, &val, &deadline) == false);

	// pop succeeds immediately when data is available
	deadline = (struct timespec){0};
	assert(rb_pop_block_timed(&rb, &out, &deadline) == true);
	assert(out == val);

	// a timed pop can wait for a producer
	{
		t_rb_pop_arg a = {0};
		pthread_t    th;

		a.rb       = &rb;
		a.deadline = (struct timespec){0};
		rbi_test_deadline(&a.deadline, RB_BLOCK_MS);
		atomic_init(&a.done, false);
		assert(pthread_create(&th, NULL, rbi_test_pop_thread, &a) == 0);
		rbi_test_sleep(50);
		assert(rb_push_block(&rb, &val) == true);
		assert(pthread_join(th, NULL) == 0);
		assert(a.ok == true && a.value == val);
	}

	rb_destroy(&rb);
}

NO_COV void *rbi_test_stress_producer(void *arg) {
	t_rb_stress_arg *a = arg;
	struct timespec  deadline;
	int              i;

	pthread_barrier_wait(a->barrier);
	rbi_test_deadline(&deadline, RB_BLOCK_MS);
	for (i = 0; i < a->nb; i++) {
		int value = a->id * a->nb + i;

		if (!rb_push_block_timed(a->rb, &value, &deadline)) {
			a->ok = false;
			return (NULL);
		}
	}
	a->ok = true;
	return (NULL);
}

NO_COV void *rbi_test_stress_consumer(void *arg) {
	t_rb_stress_arg *a = arg;
	struct timespec  deadline;
	int              i;

	pthread_barrier_wait(a->barrier);
	rbi_test_deadline(&deadline, RB_BLOCK_MS);
	for (i = 0; i < a->nb; i++) {
		int value;

		if (!rb_pop_block_timed(a->rb, &value, &deadline)) {
			a->ok = false;
			return (NULL);
		}
		atomic_fetch_add_explicit(&a->seen[value], 1, memory_order_relaxed);
	}
	a->ok = true;
	return (NULL);
}

NO_COV void test_cm_rb_block_mpmc(void) {
	enum { NB_PRODUCERS = 4, NB_CONSUMERS = 4, NB_EACH = 80 };
	enum { TOTAL = NB_PRODUCERS * NB_EACH };
	t_cm_rb           rb = {0};
	pthread_barrier_t barrier;
	pthread_t         prod[NB_PRODUCERS];
	pthread_t         cons[NB_CONSUMERS];
	t_rb_stress_arg   parg[NB_PRODUCERS];
	t_rb_stress_arg   carg[NB_CONSUMERS];
	atomic_int        seen[TOTAL];
	int              *heap;
	int               i;

	heap = malloc(sizeof(int) * 16);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 16, sizeof(int)) != NULL);
	for (i = 0; i < TOTAL; i++)
		atomic_init(&seen[i], 0);

	assert(pthread_barrier_init(&barrier, NULL, NB_PRODUCERS + NB_CONSUMERS) ==
	       0);
	for (i = 0; i < NB_PRODUCERS; i++) {
		parg[i] = (t_rb_stress_arg){&rb, &barrier, seen, i, NB_EACH, false};
		assert(pthread_create(&prod[i], NULL, rbi_test_stress_producer,
		                      &parg[i]) == 0);
	}
	for (i = 0; i < NB_CONSUMERS; i++) {
		carg[i] = (t_rb_stress_arg){&rb, &barrier, seen, i, NB_EACH, false};
		assert(pthread_create(&cons[i], NULL, rbi_test_stress_consumer,
		                      &carg[i]) == 0);
	}
	for (i = 0; i < NB_PRODUCERS; i++)
		assert(pthread_join(prod[i], NULL) == 0);
	for (i = 0; i < NB_CONSUMERS; i++)
		assert(pthread_join(cons[i], NULL) == 0);
	pthread_barrier_destroy(&barrier);

	for (i = 0; i < NB_PRODUCERS; i++)
		assert(parg[i].ok == true);
	for (i = 0; i < NB_CONSUMERS; i++)
		assert(carg[i].ok == true);
	for (i = 0; i < TOTAL; i++)
		assert(atomic_load_explicit(&seen[i], memory_order_relaxed) == 1);
	assert(rb_empty(rb) == true);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_lock_helpers(void) {
	t_cm_rb rb = {0};
	int    *heap;
	int     out  = 0;
	int     val  = 5;
	int     fill = 9;

	// grow under the lock wakes a producer blocked on a full buffer
	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);
	assert(rb_push_block(&rb, &val) == true);
	rbi_test_push_thread_run(&rb, 21, true, rbi_test_wake_grow, NULL);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == val);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == 21);
	rb_destroy(&rb);

	// resize grow under the lock wakes a consumer blocked on an empty buffer
	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);
	{
		t_rb_pop_arg a = {0};
		pthread_t    th;

		a.rb       = &rb;
		a.deadline = (struct timespec){0};
		rbi_test_deadline(&a.deadline, RB_BLOCK_MS);
		atomic_init(&a.done, false);
		assert(pthread_create(&th, NULL, rbi_test_pop_thread, &a) == 0);
		rbi_test_sleep(100);
		assert(atomic_load_explicit(&a.done, memory_order_acquire) == false);
		rb_lock(&rb);
		assert(rb_resize(&rb, 1, &fill) == true);
		rb_unlock(&rb);
		assert(pthread_join(th, NULL) == 0);
		assert(a.ok == true && a.value == fill);
	}
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_block_init_fail(void) {
	t_cm_rb rb = {0};
	int    *arr;
	int     val = 1;

	// mutex init failure releases the storage created by rb_create
	pthread_mutex_init_set_call_limit(0);
	assert(rb_create(&rb, sizeof(int), 10) == NULL);
	pthread_mutex_init_set_call_limit(SIZE_MAX);
	rb_destroy(&rb);

	// first condition variable fails
	pthread_cond_init_set_call_limit(0);
	assert(rb_create(&rb, sizeof(int), 10) == NULL);
	pthread_cond_init_set_call_limit(SIZE_MAX);
	rb_destroy(&rb);

	// second condition variable fails after the first one succeeded
	pthread_cond_init_set_call_limit(1);
	assert(rb_create(&rb, sizeof(int), 10) == NULL);
	pthread_cond_init_set_call_limit(SIZE_MAX);
	rb_destroy(&rb);

	// rb_from_array failure leaves the caller's array untouched
	arr = malloc(sizeof(int) * 2);
	assert(arr != NULL);
	pthread_cond_init_set_call_limit(0);
	assert(rb_from_array(&rb, arr, 2, sizeof(int)) == NULL);
	pthread_cond_init_set_call_limit(SIZE_MAX);
	free(arr);
	rb_destroy(&rb);

	// a successful buffer survives the injected limits being reset
	assert(rb_create(&rb, sizeof(int), 10) != NULL);
	pthread_mutex_init_set_call_limit(SIZE_MAX);
	pthread_cond_init_set_call_limit(SIZE_MAX);
	assert(rb_push_block(&rb, &val) == true);
	assert(rb_pop_block(&rb, &val) == true);
	rb_destroy(&rb);
}

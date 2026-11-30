#define C_MINI__RB_INTERNAL
#include <assert.h>
#include <stdlib.h>
#include <time.h>

#include "rb_tests.h"

typedef struct s_cov_thread_arg {
	t_cm_rb *rb;
	int      value;
	bool     ok;
} t_cov_thread_arg;

static void cov_sleep(long ms) {
	struct timespec ts = {ms / 1000, (ms % 1000) * 1000000L};

	nanosleep(&ts, NULL);
}

static void *cov_push_untimed(void *arg) {
	t_cov_thread_arg *a = arg;

	a->ok = rb_push_block(a->rb, &a->value);
	return (NULL);
}

static void *cov_pop_untimed(void *arg) {
	t_cov_thread_arg *a = arg;

	a->ok = rb_pop_block(a->rb, &a->value);
	return (NULL);
}

static void *cov_push_null_timeout(void *arg) {
	t_cov_thread_arg *a = arg;

	a->ok = rb_push_block_timed(a->rb, &a->value, NULL);
	return (NULL);
}

static void *cov_pop_null_timeout(void *arg) {
	t_cov_thread_arg *a = arg;

	a->ok = rb_pop_block_timed(a->rb, &a->value, NULL);
	return (NULL);
}

NO_COV void test_cm_rb_sync_edges(void) {
	t_cm_rb rb   = {0};
	t_cm_rb zero = {0};

	assert(rbi_sync_init(NULL) == false);

	alloc_reset_counter();
	alloc_set_call_limit(0);
	assert(rbi_sync_init(&rb) == false);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);

	pthread_condattr_init_set_call_limit(0);
	assert(rbi_sync_init(&rb) == false);
	pthread_condattr_init_set_call_limit(PTHREAD_DFT_LIMIT);

	pthread_condattr_setclock_set_call_limit(0);
	assert(rbi_sync_init(&rb) == false);
	pthread_condattr_setclock_set_call_limit(PTHREAD_DFT_LIMIT);

	assert(rbi_sync_init(&rb) == true);
	assert(rb.sync != NULL);
	rbi_sync_destroy(&rb);
	assert(rb.sync == NULL);
	rbi_sync_destroy(&rb);
	rbi_sync_destroy(NULL);

	rb_lock(NULL);
	rb_unlock(NULL);
	rb_lock(&zero);
	rb_unlock(&zero);
}

NO_COV void test_cm_rb_block_args(void) {
	t_cm_rb rb   = {0};
	t_cm_rb zero = {0};
	int     out  = 0;
	int     val  = 1;

	assert(rb_pop_block(NULL, &out) == false);
	assert(rb_pop_block(&rb, &out) == false);
	rb.array  = &out;
	rb.sz_e   = 0;
	rb.nb_max = 1;
	assert(rb_pop_block(&rb, &out) == false);
	rb.sz_e   = sizeof(int);
	rb.nb_max = 0;
	assert(rb_pop_block(&rb, &out) == false);
	rb.nb_max = 1;
	rb.sync   = NULL;
	assert(rb_pop_block(&rb, &out) == false);

	assert(rb_pop_block_timed(NULL, &out, NULL) == false);
	assert(rb_pop_block_timed(&zero, &out, NULL) == false);
	assert(rb_pop_block_timed(&rb, &out, NULL) == false);
	rb.sz_e   = 0;
	rb.nb_max = 1;
	assert(rb_pop_block_timed(&rb, &out, NULL) == false);
	rb.sz_e   = sizeof(int);
	rb.nb_max = 0;
	assert(rb_pop_block_timed(&rb, &out, NULL) == false);
	rb.nb_max = 1;
	assert(rb_pop_block_timed(&rb, &out, NULL) == false);

	assert(rb_push_block(NULL, &val) == false);
	assert(rb_push_block(&rb, &val) == false);
	assert(rb_push_block_timed(NULL, &val, NULL) == false);
	rb.array  = &val;
	rb.sz_e   = sizeof(int);
	rb.nb_max = 1;
	rb.sync   = NULL;
	assert(rb_push_block(&rb, &val) == false);
	assert(rb_push_block_timed(&rb, &val, NULL) == false);
}

NO_COV void test_cm_rb_block_untimed(void) {
	t_cm_rb          rb = {0};
	t_cov_thread_arg a  = {0};
	pthread_t        th;
	int             *heap;
	int              out = 0;
	int              val = 7;

	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);

	// a producer blocks while the buffer is full, and a pop wakes it
	assert(rb_push_block(&rb, &val) == true);
	a.rb    = &rb;
	a.value = 9;
	assert(pthread_create(&th, NULL, cov_push_untimed, &a) == 0);
	cov_sleep(50);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == val);
	assert(pthread_join(th, NULL) == 0);
	assert(a.ok == true);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == 9);

	// a consumer blocks while empty, a push wakes it
	a = (t_cov_thread_arg){.rb = &rb};
	assert(pthread_create(&th, NULL, cov_pop_untimed, &a) == 0);
	cov_sleep(50);
	assert(rb_push_block(&rb, &val) == true);
	assert(pthread_join(th, NULL) == 0);
	assert(a.ok == true && a.value == val);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_block_null_timeout(void) {
	t_cm_rb          rb = {0};
	t_cov_thread_arg a  = {0};
	pthread_t        th;
	int             *heap;
	int              out = 0;
	int              val = 3;

	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);

	// a timed producer with no deadline waits forever
	assert(rb_push_block(&rb, &val) == true);
	a.rb    = &rb;
	a.value = 4;
	assert(pthread_create(&th, NULL, cov_push_null_timeout, &a) == 0);
	cov_sleep(50);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == val);
	assert(pthread_join(th, NULL) == 0);
	assert(a.ok == true);
	assert(rb_pop_block(&rb, &out) == true);
	assert(out == 4);

	// a timed consumer with no deadline waits forever
	a = (t_cov_thread_arg){.rb = &rb};
	assert(pthread_create(&th, NULL, cov_pop_null_timeout, &a) == 0);
	cov_sleep(50);
	assert(rb_push_block(&rb, &val) == true);
	assert(pthread_join(th, NULL) == 0);
	assert(a.ok == true && a.value == val);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_wait_fail(void) {
	t_cm_rb rb = {0};
	int    *heap;
	int     out = 0;
	int     val = 5;

	heap = malloc(sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 1, sizeof(int)) != NULL);

	// pushing on a full buffer must report the condition wait failure
	assert(rb_push_block(&rb, &val) == true);
	pthread_cond_wait_set_call_limit(0);
	assert(rb_push_block(&rb, &val) == false);
	pthread_cond_wait_set_call_limit(PTHREAD_DFT_LIMIT);

	// popping on an empty buffer must report the condition wait failure
	assert(rb_pop_block(&rb, &out) == true);
	pthread_cond_wait_set_call_limit(0);
	assert(rb_pop_block(&rb, &out) == false);
	pthread_cond_wait_set_call_limit(PTHREAD_DFT_LIMIT);

	// a NULL elem_out discards the element
	assert(rb_push_block(&rb, &val) == true);
	assert(rb_pop_block(&rb, NULL) == true);
	assert(rb_empty(rb) == true);
	assert(rb_push_block(&rb, &val) == true);
	assert(rb_pop_block_timed(&rb, NULL, NULL) == true);
	assert(rb_empty(rb) == true);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_threaded_alloc_fail(void) {
	t_cm_rb src = {0};
	t_cm_rb rb  = {0};
	int    *heap;
	int     vals[] = {1, 2, 3, 4};

	// rb_dup fails when the destination synchronization objects cannot be set
	heap = malloc(4 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&src, heap, 4, sizeof(int)) != NULL);
	pthread_mutex_init_set_call_limit(0);
	assert(rb_dup(&src) == NULL);
	pthread_mutex_init_set_call_limit(PTHREAD_DFT_LIMIT);
	rb_destroy(&src);

	// shrinking fails when the temporary buffer cannot set its sync objects
	heap = malloc(8 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 8, sizeof(int)) != NULL);
	assert(rb_npush(&rb, vals, 4, NULL) == true);
	pthread_mutex_init_set_call_limit(0);
	assert(rb_shrink_min(&rb, 2) == false);
	pthread_mutex_init_set_call_limit(PTHREAD_DFT_LIMIT);
	assert(rb_capacity(rb) == 8);
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 3) == 4);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_no_sync(void) {
	t_cm_rb rb = {0};
	int    *heap;
	int     vals[8] = {1, 2, 3, 4, 5, 6, 7, 8};
	int     fill    = 9;
	int     out     = 0;

	heap = malloc(8 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 8, sizeof(int)) != NULL);
	rbi_sync_destroy(&rb);
	assert(rb.sync == NULL);
	assert(rb_capacity(rb) == 8);

	// every macro-using public entry point must also work without sync objects
	assert(rb_push(&rb, &vals[0], NULL) == true);
	assert(rb_npush(&rb, &vals[1], 2, NULL) == true);
	assert(rb_push_safe(&rb, &vals[3]) == true);
	assert(rb_npush_safe(&rb, &vals[4], 1) == true);
	assert(rb_drop(&rb, 1) == true);
	assert(rb_pop(&rb, &out) != NULL);
	assert(rb_npop(&rb, 1, &out) != NULL);
	assert(rb_filter(&rb, cb_true, NULL, NULL) == true);
	rb_clr(&rb);

	// fill the buffer to exercise the safe functions' full paths
	assert(rb_npush_safe(&rb, vals, 8) == true);
	assert(rb_push_safe(&rb, &fill) == false);
	assert(rb_npush_safe(&rb, &fill, 1) == false);
	assert(rb_drop(&rb, 1) == true);
	assert(rb_push_safe(&rb, &fill) == true);
	assert(rb_npush_safe(&rb, &fill, 0) == true);

	// structural mutations also reach their wake macros
	rb_clr(&rb);
	assert(rb_npush(&rb, vals, 4, NULL) == true);
	assert(rb_grow_in_place(&rb, 2) == true);
	assert(rb_resize(&rb, 3, NULL) == true);
	assert(rb_resize(&rb, 6, &fill) == true);
	assert(rb_shrink(&rb) == true);
	assert(rb_shrink_min(&rb, 2) == true);

	rb_destroy(&rb);
}

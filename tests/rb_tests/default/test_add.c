#include <assert.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_push(void) {
	t_cm_rb rb = {0};
	size_t  cap;
	int     val1 = 42;
	int     val2 = 43;
	int     val3 = 44;
	int     val;

	assert(rb_create(&rb, sizeof(int), 10) != NULL);
	cap = rb_capacity(rb);

	rb_push(&rb, &val1, NULL);
	assert(*(int *)rb_at(rb, 0) == val1);
	assert(rb_size(rb) == 1);
	assert(rb.o_pos == 0 && rb.i_pos == 1);

	// fill the whole magic window
	for (size_t i = 0; i < cap - 1; i++) {
		val = (int)i;
		rb_push(&rb, &val, NULL);
	}
	assert(rb_size(rb) == cap && rb.o_pos == 0 && rb.i_pos == 0);

	// one more push overwrites the oldest element
	rb_push(&rb, &val1, NULL);
	assert(rb_size(rb) == cap);
	assert(rb.o_pos == 1 && rb.i_pos == 1);
	assert(*(int *)rb_at(rb, 0) == 0);
	assert(*(int *)rb_at(rb, cap - 1) == val1);

	rb_push(&rb, &val2, NULL);
	rb_push(&rb, &val3, NULL);
	assert(*(int *)rb_at(rb, cap - 1) == val3);

	rb_push(&rb, NULL, NULL);
	rb_push(NULL, &val1, NULL);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_npush(void) {
	t_cm_rb rb = {0};
	size_t  cap;
	int    *big;

	assert(rb_create(&rb, sizeof(int), 10) != NULL);
	cap = rb_capacity(rb);
	big = malloc(sizeof(int) * (cap + 4));
	assert(big != NULL);
	for (size_t i = 0; i < cap + 4; i++)
		big[i] = (int)i + 1;

	// more than capacity: only the last cap elements are kept
	rb_npush(&rb, big, cap + 4, NULL);
	assert(rb_size(rb) == cap);
	assert(rb.o_pos == 0 && rb.i_pos == 0);
	assert(*(int *)rb_at(rb, 0) == 5);
	assert(*(int *)rb_at(rb, cap - 1) == (int)cap + 4);

	// exactly a window, as a single contiguous write
	rb_clr(&rb);
	rb_npush(&rb, big, cap, NULL);
	assert(rb_size(rb) == cap);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, cap - 1) == (int)cap);
	assert(rb.o_pos == 0 && rb.i_pos == 0);

	// partial write keeps prior content in place
	rb_clr(&rb);
	rb_npush(&rb, big, 3, NULL);
	assert(rb_size(rb) == 3 && rb.i_pos == 3);
	rb_npush(&rb, big + 3, 2, NULL);
	assert(rb_size(rb) == 5 && rb.i_pos == 5);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 4) == 5);

	// overwrite by a few elements advances the output head only
	rb_clr(&rb);
	rb_npush(&rb, big, cap, NULL);
	rb_npush(&rb, big, 3, NULL);
	assert(rb_size(rb) == cap && rb.o_pos == 3 && rb.i_pos == 3);
	assert(*(int *)rb_at(rb, 0) == 4);

	rb_npush(&rb, NULL, 12, NULL);
	rb_npush(NULL, big, 12, NULL);
	free(big);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_push_evict(void) {
	t_cm_rb rb = {0};
	t_cm_rb bad;
	int    *heap;
	int     val = 5;
	size_t  out = 99;

	heap = malloc(sizeof(int) * 4);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 4, sizeof(int)) != NULL);

	assert(rb_push(&rb, &val, &out) == true);
	assert(out == 0);
	assert(rb_size(rb) == 1);

	for (int i = 0; i < 3; i++)
		assert(rb_push(&rb, &val, NULL) == true);
	assert(rb_size(rb) == 4);

	out = 99;
	assert(rb_push(&rb, &val, &out) == true);
	assert(out == 1);
	assert(rb_size(rb) == 4);

	assert(rb_push(&rb, &val, NULL) == true); // NULL out_count is accepted

	out = 7;
	assert(rb_push(NULL, &val, &out) == false);
	assert(out == 0);
	out = 7;
	assert(rb_push(&rb, NULL, &out) == false);
	assert(out == 0);

	bad       = rb;
	bad.array = NULL;
	assert(rb_push(&bad, &val, &out) == false);
	bad      = rb;
	bad.sz_e = 0;
	assert(rb_push(&bad, &val, &out) == false);
	bad        = rb;
	bad.nb_max = 0;
	assert(rb_push(&bad, &val, &out) == false);

	rb_destroy(&rb); // frees heap
}

NO_COV void test_cm_rb_npush_evict(void) {
	t_cm_rb rb = {0};
	t_cm_rb bad;
	int    *heap;
	int     arr[10];
	size_t  out = 99;

	for (int i = 0; i < 10; i++)
		arr[i] = i + 1;
	heap = malloc(sizeof(int) * 4);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 4, sizeof(int)) != NULL);

	// empty buffer, 10 inputs: 6 incoming elements are skipped
	assert(rb_npush(&rb, arr, 10, &out) == true);
	assert(out == 6);
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 7);
	assert(*(int *)rb_at(rb, 3) == 10);

	// 2 live elements, 6 inputs: 2 evicted + 2 clipped = 4 dropped
	rb_clr(&rb);
	assert(rb_npush(&rb, arr, 2, &out) == true);
	assert(out == 0);
	out = 99;
	assert(rb_npush(&rb, arr, 6, &out) == true);
	assert(out == 4);
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 3);
	assert(*(int *)rb_at(rb, 3) == 6);

	assert(rb_npush(&rb, arr, 1, NULL) == true); // NULL out_count
	out = 99;
	assert(rb_npush(&rb, arr, 0, &out) == true);
	assert(out == 0);
	out = 7;
	assert(rb_npush(&rb, NULL, 1, &out) == false);
	assert(out == 0);
	out = 7;
	assert(rb_npush(NULL, arr, 1, &out) == false);
	assert(out == 0);
	assert(rb_npush(&rb, arr, SIZE_MAX, NULL) == false);

	bad       = rb;
	bad.array = NULL;
	assert(rb_npush(&bad, arr, 1, &out) == false);
	bad      = rb;
	bad.sz_e = 0;
	assert(rb_npush(&bad, arr, 1, &out) == false);
	bad        = rb;
	bad.nb_max = 0;
	assert(rb_npush(&bad, arr, 1, &out) == false);

	rb_destroy(&rb); // frees heap
}

NO_COV void test_cm_rb_push_safe(void) {
	t_cm_rb rb  = {0};
	int     val = 42;
	size_t  cap;

	assert(rb_create(&rb, sizeof(int), 10) != NULL);
	cap = rb_capacity(rb);

	for (size_t i = 0; i < cap; i++)
		assert(rb_push_safe(&rb, &val) == true);
	assert(rb_size(rb) == cap);
	assert(rb_push_safe(&rb, &val) == false);
	assert(rb_push_safe(NULL, &val) == false);
	assert(rb_push_safe(&rb, NULL) == false);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_npush_safe(void) {
	t_cm_rb rb = {0};
	size_t  cap;
	int    *arr;

	assert(rb_create(&rb, sizeof(int), 10) != NULL);
	cap = rb_capacity(rb);
	arr = malloc(sizeof(int) * (cap + 1));
	assert(arr != NULL);
	for (size_t i = 0; i < cap + 1; i++)
		arr[i] = (int)i;

	assert(rb_npush_safe(&rb, arr, cap + 1) == false); // n > capacity
	assert(rb_npush_safe(&rb, arr, cap) == true);
	assert(rb_size(rb) == cap && rb_capacity(rb) == cap);
	assert(rb_npush_safe(&rb, arr, 1) == false);
	assert(rb_npush_safe(&rb, arr, 0) == true);

	rb_clr(&rb);
	assert(rb_npush_safe(&rb, arr, cap - 1) == true);
	assert(rb_size(rb) == cap - 1);
	assert(rb_npush_safe(&rb, arr, 1) == true);
	assert(rb_size(rb) == cap);
	assert(rb_npush_safe(&rb, arr, 1) == false);
	assert(rb_npush_safe(&rb, NULL, 1) == false);
	assert(rb_npush_safe(NULL, arr, 1) == false);

	free(arr);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_lock_noop(void) {
#ifndef C_MINI__RB_THREADED
	t_cm_rb rb  = {0};
	int     val = 42;

	// in the single-threaded build the helpers are harmless no-ops
	assert(rb_create(&rb, sizeof(int), 4) != NULL);
	rb_lock(&rb);
	rb_unlock(&rb);
	assert(rb_push(&rb, &val, NULL) == true);
	rb_destroy(&rb);
#else
	// the threaded build exercises the real lock in the MT suite
#endif
}

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_resize(void) {
	t_cm_rb rb      = {0};
	t_cm_rb invalid = {0};
	int    *heap;
	int     fill   = 9;
	int     vals[] = {1, 2, 3, 4};

	heap = malloc(sizeof(int) * 6);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 6, sizeof(int)) != NULL);
	rb_npush(&rb, vals, 4, NULL);

	// shrinking keeps the youngest elements
	assert(rb_resize(&rb, 2, &fill) == true);
	assert(rb_size(rb) == 2);
	assert(*(int *)rb_at(rb, 0) == 3);
	assert(*(int *)rb_at(rb, 1) == 4);

	// growing fills from the input head and wraps
	assert(rb_resize(&rb, 5, &fill) == true);
	assert(rb_size(rb) == 5);
	assert(*(int *)rb_at(rb, 0) == 3);
	assert(*(int *)rb_at(rb, 1) == 4);
	assert(*(int *)rb_at(rb, 2) == fill);
	assert(*(int *)rb_at(rb, 3) == fill);
	assert(*(int *)rb_at(rb, 4) == fill);

	// growing past the capacity reallocates and zero-fills with a NULL fill
	assert(rb_resize(&rb, 7, NULL) == true);
	assert(rb_size(rb) == 7);
	assert(rb_capacity(rb) >= 7);
	assert(*(int *)rb_at(rb, 4) == fill);
	assert(*(int *)rb_at(rb, 5) == 0);
	assert(*(int *)rb_at(rb, 6) == 0);
	assert(rb_is_valid(&rb) == true);

	assert(rb_resize(&rb, 7, NULL) == true); // no-op
	assert(rb_resize(&rb, 0, NULL) == true);
	assert(rb_size(rb) == 0);
	assert(rb.i_pos == 0 && rb.o_pos == 0);
	rb_destroy(&rb);

	assert(rb_resize(NULL, 2, &fill) == false);
	assert(rb_resize(&invalid, 2, &fill) == false);

	// allocation failure on the grow path leaves the buffer untouched
	heap = malloc(sizeof(int) * 2);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 2, sizeof(int)) != NULL);
	rb_npush(&rb, vals, 1, NULL);
	alloc_set_call_limit(0);
	shm_open_set_call_limit(0);
	assert(rb_resize(&rb, 10, &fill) == false);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	shm_open_set_call_limit(SIZE_MAX);
	assert(rb_size(rb) == 1);
	assert(rb_capacity(rb) == 2);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(rb_resize(&rb, SIZE_MAX, NULL) == false);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_shrink(void) {
	t_cm_rb rb      = {0};
	t_cm_rb invalid = {0};
	int    *heap;
	int     vals[] = {1, 2, 3, 4};

	heap = malloc(sizeof(int) * 8);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 8, sizeof(int)) != NULL);
	rb_npush(&rb, vals, 4, NULL);
	assert(rb_shrink_min(&rb, SIZE_MAX) == false);

	assert(rb_shrink_min(&rb, 2) == true);
	assert(rb_capacity(rb) == 6);
	assert(rb_size(rb) == 4);
	assert(rb_is_magic(rb) == false);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 3) == 4);

	assert(rb_shrink(&rb) == true);
	assert(rb_capacity(rb) == 4);
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 3) == 4);
	assert(rb_shrink(&rb) == true); // already fits

	rb_clr(&rb);
	assert(rb_shrink_min(&rb, 0) == true); // empty target clamps to one
	assert(rb_capacity(rb) == 1);
	assert(rb_shrink(&rb) == true); // already fits
	assert(rb_is_valid(&rb) == true);
	rb_destroy(&rb);

	assert(rb_shrink(NULL) == false);
	assert(rb_shrink(&invalid) == false);
	assert(rb_shrink_min(NULL, 1) == false);
	assert(rb_shrink_min(&invalid, 1) == false);

	// allocation failure leaves a plain buffer untouched
	heap = malloc(sizeof(int) * 8);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 8, sizeof(int)) != NULL);
	rb_npush(&rb, vals, 4, NULL);
	alloc_set_call_limit(0);
	assert(rb_shrink(&rb) == false);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	assert(rb_capacity(rb) == 8);
	assert(rb_size(rb) == 4);
	alloc_set_call_limit(0);
	assert(rb_shrink_min(&rb, 2) == false);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	assert(rb_capacity(rb) == 8);
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 3) == 4);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_shrink_magic(void) {
	t_cm_rb rb = {0};
	size_t  old_cap;
	void   *old_array;
	int     vals[] = {1, 2, 3, 4};

	assert(rb_create_magic(&rb, sizeof(int), 3000) != NULL);
	old_cap = rb_capacity(rb);
	assert(old_cap == RB_TEST_PAGE_CAP(sizeof(int), 3000));
	rb_npush(&rb, vals, 4, NULL);

	// shrink stays magic, page rounded and mirrored
	assert(rb_shrink(&rb) == true);
	assert(rb_is_magic(rb) == true);
	assert(rb_capacity(rb) == RB_TEST_PAGE_CAP(sizeof(int), 4));
	assert(rb_capacity(rb) < old_cap);
	assert(rb.map_size == RB_TEST_ROUND_BYTES(sizeof(int) * 4));
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 3) == 4);
	assert(((int *)rb.array)[rb.nb_max + 2] ==
	       ((int *)rb.array)[2]); // mirror alias
	assert(rb_is_valid(&rb) == true);
	assert(rb_shrink(&rb) == true); // page rounding prevents another shrink
	assert(rb_capacity(rb) == RB_TEST_PAGE_CAP(sizeof(int), 4));
	rb_destroy(&rb);

	// shrink_min also page rounds and keeps the mirror, but never grows
	assert(rb_create_magic(&rb, sizeof(int), 3000) != NULL);
	old_cap = rb_capacity(rb);
	rb_npush(&rb, vals, 4, NULL);
	assert(rb_shrink_min(&rb, 1500) == true);
	assert(rb_is_magic(rb) == true);
	assert(rb_capacity(rb) == RB_TEST_PAGE_CAP(sizeof(int), 1504));
	assert(rb_capacity(rb) < old_cap);
	assert(rb_shrink_min(&rb, 5000) == true); // target above capacity: no-op
	assert(rb_capacity(rb) == RB_TEST_PAGE_CAP(sizeof(int), 1504));
	rb_destroy(&rb);

	// mapping failure leaves the magic buffer untouched
	assert(rb_create_magic(&rb, sizeof(int), 3000) != NULL);
	rb_npush(&rb, vals, 4, NULL);
	old_cap   = rb_capacity(rb);
	old_array = rb.array;
	shm_open_set_call_limit(0);
	assert(rb_shrink(&rb) == false);
	shm_open_set_call_limit(SIZE_MAX);
	assert(rb_capacity(rb) == old_cap);
	assert(rb.array == old_array);
	assert(rb_is_magic(rb) == true);
	assert(rb_size(rb) == 4);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(rb_is_valid(&rb) == true);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_grow_in_place(void) {
	t_cm_rb rb      = {0};
	t_cm_rb invalid = {0};
	size_t  old_cap;
	void   *old_array;
	int    *heap;
	int     vals[] = {1, 2, 3, 4, 5};

	assert(rb_create_magic(&rb, sizeof(int), 10) != NULL);
	rb_npush(&rb, vals, 5, NULL);
	old_cap = rb_capacity(rb);

	assert(rb_grow_in_place(&rb, 5) == true);
	assert(rb_is_magic(rb) == true);
	assert(rb_capacity(rb) >= old_cap + 5);
	assert(rb_size(rb) == 5);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 4) == 5);
	assert(rb_is_valid(&rb) == true);

	assert(rb_grow_in_place(&rb, 0) == true);
	assert(rb_size(rb) == 5);
	assert(*(int *)rb_at(rb, 0) == 1);

	// mapping failure leaves the magic buffer untouched
	old_cap   = rb_capacity(rb);
	old_array = rb.array;
	shm_open_set_call_limit(0);
	assert(rb_grow_in_place(&rb, 5) == false);
	shm_open_set_call_limit(SIZE_MAX);
	assert(rb_capacity(rb) == old_cap);
	assert(rb.array == old_array);
	assert(rb_is_magic(rb) == true);
	assert(rb_size(rb) == 5);
	assert(*(int *)rb_at(rb, 4) == 5);
	assert(rb_is_valid(&rb) == true);
	rb_destroy(&rb);

	assert(rb_grow_in_place(NULL, 1) == false);
	assert(rb_grow_in_place(&invalid, 1) == false);

	// a plain buffer grows in place too
	heap = malloc(sizeof(int) * 4);
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 4, sizeof(int)) != NULL);
	rb_npush(&rb, vals, 2, NULL);
	assert(rb_grow_in_place(&rb, 10) == true);
	assert(rb_capacity(rb) >= 12);
	assert(rb_size(rb) == 2);
	assert(*(int *)rb_at(rb, 0) == 1);
	assert(*(int *)rb_at(rb, 1) == 2);
	assert(rb_grow_in_place(&rb, SIZE_MAX) == false);
	rb_destroy(&rb);
}

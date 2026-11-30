#include <assert.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_grow(void) {
	int      arr[] = {1, 2, 3, 4, 5, 6, 7, 8};
	t_cm_rb  rb    = {0};
	t_cm_rb  empty = {0};
	t_cm_rb  wrapped;
	t_cm_rb  malicious;
	t_cm_rb *p;
	size_t   cap1;
	size_t   cap2;
	int     *heap;

	rb_create(&rb, sizeof(int), 2);
	cap1 = RB_TEST_PAGE_CAP(sizeof(int), 2);
	assert(rb.nb_max == cap1);
	rb_npush(&rb, arr, 2, NULL);
	assert(rb.nb_max == cap1 && rb.count == 2); // state pre-tests

	assert(rb.o_pos == 0);
	p = rb_grow(&rb, 5);
	assert(p != NULL);
	cap2 = RB_TEST_PAGE_CAP(sizeof(int), cap1 + 5);
	assert(p->nb_max == cap2 && rb.nb_max == cap1);
	assert(rb_is_magic(*p) == true);
	assert(*(int *)rb_at(*p, 0) == *(int *)rb_at(rb, 0));
	assert(*(int *)rb_at(*p, 1) == *(int *)rb_at(rb, 1));
	assert(p->i_pos == 2 && p->o_pos == 0);
	assert(rb.o_pos == 0);
	rb_destroy(p);
	free(p);

	rb.o_pos = 1; // change state for tests

	assert(rb.nb_max == cap1 && rb.count == 2); // state pre-tests
	assert(rb.o_pos == 1);

	p = rb_grow(&rb, 5);
	assert(p != NULL);
	assert(p->nb_max == cap2 && rb.nb_max == cap1);
	assert(*(int *)rb_at(*p, 0) == *(int *)rb_at(rb, 0));
	assert(*(int *)rb_at(*p, 1) == *(int *)rb_at(rb, 1));
	assert(p->i_pos == 2 && p->o_pos == 0);
	assert(rb.o_pos == 1);
	rb_destroy(p);
	free(p);

	// growing a non mirrored buffer still copies the two chunks in order
	heap = malloc(sizeof(int) * 4);
	assert(heap != NULL);
	for (size_t i = 0; i < 4; i++)
		heap[i] = arr[i];
	assert(rb_from_array(&wrapped, heap, 4, sizeof(int)) != NULL);
	wrapped.count = 4;
	wrapped.o_pos = 3;
	p             = rb_grow(&wrapped, 4);
	assert(p != NULL && rb_is_magic(*p) == true);
	assert(*(int *)rb_at(*p, 0) == 4);
	assert(*(int *)rb_at(*p, 3) == 3);
	rb_destroy(p);
	free(p);

	// plain source, mapping and backing allocation both fail
	shm_open_set_call_limit(0);
	alloc_reset_counter();
	alloc_set_call_limit(1); // the struct alloc succeeds, the array does not
	p = rb_grow(&wrapped, 1);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	alloc_reset_counter();
	shm_open_set_call_limit(SIZE_MAX);
	assert(p == NULL);
	rb_destroy(&wrapped); // frees heap, from_array takes ownership

	malicious      = rb;
	malicious.sz_e = 0;
	p              = rb_grow(&malicious, 5);
	assert(p == NULL);
	p = rb_grow(NULL, 5);
	assert(p == NULL);
	p = rb_grow(&rb, SIZE_MAX);
	assert(p == NULL);

	// growing an empty buffer still skips the element copy
	assert(rb_create(&empty, sizeof(int), 4) != NULL);
	p = rb_grow(&empty, 2);
	assert(p != NULL && p->count == 0);
	rb_destroy(p);
	free(p);
	rb_destroy(&empty);

	alloc_set_call_limit(0);
	p = rb_grow(&rb, 5);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	assert(p == NULL);

	rb_destroy(&rb);
}

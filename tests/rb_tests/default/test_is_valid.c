#include <assert.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_is_valid(void) {
	t_cm_rb rb = {0};
	t_cm_rb bad;
	t_cm_rb plain = {0};
	int    *heap;
	int     vals[] = {1, 2, 3};

	assert(rb_is_valid(NULL) == false);
	assert(rb_is_valid(&rb) == false);

	assert(rb_create(&rb, sizeof(int), 10) != NULL);
	assert(rb_is_valid(&rb) == true);

	bad      = rb;
	bad.sz_e = 0;
	assert(rb_is_valid(&bad) == false);

	bad        = rb;
	bad.nb_max = 0;
	assert(rb_is_valid(&bad) == false);

	bad       = rb;
	bad.count = bad.nb_max + 1;
	assert(rb_is_valid(&bad) == false);

	bad       = rb;
	bad.i_pos = bad.nb_max;
	assert(rb_is_valid(&bad) == false);

	bad       = rb;
	bad.o_pos = bad.nb_max;
	assert(rb_is_valid(&bad) == false);

	bad          = rb;
	bad.map_size = 0;
	assert(rb_is_valid(&bad) == false);

	bad          = rb;
	bad.mirrored = false;
	assert(rb_is_valid(&bad) == false);

	// a magic window too small to hold nb_max elements is rejected
	bad          = rb;
	bad.map_size = bad.sz_e;
	assert(rb_is_valid(&bad) == false);

	// the smallest window that holds nb_max elements is accepted
	bad          = rb;
	bad.map_size = bad.nb_max * bad.sz_e;
	assert(rb_is_valid(&bad) == true);

	rb_npush(&rb, vals, 3, NULL);
	assert(rb_is_valid(&rb) == true);
	rb_destroy(&rb);
	assert(rb_is_valid(&rb) == false);

	heap = malloc(sizeof(int) * 3);
	assert(heap != NULL);
	assert(rb_from_array(&plain, heap, 3, sizeof(int)) != NULL);
	assert(rb_is_valid(&plain) == true);
	rb_npush(&plain, vals, 3, NULL);
	assert(rb_is_valid(&plain) == true);
	rb_destroy(&plain); // frees heap
}

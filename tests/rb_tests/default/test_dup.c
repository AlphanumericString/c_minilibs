#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_dup(void) {
	t_cm_rb  src  = {0};
	t_cm_rb  wrap = {0};
	t_cm_rb  bad  = {0};
	t_cm_rb *dup;
	int      arr[4]  = {1, 2, 3, 4};
	int      more[2] = {5, 6};
	int     *heap;

	rb_create(&src, sizeof(int), 4);
	dup = rb_dup(&src); // empty source is still a valid duplicate
	assert(dup != NULL);
	assert(dup->nb_max == src.nb_max);
	assert(rb_size(*dup) == 0);
	assert(dup->o_pos == 0 && dup->i_pos == 0);
	assert(rb_is_magic(*dup) == true);
	rb_free(&dup);

	rb_npush(&src, arr, 4, NULL);
	dup = rb_dup(&src);
	assert(dup != NULL);
	assert(dup->nb_max == src.nb_max);
	assert(rb_is_magic(*dup) == true);
	assert(dup->array != src.array);
	assert(rb_size(*dup) == 4);
	assert(dup->o_pos == 0 && dup->i_pos == 4);
	for (size_t i = 0; i < 4; i++)
		assert(*(int *)rb_at(*dup, i) == arr[i]);

	rb_drop(dup, 1); // the copy is independent from the source
	assert(rb_size(*dup) == 3);
	assert(rb_size(src) == 4);
	rb_free(&dup);

	// wrapped, non magic buffer: [3, 4, 5, 6]
	heap = malloc(4 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 4, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 4, NULL);
	assert(rb_drop(&wrap, 2) == true);
	rb_npush(&wrap, more, 2, NULL);

	dup = rb_dup(&wrap);
	assert(dup != NULL);
	assert(dup->nb_max == wrap.nb_max);
	assert(rb_is_magic(*dup) == false);
	assert(rb_size(*dup) == 4);
	assert(dup->o_pos == 0 && dup->i_pos == 0); // full non-magic window
	assert(*(int *)rb_at(*dup, 0) == 3);
	assert(*(int *)rb_at(*dup, 1) == 4);
	assert(*(int *)rb_at(*dup, 2) == 5);
	assert(*(int *)rb_at(*dup, 3) == 6);
	rb_free(&dup);

	assert(rb_dup(NULL) == NULL);
	assert(rb_dup(&bad) == NULL);

	bad      = src;
	bad.sz_e = 0;
	assert(rb_dup(&bad) == NULL);
	bad        = src;
	bad.nb_max = 0;
	assert(rb_dup(&bad) == NULL);

	bad        = wrap;
	bad.nb_max = SIZE_MAX;
	bad.sz_e   = 2;
	assert(rb_dup(&bad) == NULL);

	alloc_reset_counter();
	alloc_set_call_limit(0);
	assert(rb_dup(&src) == NULL);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);

	alloc_reset_counter();
	alloc_set_call_limit(1); // struct succeeds, backing array fails
	assert(rb_dup(&wrap) == NULL);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);

	shm_open_set_call_limit(0);
	assert(rb_dup(&src) == NULL);
	shm_open_set_call_limit(SIZE_MAX);

	rb_destroy(&wrap);
	rb_destroy(&src);
}

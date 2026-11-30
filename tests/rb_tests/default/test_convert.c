#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_to_array(void) {
	t_cm_rb rb      = {0};
	t_cm_rb wrap    = {0};
	t_cm_rb bad     = {0};
	int     arr[4]  = {1, 2, 3, 4};
	int     more[2] = {5, 6};
	int    *out;
	int    *heap;

	rb_init(&rb, sizeof(int));
	assert(rb_to_array(&rb) == NULL);

	rb_npush(&rb, arr, 4, NULL);
	out = rb_to_array(&rb);
	assert(out != NULL);
	assert(out[0] == 1 && out[1] == 2 && out[2] == 3 && out[3] == 4);
	free(out);

	// wrapped, non magic buffer: [3, 4, 5, 6]
	heap = malloc(4 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 4, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 4, NULL);
	assert(rb_drop(&wrap, 2) == true);
	rb_npush(&wrap, more, 2, NULL);
	out = rb_to_array(&wrap);
	assert(out != NULL);
	assert(out[0] == 3 && out[1] == 4 && out[2] == 5 && out[3] == 6);
	free(out);

	assert(rb_to_array(NULL) == NULL);
	assert(rb_to_array(&bad) == NULL);

	bad      = rb;
	bad.sz_e = 0;
	assert(rb_to_array(&bad) == NULL);
	bad        = rb;
	bad.nb_max = 0;
	assert(rb_to_array(&bad) == NULL);

	bad        = rb;
	bad.sz_e   = 2;
	bad.nb_max = SIZE_MAX;
	bad.count  = SIZE_MAX;
	assert(rb_to_array(&bad) == NULL);

	alloc_reset_counter();
	alloc_set_call_limit(0);
	assert(rb_to_array(&rb) == NULL);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_to_loc_array(void) {
	t_cm_rb rb      = {0};
	t_cm_rb wrap    = {0};
	t_cm_rb zero    = {0};
	t_cm_rb bad     = {0};
	int     arr[4]  = {1, 2, 3, 4};
	int     more[2] = {5, 6};
	int     out[6]  = {42, 42, 42, 42, 42, 42};
	int    *heap;

	rb_init(&rb, sizeof(int));
	assert(rb_to_loc_array(&rb, out) == out);
	assert(out[0] == 42 && out[5] == 42);

	rb_npush(&rb, arr, 4, NULL);
	assert(rb_to_loc_array(&rb, out) == out);
	assert(out[0] == 1 && out[1] == 2 && out[2] == 3 && out[3] == 4);
	assert(out[4] == 42 && out[5] == 42);

	// wrapped, non magic buffer: [3, 4, 5, 6]
	heap = malloc(4 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 4, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 4, NULL);
	assert(rb_drop(&wrap, 2) == true);
	rb_npush(&wrap, more, 2, NULL);
	assert(rb_to_loc_array(&wrap, out) == out);
	assert(out[0] == 3 && out[1] == 4 && out[2] == 5 && out[3] == 6);

	assert(rb_to_loc_array(NULL, out) == NULL);
	assert(rb_to_loc_array(&rb, NULL) == NULL);
	assert(rb_to_loc_array(&zero, out) == NULL);

	bad      = rb;
	bad.sz_e = 0;
	assert(rb_to_loc_array(&bad, out) == NULL);
	bad        = rb;
	bad.nb_max = 0;
	assert(rb_to_loc_array(&bad, out) == NULL);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

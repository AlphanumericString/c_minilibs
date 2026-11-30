#include <assert.h>
#include <stdlib.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_find(void) {
	t_cm_rb   rb                = {0};
	int       arr[4]            = {1, 2, 3, 4};
	const int target            = 3;
	const int target_not_in_set = 99;
	int      *pos;

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 4, NULL);

	pos = rb_find(&rb, cb_cmp, &target);
	assert(pos != NULL);
	assert(*pos == 3);
	pos = rb_find(&rb, cb_cmp, &target_not_in_set);
	assert(pos == NULL);

	pos = rb_find(&rb, NULL, &target);
	assert(pos == NULL);
	pos = rb_find(NULL, cb_cmp, &target);
	assert(pos == NULL);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_find_rev(void) {
	t_cm_rb rb      = {0};
	t_cm_rb wrap    = {0};
	int     arr[5]  = {1, 2, 3, 2, 1};
	int     more[2] = {4, 1};
	int     target  = 2;
	int     one     = 1;
	int     missing = 99;
	int    *heap;
	void   *pos;

	rb_init(&rb, sizeof(int));
	assert(rb_find_rev(&rb, cb_cmp, &target) == NULL);

	rb_npush(&rb, arr, 5, NULL);
	pos = rb_find_rev(&rb, cb_cmp, &target);
	assert(pos != NULL && pos == rb_at(rb, 3) && *(int *)pos == 2);
	assert(rb_find_rev(&rb, cb_cmp, &missing) == NULL);
	assert(rb_find_rev(&rb, NULL, &target) == NULL);
	assert(rb_find_rev(NULL, cb_cmp, &target) == NULL);

	// wrapped, non magic buffer: [3, 2, 1, 4, 1]
	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 5, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 5, NULL);
	assert(rb_drop(&wrap, 2) == true);
	rb_npush(&wrap, more, 2, NULL);
	pos = rb_find_rev(&wrap, cb_cmp, &one);
	assert(pos != NULL && pos == rb_at(wrap, 4) && *(int *)pos == 1);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

#include <assert.h>

#include "rb_tests.h"

NO_COV void test_cm_rb_apply(void) {
	t_cm_rb rb     = {0};
	int     arr[3] = {1, 2, 3};

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 3, NULL);

	assert(rb_apply(&rb, cb_add_one, NULL) == true);
	assert(*(int *)rb_at(rb, 0) == 2);
	assert(*(int *)rb_at(rb, 1) == 3);
	assert(*(int *)rb_at(rb, 2) == 4);
	assert(rb_apply(&rb, NULL, NULL) == false);
	assert(rb_apply(NULL, cb_add_one, NULL) == false);
	assert(rb_apply(&rb, cb_false, NULL) == false);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_naplly(void) {
	t_cm_rb rb     = {0};
	int     arr[3] = {1, 2, 3};
	int     out    = 0;

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 3, NULL);

	assert(rb_napply(&rb, 2, cb_add_one, NULL) == true);
	assert(*(int *)rb_pop(&rb, &out) == 2);
	assert(*(int *)rb_pop(&rb, &out) == 3);
	assert(*(int *)rb_pop(&rb, &out) == 3);
	rb_npush(&rb, arr, 3, NULL);
	assert(rb_napply(&rb, 2, cb_false, NULL) == false);
	assert(rb_napply(&rb, 1, NULL, NULL) == false);
	assert(rb_napply(NULL, 1, cb_add_one, NULL) == false);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_apply_it(void) {
	t_cm_rb     rb = {0};
	t_rb_it_ctx ctx;
	int         arr[5] = {1, 2, 3, 4, 5};
	t_cm_rb     bad    = {0};

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	ctx = (t_rb_it_ctx){0};
	assert(rb_apply_it(&rb, cb_it_collect, &ctx) == true);
	assert(ctx.count == 5);
	assert(ctx.sum == 15);
	assert(ctx.first_pos == 0);
	assert(ctx.last_pos == 4);
	assert(ctx.saw_last == true);

	ctx         = (t_rb_it_ctx){0};
	ctx.stop_at = 2;
	assert(rb_apply_it(&rb, cb_it_stop, &ctx) == false);
	assert(ctx.count == 2);
	assert(ctx.sum == 3);
	assert(ctx.saw_last == false);

	assert(rb_apply_it(NULL, cb_it_collect, &ctx) == false);
	assert(rb_apply_it(&rb, NULL, &ctx) == false);
	assert(rb_apply_it(&bad, cb_it_collect, &ctx) == false);

	rb_clr(&rb);
	ctx = (t_rb_it_ctx){0};
	assert(rb_apply_it(&rb, cb_it_collect, &ctx) == true);
	assert(ctx.count == 0);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_napply_it(void) {
	t_cm_rb     rb = {0};
	t_rb_it_ctx ctx;
	int         arr[5] = {1, 2, 3, 4, 5};
	t_cm_rb     bad    = {0};
	size_t      i_pos;
	size_t      o_pos;
	size_t      count;

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	i_pos = rb.i_pos;
	o_pos = rb.o_pos;
	count = rb.count;

	ctx = (t_rb_it_ctx){0};
	assert(rb_napply_it(&rb, 2, cb_it_collect, &ctx) == true);
	assert(ctx.count == 2);
	assert(ctx.sum == 3);
	assert(ctx.first_pos == 0);
	assert(ctx.last_pos == 1);
	assert(ctx.saw_last == true);

	ctx = (t_rb_it_ctx){0};
	assert(rb_napply_it(&rb, 99, cb_it_collect, &ctx) == true);
	assert(ctx.count == 5);
	assert(ctx.sum == 15);
	assert(ctx.last_pos == 4);
	assert(ctx.saw_last == true);

	ctx = (t_rb_it_ctx){0};
	assert(rb_napply_it(&rb, 0, cb_it_collect, &ctx) == true);
	assert(ctx.count == 0);

	ctx         = (t_rb_it_ctx){0};
	ctx.stop_at = 3;
	assert(rb_napply_it(&rb, 4, cb_it_stop, &ctx) == false);
	assert(ctx.count == 3);
	assert(ctx.sum == 6);
	assert(ctx.saw_last == false);

	assert(rb_napply_it(NULL, 2, cb_it_collect, &ctx) == false);
	assert(rb_napply_it(&rb, 2, NULL, &ctx) == false);
	assert(rb_napply_it(&bad, 2, cb_it_collect, &ctx) == false);

	// iterating is a read-only operation
	assert(rb.i_pos == i_pos);
	assert(rb.o_pos == o_pos);
	assert(rb.count == count);

	rb_destroy(&rb);
}

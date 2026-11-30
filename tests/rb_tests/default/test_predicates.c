#include <assert.h>
#include <stdlib.h>

#include "rb_tests.h"

typedef enum e_rb_pred_mut_mode {
	RB_PRED_MUT_PUSH,
	RB_PRED_MUT_DROP_CURRENT
} t_rb_pred_mut_mode;

typedef struct s_rb_pred_mut {
	t_cm_rb           *rb;
	t_rb_pred_mut_mode mode;
	bool               ret;
	size_t             seen;
} t_rb_pred_mut;

NO_COV static bool cb_pred_mutate(void *elem, void *arg) {
	t_rb_pred_mut *ctx = arg;

	(void)elem;
	ctx->seen++;
	if (ctx->seen == 2) {
		if (ctx->mode == RB_PRED_MUT_PUSH) {
			int v = 6;

			rb_push(ctx->rb, &v, NULL);
		} else {
			rb_drop(ctx->rb, 2);
		}
	}
	return (ctx->ret);
}

NO_COV void test_cm_rb_count_if(void) {
	t_cm_rb rb     = {0};
	t_cm_rb wrap   = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int     arg    = 2;
	int    *heap;

	rb_init(&rb, sizeof(int));
	assert(rb_count_if(&rb, cb_gt, &arg) == 0);
	rb_npush(&rb, arr, 5, NULL);
	assert(rb_count_if(&rb, cb_gt, &arg) == 3);

	arg = 5;
	assert(rb_count_if(&rb, cb_gt, &arg) == 0);
	assert(rb_count_if(&rb, NULL, &arg) == 0);
	assert(rb_count_if(NULL, cb_gt, &arg) == 0);

	// wrapped, non magic buffer: [1, 2, 3, 4, 5] -> [4, 5] -> [4, 5, 1, 2, 3]
	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 5, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 5, NULL);
	assert(rb_drop(&wrap, 3) == true);
	rb_npush(&wrap, arr, 3, NULL);
	arg = 2;
	assert(rb_count_if(&wrap, cb_gt, &arg) == 3);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_any(void) {
	t_cm_rb rb     = {0};
	t_cm_rb wrap   = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int     arg    = 4;
	int    *heap;

	rb_init(&rb, sizeof(int));
	assert(rb_any(&rb, cb_gt, &arg) == false);
	rb_npush(&rb, arr, 5, NULL);
	assert(rb_any(&rb, cb_gt, &arg) == true);

	arg = 5;
	assert(rb_any(&rb, cb_gt, &arg) == false);
	assert(rb_any(&rb, NULL, &arg) == false);
	assert(rb_any(NULL, cb_gt, &arg) == false);

	// wrapped, non magic buffer: [4, 5, 1]
	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 5, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 5, NULL);
	assert(rb_drop(&wrap, 3) == true);
	rb_npush(&wrap, arr, 1, NULL); // [4, 5, 1]
	arg = 4;
	assert(rb_any(&wrap, cb_gt, &arg) == true);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_all(void) {
	t_cm_rb rb     = {0};
	t_cm_rb wrap   = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int     arg    = 0;
	int    *heap;

	rb_init(&rb, sizeof(int));
	assert(rb_all(&rb, cb_gt, &arg) == true);
	rb_npush(&rb, arr, 5, NULL);
	assert(rb_all(&rb, cb_gt, &arg) == true);

	arg = 2;
	assert(rb_all(&rb, cb_gt, &arg) == false);
	assert(rb_all(&rb, NULL, &arg) == false);
	assert(rb_all(NULL, cb_gt, &arg) == false);

	// wrapped, non magic buffer: [4, 5, 1]
	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 5, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 5, NULL);
	assert(rb_drop(&wrap, 3) == true);
	rb_npush(&wrap, arr, 1, NULL); // [4, 5, 1]
	arg = 0;
	assert(rb_all(&wrap, cb_gt, &arg) == true);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_none(void) {
	t_cm_rb rb     = {0};
	t_cm_rb wrap   = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int     arg    = 5;
	int    *heap;

	rb_init(&rb, sizeof(int));
	assert(rb_none(&rb, cb_gt, &arg) == true);
	rb_npush(&rb, arr, 5, NULL);
	assert(rb_none(&rb, cb_gt, &arg) == true);

	arg = 2;
	assert(rb_none(&rb, cb_gt, &arg) == false);
	assert(rb_none(&rb, NULL, &arg) == false);
	assert(rb_none(NULL, cb_gt, &arg) == false);

	// wrapped, non magic buffer: [4, 5, 1]
	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&wrap, heap, 5, sizeof(int)) != NULL);
	rb_npush(&wrap, arr, 5, NULL);
	assert(rb_drop(&wrap, 3) == true);
	rb_npush(&wrap, arr, 1, NULL); // [4, 5, 1]
	arg = 5;
	assert(rb_none(&wrap, cb_gt, &arg) == true);

	rb_destroy(&wrap);
	rb_destroy(&rb);
}

NO_COV void test_cm_rb_predicates_mutation(void) {
	t_cm_rb       rb     = {0};
	int           arr[5] = {1, 2, 3, 4, 5};
	t_rb_pred_mut ctx;

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	// insertions are re-anchored but not visited: the initial count is used
	ctx = (t_rb_pred_mut){
	    .rb = &rb, .mode = RB_PRED_MUT_PUSH, .ret = true, .seen = 0};
	assert(rb_count_if(&rb, cb_pred_mutate, &ctx) == 5);
	assert(ctx.seen == 5);
	assert(rb_size(rb) == 6);
	assert(*(int *)rb_at(rb, 5) == 6);

	// removing the current element stops the walk; count_if returns the
	// partial count
	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_pred_mut){
	    .rb = &rb, .mode = RB_PRED_MUT_DROP_CURRENT, .ret = true, .seen = 0};
	assert(rb_count_if(&rb, cb_pred_mutate, &ctx) == 2);
	assert(ctx.seen == 2);
	assert(rb_size(rb) == 3);
	assert(*(int *)rb_at(rb, 0) == 3);

	// all/none cannot conclude on a partial walk
	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_pred_mut){
	    .rb = &rb, .mode = RB_PRED_MUT_PUSH, .ret = true, .seen = 0};
	assert(rb_all(&rb, cb_pred_mutate, &ctx) == true);
	assert(ctx.seen == 5);
	assert(rb_size(rb) == 6);

	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_pred_mut){
	    .rb = &rb, .mode = RB_PRED_MUT_DROP_CURRENT, .ret = true, .seen = 0};
	assert(rb_all(&rb, cb_pred_mutate, &ctx) == false);
	assert(ctx.seen == 2);
	assert(rb_size(rb) == 3);

	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_pred_mut){
	    .rb = &rb, .mode = RB_PRED_MUT_DROP_CURRENT, .ret = false, .seen = 0};
	assert(rb_none(&rb, cb_pred_mutate, &ctx) == false);
	assert(ctx.seen == 2);
	assert(rb_size(rb) == 3);

	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_pred_mut){
	    .rb = &rb, .mode = RB_PRED_MUT_DROP_CURRENT, .ret = false, .seen = 0};
	assert(rb_any(&rb, cb_pred_mutate, &ctx) == false);
	assert(ctx.seen == 2);
	assert(rb_size(rb) == 3);

	rb_destroy(&rb);
}

#include <assert.h>
#include <stdlib.h>

#include "rb_tests.h"

typedef enum e_rb_fold_mut_mode {
	RB_FOLD_MUT_PUSH,
	RB_FOLD_MUT_DROP_CURRENT,
	RB_FOLD_MUT_DESTROY
} t_rb_fold_mut_mode;

typedef struct s_rb_fold_mut {
	t_cm_rb           *rb;
	t_rb_fold_mut_mode mode;
	int                sum;
	size_t             seen;
} t_rb_fold_mut;

NO_COV static void *cb_fold_mutate(void *elem, void *arg) {
	t_rb_fold_mut *ctx = arg;

	ctx->sum += *(int *)elem;
	ctx->seen++;
	switch (ctx->mode) {
	case RB_FOLD_MUT_PUSH:
		if (ctx->seen == 2) {
			int v = 6;

			rb_push(ctx->rb, &v, NULL);
		}
		break;
	case RB_FOLD_MUT_DROP_CURRENT:
		if (ctx->seen == 2) rb_drop(ctx->rb, 2);
		break;
	case RB_FOLD_MUT_DESTROY:
		if (ctx->seen == 1) rb_destroy(ctx->rb);
		break;
	}
	return (ctx);
}

NO_COV static void check_wrapped_fold(bool magic) {
	t_cm_rb rb = {0};
	size_t  cap;
	size_t  i;
	int     sum;
	int    *res;

	if (magic) {
		assert(rb_create_magic(&rb, sizeof(int), 8) != NULL);
	} else {
		int *arr = malloc(8 * sizeof(int));

		assert(arr != NULL);
		assert(rb_from_array(&rb, arr, 8, sizeof(int)) != NULL);
	}
	cap = rb_capacity(rb);
	for (i = 0; i < cap; i++) {
		int v = (int)i + 1;
		rb_push(&rb, &v, NULL);
	}
	rb.o_pos = rb.nb_max - 2;

	sum = 0;
	assert(rb_fold(&rb, cb_merger, &sum) == &sum);
	assert(sum == (int)(cap * (cap + 1) / 2));

	sum = 0;
	assert(rb_nfold(&rb, 3, cb_merger, &sum) == &sum);
	assert(sum == (int)(2 * cap));

	res = rb_reduce(&rb, cb_merger);
	assert(res != NULL);
	assert(*res == (int)(cap * (cap + 1) / 2));
	free(res);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_fold(void) {
	t_cm_rb rb     = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int     sum    = 0;
	t_cm_rb bad    = {0};
	size_t  i_pos;
	size_t  o_pos;
	size_t  count;

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	i_pos = rb.i_pos;
	o_pos = rb.o_pos;
	count = rb.count;

	assert(rb_fold(&rb, cb_merger, &sum) == &sum);
	assert(sum == 15);

	// folding is a read-only operation
	assert(rb.i_pos == i_pos);
	assert(rb.o_pos == o_pos);
	assert(rb.count == count);

	assert(rb_fold(NULL, cb_merger, &sum) == NULL);
	assert(rb_fold(&rb, NULL, &sum) == NULL);
	assert(rb_fold(&rb, cb_merger, NULL) == NULL);
	assert(rb_fold(&bad, cb_merger, &sum) == NULL);

	rb_clr(&rb);
	sum = 42;
	assert(rb_fold(&rb, cb_merger, &sum) == &sum);
	assert(sum == 42);

	rb_destroy(&rb);

	check_wrapped_fold(false);
	check_wrapped_fold(true);
}

NO_COV void test_cm_rb_fold_mutation(void) {
	t_cm_rb       rb     = {0};
	int           arr[5] = {1, 2, 3, 4, 5};
	t_rb_fold_mut ctx;

	// an insertion is observed by the iterator but the fold stops at the
	// initial element count
	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_fold_mut){.rb = &rb, .mode = RB_FOLD_MUT_PUSH};
	assert(rb_fold(&rb, cb_fold_mutate, &ctx) == &ctx);
	assert(ctx.sum == 15);
	assert(rb_size(rb) == 6);
	assert(*(int *)rb_at(rb, 5) == 6);

	// removing the current element stops the fold instead of reading it again
	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_fold_mut){.rb = &rb, .mode = RB_FOLD_MUT_DROP_CURRENT};
	assert(rb_fold(&rb, cb_fold_mutate, &ctx) == &ctx);
	assert(ctx.sum == 3);
	assert(rb_size(rb) == 3);
	assert(*(int *)rb_at(rb, 0) == 3);

	// destroying the backing array stops the walk cleanly
	rb_clr(&rb);
	rb_npush(&rb, arr, 5, NULL);
	ctx = (t_rb_fold_mut){.rb = &rb, .mode = RB_FOLD_MUT_DESTROY};
	assert(rb_fold(&rb, cb_fold_mutate, &ctx) == &ctx);
	assert(ctx.sum == 1);
	assert(rb_empty(rb) == true);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_nfold(void) {
	t_cm_rb rb     = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int     sum;
	t_cm_rb bad     = {0};
	t_cm_rb partial = {0};

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	sum = 0;
	assert(rb_nfold(&rb, 1, cb_merger, &sum) == &sum);
	assert(sum == 1);

	sum = 0;
	assert(rb_nfold(&rb, 3, cb_merger, &sum) == &sum);
	assert(sum == 6);

	sum = 0;
	assert(rb_nfold(&rb, 99, cb_merger, &sum) == &sum);
	assert(sum == 15);

	sum = 42;
	assert(rb_nfold(&rb, 0, cb_merger, &sum) == &sum);
	assert(sum == 42);

	sum = 42;
	assert(rb_nfold(&rb, (size_t)-1, cb_merger, &sum) == &sum);
	assert(sum == 57);

	assert(rb_nfold(NULL, 1, cb_merger, &sum) == NULL);
	assert(rb_nfold(&rb, 1, NULL, &sum) == NULL);
	assert(rb_nfold(&rb, 1, cb_merger, NULL) == NULL);
	assert(rb_nfold(&bad, 1, cb_merger, &sum) == NULL);

	partial.array  = &partial;
	partial.sz_e   = sizeof(int);
	partial.nb_max = 0;
	assert(rb_nfold(&partial, 1, cb_merger, &sum) == NULL);
	partial.nb_max = 1;
	partial.sz_e   = 0;
	assert(rb_nfold(&partial, 1, cb_merger, &sum) == NULL);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_reduce(void) {
	t_cm_rb rb     = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int    *res;
	t_cm_rb bad = {0};

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	alloc_set_call_limit(0);
	assert(rb_reduce(&rb, cb_merger) == NULL);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);

	res = rb_reduce(&rb, cb_merger);
	assert(res != NULL);
	assert(*res == 15);
	free(res);

	rb_clr(&rb);
	res = rb_reduce(&rb, cb_merger);
	assert(res != NULL);
	assert(*res == 0);
	free(res);

	assert(rb_reduce(NULL, cb_merger) == NULL);
	assert(rb_reduce(&rb, NULL) == NULL);
	assert(rb_reduce(&bad, cb_merger) == NULL);

	rb_destroy(&rb);
}

NO_COV void test_cm_rb_nreduce(void) {
	t_cm_rb rb     = {0};
	int     arr[5] = {1, 2, 3, 4, 5};
	int    *res;
	t_cm_rb partial = {0};

	rb_init(&rb, sizeof(int));
	rb_npush(&rb, arr, 5, NULL);

	res = rb_nreduce(&rb, 3, cb_merger);
	assert(res != NULL);
	assert(*res == 6);
	free(res);

	res = rb_nreduce(&rb, 0, cb_merger);
	assert(res != NULL);
	assert(*res == 0);
	free(res);

	res = rb_nreduce(&rb, 99, cb_merger);
	assert(res != NULL);
	assert(*res == 15);
	free(res);

	res = rb_nreduce(&rb, (size_t)-1, cb_merger);
	assert(res != NULL);
	assert(*res == 15);
	free(res);

	alloc_set_call_limit(0);
	assert(rb_nreduce(&rb, 3, cb_merger) == NULL);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);

	assert(rb_nreduce(NULL, 3, cb_merger) == NULL);
	assert(rb_nreduce(&rb, 3, NULL) == NULL);

	partial.array  = &partial;
	partial.sz_e   = sizeof(int);
	partial.nb_max = 0;
	assert(rb_nreduce(&partial, 3, cb_merger) == NULL);
	partial.nb_max = 1;
	partial.sz_e   = 0;
	assert(rb_nreduce(&partial, 3, cb_merger) == NULL);

	rb_destroy(&rb);
}

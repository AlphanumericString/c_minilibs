#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "rb_tests.h"

typedef struct s_rb_big_elem {
	unsigned char pad[80];
	int           value;
} t_rb_big_elem;

static void assert_seq(const t_cm_rb *rb, const int *expected, size_t n) {
	size_t i;

	assert(rb_size(*rb) == n);
	for (i = 0; i < n; i++) {
		assert(rb_at(*rb, i) != NULL);
		assert(*(const int *)rb_at(*rb, i) == expected[i]);
	}
}

static void build_wrapped_plain(t_cm_rb *rb) {
	int *heap;
	int  vals[] = {1, 2, 3, 4, 5, 6};
	int  more[] = {7, 8};

	heap = malloc(8 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(rb, heap, 8, sizeof(int)) != NULL);
	rb_npush(rb, vals, 6, NULL);
	rb_drop(rb, 2);
	rb_npush(rb, more, 2, NULL);
	assert(rb->o_pos == 2 && rb->i_pos == 0);
}

NO_COV void test_cm_rb_rotate(void) {
	t_cm_rb rb      = {0};
	t_cm_rb invalid = {0};
	t_cm_rb full    = {0};
	size_t  o;
	size_t  i;
	size_t  count;
	int     one    = 42;
	int     exp1[] = {5, 6, 7, 8, 3, 4};
	int     exp2[] = {7, 8, 3, 4, 5, 6};
	int     exp3[] = {4, 5, 6, 7, 8, 3};
	int     exp4[] = {3, 8, 7, 6, 5, 4};
	int     vals[] = {1, 2, 3, 4, 5};
	int     expf[] = {3, 4, 5, 1, 2};
	int    *heap;

	assert(rb_init(&rb, sizeof(int)) != NULL);
	assert(rb_rotate(&rb, 0) == true);
	assert(rb_rotate(&rb, 5) == true);
	assert(rb_size(rb) == 0);
	rb_push(&rb, &one, NULL);
	assert(rb_rotate(&rb, 7) == true);
	assert(*(int *)rb_at(rb, 0) == one);
	rb_destroy(&rb);

	build_wrapped_plain(&rb);
	o     = rb.o_pos;
	i     = rb.i_pos;
	count = rb_size(rb);
	assert(rb_rotate(&rb, 2) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb.o_pos == o && rb.i_pos == i && rb_size(rb) == count);
	assert(rb_is_valid(&rb) == true);

	assert(rb_rotate(&rb, 0) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb_rotate(&rb, 6) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb_rotate(&rb, 8) == true);
	assert_seq(&rb, exp2, 6);
	assert(rb_rotate(&rb, SIZE_MAX) == true);
	assert_seq(&rb, exp3, 6);

	// the free slots must not be touched by a logical rotation
	((int *)rb.array)[0] = 99;
	((int *)rb.array)[1] = 98;
	assert(rb_reverse(&rb) == true);
	assert_seq(&rb, exp4, 6);
	assert(((int *)rb.array)[0] == 99);
	assert(((int *)rb.array)[1] == 98);
	assert(rb_reverse(&rb) == true);
	assert_seq(&rb, exp3, 6);
	rb_destroy(&rb);

	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&full, heap, 5, sizeof(int)) != NULL);
	rb_npush(&full, vals, 5, NULL);
	assert(rb_full(full) == true);
	assert(full.o_pos == 0 && full.i_pos == 0);
	assert(rb_rotate(&full, 2) == true);
	assert_seq(&full, expf, 5);
	assert(full.o_pos == 0 && full.i_pos == 0 && rb_size(full) == 5);
	assert(rb_is_valid(&full) == true);
	rb_destroy(&full);

	assert(rb_rotate(NULL, 1) == false);
	assert(rb_rotate(&invalid, 1) == false);
}

NO_COV void test_cm_rb_rotate_right(void) {
	t_cm_rb rb      = {0};
	t_cm_rb invalid = {0};
	size_t  o;
	size_t  i;
	size_t  count;
	int     one    = 42;
	int     exp1[] = {7, 8, 3, 4, 5, 6};
	int     exp2[] = {5, 6, 7, 8, 3, 4};
	int     exp3[] = {8, 3, 4, 5, 6, 7};

	assert(rb_init(&rb, sizeof(int)) != NULL);
	assert(rb_rotate_right(&rb, 0) == true);
	assert(rb_rotate_right(&rb, 4) == true);
	assert(rb_size(rb) == 0);
	rb_push(&rb, &one, NULL);
	assert(rb_rotate_right(&rb, 3) == true);
	assert(*(int *)rb_at(rb, 0) == one);
	rb_destroy(&rb);

	build_wrapped_plain(&rb);
	o     = rb.o_pos;
	i     = rb.i_pos;
	count = rb_size(rb);
	assert(rb_rotate_right(&rb, 2) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb.o_pos == o && rb.i_pos == i && rb_size(rb) == count);
	assert(rb_is_valid(&rb) == true);

	assert(rb_rotate_right(&rb, 0) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb_rotate_right(&rb, 6) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb_rotate_right(&rb, 8) == true);
	assert_seq(&rb, exp2, 6);
	assert(rb_rotate_right(&rb, SIZE_MAX) == true);
	assert_seq(&rb, exp3, 6);
	rb_destroy(&rb);

	assert(rb_rotate_right(NULL, 1) == false);
	assert(rb_rotate_right(&invalid, 1) == false);
}

NO_COV void test_cm_rb_reverse(void) {
	t_cm_rb        rb      = {0};
	t_cm_rb        invalid = {0};
	t_cm_rb        magic   = {0};
	t_cm_rb        big     = {0};
	size_t         cap;
	size_t         o;
	size_t         i;
	size_t         count;
	int            one    = 42;
	int            exp0[] = {3, 4, 5, 6, 7, 8};
	int            exp1[] = {8, 7, 6, 5, 4, 3};
	int            expf[] = {5, 4, 3, 2, 1};
	int            vals[] = {1, 2, 3, 4, 5};
	int            more[] = {1025, 1026, 1027, 1028, 1029, 1030};
	int           *heap;
	t_rb_big_elem *big_heap;
	t_rb_big_elem  big_vals[4];
	size_t         k;

	assert(rb_init(&rb, sizeof(int)) != NULL);
	assert(rb_reverse(&rb) == true);
	assert(rb_size(rb) == 0);
	rb_push(&rb, &one, NULL);
	assert(rb_reverse(&rb) == true);
	assert(*(int *)rb_at(rb, 0) == one);
	rb_destroy(&rb);

	build_wrapped_plain(&rb);
	o                    = rb.o_pos;
	i                    = rb.i_pos;
	count                = rb_size(rb);
	((int *)rb.array)[0] = 99;
	((int *)rb.array)[1] = 98;
	assert(rb_reverse(&rb) == true);
	assert_seq(&rb, exp1, 6);
	assert(rb.o_pos == o && rb.i_pos == i && rb_size(rb) == count);
	assert(((int *)rb.array)[0] == 99);
	assert(((int *)rb.array)[1] == 98);
	assert(rb_reverse(&rb) == true);
	assert_seq(&rb, exp0, 6);
	rb_destroy(&rb);

	heap = malloc(5 * sizeof(int));
	assert(heap != NULL);
	assert(rb_from_array(&rb, heap, 5, sizeof(int)) != NULL);
	rb_npush(&rb, vals, 5, NULL);
	assert(rb_reverse(&rb) == true);
	assert_seq(&rb, expf, 5);
	assert(rb_is_valid(&rb) == true);
	rb_destroy(&rb);

	// a wrapped magic buffer exercises swaps across the two mapped windows
	assert(rb_create_magic(&magic, sizeof(int), 8) != NULL);
	cap = rb_capacity(magic);
	for (k = 0; k < cap; k++) {
		int v = (int)k + 1;
		rb_push(&magic, &v, NULL);
	}
	rb_drop(&magic, 6);
	rb_npush(&magic, more, 6, NULL);
	assert(magic.o_pos == 6 && magic.i_pos == 6);
	assert(rb_rotate(&magic, 2) == true);
	assert(*(int *)rb_at(magic, 0) == 9);
	assert(*(int *)rb_at(magic, 1) == 10);
	assert(*(int *)rb_at(magic, cap - 2) == 7);
	assert(*(int *)rb_at(magic, cap - 1) == 8);
	assert(magic.o_pos == 6 && magic.i_pos == 6);
	assert(rb_reverse(&magic) == true);
	assert(*(int *)rb_at(magic, 0) == 8);
	assert(*(int *)rb_at(magic, 1) == 7);
	assert(*(int *)rb_at(magic, cap - 1) == 9);
	for (k = 0; k < magic.nb_max; k++)
		assert(((int *)magic.array)[magic.nb_max + k] ==
		       ((int *)magic.array)[k]);
	assert(rb_is_valid(&magic) == true);
	rb_destroy(&magic);

	// an element larger than the internal swap scratch covers chunked swaps
	big_heap = malloc(4 * sizeof(t_rb_big_elem));
	assert(big_heap != NULL);
	assert(rb_from_array(&big, big_heap, 4, sizeof(t_rb_big_elem)) != NULL);
	memset(big_vals, 0, sizeof(big_vals));
	for (k = 0; k < 4; k++)
		big_vals[k].value = (int)k + 1;
	rb_npush(&big, big_vals, 4, NULL);
	assert(rb_reverse(&big) == true);
	assert(((t_rb_big_elem *)rb_at(big, 0))->value == 4);
	assert(((t_rb_big_elem *)rb_at(big, 3))->value == 1);
	assert(rb_rotate(&big, 1) == true);
	assert(((t_rb_big_elem *)rb_at(big, 0))->value == 3);
	assert(((t_rb_big_elem *)rb_at(big, 3))->value == 4);
	assert(rb_is_valid(&big) == true);
	rb_destroy(&big);

	assert(rb_reverse(NULL) == false);
	assert(rb_reverse(&invalid) == false);
}

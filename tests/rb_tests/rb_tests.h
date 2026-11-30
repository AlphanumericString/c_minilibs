#pragma once

#include <sys/mman.h>
#include <unistd.h>

#ifndef C_MINI__TESTS
#	define C_MINI__TESTS
#endif
#include "common_base/tests.h"
#include "rb/round_buffer.h"

/* magic buffers round their byte capacity up to a whole page */
#define RB_TEST_PAGE_SIZE ((size_t)sysconf(_SC_PAGESIZE))
#define RB_TEST_ROUND_BYTES(nb_bytes)                                          \
	((((nb_bytes) + RB_TEST_PAGE_SIZE - 1) / RB_TEST_PAGE_SIZE) *              \
	 RB_TEST_PAGE_SIZE)
#define RB_TEST_PAGE_CAP(sz, n) (RB_TEST_ROUND_BYTES((sz) * (n)) / (sz))

#define ASSERT_RB_STATE(rb, sz, max, i, o)                                     \
	do {                                                                       \
		assert((rb).sz_e == (sz));                                             \
		assert((rb).nb_max == (max));                                          \
		assert((rb).i_pos == (i));                                             \
		assert((rb).o_pos == (o));                                             \
		assert((rb).array != NULL);                                            \
	} while (0);

typedef struct s_rb_it_ctx {
	int    sum;
	size_t count;
	size_t first_pos;
	size_t last_pos;
	size_t stop_at;
	bool   saw_last;
} t_rb_it_ctx;

bool  cb_true(void *elem, void *arg);
bool  cb_false(void *elem, void *arg);
bool  cb_add_one(void *elem, void *arg);
bool  cb_gt(void *elem, void *arg);
bool  cb_dump_int(void *elem, void *arg);
bool  cb_it_collect(void *elem, void *arg, size_t pos, bool last);
bool  cb_it_stop(void *elem, void *arg, size_t pos, bool last);
void *cb_merger(void *elem, void *arg);
int   cb_cmp(const void *a, const void *b);
void *cb_dup(const void *elem);
void *cb_dup_fail3(const void *elem);
void  cb_destroy(void *elem);

void test_cm_rb_create(void);
void test_cm_rb_create_magic(void);
void test_cm_rb_init(void);
void test_cm_rb_from_array(void);
void test_cm_rb_from_array_owned(void);
void test_cm_rb_new(void);

void test_cm_rb_free(void);
void test_cm_rb_destroy(void);
void test_cm_rb_clr(void);

void test_cm_rb_is_valid(void);
void test_cm_rb_full(void);
void test_cm_rb_empty(void);
void test_cm_rb_size(void);
void test_cm_rb_capacity(void);
void test_cm_rb_remaining_space(void);

void test_cm_rb_drop(void);
void test_cm_rb_pop(void);
void test_cm_rb_npop(void);
void test_cm_rb_peek(void);
void test_cm_rb_npeek(void);

void test_cm_rb_push(void);
void test_cm_rb_npush(void);
void test_cm_rb_push_evict(void);
void test_cm_rb_npush_evict(void);
void test_cm_rb_push_safe(void);
void test_cm_rb_npush_safe(void);
void test_cm_rb_lock_noop(void);

void test_cm_rb_apply(void);
void test_cm_rb_naplly(void);
void test_cm_rb_apply_it(void);
void test_cm_rb_napply_it(void);

void test_cm_rb_fold(void);
void test_cm_rb_fold_mutation(void);
void test_cm_rb_nfold(void);
void test_cm_rb_reduce(void);
void test_cm_rb_nreduce(void);

void test_cm_rb_iter(void);
void test_cm_rb_iter_rev(void);
void test_cm_rb_iter_range(void);
void test_cm_rb_advance_it(void);
void test_cm_rb_recede_it(void);
void test_cm_rb_iter_wrap(void);
void test_cm_rb_iter_shift(void);

void test_cm_rb_filter(void);

void test_cm_rb_rotate(void);
void test_cm_rb_rotate_right(void);
void test_cm_rb_reverse(void);

void test_cm_rb_at(void);
void test_cm_rb_nat(void);
void test_cm_rb_front(void);
void test_cm_rb_back(void);
void test_cm_rb_peek_back(void);

void test_cm_rb_get(void);
void test_cm_rb_nget(void);
void test_cm_rb_getn(void);

void test_cm_rb_find(void);
void test_cm_rb_find_rev(void);
void test_cm_rb_count_if(void);
void test_cm_rb_any(void);
void test_cm_rb_all(void);
void test_cm_rb_none(void);
void test_cm_rb_predicates_mutation(void);

void test_cm_rb_to_array(void);
void test_cm_rb_to_loc_array(void);
void test_cm_rb_dup(void);

void test_cm_rb_map(void);
void test_cm_rb_nmap(void);

void test_cm_rb_grow(void);
void test_cm_rb_grow_in_place(void);
void test_cm_rb_resize(void);
void test_cm_rb_shrink(void);
void test_cm_rb_shrink_magic(void);

void test_cm_rb_is_magic(void);
void test_cm_rb_magic_alias(void);
void test_cm_rb_magic_copy(void);
void test_cm_rb_magic_bulk(void);
void test_cm_rb_from_array_paths(void);
void test_cm_rb_mirror_helpers(void);

#ifdef C_MINI__RB_THREADED
void test_cm_rb_block(void);
void test_cm_rb_block_timed(void);
void test_cm_rb_block_mpmc(void);
void test_cm_rb_lock_helpers(void);
void test_cm_rb_block_init_fail(void);
void test_cm_rb_sync_edges(void);
void test_cm_rb_block_args(void);
void test_cm_rb_block_untimed(void);
void test_cm_rb_block_null_timeout(void);
void test_cm_rb_wait_fail(void);
void test_cm_rb_threaded_alloc_fail(void);
void test_cm_rb_no_sync(void);
#endif

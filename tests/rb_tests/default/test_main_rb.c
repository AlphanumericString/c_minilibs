#include <stdlib.h>

#define C_MINI__TWRAP_IMPL
#include "rb_tests.h"

NO_COV int main(void) {
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Create", )
	test_cm_rb_create();
	test_cm_rb_create_magic();
	test_cm_rb_init();
	test_cm_rb_from_array();
	test_cm_rb_from_array_owned();
	test_cm_rb_new();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Delete", )
	test_cm_rb_destroy();
	test_cm_rb_free();
	test_cm_rb_clr();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Querry", )
	test_cm_rb_is_valid();
	test_cm_rb_full();
	test_cm_rb_empty();
	test_cm_rb_size();
	test_cm_rb_capacity();
	test_cm_rb_remaining_space();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Rm", )
	test_cm_rb_drop();
	test_cm_rb_pop();
	test_cm_rb_npop();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Peek", )
	test_cm_rb_peek();
	test_cm_rb_npeek();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Push", )
	test_cm_rb_push();
	test_cm_rb_npush();
	test_cm_rb_push_evict();
	test_cm_rb_npush_evict();
	test_cm_rb_push_safe();
	test_cm_rb_npush_safe();
	test_cm_rb_lock_noop();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Foreach", )
	test_cm_rb_apply();
	test_cm_rb_naplly();
	test_cm_rb_apply_it();
	test_cm_rb_napply_it();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Fold", )
	test_cm_rb_fold();
	test_cm_rb_fold_mutation();
	test_cm_rb_nfold();
	test_cm_rb_reduce();
	test_cm_rb_nreduce();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Iter", )
	test_cm_rb_iter();
	test_cm_rb_iter_rev();
	test_cm_rb_iter_range();
	test_cm_rb_advance_it();
	test_cm_rb_recede_it();
	test_cm_rb_iter_wrap();
	test_cm_rb_iter_shift();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Filter", )
	test_cm_rb_filter();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Reorder", )
	test_cm_rb_rotate();
	test_cm_rb_rotate_right();
	test_cm_rb_reverse();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Access", )
	test_cm_rb_at();
	test_cm_rb_nat();
	test_cm_rb_front();
	test_cm_rb_back();
	test_cm_rb_peek_back();
	test_cm_rb_get();
	test_cm_rb_nget();
	test_cm_rb_getn();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Find", )
	test_cm_rb_find();
	test_cm_rb_find_rev();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Predicates", )
	test_cm_rb_count_if();
	test_cm_rb_any();
	test_cm_rb_all();
	test_cm_rb_none();
	test_cm_rb_predicates_mutation();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Map", )
	test_cm_rb_map();
	test_cm_rb_nmap();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Copy", )
	test_cm_rb_to_array();
	test_cm_rb_to_loc_array();
	test_cm_rb_dup();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Grow", )
	test_cm_rb_grow();
	test_cm_rb_grow_in_place();
	test_cm_rb_resize();
	test_cm_rb_shrink();
	test_cm_rb_shrink_magic();
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Magic", )
	test_cm_rb_is_magic();
	test_cm_rb_magic_alias();
	test_cm_rb_magic_copy();
	test_cm_rb_magic_bulk();
	test_cm_rb_from_array_paths();
	test_cm_rb_mirror_helpers();
#ifdef C_MINI__RB_THREADED
	CM_LOG(C_MINI__LEVEL_ALWAYS, "", )
	CM_LOG(C_MINI__LEVEL_ALWAYS, "Blocking", )
	test_cm_rb_block();
	test_cm_rb_block_timed();
	test_cm_rb_block_mpmc();
	test_cm_rb_lock_helpers();
	test_cm_rb_block_init_fail();
	test_cm_rb_sync_edges();
	test_cm_rb_block_args();
	test_cm_rb_block_untimed();
	test_cm_rb_block_null_timeout();
	test_cm_rb_wait_fail();
	test_cm_rb_threaded_alloc_fail();
	test_cm_rb_no_sync();
#endif

	CM_LOG(C_MINI__LEVEL_ALWAYS, "All RB tests completed successfully.", )
	return (EXIT_SUCCESS);
}

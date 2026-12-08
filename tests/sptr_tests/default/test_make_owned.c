#include <assert.h>
#include <stdlib.h>

#include "sptr_tests.h"

static void local_dtor(void *_) {
	return;
}
static void other_dtor(void *_) {
	return;
}

// make_owned_from_raw
static void test_sptr_make_owned_from_raw_errors(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_raw(NULL, NULL),
	    sptr_make_owned_from_raw(NULL, dtor),
	    (t_cm_owned_ptr){0},
	};

	assert(!res[0].data && !res[0].meta && !res[0].owner);
	assert(!res[1].data && !res[1].meta && !res[1].owner);
	alloc_set_call_limit(0);
	res[2] = sptr_make_owned_from_raw(data, dtor);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	assert(!res[2].data && !res[2].meta && !res[2].owner);
}

static void test_sptr_make_owned_from_raw_ok(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_raw(data, NULL),
	    sptr_make_owned_from_raw(data, dtor),
	};

	assert(res[0].data == data && res[0].meta != NULL && res[0].owner == true);
	assert(res[0].data == res[0].meta->data);
	assert(sptr_get_rc(&res[0]) == 1 && sptr_get_wc(&res[0]) == 0);
	assert(sptr_get_dtor(&res[0]) == NULL);
	free(res[0].meta);

	assert(res[1].data == data && res[1].meta != NULL && res[1].owner == true);
	assert(res[1].data == res[1].meta->data);
	assert(sptr_get_rc(&res[1]) == 1 && sptr_get_wc(&res[1]) == 0);
	assert(sptr_get_dtor(&res[1]) == dtor);
	free(res[1].meta);
}

NO_COV void test_sptr_make_owned_from_raw(void) {
	test_sptr_make_owned_from_raw_errors();
	test_sptr_make_owned_from_raw_ok();
}

// make_owned_from_weak (always illegal)
NO_COV void test_sptr_make_owned_from_weak(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	t_cm_fbox b0 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 1};
	t_cm_fbox b1 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 0, .wc = 1};

	t_cm_weak_ptr w0 = (t_cm_weak_ptr){&b0};
	t_cm_weak_ptr w1 = (t_cm_weak_ptr){&b1};
	t_cm_weak_ptr w2 = (t_cm_weak_ptr){NULL};

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_weak(&w0, NULL),
	    sptr_make_owned_from_weak(&w0, dtor),
	    sptr_make_owned_from_weak(&w1, NULL),
	    sptr_make_owned_from_weak(&w2, NULL),
	    sptr_make_owned_from_weak(NULL, NULL),
	    sptr_make_owned(&w0, dtor),
	};

	assert(!res[0].data && !res[0].meta && !res[0].owner);
	assert(!res[1].data && !res[1].meta && !res[1].owner);
	assert(!res[2].data && !res[2].meta && !res[2].owner);
	assert(!res[3].data && !res[3].meta && !res[3].owner);
	assert(!res[4].data && !res[4].meta && !res[4].owner);
	assert(!res[5].data && !res[5].meta && !res[5].owner);

	// the rejected conversion must not touch the source box
	assert(sptr_fb_get_count(&b0) == 1 && sptri_wc_get(&b0) == 1);
}

// make_owned_from_strong
static void test_sptr_make_owned_from_strong_errors(void) {
	void     *data     = (void *)0xDEAD;
	t_cm_dtor dtor     = local_dtor;
	t_cm_dtor not_dtor = other_dtor;

	t_cm_fbox b0_no_rc =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 0, .wc = 1};
	t_cm_fbox b1_rc_many =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 2, .wc = 1};
	t_cm_fbox b2_dt_mismatch =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 1};
	t_cm_fbox b3_meta_null =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 1};
	t_cm_fbox b4_data_null =
	    (t_cm_fbox){.data = NULL, .dtor = dtor, .rc = 1, .wc = 1};
	t_cm_fbox b5_data_mismatch =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 1};

	t_cm_strong_ptr s0_no_rc = (t_cm_strong_ptr){b0_no_rc.data, &b0_no_rc};
	t_cm_strong_ptr s1_rc_many =
	    (t_cm_strong_ptr){b1_rc_many.data, &b1_rc_many};
	t_cm_strong_ptr s2_dt_mismatch =
	    (t_cm_strong_ptr){b2_dt_mismatch.data, &b2_dt_mismatch};
	t_cm_strong_ptr s3_meta_null = (t_cm_strong_ptr){b3_meta_null.data, NULL};
	t_cm_strong_ptr s4_data_null = (t_cm_strong_ptr){NULL, &b4_data_null};
	t_cm_strong_ptr s5_data_mismatch =
	    (t_cm_strong_ptr){(void *)(data + 12), &b5_data_mismatch};

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_strong(NULL, NULL),
	    sptr_make_owned_from_strong(NULL, dtor),
	    sptr_make_owned_from_strong(&s0_no_rc, NULL),
	    sptr_make_owned_from_strong(&s1_rc_many, NULL),
	    sptr_make_owned_from_strong(&s2_dt_mismatch, not_dtor),
	    sptr_make_owned_from_strong(&s3_meta_null, NULL),
	    sptr_make_owned_from_strong(&s4_data_null, NULL),
	    sptr_make_owned_from_strong(&s5_data_mismatch, NULL),
	};

	assert(!res[0].data && !res[0].meta && !res[0].owner);
	assert(!res[1].data && !res[1].meta && !res[1].owner);
	assert(!res[2].data && !res[2].meta && !res[2].owner);
	assert(!res[3].data && !res[3].meta && !res[3].owner);
	assert(!res[4].data && !res[4].meta && !res[4].owner);
	assert(!res[5].data && !res[5].meta && !res[5].owner);
	assert(!res[6].data && !res[6].meta && !res[6].owner);
	assert(!res[7].data && !res[7].meta && !res[7].owner);
}

static void test_sptr_make_owned_from_strong_ok(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	t_cm_fbox b0 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 1};
	t_cm_fbox b1 = (t_cm_fbox){.data = data, .dtor = NULL, .rc = 1, .wc = 1};
	t_cm_fbox b2 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 2};
	t_cm_fbox b3 = (t_cm_fbox){.data = data, .dtor = NULL, .rc = 1, .wc = 10};

	t_cm_strong_ptr s0_dt_match      = (t_cm_strong_ptr){b0.data, &b0};
	t_cm_strong_ptr s1_dt_override   = (t_cm_strong_ptr){b1.data, &b1};
	t_cm_strong_ptr s2_dt_left_as_is = (t_cm_strong_ptr){b2.data, &b2};
	t_cm_strong_ptr s3_dt_left_null  = (t_cm_strong_ptr){b3.data, &b3};

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_strong(&s0_dt_match, dtor),
	    sptr_make_owned_from_strong(&s1_dt_override, dtor),
	    sptr_make_owned_from_strong(&s2_dt_left_as_is, NULL),
	    sptr_make_owned_from_strong(&s3_dt_left_null, NULL),
	};

	assert(res[0].data == data && res[0].meta == &b0 && res[0].owner == true);
	assert(res[1].data == data && res[1].meta == &b1 && res[1].owner == true);
	assert(res[2].data == data && res[2].meta == &b2 && res[2].owner == true);
	assert(res[3].data == data && res[3].meta == &b3 && res[3].owner == true);

	assert(!s0_dt_match.data && !s0_dt_match.meta);
	assert(!s1_dt_override.data && !s1_dt_override.meta);
	assert(!s2_dt_left_as_is.data && !s2_dt_left_as_is.meta);
	assert(!s3_dt_left_null.data && !s3_dt_left_null.meta);

	assert(sptr_get_rc(&res[0]) == 1 && sptr_get_wc(&res[0]) == 1);
	assert(sptr_get_rc(&res[1]) == 1 && sptr_get_wc(&res[1]) == 1);
	assert(sptr_get_rc(&res[2]) == 1 && sptr_get_wc(&res[2]) == 2);
	assert(sptr_get_rc(&res[3]) == 1 && sptr_get_wc(&res[3]) == 10);

	assert(sptr_get_dtor(&res[0]) == dtor);
	assert(sptr_get_dtor(&res[1]) == dtor);
	assert(sptr_get_dtor(&res[2]) == dtor);
	assert(sptr_get_dtor(&res[3]) == NULL);
}

NO_COV void test_sptr_make_owned_from_strong(void) {
	test_sptr_make_owned_from_strong_errors();
	test_sptr_make_owned_from_strong_ok();
}

// make_owned_from_owned
static void test_sptr_make_owned_from_owned_errors(void) {
	void     *data     = (void *)0xDEAD;
	t_cm_dtor dtor     = local_dtor;
	t_cm_dtor not_dtor = other_dtor;

	t_cm_fbox b0_ok = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_fbox b1_data_null =
	    (t_cm_fbox){.data = NULL, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_fbox b2_borrow =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 1};
	t_cm_fbox b3_rc_many =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 2, .wc = 1};
	t_cm_fbox b4_rc0 =
	    (t_cm_fbox){.data = data, .dtor = dtor, .rc = 0, .wc = 1};

	t_cm_owned_ptr o0_meta_null =
	    (t_cm_owned_ptr){.data = data, .meta = NULL, .owner = true};
	t_cm_owned_ptr o1_dt_mismatch =
	    (t_cm_owned_ptr){.data = data, .meta = &b0_ok, .owner = true};
	t_cm_owned_ptr o2_data_null =
	    (t_cm_owned_ptr){.data = NULL, .meta = &b1_data_null, .owner = true};
	t_cm_owned_ptr o3_borrow_dt =
	    (t_cm_owned_ptr){.data = data, .meta = &b2_borrow, .owner = false};
	t_cm_owned_ptr o4_rc_many_dt =
	    (t_cm_owned_ptr){.data = data, .meta = &b3_rc_many, .owner = true};
	t_cm_owned_ptr o5_rc0 =
	    (t_cm_owned_ptr){.data = data, .meta = &b4_rc0, .owner = true};

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_owned(NULL, NULL),
	    sptr_make_owned_from_owned(NULL, dtor),
	    sptr_make_owned_from_owned(&o0_meta_null, NULL),
	    sptr_make_owned_from_owned(&o1_dt_mismatch, not_dtor),
	    sptr_make_owned_from_owned(&o2_data_null, NULL),
	    sptr_make_owned_from_owned(&o3_borrow_dt, dtor),
	    sptr_make_owned_from_owned(&o4_rc_many_dt, dtor),
	    sptr_make_owned_from_owned(&o5_rc0, NULL),
	};

	assert(!res[0].data && !res[0].meta && !res[0].owner);
	assert(!res[1].data && !res[1].meta && !res[1].owner);
	assert(!res[2].data && !res[2].meta && !res[2].owner);
	assert(!res[3].data && !res[3].meta && !res[3].owner);
	assert(!res[4].data && !res[4].meta && !res[4].owner);
	assert(!res[5].data && !res[5].meta && !res[5].owner);
	assert(!res[6].data && !res[6].meta && !res[6].owner);
	assert(!res[7].data && !res[7].meta && !res[7].owner);
	// gated dtor mutations leave the boxes untouched
	assert(b2_borrow.dtor == dtor && b2_borrow.wc == 1);
	assert(b3_rc_many.dtor == dtor && b3_rc_many.rc == 2);
}

static void test_sptr_make_owned_from_owned_ok(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	t_cm_fbox b0 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_fbox b1 = (t_cm_fbox){.data = data, .dtor = NULL, .rc = 1, .wc = 1};
	t_cm_fbox b2 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 5};
	t_cm_fbox b3 = (t_cm_fbox){.data = data, .dtor = NULL, .rc = 1, .wc = 0};

	t_cm_owned_ptr o0_dt_match =
	    (t_cm_owned_ptr){.data = b0.data, .meta = &b0, .owner = true};
	t_cm_owned_ptr o1_dt_override =
	    (t_cm_owned_ptr){.data = b1.data, .meta = &b1, .owner = true};
	t_cm_owned_ptr o2_dt_left_as_is =
	    (t_cm_owned_ptr){.data = b2.data, .meta = &b2, .owner = false};
	t_cm_owned_ptr o3_dt_left_null =
	    (t_cm_owned_ptr){.data = b3.data, .meta = &b3, .owner = false};

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_owned(&o0_dt_match, dtor),
	    sptr_make_owned_from_owned(&o1_dt_override, dtor),
	    sptr_make_owned_from_owned(&o2_dt_left_as_is, NULL),
	    sptr_make_owned_from_owned(&o3_dt_left_null, NULL),
	};

	// Borrowed copy: owner is false
	assert(res[0].data == data && res[0].meta == &b0 && !res[0].owner);
	assert(res[1].data == data && res[1].meta == &b1 && !res[1].owner);
	assert(res[2].data == data && res[2].meta == &b2 && !res[2].owner);
	assert(res[3].data == data && res[3].meta == &b3 && !res[3].owner);

	// Original owned unchanged in ownership flag
	assert(o0_dt_match.owner == true);
	assert(o1_dt_override.owner == true);
	assert(!o2_dt_left_as_is.owner);
	assert(!o3_dt_left_null.owner);

	// wc incremented by 1
	assert(sptr_get_wc(&res[0]) == 1);
	assert(sptr_get_wc(&res[1]) == 2);
	assert(sptr_get_wc(&res[2]) == 6);
	assert(sptr_get_wc(&res[3]) == 1);

	// dtor management
	assert(sptr_get_dtor(&res[0]) == dtor);
	assert(sptr_get_dtor(&res[1]) == dtor);
	assert(sptr_get_dtor(&res[2]) == dtor);
	assert(sptr_get_dtor(&res[3]) == NULL);
}

NO_COV void test_sptr_make_owned_from_owned(void) {
	test_sptr_make_owned_from_owned_errors();
	test_sptr_make_owned_from_owned_ok();
}

// make_owned_from_uniq
static void test_sptr_make_owned_from_uniq_errors(void) {
	void     *data     = (void *)0xDEAD;
	t_cm_dtor dtor     = local_dtor;
	t_cm_dtor not_dtor = other_dtor;

	t_cm_uniq_ptr u0    = (t_cm_uniq_ptr){.data = data, .dtor = dtor};
	t_cm_uniq_ptr u1    = (t_cm_uniq_ptr){.data = NULL, .dtor = dtor};
	t_cm_uniq_ptr u_emp = (t_cm_uniq_ptr)C_MINI__SPTR_DEFAULT_VAL;

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_uniq(NULL, NULL),
	    sptr_make_owned_from_uniq(NULL, dtor),
	    sptr_make_owned_from_uniq(&u0, not_dtor),
	    sptr_make_owned_from_uniq(&u1, NULL),
	    sptr_make_owned_from_uniq(&u_emp, NULL),
	    (t_cm_owned_ptr){0},
	};

	assert(!res[0].data && !res[0].meta && !res[0].owner);
	assert(!res[1].data && !res[1].meta && !res[1].owner);
	assert(!res[2].data && !res[2].meta && !res[2].owner);
	assert(!res[3].data && !res[3].meta && !res[3].owner);
	assert(!res[4].data && !res[4].meta && !res[4].owner);
	// an empty source stays empty
	assert(!u_emp.data && !u_emp.dtor);
	alloc_set_call_limit(0);
	res[5] = sptr_make_owned_from_uniq(&u0, dtor);
	alloc_set_call_limit(ALLOC_DFT_LIMIT);
	assert(!res[5].data && !res[5].meta && !res[5].owner);
}

static void test_sptr_make_owned_from_uniq_ok(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	t_cm_uniq_ptr u0 = (t_cm_uniq_ptr){.data = data, .dtor = dtor};
	t_cm_uniq_ptr u1 = (t_cm_uniq_ptr){.data = data, .dtor = dtor};
	t_cm_uniq_ptr u2 = (t_cm_uniq_ptr){.data = data, .dtor = NULL};
	t_cm_uniq_ptr u3 = (t_cm_uniq_ptr){.data = data, .dtor = NULL};

	t_cm_owned_ptr res[] = {
	    sptr_make_owned_from_uniq(&u0, NULL),
	    sptr_make_owned_from_uniq(&u1, dtor),
	    sptr_make_owned_from_uniq(&u2, dtor),
	    sptr_make_owned_from_uniq(&u3, NULL),
	};

	assert(res[0].data == data && res[0].meta != NULL && res[0].owner == true);
	assert(res[1].data == data && res[1].meta != NULL && res[1].owner == true);
	assert(res[2].data == data && res[2].meta != NULL && res[2].owner == true);
	assert(res[3].data == data && res[3].meta != NULL && res[3].owner == true);

	// uptr was nulled out
	assert(!u0.data && !u0.dtor);
	assert(!u1.data && !u1.dtor);
	assert(!u2.data && !u2.dtor);
	assert(!u3.data && !u3.dtor);

	assert(sptr_get_rc(&res[0]) == 1 && sptr_get_wc(&res[0]) == 0);
	assert(sptr_get_rc(&res[1]) == 1 && sptr_get_wc(&res[1]) == 0);
	assert(sptr_get_rc(&res[2]) == 1 && sptr_get_wc(&res[2]) == 0);
	assert(sptr_get_rc(&res[3]) == 1 && sptr_get_wc(&res[3]) == 0);

	assert(sptr_get_dtor(&res[0]) == dtor);
	assert(sptr_get_dtor(&res[1]) == dtor);
	assert(sptr_get_dtor(&res[2]) == dtor);
	assert(sptr_get_dtor(&res[3]) == NULL);

	free(res[0].meta);
	free(res[1].meta);
	free(res[2].meta);
	free(res[3].meta);
}

NO_COV void test_sptr_make_owned_from_uniq(void) {
	test_sptr_make_owned_from_uniq_errors();
	test_sptr_make_owned_from_uniq_ok();
}

#include <assert.h>
#include <stdlib.h>

#include "sptr_tests.h"

static int  g_auto_dtor_calls = 0;
static void auto_dtor(void *p) {
	g_auto_dtor_calls++;
	free(p);
}
static void local_dtor(void *_) {
	return;
}

static void auto_strong_scope(t_cm_strong_ptr *origin) {
	auto_strong copy = C_MINI__SPTR_DEFAULT_VAL;

	copy = sptr_make_shared_from_strong(origin, NULL);
	assert(copy.meta == origin->meta);
	assert(sptr_get_rc(origin) == 2);
}

static void auto_weak_scope(t_cm_strong_ptr *origin) {
	auto_weak w = C_MINI__SPTR_DEFAULT_VAL;

	w = sptr_make_weak_from_strong(origin);
	assert(w.meta != NULL);
	assert(sptr_get_wc(origin) == 1);
}

static void auto_owned_scope(t_cm_owned_ptr *origin) {
	auto_owned borrowed = C_MINI__SPTR_DEFAULT_VAL;

	borrowed = sptr_make_owned_from_owned(origin, NULL);
	assert(borrowed.owner == false);
	assert(sptr_get_wc(origin) == 1);
}

static void auto_uniq_scope(void) {
	int *data = malloc(sizeof(*data));
	assert(data != NULL);
	*data = 42;

	auto_uniq u = C_MINI__SPTR_DEFAULT_VAL;

	u = sptr_make_uniq_from_raw(data, auto_dtor);
	assert(u.data == data);
}

static void auto_empty_scope(void) {
	auto_strong s = C_MINI__SPTR_DEFAULT_VAL;
	auto_weak   w = C_MINI__SPTR_DEFAULT_VAL;
	auto_owned  o = C_MINI__SPTR_DEFAULT_VAL;
	auto_uniq   u = C_MINI__SPTR_DEFAULT_VAL;

	(void)s;
	(void)w;
	(void)o;
	(void)u;
}

static void auto_into_scope(t_cm_strong_ptr *origin) {
	auto_weak w = C_MINI__SPTR_DEFAULT_VAL;

	w             = sptr_make_weak_from_strong(origin);
	auto_strong s = C_MINI__SPTR_DEFAULT_VAL;
	s             = sptr_into_strong(&w);

	assert(!w.meta);
	assert(s.meta == origin->meta);
}

static void auto_into_weak_scope(t_cm_strong_ptr *origin) {
	auto_strong s = C_MINI__SPTR_DEFAULT_VAL;

	s           = sptr_make_shared_from_strong(origin, NULL);
	auto_weak w = C_MINI__SPTR_DEFAULT_VAL;
	w           = sptr_into_weak(&s);

	assert(!s.data && !s.meta);
	assert(w.meta == origin->meta);
}

NO_COV void test_sptr_auto_cleanup(void) {
	void     *data = (void *)0xDEAD;
	t_cm_dtor dtor = local_dtor;

	// strong copy is released on scope exit
	t_cm_fbox b0 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_strong_ptr s0 = (t_cm_strong_ptr){data, &b0};

	auto_strong_scope(&s0);
	assert(b0.rc == 1 && b0.wc == 0);

	// weak copy is released on scope exit
	t_cm_fbox b1 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_strong_ptr s1 = (t_cm_strong_ptr){data, &b1};

	auto_weak_scope(&s1);
	assert(b1.rc == 1 && b1.wc == 0);

	// borrowed owned copy is released on scope exit
	t_cm_fbox b2 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_owned_ptr o2 = (t_cm_owned_ptr){data, &b2, true};

	auto_owned_scope(&o2);
	assert(b2.rc == 1 && b2.wc == 0);

	// uniq cleanup runs the dtor
	g_auto_dtor_calls = 0;
	auto_uniq_scope();
	assert(g_auto_dtor_calls == 1);

	// empty handles are harmless
	auto_empty_scope();

	// into_* consumes a source that also has auto cleanup attached
	t_cm_fbox b3 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_strong_ptr s3 = (t_cm_strong_ptr){data, &b3};

	auto_into_scope(&s3);
	assert(b3.rc == 1 && b3.wc == 0);

	t_cm_fbox b4 = (t_cm_fbox){.data = data, .dtor = dtor, .rc = 1, .wc = 0};
	t_cm_strong_ptr s4 = (t_cm_strong_ptr){data, &b4};

	auto_into_weak_scope(&s4);
	assert(b4.rc == 1 && b4.wc == 0);
}

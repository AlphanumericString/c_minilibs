#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

#ifdef C_MINI__SPTR_THREADED
void sptri_rc_inc(t_cm_fbox *b) {
	atomic_fetch_add_explicit(&b->rc, 1, memory_order_acq_rel);
}
bool sptri_rc_try_inc(t_cm_fbox *b) {
	size_t cur;

	cur = atomic_load_explicit(&b->rc, memory_order_relaxed);
	while (cur != 0) {
		if (atomic_compare_exchange_weak_explicit(&b->rc, &cur, cur + 1,
		                                          memory_order_acq_rel,
		                                          memory_order_relaxed))
			return (true);
	}
	return (false);
}
bool sptri_rc_dec(t_cm_fbox *b) {
	size_t old;

	old = atomic_fetch_sub_explicit(&b->rc, 1, memory_order_acq_rel);
	if (old == 1) {
		atomic_thread_fence(memory_order_acquire);
		return (true);
	}
	return (false);
}

void sptri_wc_inc(t_cm_fbox *b) {
	atomic_fetch_add_explicit(&b->wc, 1, memory_order_acq_rel);
}
bool sptri_wc_dec(t_cm_fbox *b) {
	size_t old;

	old = atomic_fetch_sub_explicit(&b->wc, 1, memory_order_acq_rel);
	if (old == 1) {
		atomic_thread_fence(memory_order_acquire);
		return (true);
	}
	return (false);
}

size_t sptri_rc_get(const t_cm_fbox *b) {
	return (atomic_load_explicit(&b->rc, memory_order_seq_cst));
}
size_t sptri_wc_get(const t_cm_fbox *b) {
	return (atomic_load_explicit(&b->wc, memory_order_seq_cst));
}

void sptri_refs_inc(t_cm_fbox *b) {
	atomic_fetch_add_explicit(&b->refs, 1, memory_order_acq_rel);
}
bool sptri_refs_dec(t_cm_fbox *b) {
	size_t old;

	old = atomic_fetch_sub_explicit(&b->refs, 1, memory_order_acq_rel);
	if (old == 1) {
		atomic_thread_fence(memory_order_acquire);
		return (true);
	}
	return (false);
}
size_t sptri_refs_get(const t_cm_fbox *b) {
	return (atomic_load_explicit(&b->refs, memory_order_seq_cst));
}

#else

void sptri_rc_inc(t_cm_fbox *b) {
	b->rc++;
}
bool sptri_rc_try_inc(t_cm_fbox *b) {
	if (!b->rc) return (false);
	b->rc++;
	return (true);
}
bool sptri_rc_dec(t_cm_fbox *b) {
	return (--b->rc == 0);
}

void sptri_wc_inc(t_cm_fbox *b) {
	b->wc++;
}
bool sptri_wc_dec(t_cm_fbox *b) {
	return (--b->wc == 0);
}

size_t sptri_rc_get(const t_cm_fbox *b) {
	return b->rc;
}
size_t sptri_wc_get(const t_cm_fbox *b) {
	return b->wc;
}
#endif

/*********************/
/* is_sole_box_owner */
/*********************/

/**
 * \brief checks whether a shared (strong) pointer is the sole owner of an
 * internal box
 * \param ptr the shared (strong) pointer to check
 * \return true if it is the sole owner, otherwise false
 * \ingroup sptr
**/
bool sptri_is_sole_box_owns(const t_cm_strong_ptr *ptr) {
	bool ret;

	if (!ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	ret = (sptr_get_strongcount_s(ptr) == 1 && !sptr_get_weakcount_s(ptr));
	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief checks whether a shared (weak) pointer is the sole owner of an
 * internal box
 * \param ptr the shared (weak) pointer to check
 * \return true if it is the sole owner, otherwise false
 * \ingroup sptr
**/
bool sptri_is_sole_box_ownw(const t_cm_weak_ptr *ptr) {
	bool ret;

	if (!ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	ret = (!sptr_get_strongcount_w(ptr) && sptr_get_weakcount_w(ptr) == 1);
	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check whether the owned pointer is the sole owner of an internal box
 * \param ptr the owned pointer to check
 * \return true if it is the sole owner, otherwise false
 * \ingroup sptr
**/
bool sptri_is_sole_box_owno(const t_cm_owned_ptr *ptr) {
	bool   ret;
	size_t rc;
	size_t wc;

	if (!ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	rc  = sptr_get_strongcount_o(ptr);
	wc  = sptr_get_weakcount_o(ptr);
	ret = ((rc == 1 && !wc) || (!rc && wc == 1));
	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check whether the uniq pointer is the sole owner of an internal box
 * \param u the uniq pointer to check
 * \return false. Unique pointer interface does not have a box.
 * \ingroup sptr
**/
bool sptri_is_sole_box_ownu(const t_cm_uniq_ptr *u) {
	if (!u || !sptr_getuc(u)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	return (false);
}

#include <stdbool.h>
#include <stdlib.h>

#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

// *------*
// |strong|
// *------*

/**
 * \brief create a strong pointer from a raw pointer
 * \param raw_ptr pointer to the object to wrap
 * \param d destructor to use when the object will be deallocated
 * \return the strong pointer on success, or a zero-filled struct on failure
 * \note allocates a complete box with strong count = 1 and weak count = 0
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_raw(void *raw_ptr, t_cm_dtor d) {
	t_cm_fbox *complete_box;

	if (!raw_ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	complete_box = malloc(sizeof(*complete_box));
	if (!complete_box) {
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__SPTR_LOG_EALLOC)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	*complete_box = (t_cm_fbox){.data = raw_ptr, .dtor = d, .rc = 1, .wc = 0};
	SPTRI_REFS_INIT(complete_box, 1);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return ((t_cm_strong_ptr){.data = raw_ptr, .meta = complete_box});
}
/**
 * \brief create a strong pointer from a weak pointer
 * \param weak_ptr weak pointer to copy
 * \param d destructor to update or NULL to keep existing
 * \return the strong pointer on success, or a zero-filled struct on failure
 * \note increments strong count; fails if d is provided and conflicts with an
 * existing non-NULL destructor, or if d is provided while the strong count is
 * not 1 (mutating a shared dtor requires a unique strong owner)
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_weak(t_cm_weak_ptr *weak_ptr,
                                           t_cm_dtor      d) {
	t_cm_strong_ptr ret;

	if (!weak_ptr || !weak_ptr->meta) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (!weak_ptr->meta->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (d && sptr_get_dtorw(weak_ptr) && sptr_get_dtorw(weak_ptr) != d) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILL)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	// mutating the shared dtor is only safe while a single strong owner exists
	if (d && sptr_get_strongcount_w(weak_ptr) != 1) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDTOR)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (!sptri_rc_try_inc(weak_ptr->meta)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	SPTRI_REFS_INC(weak_ptr->meta);
	ret =
	    (t_cm_strong_ptr){.meta = weak_ptr->meta, .data = weak_ptr->meta->data};
	if (d) ret.meta->dtor = d;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (ret);
}
/**
 * \brief create a strong pointer from a strong pointer
 * \param strong_ptr strong pointer to copy
 * \param d destructor to update or NULL to keep existing
 * \return the strong pointer on success, or a zero-filled struct on failure
 * \note increments strong count on the underlying box; fails if d is provided
 * and conflicts with an existing destructor, or if d is provided while the
 * strong count is not 1 (mutating a shared dtor requires a unique strong owner)
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_strong(t_cm_strong_ptr *strong_ptr,
                                             t_cm_dtor        d) {
	t_cm_strong_ptr ret;

	if (!strong_ptr || !sptr_get_strongcount_s(strong_ptr)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (!strong_ptr->data || strong_ptr->data != strong_ptr->meta->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	ret = *strong_ptr;
	if (d && sptr_get_dtors(strong_ptr) && sptr_get_dtors(strong_ptr) != d) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILL)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	// mutating the shared dtor is only safe while a single strong owner exists
	if (d && sptr_get_strongcount_s(strong_ptr) != 1) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDTOR)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	sptri_rc_inc(ret.meta);
	SPTRI_REFS_INC(ret.meta);
	if (d) ret.meta->dtor = d;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (ret);
}
/**
 * \brief convert an owned unique pointer into a new strong shared pointer
 * \param own owned pointer to convert
 * \param d destructor to update or NULL to keep existing
 * \return the strong pointer on success, or a zero-filled struct on failure
 * \note transfers ownership; owned loses ownership (owner becomes false) and is
 * zeroed out; the strong count stays 1 (it is not decremented). Fails if owned
 * is not an owner, strong count != 1, or the dtor is gated.
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_owned(t_cm_owned_ptr *own, t_cm_dtor d) {
	t_cm_strong_ptr ret;

	if (!own || !own->meta || !own->data || own->data != own->meta->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (own->owner != true || sptr_get_strongcount_o(own) != 1) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILL)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (d && sptr_get_dtoro(own) && sptr_get_dtoro(own) != d) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILL)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (d) sptr_set_dtoro(own, d);
	ret = (t_cm_strong_ptr){.meta = own->meta, .data = own->meta->data};
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	*own = (t_cm_owned_ptr)C_MINI__SPTR_DEFAULT_VAL;
	return (ret);
}
/**
 * \brief makes a shared (strong) pointer from a uniq pointer
 * \param u the uniq pointer used as a source
 * \param d the dtor used for init (only applied if the uniq pointer has no
 * dtor)
 * \return the shared (strong) pointer on success, or a zero-filled struct on
 * failure
 * \note consumes the uniq handle: ownership moves into a newly allocated box
 * and the source is zeroed out on success
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_uniq(t_cm_uniq_ptr *u, t_cm_dtor d) {
	t_cm_strong_ptr ret;

	if (!u) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (!u->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (d && u->dtor && d != u->dtor) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILL)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	ret.meta = malloc(sizeof(*ret.meta));
	if (!ret.meta) {
		CM_LOG(C_MINI__LEVEL_ERR, C_MINI__SPTR_LOG_EALLOC)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	*(ret.meta) =
	    (t_cm_fbox){.data = u->data, .dtor = u->dtor, .rc = 1, .wc = 0};
	SPTRI_REFS_INIT(ret.meta, 1);
	ret.data = ret.meta->data;
	if (d) sptr_set_dtors(&ret, d);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	*u = (t_cm_uniq_ptr)C_MINI__SPTR_DEFAULT_VAL;
	return (ret);
}

// *----*
// |weak|
// *----*

/**
 * \brief makes a weak copy of a shared (strong) pointer
 * \param s the strong pointer to copy
 * \return the weak pointer on success, or a zeroed weak pointer on error
 * \ingroup sptr
**/
t_cm_weak_ptr sptr_make_weak_from_strong(t_cm_strong_ptr *s) {
	if (!s || !sptr_get_strongcount_s(s) || s->data != s->meta->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_weak_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	sptri_wc_inc(s->meta);
	SPTRI_REFS_INC(s->meta);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return ((t_cm_weak_ptr){s->meta});
}
/**
 * \brief makes a weak copy of a shared (weak) pointer
 * \param w the weak pointer to copy
 * \return the weak pointer on success, or a zeroed weak pointer on error
 * \ingroup sptr
**/
t_cm_weak_ptr sptr_make_weak_from_weak(t_cm_weak_ptr *w) {

	if (!w || !sptr_get_weakcount_w(w)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_weak_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	sptri_wc_inc(w->meta);
	SPTRI_REFS_INC(w->meta);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return ((t_cm_weak_ptr){w->meta});
}

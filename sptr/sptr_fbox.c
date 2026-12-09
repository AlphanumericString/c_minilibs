#include <stdlib.h>
#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

/**
 * \brief get the strong reference count (rc) of an fbox
 * \param f the fbox to read
 * \return the strong count, or 0 if f is NULL
 * \ingroup sptr
**/
size_t sptr_fb_get_count(const t_cm_fbox *f) {
	if (!f) return (0);
	return (sptri_rc_get(f));
}
/**
 * \brief increment the strong reference count (rc) of an fbox
 * \param f the fbox to increment
 * \return true on success, false if f is NULL or has a zero strong count
 * \note uses an atomic compare-and-swap loop so that promoting an fbox cannot
 * race with the last strong release
 * \ingroup sptr
**/
bool sptr_fb_increment(t_cm_fbox *f) {
	if (!f) return (false);
	if (!sptri_rc_try_inc(f)) return (false);
	SPTRI_REFS_INC(f);
	return (true);
}
/**
 * \brief decrement the strong reference count (rc) of an fbox and run its
 * destructor once the count reaches 0
 * \param f the fbox to decrement
 * \return true on success, false if f is NULL or has a zero strong count
 * \note when the count reaches 0 the destructor is called on the data and both
 * data and destructor are reset to NULL
 * \note the box storage is caller-owned: this function never frees f, even when
 * both counts reach 0. A box allocated with sptr_fb_new must be released by the
 * caller with free() once it is no longer used; inline/stack boxes need no
 * release.
 * \ingroup sptr
**/
bool sptr_fb_decrement(t_cm_fbox *f) {
	if (!f) return (false);
	if (!sptri_rc_get(f)) return (false);
	if (sptri_rc_dec(f)) {
		if (f->dtor) f->dtor(f->data);
		f->data = NULL;
		f->dtor = NULL;
	}
	SPTRI_REFS_DEC(f);
	return (true);
}
/**
 * \brief check whether an fbox wraps a non-NULL data pointer
 * \param f the fbox to inspect
 * \return true if f is non-NULL and its data is non-NULL, false otherwise
 * \ingroup sptr
**/
bool sptr_fb_get_cm_data(const t_cm_fbox *f) {
	return (f != NULL && f->data != NULL);
}
/**
 * \brief initialize a caller-owned fbox with data, destructor and a single
 * strong reference
 * \param f the fbox to initialize
 * \param d pointer to the wrapped data
 * \param dt destructor to call once the strong count reaches 0
 * \return f on success, NULL if f is NULL
 * \note the box starts with rc = 1 (the caller owns the first strong
 * reference) and wc = 0, so sptr_fb_increment can add references immediately.
 * The caller owns the storage: sptr_fb_init never allocates, and
 * sptr_fb_decrement never frees it.
 * \ingroup sptr
**/
t_cm_fbox *sptr_fb_init(t_cm_fbox *f, void *d, t_cm_dtor dt) {
	if (!f) return (NULL);
	f->data = d;
	f->dtor = dt;
	f->rc   = 1;
	f->wc   = 0;
	SPTRI_REFS_INIT(f, 1);
	return (f);
}
/**
 * \brief allocate and initialize a new fbox
 * \param d pointer to the wrapped data
 * \param dt destructor to call once the strong count reaches 0
 * \return pointer to the new fbox with rc = 1 and wc = 0, or NULL on
 * allocation or initialization failure
 * \note the returned box is caller-owned and must be released with free() once
 * both counts reach 0 (sptr_fb_decrement never frees it)
 * \ingroup sptr
**/
t_cm_fbox *sptr_fb_new(void *d, t_cm_dtor dt) {
	t_cm_fbox *f;

	f = calloc(1, sizeof(*f));
	return (sptr_fb_init(f, d, dt));
}

#include <stdbool.h>

#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

/**
 * \brief strengthens a weak pointer to a strong pointer
 * \param sptr weak pointer to strengthen
 * \return strong pointer on success, or a zeroed strong pointer on failure
 * \note converts pointer in-place (increments strong count, decrements
 * weak count); fails if sptr is NULL, weak count is 0, or the strong count is
 * already 0
 * \note consumes the weak handle: it is zeroed out on success, so the caller
 * must discard the source afterwards (the zeroed struct makes auto_* cleanup
 * and double-delete harmless)
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_into_strong(t_cm_weak_ptr *sptr) {
	t_cm_strong_ptr ret;

	if (!sptr || !sptr->meta || sptr_get_weakcount_w(sptr) == 0) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (!sptri_rc_try_inc(sptr->meta)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	ret = (t_cm_strong_ptr){.meta = sptr->meta, .data = sptr->meta->data};
	sptri_wc_dec(sptr->meta);
	*sptr = (t_cm_weak_ptr)C_MINI__SPTR_DEFAULT_VAL;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (ret);
}
/**
 * \brief weakens a strong pointer to a weak pointer
 * \param sptr strong pointer to weaken
 * \return weak pointer on success, or a zeroed weak pointer on failure
 * \note converts pointer in-place; decrements strong count and increments
 * weak count; if strong count reaches 0, calls destructor on data and sets data
 * to NULL
 * \note consumes the strong handle: it is zeroed out on success, so the caller
 * must discard the source afterwards (the zeroed struct makes auto_* cleanup
 * and double-delete harmless)
 * \ingroup sptr
**/
t_cm_weak_ptr sptr_into_weak(t_cm_strong_ptr *sptr) {
	t_cm_weak_ptr ret;

	if (!sptr || !sptr->meta || sptr_get_strongcount_s(sptr) == 0) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_weak_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	ret = (t_cm_weak_ptr){sptr->meta};
	// take the weak reference before dropping the strong one: the box refcount
	// (rc + wc) stays unchanged, but the new weak handle must be counted before
	// a concurrent last-weak release can free the box
	sptri_wc_inc(sptr->meta);
	if (sptri_rc_dec(sptr->meta)) {
		if (sptr->meta->dtor) sptr->meta->dtor(sptr->meta->data);
		sptr->meta->data = NULL;
		sptr->meta->dtor = NULL;
	}
	*sptr = (t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (ret);
}
/**
 * \brief steals the ownership of an owned pointer
 * \param to owned pointer to transfer ownership to
 * \param from owned pointer to transfer ownership from
 * \return true if successful, false otherwise
 * \note transfers ownership between owned pointers referencing the same box;
 * fails if to is already owner, from is not owner, or boxes differ
 * \ingroup sptr
**/
bool sptr_transfer_ownership(t_cm_owned_ptr *to, t_cm_owned_ptr *from) {
	if (!to || !from || !to->meta || !from->meta || from->owner == false ||
	    to->owner == true) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (to->meta != from->meta) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return (false);
	}
	to->owner   = true;
	from->owner = false;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (true);
}
/**
 * \brief moves the owned smart pointer from `from` into `dest` and switches
 * who owns the data. If dest is not empty, calls the delete function on it
 * before moving the data. The variable from is zeroed out.
 * \param dest the destination where the data is placed. If not zero filled,
 * calls delete on it before moving the data in.
 * \param from the source to move the data from. On success the variable is
 * zeroed out.
 * \return true on success, false otherwise.
 * \note `dest == from` is rejected before `dest` is deleted, so a self-move
 * never loses the source.
 * \ingroup sptr
**/
bool sptr_move_ownership(t_cm_owned_ptr *dest, t_cm_owned_ptr *from) {
	t_cm_owned_ptr r;

	if (!dest || !from || !from->meta || !from->owner ||
	    sptr_get_strongcount_o(from) != 1) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (dest == from) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (dest->meta && sptr_deleteo(dest) != true) {
		CM_LOG(C_MINI__LEVEL_WARN, "non-empty container overridden")
		return (false);
	}
	r     = *from;
	*from = (t_cm_owned_ptr)C_MINI__SPTR_DEFAULT_VAL;
	*dest = r;
	return (true);
}
/**
 * \brief switches data from one pointer to another. Does not swap.
 * \param src source of data to move
 * \param dst destination of where to put the data to.
 * \return destination on success, null on error
 * \note if destination's data exist calls sptr_delete() on destination
 * beforehand
 * \note an empty source (`src->data == NULL`) or `dst == src` is rejected
 * without touching destination
 * \ingroup sptr
**/
t_cm_uniq_ptr *sptr_uniq_yield(t_cm_uniq_ptr *dst, t_cm_uniq_ptr *src) {
	if (!dst || !src) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (NULL);
	}
	// rejecting self-yield and empty sources before touching dst avoids
	// destroying dst and then overwriting it with an empty struct
	if (dst == src || !src->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (NULL);
	}
	if (dst->data) sptr_deleteu(dst);
	*dst = *src;
	*src = (t_cm_uniq_ptr)C_MINI__SPTR_DEFAULT_VAL;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (dst);
}
/**
 * \brief switches data from both uniq
 * \param sw1 to swap data to and fro
 * \param sw2 to swap data to and fro
 * \return true on success, false on error
 * \ingroup sptr
**/
bool sptr_uniq_swap(t_cm_uniq_ptr *sw1, t_cm_uniq_ptr *sw2) {
	t_cm_uniq_ptr tmp;

	if (!sw1 || !sw2) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	tmp  = *sw1;
	*sw1 = *sw2;
	*sw2 = tmp;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (true);
}

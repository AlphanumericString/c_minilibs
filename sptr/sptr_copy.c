#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

/**
 * \brief copy a strong pointer by incrementing its strong reference count
 * \param strong_ptr strong pointer to copy
 * \return the same strong handle (aliased) on success, NULL on failure
 * \note increments the strong count and returns the argument pointer itself;
 * the caller becomes responsible for releasing the extra strong reference
 * \note fails if strong_ptr is NULL or its strong count is 0
 * \ingroup sptr
**/
t_cm_strong_ptr *sptr_copys(t_cm_strong_ptr *strong_ptr) {
	if (!strong_ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (NULL);
	}
	if (!sptr_get_strongcount_s(strong_ptr)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return (NULL);
	}
	sptri_rc_inc(strong_ptr->meta);
	SPTRI_REFS_INC(strong_ptr->meta);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (strong_ptr);
}
/**
 * \brief copy a weak pointer by incrementing its weak reference count
 * \param weak_ptr weak pointer to copy
 * \return the same weak handle (aliased) on success, NULL on failure
 * \note increments the weak count and returns the argument pointer itself; the
 * caller becomes responsible for releasing the extra weak reference
 * \note fails if argument is NULL or its weak count is 0
 * \ingroup sptr
**/
t_cm_weak_ptr *sptr_copyw(t_cm_weak_ptr *weak_ptr) {
	if (!weak_ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (NULL);
	}
	if (!sptr_get_weakcount_w(weak_ptr)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return (NULL);
	}
	sptri_wc_inc(weak_ptr->meta);
	SPTRI_REFS_INC(weak_ptr->meta);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (weak_ptr);
}
/**
 * \brief create a borrowed (non-owning) copy of an owned pointer
 * \param owned_ptr owned pointer to copy
 * \return a non-owning owned copy by value, or a zero-filled owned structure on
 * failure
 * \note the returned owned pointer has owner set to false and increments the
 * weak count; the source handle is left unchanged
 * \note fails if argument is NULL, has no metadata, or its strong count is 0
 * \ingroup sptr
**/
t_cm_owned_ptr sptr_copyo(t_cm_owned_ptr *owned_ptr) {
	t_cm_owned_ptr ret;

	if (!owned_ptr || !owned_ptr->meta) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_owned_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	if (!sptr_get_strongcount_o(owned_ptr)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return ((t_cm_owned_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	sptri_wc_inc(owned_ptr->meta);
	SPTRI_REFS_INC(owned_ptr->meta);
	ret       = *owned_ptr;
	ret.owner = false;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (ret);
}
/**
 * \brief moves a uniq pointer into a returned value
 * \param ptr the uniq pointer to use as a source
 * \return a uniq pointer holding the source values, or a zero-filled struct
 * when ptr is NULL
 * \note no allocation or refcount change: the source uniq handle is moved and
 * zeroed out. A copy of an empty handle returns an empty handle.
 * \ingroup sptr
**/
t_cm_uniq_ptr sptr_copyu(t_cm_uniq_ptr *ptr) {
	t_cm_uniq_ptr ret;

	if (!ptr) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return ((t_cm_uniq_ptr)C_MINI__SPTR_DEFAULT_VAL);
	}
	ret  = (t_cm_uniq_ptr){.data = ptr->data, .dtor = ptr->dtor};
	*ptr = (t_cm_uniq_ptr)C_MINI__SPTR_DEFAULT_VAL;
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	return (ret);
}

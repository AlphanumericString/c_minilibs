#include <stdlib.h>

#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

/**
 * \brief decrement strong reference count and delete or destroy data if count
 * reaches 0
 * \param ptr strong pointer to decrement or delete
 * \return true on success, false on failure
 * \note decrements strong count; if strong count reaches 0, calls destructor on
 * data and sets data to NULL; frees strong pointer box if both strong count and
 * weak count reach 0
 * \warning concurrent get/delete operations on the same handle are unsafe;
 * separate handles sharing the same box may be used concurrently
 * \ingroup sptr
**/
bool sptr_deletes(t_cm_strong_ptr *ptr) {
	if (!ptr || !ptr->meta || !sptr_get_strongcount_s(ptr)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (sptri_rc_dec(ptr->meta)) {
		if (ptr->meta->dtor) ptr->meta->dtor(ptr->data);
		ptr->meta->dtor = NULL;
		ptr->meta->data = NULL;
		if (!sptri_wc_get(ptr->meta)) free(ptr->meta);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	*ptr = (t_cm_strong_ptr)C_MINI__SPTR_DEFAULT_VAL;
	return (true);
}
/**
 * \brief decrement weak reference count and free memory if all counts reach 0
 * \param ptr weak pointer to decrement or delete
 * \return true on success, false on failure
 * \note decrements weak count; frees memory if both weak count and strong count
 * reach 0
 * \warning concurrent get/delete operations on the same handle are unsafe;
 * separate handles sharing the same box may be used concurrently
 * \ingroup sptr
**/
bool sptr_deletew(t_cm_weak_ptr *ptr) {
	if (!ptr || !ptr->meta || !sptr_get_weakcount_w(ptr)) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (sptri_wc_dec(ptr->meta) && !sptri_rc_get(ptr->meta)) free(ptr->meta);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	*ptr = (t_cm_weak_ptr)C_MINI__SPTR_DEFAULT_VAL;
	return (true);
}
/**
 * \brief delete or release a reference to an owned pointer
 * \param ptr owned pointer to delete or release
 * \return true on success, false on failure
 * \note if smart pointer is the owner, calls destructor on data and decrements
 * strong count; otherwise decrements weak count; frees memory if both strong
 * count and weak count reach 0
 * \warning concurrent get/delete operations on the same handle are unsafe;
 * separate handles sharing the same box may be used concurrently
 * \ingroup sptr
**/
bool sptr_deleteo(t_cm_owned_ptr *ptr) {
	if (!ptr || !ptr->meta || (!ptr->owner && !sptri_wc_get(ptr->meta))) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (ptr->owner == true && sptr_get_strongcount_o(ptr) != 1) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_ILLDATA)
		return (false);
	}
	if (ptr->owner) {
		if (sptri_rc_dec(ptr->meta)) {
			if (ptr->meta->dtor) ptr->meta->dtor(ptr->data);
			ptr->meta->dtor = NULL;
			ptr->meta->data = NULL;
			if (!sptri_wc_get(ptr->meta)) free(ptr->meta);
		}
	} else if (sptri_wc_dec(ptr->meta) && !sptri_rc_get(ptr->meta)) {
		free(ptr->meta);
	}
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	*ptr = (t_cm_owned_ptr)C_MINI__SPTR_DEFAULT_VAL;
	return (true);
}
/**
 * \brief delete a uniq pointer
 * \param ptr the uniq pointer to delete
 * \return true on success, false on error
 * \note all fields are zeroed out for safety
 * \warning concurrent get/delete operations on the same handle are unsafe
 * \ingroup sptr
**/
bool sptr_deleteu(t_cm_uniq_ptr *ptr) {
	if (!ptr || !ptr->data) {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
		return (false);
	}
	if (ptr->dtor) ptr->dtor(ptr->data);
	CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	*ptr = (t_cm_uniq_ptr)C_MINI__SPTR_DEFAULT_VAL;
	return (true);
}

#define C_MINI__SPTR_INTERNAL
#include "sptr/smart_pointer.h"

/***********/
/* is_uniq */
/***********/

/**
 * \brief check if a strong pointer is unique (strong count == 1)
 * \param ptr strong pointer to check
 * \return true if the strong pointer is unique, false otherwise
 * \ingroup sptr
**/
bool sptr_is_uniqs(const t_cm_strong_ptr *ptr) {
	bool ret = (sptr_get_strongcount_s(ptr) == 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check if a weak pointer is unique (strong count == 1)
 * \param ptr weak pointer to check
 * \return true if the weak pointer is unique, false otherwise
 * \ingroup sptr
**/
bool sptr_is_uniqw(const t_cm_weak_ptr *ptr) {
	bool ret = (sptr_get_strongcount_w(ptr) == 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check if an owned pointer is unique (strong count == 1)
 * \param ptr owned pointer to check
 * \return true if the owned pointer is unique, false otherwise
 * \note only the strong count is checked; the `owner` flag is ignored, so a
 * borrowed owned handle can report unique
 * \ingroup sptr
**/
bool sptr_is_uniqo(const t_cm_owned_ptr *ptr) {
	bool ret = (sptr_get_strongcount_o(ptr) == 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check if a uniq pointer is uniq (strong count == 1)
 * \param u uniq pointer to check
 * \return true if the strong count is 1, false otherwise
 * \note a uniq handle has no metadata box; the count is synthesised from
 * `data != NULL`
 * \ingroup sptr
**/
bool sptr_is_uniqu(const t_cm_uniq_ptr *u) {
	bool ret = (sptr_get_strongcount_u(u) == 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}

/*************/
/* is_shared */
/*************/

/**
 * \brief check whether a shared (strong) pointer is shared
 * \param ptr the shared (strong) pointer to check
 * \return true if the shared (strong) pointer is alive, false otherwise
 * \note "shared" means alive (strong count >= 1), not strong count > 1
 * \ingroup sptr
**/
bool sptr_is_shareds(const t_cm_strong_ptr *ptr) {
	bool ret = (sptr_get_strongcount_s(ptr) >= 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check whether a shared (weak) pointer is shared
 * \param ptr the shared (weak) pointer to check
 * \return true if the shared (weak) pointer is alive, false otherwise
 * \note "shared" means alive (strong count >= 1), not strong count > 1
 * \ingroup sptr
**/
bool sptr_is_sharedw(const t_cm_weak_ptr *ptr) {
	bool ret = (sptr_get_strongcount_w(ptr) >= 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief check whether an owned pointer is shared
 * \param ptr owned pointer to check
 * \return true if the owned pointer is alive, false otherwise
 * \note "shared" means alive (strong count >= 1), not strong count > 1
 * \ingroup sptr
**/
bool sptr_is_sharedo(const t_cm_owned_ptr *ptr) {
	bool ret = (sptr_get_strongcount_o(ptr) >= 1);

	if (ret) {
		CM_LOG(C_MINI__LEVEL_INFO, C_MINI__SPTR_LOG_SUCCESS)
	} else {
		CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	}
	return (ret);
}
/**
 * \brief checks whether a uniq pointer is shared
 * \param u the uniq pointer to check
 * \return false, always
 * \note a uniq handle is never shared, even though sptr_get_rc(uniq) is 1 for a
 * live uniq pointer. Use sptr_get_rc or sptr_is_uniqu to test liveness.
 * \ingroup sptr
**/
bool sptr_is_sharedu(const t_cm_uniq_ptr *u) {
	CM_LOG(C_MINI__LEVEL_WARN, C_MINI__SPTR_LOG_EARG)
	(void)u;
	return (false);
}

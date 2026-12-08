#ifndef C_MINI__SPTR
#define C_MINI__SPTR

#include <stdbool.h>
#include <stddef.h>

#ifdef C_MINI__SPTR_THREADED
#	include <stdatomic.h>
#endif

#include "common_base/fptr.h"
#include "common_base/log.h"

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#	define C_MINI__SPTR_HAS_GENERIC
#endif

/**
 * \brief threading model
 * C_MINI__SPTR_THREADED is opt-in: define it consistently for the library and
 * every consumer. When defined, reference counts are atomic and separate
 * handles sharing the same box may be used from several threads (link with
 * -pthread). The default build is single-threaded, keeps plain `size_t` counts
 * and has no atomics/pthread dependency. The `sptr_*` `_Generic` dispatch
 * macros are only provided for C11 and newer; use the typed functions directly
 * on older C versions.
**/

#ifdef C_MINI__TESTS

#	define C_MINI__SPTR_LOG_SUCCESS   C_MINI__LOG_SUCCESS
#	define C_MINI__SPTR_LOG_EARG      C_MINI__LOG_F_PREFIX "Bad arguments"
#	define C_MINI__SPTR_LOG_ILL       C_MINI__SPTR_LOG_EARG ": Illegal."
#	define C_MINI__SPTR_LOG_ILLUNIQ   C_MINI__SPTR_LOG_EARG ": Illegal(uniq)"
#	define C_MINI__SPTR_LOG_ILLDATA   C_MINI__SPTR_LOG_EARG ": Illegal(data)"
#	define C_MINI__SPTR_LOG_ILLSHARED C_MINI__SPTR_LOG_EARG ": Illegal(shared)"
#	define C_MINI__SPTR_LOG_ILLDTOR   C_MINI__SPTR_LOG_EARG ": Illegal(dtor)"
#	define C_MINI__SPTR_LOG_ETODO     C_MINI__LOG_ETODO
#	define C_MINI__SPTR_LOG_EALLOC    C_MINI__LOG_EALLOC
#	define C_MINI__SPTR_LOG_EIO       C_MINI__LOG_F_PREFIX "I/O error"
#endif

/**
 * \def C_MINI__SPTR_DEFAULT_VAL
 * \brief supported zero/empty initializer for smart pointer variables
 * \note use it to declare an empty, valid-to-delete handle, e.g.
 * `t_cm_strong_ptr s = C_MINI__SPTR_DEFAULT_VAL;`. This is required for
 * `auto_*` variables that are not assigned immediately and for any handle that
 * may later be passed to `sptr_delete`/`sptr_into_*`. `{0}` is equivalent but
 * this macro documents the intent.
 * \ingroup sptr
**/
#define C_MINI__SPTR_DEFAULT_VAL {0}

/**
 * \defgroup sptr Smart pointers
**/

/**
 * \defgroup sptr_internals Smart pointer internals
 * \brief reference-count and box helpers, not part of the public API
**/

/**
 * \brief generic reference counted box with full capabilities
 * \param data pointer to the wrapped address
 * \param dtor pointer to the function to call when strong count equal 0
 * \param rc strong count (when 0 dtor is called on data)
 * \param wc weak count (when weak count 0 AND strong count 0 box can be safely
 * free'd)
 * \ingroup sptr
**/
typedef struct {
	void     *data;
	t_cm_dtor dtor;
#ifdef C_MINI__SPTR_THREADED
	atomic_size_t rc;
	atomic_size_t wc;
	// total live handles (rc + wc); only the thread that drops it to zero frees
	// the box, which avoids the split-counter last-release race
	atomic_size_t refs;
#else
	size_t rc;
	size_t wc;
#endif
} t_cm_fbox;

/**
 * \brief generic box for pointer handling, coupling dtor and data
 * \param data pointer to the address wrapped by the box
 * \param dtor pointer to the dtor to call when data needs to be destroyed
 * \ingroup sptr
**/
typedef struct {
	void     *data;
	t_cm_dtor dtor;
} t_cm_box;

/**
 * \brief strong shared smart pointer
 * \param data direct access to the data pointer
 * \param meta pointer to the shared metadata box
 * \ingroup sptr
**/
typedef struct {
	void      *data;
	t_cm_fbox *meta;
} t_cm_strong_ptr;

/**
 * \brief owned shared smart pointer
 * \param data direct access to the data address
 * \param meta pointer to the shared metadata box
 * \param owner ownership boolean
 * \ingroup sptr
**/
typedef struct s_cm_owned_ptr {
	void      *data;
	t_cm_fbox *meta;
	bool       owner;
} t_cm_owned_ptr;

/**
 * \brief shared weak smart pointer
 * \param meta pointer to the shared metadata box
 * \note left as struct instead of typedef for future proofing
 * \ingroup sptr
**/
typedef struct {
	t_cm_fbox *meta;
} t_cm_weak_ptr;

/**
 * \brief re-define of t_cm_box to dedicated t_cm_uniq_ptr for clarity
 * \ingroup sptr
**/
typedef t_cm_box t_cm_uniq_ptr;

/**
 * \name Shared pointer construction
 * Build a strong pointer from a raw pointer or another handle type.
 * @{
**/
/**
 * \brief create a strong pointer wrapping a raw pointer
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_raw(void *raw_ptr, t_cm_dtor d);
/**
 * \brief promote a weak pointer to a strong pointer
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_weak(t_cm_weak_ptr *weak_ptr,
                                           t_cm_dtor      d);
/**
 * \brief share an existing strong pointer, incrementing its strong count
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_strong(t_cm_strong_ptr *strong_ptr,
                                             t_cm_dtor        d);
/**
 * \brief share an owned pointer, taking ownership of its reference
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_owned(t_cm_owned_ptr *owned, t_cm_dtor d);
/**
 * \brief move a unique pointer into a strong pointer
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_make_shared_from_uniq(t_cm_uniq_ptr *uniq_ptr,
                                           t_cm_dtor      d);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_make_shared(pointer, dtor)
 * \brief _generic macro to re-direct to sptr_make_shared*
 * \param pointer pointer to wrap (raw, weak, strong, owned, uniq)
 * \param dtor destructor callback to call when freeing pointer
 * \return created or updated smart pointer; on failure a zero-filled struct is
 * returned (never a NULL pointer)
 * \note make/create the handle from a source; when the source owns the data
 * strongly (strong/owned/uniq), the conversion transfers ownership and zeroes
 * the source handle out
 * \note for specifics, check the doc for sptr_make_shared_from_<type>
 * \ingroup sptr
**/
#	define sptr_make_shared(pointer, dtor)                                    \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_make_shared_from_weak,                       \
		    t_cm_strong_ptr *: sptr_make_shared_from_strong,                   \
		    t_cm_owned_ptr *: sptr_make_shared_from_owned,                     \
		    t_cm_uniq_ptr *: sptr_make_shared_from_uniq,                       \
		    default: sptr_make_shared_from_raw)(pointer, dtor)
#endif

/** @} **/

/**
 * \name Weak pointer construction
 * Build a weak pointer from another handle type.
 * @{
**/
/**
 * \brief create a weak pointer sharing an existing weak pointer
 * \ingroup sptr
**/
t_cm_weak_ptr sptr_make_weak_from_weak(t_cm_weak_ptr *w);
/**
 * \brief create a weak pointer observing an existing strong pointer
 * \ingroup sptr
**/
t_cm_weak_ptr sptr_make_weak_from_strong(t_cm_strong_ptr *s);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_make_weak(pointer)
 * \brief _generic macro to re-direct to sptr_make_weak_from_*
 * \param pointer pointer to make a weak shared pointer from any shared pointer
 * \return weak pointer struct
 * \note for specifics, check the doc for sptr_make_weak_from_<weak|strong>
 * \ingroup sptr
**/
#	define sptr_make_weak(pointer)                                            \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_make_weak_from_weak,                         \
		    t_cm_strong_ptr *: sptr_make_weak_from_strong)(pointer)
#endif

/** @} **/

/**
 * \name Owned pointer construction
 * Build an owned pointer from a raw pointer or another handle type.
 * @{
**/
/**
 * \brief create an owned pointer wrapping a raw pointer
 * \ingroup sptr
**/
t_cm_owned_ptr sptr_make_owned_from_raw(void *raw_ptr, t_cm_dtor d);
/**
 * \brief create an owned pointer from a weak pointer (always rejected)
 * \ingroup sptr
**/
t_cm_owned_ptr sptr_make_owned_from_weak(t_cm_weak_ptr *w, t_cm_dtor d);
/**
 * \brief create an owned pointer sharing an existing strong pointer
 * \ingroup sptr
**/
t_cm_owned_ptr sptr_make_owned_from_strong(t_cm_strong_ptr *strong_ptr,
                                           t_cm_dtor        d);
/**
 * \brief copy an owned pointer value
 * \ingroup sptr
**/
t_cm_owned_ptr sptr_make_owned_from_owned(t_cm_owned_ptr *owned, t_cm_dtor d);
/**
 * \brief move a unique pointer into an owned pointer
 * \ingroup sptr
**/
t_cm_owned_ptr sptr_make_owned_from_uniq(t_cm_uniq_ptr *uniq_ptr, t_cm_dtor d);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_make_owned(pointer, dtor)
 * \brief _generic macro to re-direct to sptr_make_owned*
 * \param pointer pointer to wrap (raw pointer, weak ptr, strong ptr, owned ptr,
 * or uniq ptr)
 * \param dtor destructor callback to call when freeing pointer
 * \return owned pointer struct (t_cm_owned_ptr)
 * \note a weak pointer cannot be promoted to an owned pointer (the weak pointer
 * does not keep the object alive); that branch rejects and returns an empty
 * struct
 * \note for specifics, check the doc for sptr_make_owned_from_<type>
 * \ingroup sptr
**/
#	define sptr_make_owned(pointer, dtor)                                     \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_make_owned_from_weak,                        \
		    t_cm_strong_ptr *: sptr_make_owned_from_strong,                    \
		    t_cm_owned_ptr *: sptr_make_owned_from_owned,                      \
		    t_cm_uniq_ptr *: sptr_make_owned_from_uniq,                        \
		    default: sptr_make_owned_from_raw)(pointer, dtor)
#endif

/** @} **/

/**
 * \name Unique pointer construction
 * Build a unique pointer from a raw pointer or another handle type.
 * @{
**/
/**
 * \brief create a unique pointer wrapping a raw pointer
 * \ingroup sptr
**/
t_cm_uniq_ptr sptr_make_uniq_from_raw(void *raw, t_cm_dtor d);
/**
 * \brief create a unique pointer from a weak pointer
 * \ingroup sptr
**/
t_cm_uniq_ptr sptr_make_uniq_from_weak(const t_cm_weak_ptr *wptr, t_cm_dtor d);
/**
 * \brief move a strong pointer into a unique pointer
 * \ingroup sptr
**/
t_cm_uniq_ptr sptr_make_uniq_from_strong(t_cm_strong_ptr *sptr, t_cm_dtor d);
/**
 * \brief create a unique pointer from an owned pointer
 * \ingroup sptr
**/
t_cm_uniq_ptr sptr_make_uniq_from_owned(t_cm_owned_ptr *optr, t_cm_dtor d);
/**
 * \brief copy the value of a unique pointer, zeroing the source
 * \ingroup sptr
**/
t_cm_uniq_ptr sptr_make_uniq_from_uniq(t_cm_uniq_ptr *uptr, t_cm_dtor d);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_make_uniq(pointer, dtor)
 * \brief _generic macro to re-direct to sptr_make_uniq*
 * \param pointer pointer to wrap (raw pointer, strong ptr, or uniq ptr)
 * \param dtor destructor callback to call when freeing pointer
 * \return unique pointer struct (t_cm_uniq_ptr)
 * \note for specifics, check the doc for sptr_make_uniq_from_<type>
 * \ingroup sptr
**/
#	define sptr_make_uniq(pointer, dtor)                                      \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_make_uniq_from_weak,                         \
		    t_cm_strong_ptr *: sptr_make_uniq_from_strong,                     \
		    t_cm_owned_ptr *: sptr_make_uniq_from_owned,                       \
		    t_cm_uniq_ptr *: sptr_make_uniq_from_uniq,                         \
		    default: sptr_make_uniq_from_raw)(pointer, dtor)
#endif

/** @} **/

/**
 * \name Uniqueness predicates
 * Query whether a handle is the only owner of its data.
 * @{
**/
/**
 * \brief check whether a strong pointer owns the only reference
 * \ingroup sptr
**/
bool sptr_is_uniqs(const t_cm_strong_ptr *strong_ptr);
/**
 * \brief check whether a weak pointer is the only live handle
 * \ingroup sptr
**/
bool sptr_is_uniqw(const t_cm_weak_ptr *weak_ptr);
/**
 * \brief check whether an owned pointer has a strong count of one
 * \ingroup sptr
**/
bool sptr_is_uniqo(const t_cm_owned_ptr *owned_ptr);
/**
 * \brief check whether a unique pointer wraps live data
 * \ingroup sptr
**/
bool sptr_is_uniqu(const t_cm_uniq_ptr *u);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_is_uniq(pointer)
 * \brief _generic macro to re-direct to sptr_is_uniq*
 * \param pointer smart pointer to check (weak, strong, owned, uniq)
 * \return true if the smart pointer has a strong count of 1, false otherwise
 * \note `sptr_is_uniqo` only checks the strong count and ignores the `owner`
 * flag, so a borrowed owned handle can report unique.
 * \note a uniq handle has no metadata box: its "strong count" is synthesised
 * from `data != NULL`.
 * \note for specifics, check the doc for sptr_is_uniq<type's letter>
 * \ingroup sptr
**/
#	define sptr_is_uniq(pointer)                                              \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_is_uniqw,                                    \
		    t_cm_strong_ptr *: sptr_is_uniqs,                                  \
		    t_cm_uniq_ptr *: sptr_is_uniqu,                                    \
		    t_cm_owned_ptr *: sptr_is_uniqo,                                   \
		    const t_cm_weak_ptr *: sptr_is_uniqw,                              \
		    const t_cm_strong_ptr *: sptr_is_uniqs,                            \
		    const t_cm_uniq_ptr *: sptr_is_uniqu,                              \
		    const t_cm_owned_ptr *: sptr_is_uniqo)(pointer)
#endif

/** @} **/

/**
 * \name Liveness predicates
 * Query whether a handle still refers to live data.
 * @{
**/
/**
 * \brief check whether a strong pointer's data is alive
 * \ingroup sptr
**/
bool sptr_is_shareds(const t_cm_strong_ptr *smart_ptr);
/**
 * \brief check whether a weak pointer's data is alive
 * \ingroup sptr
**/
bool sptr_is_sharedw(const t_cm_weak_ptr *weak_ptr);
/**
 * \brief check whether an owned pointer's data is alive
 * \ingroup sptr
**/
bool sptr_is_sharedo(const t_cm_owned_ptr *owned_ptr);
/**
 * \brief check whether a unique pointer is shared (always false)
 * \ingroup sptr
**/
bool sptr_is_sharedu(const t_cm_uniq_ptr *u);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_is_shared(pointer)
 * \brief _generic macro to re-direct to sptr_is_shared*
 * \param pointer smart pointer to check (weak, strong, owned, uniq)
 * \return true if the smart pointer has a strong count greater than or equal to
 * 1, false otherwise
 * \note "shared" means alive (`rc >= 1`), not `rc > 1`.
 * \note `sptr_is_sharedu` always returns false: a uniq handle is never shared
 * even though `sptr_get_rc(uniq)` is 1 for a live uniq pointer.
 * \note for specifics, check the doc for sptr_is_shared<type's letter>
 * \ingroup sptr
**/
#	define sptr_is_shared(pointer)                                            \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_is_sharedw,                                  \
		    t_cm_strong_ptr *: sptr_is_shareds,                                \
		    t_cm_uniq_ptr *: sptr_is_sharedu,                                  \
		    t_cm_owned_ptr *: sptr_is_sharedo,                                 \
		    const t_cm_weak_ptr *: sptr_is_sharedw,                            \
		    const t_cm_strong_ptr *: sptr_is_shareds,                          \
		    const t_cm_uniq_ptr *: sptr_is_sharedu,                            \
		    const t_cm_owned_ptr *: sptr_is_sharedo)(pointer)
#endif

/** @} **/

/**
 * \name Destruction
 * Release a handle and run the destructor when the last owner goes away.
 * @{
**/
/**
 * \brief decrement a strong pointer's reference count
 * \ingroup sptr
**/
bool sptr_deletes(t_cm_strong_ptr *strong_ptr);
/**
 * \brief decrement a weak pointer's reference count
 * \ingroup sptr
**/
bool sptr_deletew(t_cm_weak_ptr *weak_ptr);
/**
 * \brief decrement an owned pointer's reference count
 * \ingroup sptr
**/
bool sptr_deleteo(t_cm_owned_ptr *owned_ptr);
/**
 * \brief destroy a unique pointer's data
 * \ingroup sptr
**/
bool sptr_deleteu(t_cm_uniq_ptr *u);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_delete(pointer)
 * \brief _generic macro to re-direct to sptr_delete*
 * \param pointer smart pointer to decrement or delete (weak, strong, owned,
 * uniq)
 * \return true if successfully decremented or deleted, false otherwise
 * \warning concurrent get/delete operations on the same handle are unsafe;
 * separate handles sharing the same box may be used concurrently
 * \note for specifics, check the doc for sptr_delete<type's letter>
 * \ingroup sptr
**/
#	define sptr_delete(pointer)                                               \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_deletew,                                     \
		    t_cm_strong_ptr *: sptr_deletes,                                   \
		    t_cm_uniq_ptr *: sptr_deleteu,                                     \
		    t_cm_owned_ptr *: sptr_deleteo)(pointer)
#endif

/** @} **/

/**
 * \name Data access
 * Read the wrapped data pointer, const or mutable.
 * @{
**/
// Const get
/**
 * \brief return the data of a const strong pointer
 * \ingroup sptr
**/
const void *sptr_getsc(const t_cm_strong_ptr *sptr);
/**
 * \brief return the data of a const weak pointer
 * \ingroup sptr
**/
const void *sptr_getwc(const t_cm_weak_ptr *sptr);
/**
 * \brief return the data of a const owned pointer
 * \ingroup sptr
**/
const void *sptr_getoc(const t_cm_owned_ptr *sptr);
/**
 * \brief return the data of a const unique pointer
 * \ingroup sptr
**/
const void *sptr_getuc(const t_cm_uniq_ptr *u);
// non-const get
/**
 * \brief return the data of a strong pointer
 * \ingroup sptr
**/
void       *sptr_gets(t_cm_strong_ptr *sptr);
/**
 * \brief return the data of a weak pointer
 * \ingroup sptr
**/
void       *sptr_getw(t_cm_weak_ptr *sptr);
/**
 * \brief return the data of an owned pointer
 * \ingroup sptr
**/
void       *sptr_geto(t_cm_owned_ptr *sptr);
/**
 * \brief return the data of a unique pointer
 * \ingroup sptr
**/
void       *sptr_getu(t_cm_uniq_ptr *u);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_get(pointer)
 * \brief _generic macro to re-direct to sptr_get*
 * \param pointer smart pointer (const or non-const)
 * \return pointer to the underlying data, or NULL if invalid or destroyed
 * \note for specifics, check the doc for sptr_get<type's letter>[C (const)]
 * \ingroup sptr
**/
#	define sptr_get(pointer)                                                  \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_getw,                                        \
		    t_cm_strong_ptr *: sptr_gets,                                      \
		    t_cm_owned_ptr *: sptr_geto,                                       \
		    t_cm_uniq_ptr *: sptr_getu,                                        \
		    const t_cm_weak_ptr *: sptr_getwc,                                 \
		    const t_cm_strong_ptr *: sptr_getsc,                               \
		    const t_cm_owned_ptr *: sptr_getoc,                                \
		    const t_cm_uniq_ptr *: sptr_getuc)(pointer)
#endif

/** @} **/

/**
 * \name Reference counts
 * Query the strong and weak reference counts.
 * @{
**/
/**
 * \brief return the strong count of a strong pointer
 * \ingroup sptr
**/
size_t sptr_get_strongcount_s(const t_cm_strong_ptr *sptr);
/**
 * \brief return the strong count seen by a weak pointer
 * \ingroup sptr
**/
size_t sptr_get_strongcount_w(const t_cm_weak_ptr *wptr);
/**
 * \brief return the strong count of an owned pointer
 * \ingroup sptr
**/
size_t sptr_get_strongcount_o(const t_cm_owned_ptr *optr);
/**
 * \brief return the strong count of a unique pointer
 * \ingroup sptr
**/
size_t sptr_get_strongcount_u(const t_cm_uniq_ptr *uptr);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_get_rc(pointer)
 * \brief _generic macro to re-direct to sptr_get_strongcount_*
 * \param pointer smart pointer (weak, strong, owned, uniq)
 * \return strong reference count (or 0 on error)
 * \note for specifics, check the doc for sptr_get_strongcount_<type's letter>
 * \ingroup sptr
**/
#	define sptr_get_rc(pointer)                                               \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_get_strongcount_w,                           \
		    t_cm_strong_ptr *: sptr_get_strongcount_s,                         \
		    t_cm_uniq_ptr *: sptr_get_strongcount_u,                           \
		    t_cm_owned_ptr *: sptr_get_strongcount_o,                          \
		    const t_cm_weak_ptr *: sptr_get_strongcount_w,                     \
		    const t_cm_strong_ptr *: sptr_get_strongcount_s,                   \
		    const t_cm_uniq_ptr *: sptr_get_strongcount_u,                     \
		    const t_cm_owned_ptr *: sptr_get_strongcount_o)(pointer)
#endif

/**
 * \brief return the weak count of a strong pointer
 * \ingroup sptr
**/
size_t sptr_get_weakcount_s(const t_cm_strong_ptr *sptr);
/**
 * \brief return the weak count of a weak pointer
 * \ingroup sptr
**/
size_t sptr_get_weakcount_w(const t_cm_weak_ptr *wptr);
/**
 * \brief return the weak count of an owned pointer
 * \ingroup sptr
**/
size_t sptr_get_weakcount_o(const t_cm_owned_ptr *optr);
/**
 * \brief return the weak count of a unique pointer
 * \ingroup sptr
**/
size_t sptr_get_weakcount_u(const t_cm_uniq_ptr *uptr);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_get_wc(pointer)
 * \brief _generic macro to re-direct to sptr_get_weakcount_*
 * \param pointer smart pointer (weak, strong, owned, uniq)
 * \return weak reference count (or 0 on error)
 * \note for specifics, check the doc for sptr_get_weakcount_<type's letter>
 * \ingroup sptr
**/
#	define sptr_get_wc(pointer)                                               \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_get_weakcount_w,                             \
		    t_cm_strong_ptr *: sptr_get_weakcount_s,                           \
		    t_cm_uniq_ptr *: sptr_get_weakcount_u,                             \
		    t_cm_owned_ptr *: sptr_get_weakcount_o,                            \
		    const t_cm_weak_ptr *: sptr_get_weakcount_w,                       \
		    const t_cm_strong_ptr *: sptr_get_weakcount_s,                     \
		    const t_cm_uniq_ptr *: sptr_get_weakcount_u,                       \
		    const t_cm_owned_ptr *: sptr_get_weakcount_o)(pointer)
#endif

/** @} **/

/**
 * \name Destructor management
 * Read and replace the callback run when the data is released.
 * @{
**/
/**
 * \brief return the destructor of a strong pointer
 * \ingroup sptr
**/
t_cm_dtor sptr_get_dtors(const t_cm_strong_ptr *ptr);
/**
 * \brief return the destructor of a weak pointer
 * \ingroup sptr
**/
t_cm_dtor sptr_get_dtorw(const t_cm_weak_ptr *ptr);
/**
 * \brief return the destructor of an owned pointer
 * \ingroup sptr
**/
t_cm_dtor sptr_get_dtoro(const t_cm_owned_ptr *ptr);
/**
 * \brief return the destructor of a unique pointer
 * \ingroup sptr
**/
t_cm_dtor sptr_get_dtoru(const t_cm_uniq_ptr *ptr);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_get_dtor(pointer)
 * \brief _generic macro to re-direct to sptr_get_dtor*
 * \param pointer smart pointer (weak, strong, owned, uniq)
 * \return destructor function pointer, or NULL on error
 * \note for specifics, check the doc for sptr_get_dtor<type's letter>
 * \ingroup sptr
**/
#	define sptr_get_dtor(pointer)                                             \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_get_dtorw,                                   \
		    t_cm_strong_ptr *: sptr_get_dtors,                                 \
		    t_cm_uniq_ptr *: sptr_get_dtoru,                                   \
		    t_cm_owned_ptr *: sptr_get_dtoro,                                  \
		    const t_cm_weak_ptr *: sptr_get_dtorw,                             \
		    const t_cm_strong_ptr *: sptr_get_dtors,                           \
		    const t_cm_uniq_ptr *: sptr_get_dtoru,                             \
		    const t_cm_owned_ptr *: sptr_get_dtoro)(pointer)
#endif

/**
 * \brief replace the destructor of a strong pointer
 * \ingroup sptr
**/
bool sptr_set_dtors(t_cm_strong_ptr *ptr, t_cm_dtor dtor);
/**
 * \brief replace the destructor of a weak pointer
 * \ingroup sptr
**/
bool sptr_set_dtorw(t_cm_weak_ptr *ptr, t_cm_dtor dtor);
/**
 * \brief replace the destructor of an owned pointer
 * \ingroup sptr
**/
bool sptr_set_dtoro(t_cm_owned_ptr *ptr, t_cm_dtor dtor);
/**
 * \brief replace the destructor of a unique pointer
 * \ingroup sptr
**/
bool sptr_set_dtoru(t_cm_uniq_ptr *ptr, t_cm_dtor dtor);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_set_dtor(pointer, dtor)
 * \brief _generic macro to re-direct to sptr_set_dtor*
 * \param pointer smart pointer (weak, strong, owned, uniq)
 * \param dtor function pointer to call when freeing data inside the sptr
 * \return true on success, false otherwise
 * \note for specifics, check the doc for sptr_set_dtor<type's letter>
 * \ingroup sptr
**/
#	define sptr_set_dtor(pointer, dtor)                                       \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_set_dtorw,                                   \
		    t_cm_strong_ptr *: sptr_set_dtors,                                 \
		    t_cm_uniq_ptr *: sptr_set_dtoru,                                   \
		    t_cm_owned_ptr *: sptr_set_dtoro)(pointer, dtor)
#endif

/** @} **/

/**
 * \name Copy
 * Duplicate or move a handle according to its ownership model.
 * @{
**/
/**
 * \brief copy a strong pointer, incrementing its strong count
 * \ingroup sptr
**/
t_cm_strong_ptr *sptr_copys(t_cm_strong_ptr *sptr);
/**
 * \brief copy a weak pointer, incrementing its weak count
 * \ingroup sptr
**/
t_cm_weak_ptr   *sptr_copyw(t_cm_weak_ptr *weak_ptr);
/**
 * \brief copy an owned pointer as a borrowed handle
 * \ingroup sptr
**/
t_cm_owned_ptr   sptr_copyo(t_cm_owned_ptr *owned_ptr);
/**
 * \brief move a unique pointer, zeroing the source
 * \ingroup sptr
**/
t_cm_uniq_ptr    sptr_copyu(t_cm_uniq_ptr *ptr);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_copy(pointer)
 * \brief _generic macro to re-direct to sptr_copy*
 * \param pointer smart pointer to copy
 * \return strong/weak: the same handle with its count incremented (NULL on
 * error); owned: a borrowed copy returned by value (empty struct on error);
 * uniq: a moved copy returned by value with the source zeroed (empty struct on
 * error)
 * \note for specifics, check the doc for sptr_copy<type's letter>
 * \ingroup sptr
**/
#	define sptr_copy(pointer)                                                 \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_copyw,                                       \
		    t_cm_strong_ptr *: sptr_copys,                                     \
		    t_cm_uniq_ptr *: sptr_copyu,                                       \
		    t_cm_owned_ptr *: sptr_copyo)(pointer)
#endif

/** @} **/

/**
 * \name Serialization
 * Dump handles to a file descriptor or render them as strings.
 * @{
**/
/**
 * \brief dump a strong pointer to fd
 * \ingroup sptr
**/
bool sptr_dumps(int fd, const t_cm_strong_ptr *ptr);
/**
 * \brief dump a weak pointer to fd
 * \ingroup sptr
**/
bool sptr_dumpw(int fd, const t_cm_weak_ptr *ptr);
/**
 * \brief dump an owned pointer to fd
 * \ingroup sptr
**/
bool sptr_dumpo(int fd, const t_cm_owned_ptr *ptr);
/**
 * \brief dump a unique pointer to fd
 * \ingroup sptr
**/
bool sptr_dumpu(int fd, const t_cm_uniq_ptr *ptr);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_dump(fd, pointer)
 * \brief _generic macro to re-direct to sptr_dump*
 * \param fd file descriptor to output the dump to
 * \param pointer smart pointer to dump (weak, strong, owned, uniq)
 * \return true on success, false otherwise.
 * \note for specifics, check the doc for sptr_dump<type's letter>
 * \ingroup sptr
**/
#	define sptr_dump(fd, pointer)                                             \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_dumpw,                                       \
		    t_cm_strong_ptr *: sptr_dumps,                                     \
		    t_cm_uniq_ptr *: sptr_dumpu,                                       \
		    t_cm_owned_ptr *: sptr_dumpo,                                      \
		    const t_cm_weak_ptr *: sptr_dumpw,                                 \
		    const t_cm_strong_ptr *: sptr_dumps,                               \
		    const t_cm_uniq_ptr *: sptr_dumpu,                                 \
		    const t_cm_owned_ptr *: sptr_dumpo)(fd, pointer)
#endif

/**
 * \brief render a strong pointer as a newly allocated string
 * \ingroup sptr
**/
char *sptr_to_strings(const t_cm_strong_ptr *sptr);
/**
 * \brief render a weak pointer as a newly allocated string
 * \ingroup sptr
**/
char *sptr_to_stringw(const t_cm_weak_ptr *sptr);
/**
 * \brief render an owned pointer as a newly allocated string
 * \ingroup sptr
**/
char *sptr_to_stringo(const t_cm_owned_ptr *sptr);
/**
 * \brief render a unique pointer as a newly allocated string
 * \ingroup sptr
**/
char *sptr_to_stringu(const t_cm_uniq_ptr *sptr);
#ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \brief turns a smart pointer to a string
 * \param pointer the smart pointer to turn to a string
 * \note for specifics, check the doc for sptr_to_string<type's letter>
 * \warning THE CALLER MUST FREE THE RETURNED STRING!
 * \ingroup sptr
**/
#	define sptr_to_string(pointer)                                            \
		_Generic((pointer),                                                    \
		    t_cm_weak_ptr *: sptr_to_stringw,                                  \
		    t_cm_strong_ptr *: sptr_to_strings,                                \
		    t_cm_uniq_ptr *: sptr_to_stringu,                                  \
		    t_cm_owned_ptr *: sptr_to_stringo,                                 \
		    const t_cm_weak_ptr *: sptr_to_stringw,                            \
		    const t_cm_strong_ptr *: sptr_to_strings,                          \
		    const t_cm_uniq_ptr *: sptr_to_stringu,                            \
		    const t_cm_owned_ptr *: sptr_to_stringo)(pointer)
#endif

/** @} **/

/**
 * \name Ownership transfer
 * Convert handles in place and move ownership between owned handles.
 * @{
**/
// -- non generic functions
//
// make_* vs into_*:
//   make_* creates a handle (or a new box) from a source. When the source owns
//   the data strongly (strong/owned/uniq), ownership is transferred and the
//   source handle is zeroed out on success.
//   into_* mutates/converts the source handle in place and zeroes it out. The
//   caller must discard the source afterwards (the zeroed struct makes auto_*
//   cleanup and double-delete harmless).

/**
 * \brief convert a weak pointer into a strong pointer in place
 * \ingroup sptr
**/
t_cm_strong_ptr sptr_into_strong(t_cm_weak_ptr *sptr);
/**
 * \brief convert a strong pointer into a weak pointer in place
 * \ingroup sptr
**/
t_cm_weak_ptr   sptr_into_weak(t_cm_strong_ptr *sptr);
/**
 * \brief transfer ownership from one owned pointer to another
 * \ingroup sptr
**/
bool sptr_transfer_ownership(t_cm_owned_ptr *to, t_cm_owned_ptr *from);
/**
 * \brief move ownership from one owned pointer to another
 * \ingroup sptr
**/
bool sptr_move_ownership(t_cm_owned_ptr *to, t_cm_owned_ptr *from);
/**
 * \brief move a unique pointer into dst and zero the source
 * \ingroup sptr
**/
t_cm_uniq_ptr *sptr_uniq_yield(t_cm_uniq_ptr *dst, t_cm_uniq_ptr *from);
/**
 * \brief swap two unique pointers
 * \ingroup sptr
**/
bool           sptr_uniq_swap(t_cm_uniq_ptr *sw1, t_cm_uniq_ptr *sw2);
/** @} **/

/**
 * \name Metadata box
 * Inspect and manage the reference-counted metadata box directly.
 * @{
**/
// -- fbox functions
/**
 * \brief return the reference count of a metadata box
 * \ingroup sptr
**/
size_t     sptr_fb_get_count(const t_cm_fbox *f);
/**
 * \brief increment the reference count of a metadata box
 * \ingroup sptr
**/
bool       sptr_fb_increment(t_cm_fbox *f);
/**
 * \brief decrement the reference count of a metadata box
 * \ingroup sptr
**/
bool       sptr_fb_decrement(t_cm_fbox *f);
/**
 * \brief check whether a metadata box still has live references
 * \ingroup sptr
**/
bool       sptr_fb_get_cm_data(const t_cm_fbox *f);
/**
 * \brief initialize a caller-owned metadata box
 * \ingroup sptr
**/
t_cm_fbox *sptr_fb_init(t_cm_fbox *f, void *d, t_cm_dtor dt);
/**
 * \brief allocate and initialize a metadata box
 * \ingroup sptr
**/
t_cm_fbox *sptr_fb_new(void *d, t_cm_dtor dt);
/** @} **/

#ifdef C_MINI__SPTR_INTERNAL

/**
 * \name Internal metadata helpers
 * Ownership tests and reference-count primitives used by the implementation.
 * @{
**/
/**
 * \brief check whether a strong pointer is the sole owner of its box
 * \ingroup sptr_internals
**/
bool sptri_is_sole_box_owns(const t_cm_strong_ptr *ptr);
/**
 * \brief check whether a weak pointer is the sole owner of its box
 * \ingroup sptr_internals
**/
bool sptri_is_sole_box_ownw(const t_cm_weak_ptr *ptr);
/**
 * \brief check whether an owned pointer is the sole owner of its box
 * \ingroup sptr_internals
**/
bool sptri_is_sole_box_owno(const t_cm_owned_ptr *ptr);
/**
 * \brief check whether a unique pointer is the sole owner of its box
 * \ingroup sptr_internals
**/
bool sptri_is_sole_box_ownu(const t_cm_uniq_ptr *u);
#	ifdef C_MINI__SPTR_HAS_GENERIC
/**
 * \def sptr_is_sole_box_owner(pointer)
 * \brief _generic macro to re-direct to sptr_is_sole_box_own*
 * \param pointer smart pointer to check (weak, strong, owned, uniq)
 * \return true if the pointer is considered an owner of the data, false
 * otherwise
 * \note for specifics, check the doc for sptr_is_sole_box_own<type's letter>
 * \ingroup sptr_internals
**/
#		define sptr_is_sole_box_owner(pointer)                                \
			_Generic((pointer),                                                \
			    t_cm_weak_ptr *: sptri_is_sole_box_ownw,                       \
			    t_cm_strong_ptr *: sptri_is_sole_box_owns,                     \
			    t_cm_uniq_ptr *: sptri_is_sole_box_ownu,                       \
			    t_cm_owned_ptr *: sptri_is_sole_box_owno,                      \
			    const t_cm_weak_ptr *: sptri_is_sole_box_ownw,                 \
			    const t_cm_strong_ptr *: sptri_is_sole_box_owns,               \
			    const t_cm_uniq_ptr *: sptri_is_sole_box_ownu,                 \
			    const t_cm_owned_ptr *: sptri_is_sole_box_owno)(pointer)
#	endif

// defined functions documentation here due to multiple [wr]c_[inc|dec|get]
//		implementation for atomic and non-atomic and other variations of rc/wc

/**
 * \brief increases the strong count (rc) of a meta info box
 * \param b the box to increase the strong count (rc) of
 * \note variation exists for : base size_t, atomic size_t
 * \ingroup sptr_internals
**/
void sptri_rc_inc(t_cm_fbox *b);
/**
 * \brief tries to increase the strong count (rc) of a meta info box
 * \param b the box to increase the strong count (rc) of
 * \return true if the count was incremented, false if it was already 0
 * \note uses an atomic compare-and-swap loop so that a weak-to-strong
 * promotion cannot race with the last strong release
 * \ingroup sptr_internals
**/
bool sptri_rc_try_inc(t_cm_fbox *b);
/**
 * \brief decrease the strong count (rc) of a meta info box
 * \param b the box to decrease the strong count (rc) of
 * \return true if the strong count reached 0, false otherwise
 * \note variation exists for : base size_t, atomic size_t
 * \ingroup sptr_internals
**/
bool sptri_rc_dec(t_cm_fbox *b);

/**
 * \brief increase the weak count (wc) of a meta info box
 * \param b the box to increase the weak count (wc) of
 * \note variation exists for : base size_t, atomic size_t
 * \ingroup sptr_internals
**/
void sptri_wc_inc(t_cm_fbox *b);
/**
 * \brief decrease the weak count (wc) of a meta info box
 * \param b the box to decrease the weak count (wc) of
 * \return true if the weak count reached 0, false otherwise
 * \note variation exists for : base size_t, atomic size_t
 * \ingroup sptr_internals
**/
bool sptri_wc_dec(t_cm_fbox *b);

/**
 * \brief get the strong count (rc) of a meta info box
 * \param b the box to get the strong count (rc) of
 * \return the value of strong count (rc)
 * \note variation exists for : base size_t, atomic size_t
 * \ingroup sptr_internals
**/
size_t sptri_rc_get(const t_cm_fbox *b);
/**
 * \brief get the weak count (wc) of a meta info box
 * \param b the box to get the weak count (wc) of
 * \return the value of weak count (wc)
 * \note variation exists for : base size_t, atomic size_t
 * \ingroup sptr_internals
**/
size_t sptri_wc_get(const t_cm_fbox *b);

#	ifdef C_MINI__SPTR_THREADED
/**
 * \brief increase the total live-handle count of a box
 * \param b the box to increment
 * \ingroup sptr_internals
**/
void   sptri_refs_inc(t_cm_fbox *b);
/**
 * \brief decrease the total live-handle count of a box
 * \param b the box to decrement
 * \return true when this release dropped the last live handle
 * \ingroup sptr_internals
**/
bool   sptri_refs_dec(t_cm_fbox *b);
/**
 * \brief read the total live-handle count of a box
 * \param b the box to read
 * \return the current handle count
 * \ingroup sptr_internals
**/
size_t sptri_refs_get(const t_cm_fbox *b);

#		define SPTRI_REFS_INIT(b, n) atomic_init(&(b)->refs, (n))
// refs == 0 means the box was not created through the API (manual aggregates
// in tests): fall back to the legacy rc/wc check instead of touching refs.
#		define SPTRI_REFS_INC(b)                                              \
			do {                                                               \
				if (sptri_refs_get(b)) sptri_refs_inc(b);                      \
			} while (0)
#		define SPTRI_REFS_DEC(b)                                              \
			(sptri_refs_get(b) ? sptri_refs_dec(b) : false)
#		define SPTRI_REFS_FREE_LAST(b)                                        \
			do {                                                               \
				if (sptri_refs_get(b)) {                                       \
					if (sptri_refs_dec(b)) free(b);                            \
				} else if (!sptri_rc_get(b) && !sptri_wc_get(b)) {             \
					free(b);                                                   \
				}                                                              \
			} while (0)
#	else
#		define SPTRI_REFS_INIT(b, n) ((void)(b), (void)(n))
#		define SPTRI_REFS_INC(b)     ((void)(b))
#		define SPTRI_REFS_DEC(b)     (false)
#		define SPTRI_REFS_FREE_LAST(b)                                        \
			do {                                                               \
				if (!sptri_rc_get(b) && !sptri_wc_get(b)) free(b);             \
			} while (0)
#	endif
/** @} **/

#endif // !C_MINI__SPTR_INTERNAL

/**
 * \name Auto cleanup
 * Declare handles that are released automatically at scope exit.
 * @{
**/
/**
 * \def auto_strong
 * \brief shortcut to declare an auto deleted strong pointer when variable goes
 * out of scope
 * \ingroup sptr
**/
#define auto_strong __attribute__((cleanup(sptr_deletes))) t_cm_strong_ptr
/**
 * \def auto_weak
 * \brief shortcut to declare an auto deleted weak pointer when variable goes
 * out of scope
 * \ingroup sptr
**/
#define auto_weak   __attribute__((cleanup(sptr_deletew))) t_cm_weak_ptr
/**
 * \def auto_owned
 * \brief shortcut to declare an auto deleted owned pointer when variable goes
 * out of scope
 * \ingroup sptr
**/
#define auto_owned  __attribute__((cleanup(sptr_deleteo))) t_cm_owned_ptr
/**
 * \def auto_uniq
 * \brief shortcut to declare an auto deleted unique pointer when variable goes
 * out of scope
 * \ingroup sptr
**/
#define auto_uniq   __attribute__((cleanup(sptr_deleteu))) t_cm_uniq_ptr
/** @} **/

#endif //! C_MINI__SPTR

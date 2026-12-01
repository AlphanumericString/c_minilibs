#ifndef C_MINI__RB
#define C_MINI__RB

/**
 * The magic buffer backend needs POSIX 2008 (shm_open, ftruncate, mmap).
 * Defined before any system header so -std=c11/c17 builds and the amalgamated
 * single header keep the declarations. A user that already pulled a system
 * header before this one has to define a feature macro itself.
**/
#if !defined(_POSIX_C_SOURCE) && !defined(_GNU_SOURCE) &&                      \
    !defined(_DEFAULT_SOURCE) && !defined(_XOPEN_SOURCE)
#	define _POSIX_C_SOURCE 200809L
#endif

#include <stdbool.h>
#include <stddef.h>

/**
 * C_MINI__RB_THREADED is opt-in: define it consistently for the library and
 * every translation unit that includes this header. It changes the t_cm_rb
 * layout (adds a mutex and two condition variables), enables the blocking
 * push/pop API and requires linking with -pthread. The default build is
 * single-threaded and has no pthread dependency.
**/
#ifdef C_MINI__RB_THREADED
#	include <pthread.h>
#	include <stdatomic.h>
#	include <time.h>
#endif

#include "common_base/log.h"

#ifdef C_MINI__TESTS
#	define C_MINI__RB_LOG_EARG   C_MINI__LOG_F_PREFIX "Bad arguments."
#	define C_MINI__RB_LOG_ESPACE C_MINI__LOG_F_PREFIX "Not enough space."
#	define C_MINI__RB_LOG_EALLOC C_MINI__LOG_F_PREFIX "Allocation Fail."
#	define C_MINI__RB_LOG_ECB    C_MINI__LOG_F_PREFIX "Callback failed."

#	define C_MINI__RB_LOG_FAIL    C_MINI__LOG_FAIL
#	define C_MINI__RB_LOG_SUCCESS C_MINI__LOG_SUCCESS
#endif

#include "common_base/fptr.h"

#ifndef C_MINI__RB_NBE_DFLT
#	ifdef C_MINI__TESTS
#		define C_MINI__RB_NBE_DFLT 4
#	else // ||!C_MINI__TESTS
#		define C_MINI__RB_NBE_DFLT 64
#	endif
#endif // !C_MINI__RB_NBE_DFLT

/**
 * \defgroup rb Round Buffer
**/

/**
 * \defgroup rb_internals Round Buffer internals
 * \brief storage, mapping and synchronization helpers, not part of the public
 * API
**/

#ifdef C_MINI__RB_THREADED
/**
 * \typedef t_cm_rb_sync
 * \brief Mutex and condition variables owned by a threaded round buffer.
 * Kept behind a pointer so t_cm_rb stays safely copyable by value.
 * \ingroup rb
**/
typedef struct s_cm_rb_sync {
	pthread_mutex_t lock;
	pthread_cond_t  not_empty;
	pthread_cond_t  not_full;
} t_cm_rb_sync;
#endif

/**
 * \typedef t_cm_rb
 * \brief t_cm_rb represents a round buffer.
 *
 * The capacity is stored in two units on purpose:
 * - nb_max is the usable capacity in elements. It drives all the index and
 *   wrap arithmetic, so the hot paths never divide by sz_e.
 * - map_size is the exact byte length of one mmap window. It is only used to
 *   release a magic buffer and is page rounded, so it is NOT nb_max * sz_e:
 *   the page tail below one element is unusable.
 *
 * Invariants:
 * - plain buffer (malloc or rb_from_array): mirrored == false, map_size == 0,
 *   nb_max is the exact element capacity.
 * - magic buffer: mirrored == true, map_size > 0 and is a whole number of
 *   pages, nb_max == map_size / sz_e (integer division), so the window always
 *   holds nb_max elements and map_size - nb_max * sz_e bytes are unused.
 *   array is mapped twice back to back, the second window aliasing the first.
 * - nb_max > 0 and count, i_pos and o_pos are all <= nb_max (strictly < for
 *   the positions).
 *
 * \param array the raw buffer pointer
 * \param nb_max number max of elements in the array
 * \param sz_e size of elements in the array
 * \param map_size byte size of one mirrored window (0 when not mirrored)
 * \param mirrored true when array is mapped twice back to back (magic buffer)
 * \param count number of elements currently in the buffer
 * \param i_pos input position (input head)
 * \param o_pos output position (output head)
 * \param sync mutex and condition variables (threaded build only, NULL when
 * not initialized)
 * \ingroup rb
**/
typedef struct s_cm_roundbuffer_array {
	void  *array;
	size_t nb_max;
	size_t sz_e;
	size_t map_size;
	bool   mirrored;
#ifdef C_MINI__RB_THREADED
	atomic_size_t count;

	atomic_size_t i_pos;
	atomic_size_t o_pos;

	t_cm_rb_sync *sync;
#else
	size_t count;

	size_t i_pos;
	size_t o_pos;
#endif
} t_cm_rb;

/**
 * \name Lifecycle
 * Create, initialize, wrap, reset and release a round buffer.
 * @{
**/
t_cm_rb *rb_create(t_cm_rb *rb, size_t sz_elem, size_t nb_e);
t_cm_rb *rb_create_magic(t_cm_rb *rb, size_t sz_elem, size_t nb_e);
t_cm_rb *rb_init(t_cm_rb *rb, size_t sz_elem);
t_cm_rb *rb_init_magic(t_cm_rb *rb, size_t sz_elem);
t_cm_rb *rb_from_array(t_cm_rb *rb, void *array, size_t arr_cap,
                       size_t sz_elem);
t_cm_rb *rb_new(size_t sz_elem);
t_cm_rb *rb_new_magic(size_t sz_elem);
void     rb_destroy(t_cm_rb *rb);
void     rb_clr(t_cm_rb *rb);
void     rb_free(t_cm_rb **rb);
/** @} **/

/**
 * \name State and capacity
 * Inspect the buffer state and the element capacity.
 * @{
**/
bool   rb_is_valid(const t_cm_rb *rb);
bool   rb_is_magic(t_cm_rb rb);
bool   rb_full(t_cm_rb rb);
bool   rb_empty(t_cm_rb rb);
size_t rb_size(t_cm_rb rb);
size_t rb_capacity(t_cm_rb rb);
size_t rb_remaining_space(t_cm_rb rb);
/** @} **/

/**
 * \name Producer side
 * Write elements at the input head. The plain push family overwrites the
 * oldest elements when the buffer is full; the *_safe variants fail instead.
 * @{
**/
bool rb_push(t_cm_rb *rb, const void *data, size_t *out_count);
bool rb_npush(t_cm_rb *rb, const void *data, size_t nb_elem, size_t *out_count);
bool rb_push_safe(t_cm_rb *rb, const void *data);
bool rb_npush_safe(t_cm_rb *rb, const void *data, size_t nb_elem);
/** @} **/

/**
 * \name Consumer side
 * Inspect and consume the live elements. Peeks read without removing, pops
 * remove from the output head, and rb_peek_back reads the newest element.
 * @{
**/
void *rb_peek(t_cm_rb rb, void *elem_out);
void *rb_npeek(t_cm_rb rb, size_t n, void *elem_out);
void *rb_peek_back(const t_cm_rb *rb, void *elem_out);
void *rb_pop(t_cm_rb *rb, void *elem_out);
void *rb_npop(t_cm_rb *rb, size_t n, void *elem_out);
bool  rb_drop(t_cm_rb *rb, size_t n);
/** @} **/

/**
 * \name Thread safety
 * In the optional threaded build, rb_lock / rb_unlock expose the buffer mutex
 * so structural mutations and compound operations can be guarded. They are
 * non-recursive and are no-ops in the single-threaded build.
 *
 * Concurrently safe: the push/pop family (including the blocking variants),
 * rb_drop, rb_clr, the state getters and rb_is_valid. Quiescent-only, or under
 * rb_lock: direct pointer access, iterators, callback algorithms, reordering
 * helpers, snapshot / duplicate helpers and the structural capacity operations.
 * rb_destroy and rb_free require quiescence.
 * @{
**/
/**
 * \brief acquire the buffer mutex (no-op in the single-threaded build)
 * \param rb the round buffer
 * \note non-recursive: do not call internally-locking functions while holding
 * the lock
 * \ingroup rb
**/
void rb_lock(t_cm_rb *rb);
/**
 * \brief release the buffer mutex (no-op in the single-threaded build)
 * \param rb the round buffer
 * \ingroup rb
**/
void rb_unlock(t_cm_rb *rb);
/** @} **/

/**
 * \name Blocking producer / consumer
 * Available in the threaded build only. The blocking push waits while the
 * buffer is full and never overwrites; the blocking pop waits while the buffer
 * is empty and copies the element out. Timed variants take an absolute
 * CLOCK_MONOTONIC deadline and return false on timeout.
 * @{
**/
#ifdef C_MINI__RB_THREADED
bool rb_push_block(t_cm_rb *rb, const void *data);
bool rb_push_block_timed(t_cm_rb *rb, const void *data,
                         const struct timespec *abs_timeout);
bool rb_pop_block(t_cm_rb *rb, void *elem_out);
bool rb_pop_block_timed(t_cm_rb *rb, void *elem_out,
                        const struct timespec *abs_timeout);
#endif
/** @} **/

/**
 * \name Element access
 * Random access and direct pointers to the live elements, indexed from the
 * output head.
 * @{
**/
void *rb_at(t_cm_rb rb, size_t idx);
void *rb_nat(t_cm_rb rb, size_t idx, size_t n, void *buff);
void *rb_front(const t_cm_rb *rb);
void *rb_back(const t_cm_rb *rb);
/** @} **/

/**
 * \name Search and predicates
 * Comparator lookups and predicate queries over the live elements.
 * @{
**/
void  *rb_get(const t_cm_rb *rb, t_cm_comparator comp, const void *arg,
              void *buffer);
void  *rb_nget(const t_cm_rb *rb, size_t n, t_cm_comparator comp,
               const void *arg, void *buffer);
void  *rb_getn(const t_cm_rb *rb, size_t n, t_cm_comparator comp,
               const void *arg, void *buffer);
void  *rb_find(const t_cm_rb *rb, t_cm_comparator c, const void *a);
void  *rb_find_rev(const t_cm_rb *rb, t_cm_comparator c, const void *a);
size_t rb_count_if(const t_cm_rb *rb, t_cm_callback cb, const void *arg);
bool   rb_any(const t_cm_rb *rb, t_cm_callback cb, const void *arg);
bool   rb_all(const t_cm_rb *rb, t_cm_callback cb, const void *arg);
bool   rb_none(const t_cm_rb *rb, t_cm_callback cb, const void *arg);
/** @} **/

/**
 * \name Iteration
 * Pull, reverse and ranged iteration, plus stateless single-step moves.
 * @{
**/
bool  rb_iter(const t_cm_rb *rb, size_t start, size_t last, void **it_val);
bool  rb_iter_rev(const t_cm_rb *rb, size_t start, size_t last, void **it_val);
bool  rb_iter_range(const t_cm_rb *rb, size_t start, size_t last,
                    t_cm_callback_it cb, void *arg);
void *rb_advance_it(const t_cm_rb *rb, const void *it);
void *rb_recede_it(const t_cm_rb *rb, const void *it);
/** @} **/

/**
 * \name Callback algorithms
 * Apply callbacks, fold and reduce over the live elements.
 * @{
**/
bool  rb_apply(const t_cm_rb *rb, t_cm_callback cb, const void *arg);
bool  rb_napply(const t_cm_rb *rb, size_t n, t_cm_callback cb, const void *arg);
bool  rb_apply_it(const t_cm_rb *rb, t_cm_callback_it cb, void *arg);
bool  rb_napply_it(const t_cm_rb *rb, size_t n, t_cm_callback_it cb, void *arg);
void *rb_fold(const t_cm_rb *rb, t_cm_merger m, void *start);
void *rb_nfold(const t_cm_rb *rb, size_t n, t_cm_merger m, void *start);
void *rb_reduce(const t_cm_rb *rb, t_cm_merger m);
void *rb_nreduce(const t_cm_rb *rb, size_t n, t_cm_merger m);
/** @} **/

/**
 * \name Map and filter
 * Build a transformed copy or remove elements in place.
 * @{
**/
bool rb_map(const t_cm_rb *rb, t_cm_duplicator dup, void **out_buff);
bool rb_nmap(const t_cm_rb *rb, size_t n, t_cm_duplicator dup, void **out_buff);
bool rb_filter(t_cm_rb *rb, t_cm_callback cb, const void *arg,
               void (*destroyer)(void *elem));
/** @} **/

/**
 * \name Reordering
 * Rotate the live elements left or right by n positions, or reverse them in
 * place. The output and input heads and the live count are unchanged; only the
 * payload order changes. These are quiescent-only, or must run under rb_lock in
 * the threaded build.
 * @{
**/
bool rb_rotate(const t_cm_rb *rb, size_t n);
bool rb_rotate_right(const t_cm_rb *rb, size_t n);
bool rb_reverse(const t_cm_rb *rb);
/** @} **/

/**
 * \name Copy and export
 * Duplicate the buffer or copy the live elements out in FIFO order.
 * @{
**/
void    *rb_to_array(const t_cm_rb *rb);
void    *rb_to_loc_array(const t_cm_rb *rb, void *arr);
t_cm_rb *rb_dup(const t_cm_rb *src);
/** @} **/

/**
 * \name Capacity management
 * Grow, resize and shrink the backing storage.
 * @{
**/
t_cm_rb *rb_grow(const t_cm_rb *rb, size_t nb_elem_added);
bool     rb_grow_in_place(t_cm_rb *rb, size_t nb_elem_added);
bool     rb_resize(t_cm_rb *rb, size_t n, const void *fill);
bool     rb_shrink(t_cm_rb *rb);
bool     rb_shrink_min(t_cm_rb *rb, size_t keep_n);
/** @} **/

#ifdef C_MINI__RB_INTERNAL

/**
 * \name Internal element access
 * @{
**/
/**
 * \brief pointer to the element at a raw storage position
 * \param rb the round buffer
 * \param pos storage index in [0, nb_max)
 * \return address of the element at pos
 * \ingroup rb_internals
**/
void *rbi_get_pos(const t_cm_rb *rb, size_t pos);
/** @} **/

/**
 * \name Mirror mapping
 * Map and release the doubled backing window used by magic buffers.
 * @{
**/
/**
 * \brief map nb_bytes (rounded up to a page) twice, back to back, so indices
 * can run past nb_max without wrapping.
 * \param nb_bytes requested byte capacity
 * \param out_array receives the mapping base
 * \param out_size receives the page-rounded byte size of one window
 * \return true on success, false on any failure (nothing is leaked)
 * \ingroup rb_internals
**/
bool rbi_map_ring(size_t nb_bytes, void **out_array, size_t *out_size);
/**
 * \brief release a mapping produced by rbi_map_ring
 * \param array mapping base
 * \param map_size one window byte size
 * \ingroup rb_internals
**/
void rbi_unmap_ring(void *array, size_t map_size);
/** @} **/

/**
 * \name Bulk copies
 * Copy elements in or out of the buffer, wrapping at most once.
 * @{
**/
/**
 * \brief copy n elements starting at pos out of the buffer into dst. Single
 * memcpy on a magic buffer, one or two chunks otherwise.
 * \param rb the round buffer
 * \param pos start position, must be < nb_max when rb is not mirrored
 * \param n number of elements
 * \param dst destination buffer, assumed correctly sized
 * \ingroup rb_internals
**/
void rbi_copy_out(const t_cm_rb *rb, size_t pos, size_t n, void *dst);
/**
 * \brief copy n elements from src into the buffer at pos. Single memcpy on a
 * magic buffer, one or two chunks otherwise.
 * \param rb the round buffer
 * \param pos start position, must be < nb_max when rb is not mirrored
 * \param n number of elements
 * \param src source buffer, assumed to hold n elements
 * \ingroup rb_internals
**/
void rbi_copy_in(t_cm_rb *rb, size_t pos, const void *src, size_t n);
/** @} **/

/**
 * \name Storage ownership
 * Move backing storage between buffers without copying the elements.
 * @{
**/
/**
 * \brief take ownership of src's backing storage and release rb's old storage
 * \param rb destination round buffer, left with src's storage fields
 * \param src source round buffer, zeroed so it no longer owns its storage
 * \note src is not freed, only its storage ownership is transferred
 * \ingroup rb_internals
**/
void rbi_adopt_storage(t_cm_rb *rb, t_cm_rb *src);
/** @} **/

/**
 * \name Synchronization lifecycle
 * Initialize and release the mutex/condition variables used by the threaded
 * build. They are no-ops in the single-threaded build.
 * @{
**/
/**
 * \brief initialize the mutex and condition variables of rb
 * \param rb the round buffer
 * \return true on success, false on any pthread failure (nothing is leaked)
 * \ingroup rb_internals
**/
bool rbi_sync_init(t_cm_rb *rb);
/**
 * \brief destroy the mutex and condition variables of rb
 * \param rb the round buffer
 * \ingroup rb_internals
**/
void rbi_sync_destroy(t_cm_rb *rb);
/** @} **/

/**
 * \name Unlocked internals
 * Operations used by the public locking wrappers. They assume the caller
 * already holds the buffer lock, or that the buffer is quiescent.
 * @{
**/
/**
 * \brief clear the buffer without taking the lock
 * \param rb the round buffer
 * \ingroup rb_internals
**/
void rbi_clr_locked(t_cm_rb *rb);
/** @} **/

/**
 * \name Locking primitives
 * Centralized so the single-threaded build compiles the same call sites.
 * @{
**/
#	ifdef C_MINI__RB_THREADED
#		define RBI_LOCK(rb)                                                   \
			do {                                                               \
				if ((rb)->sync) pthread_mutex_lock(&(rb)->sync->lock);         \
			} while (0)
#		define RBI_UNLOCK(rb)                                                 \
			do {                                                               \
				if ((rb)->sync) pthread_mutex_unlock(&(rb)->sync->lock);       \
			} while (0)
#		define RBI_SIGNAL_EMPTY(rb)                                           \
			do {                                                               \
				if ((rb)->sync) pthread_cond_signal(&(rb)->sync->not_empty);   \
			} while (0)
#		define RBI_SIGNAL_FULL(rb)                                            \
			do {                                                               \
				if ((rb)->sync) pthread_cond_signal(&(rb)->sync->not_full);    \
			} while (0)
#		define RBI_WAKE_EMPTY(rb)                                             \
			do {                                                               \
				if ((rb)->sync)                                                \
					pthread_cond_broadcast(&(rb)->sync->not_empty);            \
			} while (0)
#		define RBI_WAKE_FULL(rb)                                              \
			do {                                                               \
				if ((rb)->sync) pthread_cond_broadcast(&(rb)->sync->not_full); \
			} while (0)
#		define RBI_WAKE_ALL(rb)                                               \
			do {                                                               \
				RBI_WAKE_EMPTY(rb);                                            \
				RBI_WAKE_FULL(rb);                                             \
			} while (0)
#	else
#		define RBI_LOCK(rb)         ((void)(rb))
#		define RBI_UNLOCK(rb)       ((void)(rb))
#		define RBI_SIGNAL_EMPTY(rb) ((void)(rb))
#		define RBI_SIGNAL_FULL(rb)  ((void)(rb))
#		define RBI_WAKE_EMPTY(rb)   ((void)(rb))
#		define RBI_WAKE_FULL(rb)    ((void)(rb))
#		define RBI_WAKE_ALL(rb)     ((void)(rb))
#	endif
/** @} **/

/**
 * \name Position synchronization
 * The rb positions (i_pos, o_pos) and count are atomic in multi-threaded
 * builds. Every read/write goes through the accessors below so the memory
 * orders are declared once and can be changed here without touching any call
 * site.
 * \note static inline so function are posted here
 * @{
**/

#	ifdef C_MINI__RB_THREADED

#		define C_MINI__RB_LOAD_ORDER  memory_order_acquire
#		define C_MINI__RB_STORE_ORDER memory_order_release
#		define C_MINI__RB_RMW_ORDER   memory_order_acq_rel

static inline size_t rbi_ipos_get(const t_cm_rb *rb) {
	return atomic_load_explicit(&rb->i_pos, C_MINI__RB_LOAD_ORDER);
}
static inline void rbi_ipos_set(t_cm_rb *rb, size_t pos) {
	atomic_store_explicit(&rb->i_pos, pos, C_MINI__RB_STORE_ORDER);
}
static inline size_t rbi_opos_get(const t_cm_rb *rb) {
	return atomic_load_explicit(&rb->o_pos, C_MINI__RB_LOAD_ORDER);
}
static inline void rbi_opos_set(t_cm_rb *rb, size_t pos) {
	atomic_store_explicit(&rb->o_pos, pos, C_MINI__RB_STORE_ORDER);
}
static inline size_t rbi_count_get(const t_cm_rb *rb) {
	return atomic_load_explicit(&rb->count, C_MINI__RB_LOAD_ORDER);
}
static inline void rbi_count_set(t_cm_rb *rb, size_t n) {
	atomic_store_explicit(&rb->count, n, C_MINI__RB_STORE_ORDER);
}
static inline size_t rbi_count_inc(t_cm_rb *rb) {
	return atomic_fetch_add_explicit(&rb->count, 1, C_MINI__RB_RMW_ORDER);
}
static inline size_t rbi_count_dec(t_cm_rb *rb) {
	return atomic_fetch_sub_explicit(&rb->count, 1, C_MINI__RB_RMW_ORDER);
}

#	else // ||!C_MINI__RB_THREADED

static inline size_t rbi_ipos_get(const t_cm_rb *rb) {
	return rb->i_pos;
}
static inline void rbi_ipos_set(t_cm_rb *rb, size_t pos) {
	rb->i_pos = pos;
}
static inline size_t rbi_opos_get(const t_cm_rb *rb) {
	return rb->o_pos;
}
static inline void rbi_opos_set(t_cm_rb *rb, size_t pos) {
	rb->o_pos = pos;
}
static inline size_t rbi_count_get(const t_cm_rb *rb) {
	return rb->count;
}
static inline void rbi_count_set(t_cm_rb *rb, size_t n) {
	rb->count = n;
}
static inline size_t rbi_count_inc(t_cm_rb *rb) {
	return rb->count++;
}
static inline size_t rbi_count_dec(t_cm_rb *rb) {
	return rb->count--;
}

#	endif // !C_MINI__RB_THREADED

/** @} **/

/**
 * \name Position arithmetic
 * Convert logical offsets into storage positions.
 * @{
**/
/**
 * Wrap a bounded position without a division. Precondition: pos < 2 * nb_max.
 * \ingroup rb_internals
**/
static inline size_t rbi_wrap(const t_cm_rb *rb, size_t pos) {
	return (pos >= rb->nb_max) ? pos - rb->nb_max : pos;
}
/**
 * Position of the off-th element counted from base. On a magic buffer the
 * second window makes the address valid without any wrap.
 * \ingroup rb_internals
**/
static inline size_t rbi_off_at(const t_cm_rb *rb, size_t base, size_t off) {
	size_t pos = base + off;

	return rb->mirrored ? pos : rbi_wrap(rb, pos);
}
/**
 * Position of the off-th element counted from the output head.
 * \ingroup rb_internals
**/
static inline size_t rbi_head_off(const t_cm_rb *rb, size_t off) {
	return rbi_off_at(rb, rbi_opos_get(rb), off);
}
/** @} **/

#endif // !C_MINI__RB_INTERNAL

#endif // !C_MINI__RB

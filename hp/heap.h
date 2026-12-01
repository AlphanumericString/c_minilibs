#ifndef C_MINI__HP
#define C_MINI__HP

#include <stdbool.h>
#include <stddef.h>

#include "common_base/fptr.h"
#include "common_base/log.h"

#ifdef C_MINI__TESTS

#	define C_MINI__HP_LOG_SUCCESS C_MINI__LOG_SUCCESS
#	define C_MINI__HP_LOG_CLR     "Clear Heap"
#	define C_MINI__HP_LOG_STATUS  "Heap(%p), {nb:%zu, cap:%zu, sz:%zu}"
#	define C_MINI__HP_LOG_POP     "Pop (out:%p)\t" C_MINI__HP_LOG_STATUS
#	define C_MINI__HP_LOG_PUSH    "Push (elem:%p)\t" C_MINI__HP_LOG_STATUS
#	define C_MINI__HP_LOG_SWAP    "Swap (%zu, %zu)"

#	define C_MINI__HP_LOG_CB_FAIL                                             \
		C_MINI__LOG_F_PREFIX "Callback failed. (element %zu)"
#	define C_MINI__HP_LOG_EARG   C_MINI__LOG_EARG
#	define C_MINI__HP_LOG_EALLOC C_MINI__LOG_EALLOC

#endif // !C_MINI__TESTS

/**
 * \defgroup hp Heap
**/

/**
 * \defgroup hp_internals Heap internals
 * \brief sift and storage helpers, not part of the public API
**/

/**
 * \typedef t_cm_hp
 * \brief The heap structure is a representation of a heap, min or max depends
 * on the user's usage of said heap.
 * \param nb the number of elements currently present in the heap
 * \param capacity max number of elements in the heap
 * \param sz_e size of one element (the generic part of the storage)
 * \param elems reference to the elements as a raw byte buffer
 * \param cmp comparator function
 * \ingroup hp
**/
typedef struct s_cm_heap {
	size_t          nb;
	size_t          capacity;
	size_t          sz_e;
	void           *elems;
	t_cm_comparator cmp;
} t_cm_hp;

/**
 * \name Lifecycle
 * Create, initialize, copy, clear and release a heap.
 * @{
**/
/**
 * \brief allocate and initialize a heap with room for nb_elems elements
 * \ingroup hp
**/
t_cm_hp *hp_create(size_t nb_elems, size_t sz_elem, t_cm_comparator cmp);
/**
 * \brief initialize a caller-owned heap
 * \ingroup hp
**/
t_cm_hp *hp_init(t_cm_hp *hp, size_t nb_elems, size_t sz_elem,
                 t_cm_comparator cmp);

/**
 * \brief allocate a heap around a caller-owned array and heapify it
 * \ingroup hp
**/
t_cm_hp *hp_new_from_array(void *arr, size_t nb_elems, size_t sz_elem,
                           t_cm_comparator cmp);
/**
 * \brief initialize a caller-owned heap around an existing array
 * \ingroup hp
**/
t_cm_hp *hp_init_from_array(t_cm_hp *hp, void *arr, size_t nb_elems,
                            size_t sz_elem, t_cm_comparator cmp);

/**
 * \brief allocate a min-heap around a caller-owned array
 * \ingroup hp
**/
t_cm_hp *hp_min_new_from_array(void *arr, size_t nb_elems, size_t sz_elem,
                               t_cm_comparator cmp);
/**
 * \brief allocate a max-heap around a caller-owned array
 * \ingroup hp
**/
t_cm_hp *hp_max_new_from_array(void *arr, size_t nb_elems, size_t sz_elem,
                               t_cm_comparator cmp);
/**
 * \brief initialize a caller-owned min-heap around an existing array
 * \ingroup hp
**/
t_cm_hp *hp_min_init_from_array(t_cm_hp *hp, void *arr, size_t nb_elems,
                                size_t sz_elem, t_cm_comparator cmp);
/**
 * \brief initialize a caller-owned max-heap around an existing array
 * \ingroup hp
**/
t_cm_hp *hp_max_init_from_array(t_cm_hp *hp, void *arr, size_t nb_elems,
                                size_t sz_elem, t_cm_comparator cmp);

/**
 * \brief duplicate a heap into a newly allocated one
 * \ingroup hp
**/
t_cm_hp *hp_dup(const t_cm_hp *src);
/**
 * \brief duplicate a heap, keeping room for at least n elements
 * \ingroup hp
**/
t_cm_hp *hp_ndup(const t_cm_hp *src, size_t n);

/**
 * \brief release the heap's storage
 * \ingroup hp
**/
bool hp_delete(t_cm_hp *hp);
/**
 * \brief release the heap's storage and free the struct itself
 * \ingroup hp
**/
bool hp_free(t_cm_hp **hp);
/**
 * \brief remove every element from the heap
 * \ingroup hp
**/
bool hp_clear(t_cm_hp *hp);
/** @} **/

/**
 * \name State and capacity
 * Inspect the heap fill state and storage properties.
 * @{
**/
/**
 * \brief check whether the heap has no elements
 * \ingroup hp
**/
bool hp_is_empty(const t_cm_hp *hp);
/**
 * \brief check whether the heap has no free slot
 * \ingroup hp
**/
bool hp_is_full(const t_cm_hp *hp);
/**
 * \brief check that the heap is internally consistent
 * \ingroup hp
**/
bool hp_is_valid(const t_cm_hp *hp);
/**
 * \brief check that the heap verifies the min-heap ordering
 * \ingroup hp
**/
bool hp_min_is_valid(const t_cm_hp *hp);
/**
 * \brief check that the heap verifies the max-heap ordering
 * \ingroup hp
**/
bool hp_max_is_valid(const t_cm_hp *hp);

/**
 * \brief return the heap's comparator
 * \ingroup hp
**/
t_cm_comparator hp_get_cmp(const t_cm_hp *hp);
/**
 * \brief return the heap's element capacity
 * \ingroup hp
**/
size_t          hp_get_cap(const t_cm_hp *hp);
/**
 * \brief return the number of elements currently in the heap
 * \ingroup hp
**/
size_t          hp_get_current_size(const t_cm_hp *hp);
/**
 * \brief return the size of one element
 * \ingroup hp
**/
size_t          hp_get_elem_size(const t_cm_hp *hp);
/**
 * \brief return the raw backing array
 * \ingroup hp
**/
void           *hp_get_elems_array(const t_cm_hp *hp);
/** @} **/

/**
 * \name Element access
 * Inspect elements without consuming them.
 * @{
**/
/**
 * \brief return a pointer to the element at pos, or NULL when out of range
 * \ingroup hp
**/
void *hp_at(const t_cm_hp *hp, size_t pos);
/**
 * \brief return a pointer to the root element, or NULL when empty
 * \ingroup hp
**/
void *hp_peek(const t_cm_hp *h);
/** @} **/

/**
 * \name Producer side
 * Insert elements while preserving the heap ordering.
 * @{
**/
/**
 * \brief insert an element into a min-heap
 * \ingroup hp
**/
bool hp_min_push(t_cm_hp *h, const void *e);
/**
 * \brief insert an element into a max-heap
 * \ingroup hp
**/
bool hp_max_push(t_cm_hp *h, const void *e);
/** @} **/

/**
 * \name Consumer side
 * Remove or replace elements while preserving the heap ordering.
 * @{
**/
/**
 * \brief remove the root of a min-heap into out
 * \ingroup hp
**/
bool hp_min_pop(t_cm_hp *h, void *out);
/**
 * \brief remove the root of a max-heap into out
 * \ingroup hp
**/
bool hp_max_pop(t_cm_hp *h, void *out);

/**
 * \brief remove n elements from a min-heap into out
 * \ingroup hp
**/
bool hp_min_rm(t_cm_hp *h, size_t n, void *out);
/**
 * \brief remove n elements from a max-heap into out
 * \ingroup hp
**/
bool hp_max_rm(t_cm_hp *h, size_t n, void *out);

/**
 * \brief push then pop a min-heap in one operation
 * \ingroup hp
**/
bool hp_min_pushpop(t_cm_hp *h, const void *e, void *out);
/**
 * \brief push then pop a max-heap in one operation
 * \ingroup hp
**/
bool hp_max_pushpop(t_cm_hp *h, const void *e, void *out);
/**
 * \brief replace the min-heap root with e and return the old root in out
 * \ingroup hp
**/
bool hp_min_replace(t_cm_hp *h, const void *e, void *out);
/**
 * \brief replace the max-heap root with e and return the old root in out
 * \ingroup hp
**/
bool hp_max_replace(t_cm_hp *h, const void *e, void *out);
/** @} **/

/**
 * \name Iteration and callbacks
 * Walk the backing array and apply callbacks.
 * @{
**/
/**
 * \brief apply a callback to every element in array order
 * \ingroup hp
**/
bool hp_foreach(const t_cm_hp *h, t_cm_callback cb, void *u_arg);
/**
 * \brief apply an iterator callback to every element in array order
 * \ingroup hp
**/
bool hp_foreach_it(const t_cm_hp *h, t_cm_callback_it cb, void *u_arg);
/**
 * \brief apply a callback to every element in array order, visiting internal
 * nodes
 * \ingroup hp
**/
bool hp_foreach_in(const t_cm_hp *h, t_cm_callback cb, void *u_arg);
/**
 * \brief apply a callback to every element in pre-order
 * \ingroup hp
**/
bool hp_foreach_pre(const t_cm_hp *h, t_cm_callback cb, void *u_arg);
/**
 * \brief apply a callback to every element in post-order
 * \ingroup hp
**/
bool hp_foreach_post(const t_cm_hp *h, t_cm_callback cb, void *u_arg);

/**
 * \brief walk the heap from start to last
 * \ingroup hp
**/
bool  hp_iter(const t_cm_hp *h, size_t start, size_t last, void **it_val);
/**
 * \brief walk the heap backwards from last to start
 * \ingroup hp
**/
bool  hp_iter_rev(const t_cm_hp *h, size_t start, size_t last, void **it_val);
/**
 * \brief advance a raw iterator pointer by one element
 * \ingroup hp
**/
void *hp_it_advance(const t_cm_hp *h, void **it);
/**
 * \brief move a raw iterator pointer back by one element
 * \ingroup hp
**/
void *hp_it_back(const t_cm_hp *h, void **it);
/** @} **/

/**
 * \name Fold and reduce
 * Combine elements through a merger callback.
 * @{
**/
/**
 * \brief fold a merger over every element starting from start_val
 * \ingroup hp
**/
void *hp_fold(const t_cm_hp *h, t_cm_merger m, void *start_val);
/**
 * \brief reduce every element with a merger
 * \ingroup hp
**/
void *hp_reduce(const t_cm_hp *h, t_cm_merger m);
/** @} **/

/**
 * \name Search and map
 * Comparator lookups and transformed copies.
 * @{
**/
/**
 * \brief return a pointer to the first element matching the comparator
 * \ingroup hp
**/
void *hp_find(const t_cm_hp *h, t_cm_comparator c, void *u_data);
/**
 * \brief copy the first matching element into out_buffer
 * \ingroup hp
**/
bool  hp_find_get(const t_cm_hp *h, t_cm_comparator c, void *u_data,
                  void *out_buffer);

/**
 * \brief map every element through fn into a newly allocated pointer array
 * \ingroup hp
**/
void **hp_map(const t_cm_hp *h, t_cm_mapper fn);
/** @} **/

/**
 * \name Filter and heapify
 * Remove elements and restore the heap ordering.
 * @{
**/
/**
 * \brief keep only the elements accepted by the callback in a min-heap
 * \ingroup hp
**/
bool hp_min_filter(t_cm_hp *h, t_cm_callback keep, void *u_data,
                   t_cm_callback deletor);
/**
 * \brief keep only the elements accepted by the callback in a max-heap
 * \ingroup hp
**/
bool hp_max_filter(t_cm_hp *h, t_cm_callback keep, void *u_data,
                   t_cm_callback deletor);

/**
 * \brief restore the min-heap ordering of the whole array
 * \ingroup hp
**/
bool hp_min_heapify(t_cm_hp *h);
/**
 * \brief restore the max-heap ordering of the whole array
 * \ingroup hp
**/
bool hp_max_heapify(t_cm_hp *h);
/** @} **/

#ifdef C_MINI__HP_INTERNAL

/**
 * \name Internal heap helpers
 * Random access and sift helpers used by the heap implementation.
 * @{
**/
/**
 * \brief return a pointer to the element at idx in the backing array
 * \ingroup hp_internals
**/
void *hpi_elem_ptr(const t_cm_hp *h, size_t idx);

/**
 * \brief swap the elements at pos1 and pos2
 * \ingroup hp_internals
**/
void hpi_swap(const t_cm_hp *h, size_t pos1, size_t pos2);

/**
 * \brief move the element at idx up until the heap ordering holds
 * \ingroup hp_internals
**/
void hpi_sift_up(t_cm_hp *h, size_t idx, bool max);
/**
 * \brief move the element at idx down until the heap ordering holds
 * \ingroup hp_internals
**/
void hpi_sift_down(t_cm_hp *h, size_t idx, bool max);
/**
 * \brief restore the ordering of the whole array
 * \ingroup hp_internals
**/
void hpi_heapify(t_cm_hp *h, bool max);

/**
 * \brief replace the root element and restore the ordering
 * \ingroup hp_internals
**/
void hpi_replace_root(t_cm_hp *h, const void *e, void *out, bool max);
/** @} **/

#endif // !C_MINI__HP_INTERNAL

#endif // !C_MINI__HP

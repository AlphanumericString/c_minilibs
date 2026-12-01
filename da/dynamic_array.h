#ifndef C_MINI__DA
#define C_MINI__DA

#include <stdbool.h>
#include <stddef.h>

#include "common_base/log.h"
#ifdef C_MINI__TESTS

#	define C_MINI__DA_LOG_EARG     C_MINI__LOG_EARG
#	define C_MINI__DA_LOG_EALLOC   C_MINI__LOG_EALLOC
#	define C_MINI__DA_LOG_GETFAIL  C_MINI__LOG_F_PREFIX "get."
#	define C_MINI__DA_LOG_FINDFAIL C_MINI__LOG_F_PREFIX "find."

#	define C_MINI__DA_LOG_SUCCESS C_MINI__LOG_SUCCESS
#	define C_MINI__DA_LOG_SWAP    "Swap (nb:%zu, pos1:%zu, pos2:%zu)"
#	define C_MINI__DA_LOG_GROWTH  "Growth (arr:%p -> %p, cap:%zu -> %zu)"
#	define C_MINI__DA_LOG_RM      "Remove (pos:%zu, nb del:%zu, nb_e:%zu -> %zu)"

#endif // !C_MINI__TESTS

#include "common_base/fptr.h"

/**
 * \defgroup da Dynamic array
**/

/**
 * \typedef t_cm_da
 * \brief da struct represents a dynamic array
 * \param array pointer holder for the memory
 * \param nb_e number of elements currently present in the array
 * \param cap_e number of elements the memory can hold
 * \param sz_e size of one element (the generic part of the array)
 * \ingroup da
**/
typedef struct s_cm_dynamic_memory_array {
	void  *array;
	size_t nb_e;
	size_t cap_e;
	size_t sz_e;
} t_cm_da;

/**
 * \name Lifecycle
 * Create, initialize, copy, clear and release a dynamic array.
 * @{
**/
/**
 * \brief initialize a caller-owned empty array with the given element size
 * \ingroup da
**/
t_cm_da *da_init(t_cm_da *ret, size_t sz_elem);
/**
 * \brief initialize a caller-owned array with room for n elements
 * \ingroup da
**/
t_cm_da *da_ninit(t_cm_da *ret, size_t n, size_t sz_elem);
/**
 * \brief wrap a caller-owned storage buffer as a dynamic array
 * \ingroup da
**/
t_cm_da *da_from_array(t_cm_da *da, void *array, size_t nb_elem,
                       size_t sz_elem);
/**
 * \brief allocate and initialize an empty dynamic array
 * \ingroup da
**/
t_cm_da *da_new(size_t sz_elem);

/**
 * \brief duplicate a dynamic array by value
 * \ingroup da
**/
t_cm_da  da_dup(const t_cm_da *src);
/**
 * \brief duplicate the first n elements of a dynamic array
 * \ingroup da
**/
t_cm_da  da_ndup(const t_cm_da *src, size_t n);
/**
 * \brief copy src into a caller-owned dynamic array
 * \ingroup da
**/
t_cm_da *da_dup_to(t_cm_da *dst, const t_cm_da *src);
/**
 * \brief copy the first n elements of src into a caller-owned dynamic array
 * \ingroup da
**/
t_cm_da *da_ndup_to(t_cm_da *dst, size_t n, const t_cm_da *src);

/**
 * \brief remove every element from the array
 * \ingroup da
**/
void da_clr(t_cm_da *ret);

/**
 * \brief release the array's storage
 * \ingroup da
**/
void da_destroy(t_cm_da *ret);
/**
 * \brief release the array's storage and free the struct itself
 * \ingroup da
**/
void da_free(t_cm_da *ret);
/** @} **/

/**
 * \name Producer side
 * Append single elements or concatenate a raw buffer.
 * @{
**/
/**
 * \brief append one element, growing the array when needed
 * \ingroup da
**/
bool da_add(t_cm_da *da, const void *elem);
/**
 * \brief append one element, growing the array when needed
 * \ingroup da
**/
bool da_push(t_cm_da *da, const void *elem);
/**
 * \brief append nb_e elements from a raw buffer
 * \ingroup da
**/
bool da_cat_array(t_cm_da *da, const void *arr, size_t nb_e, size_t sz_e);
/** @} **/

/**
 * \name State and capacity
 * Inspect the size, endpoints and reserved capacity.
 * @{
**/
/**
 * \brief return the number of elements in the array
 * \ingroup da
**/
size_t da_size(const t_cm_da *da);
/**
 * \brief return the number of elements the array can hold
 * \ingroup da
**/
size_t da_capacity(const t_cm_da *da);
/**
 * \brief return a pointer to the first element, or NULL when empty
 * \ingroup da
**/
void  *da_front(const t_cm_da *da);
/**
 * \brief return a pointer to the last element, or NULL when empty
 * \ingroup da
**/
void  *da_back(const t_cm_da *da);
/**
 * \brief ensure the array can hold at least n elements
 * \ingroup da
**/
bool   da_reserve(t_cm_da *da, size_t n);
/**
 * \brief resize the array to n elements, filling new slots with fill
 * \ingroup da
**/
bool   da_resize(t_cm_da *da, size_t n, const void *fill);
/**
 * \brief insert one element at pos, shifting the following elements
 * \ingroup da
**/
bool   da_insert(t_cm_da *da, size_t pos, const void *elem);
/** @} **/

/**
 * \name Element access
 * Read, write and address elements by position.
 * @{
**/
/**
 * \brief return a pointer to the element at pos, or NULL when out of range
 * \ingroup da
**/
void *da_at(const t_cm_da *da, size_t pos);
/**
 * \brief copy the element at pos into elem, returning a status code
 * \ingroup da
**/
int   da_get(const t_cm_da *da, size_t pos, void *elem);
/**
 * \brief copy n elements starting at pos into out_buffer
 * \ingroup da
**/
int   da_nget(const t_cm_da *da, size_t n, size_t pos, void *out_buffer);
/**
 * \brief return the raw backing buffer
 * \ingroup da
**/
void *da_array(const t_cm_da *da);

/**
 * \brief overwrite the element at pos
 * \ingroup da
**/
bool da_set(const t_cm_da *da, size_t pos, const void *elem);
/**
 * \brief overwrite n elements starting at pos
 * \ingroup da
**/
bool da_nset(const t_cm_da *da, size_t n, size_t pos, const void *elems);
/** @} **/

/**
 * \name Removal
 * Erase by position with or without preserving order, and pop the tail.
 * @{
**/
/**
 * \brief remove the element at pos, shifting the following elements
 * \ingroup da
**/
bool da_erase(t_cm_da *da, size_t pos);
/**
 * \brief remove the element at pos, preserving the order of the others
 * \ingroup da
**/
bool da_rm_order(t_cm_da *da, size_t pos);
/**
 * \brief remove the elements in [start, end), preserving order
 * \ingroup da
**/
bool da_rms_order(t_cm_da *da, size_t start, size_t end);
/**
 * \brief remove the element at pos by moving the last element into its slot
 * \ingroup da
**/
bool da_rm(t_cm_da *da, size_t pos);
/**
 * \brief remove the elements in [start, end) by swapping with the tail
 * \ingroup da
**/
bool da_rms(t_cm_da *da, size_t start, size_t end);
/**
 * \brief remove and copy out the last element
 * \ingroup da
**/
bool da_pop(t_cm_da *da, void *out);
/** @} **/

/**
 * \name Swap
 * Exchange elements in place.
 * @{
**/
/**
 * \brief swap the elements at pos_a and pos_b
 * \ingroup da
**/
bool da_swap(const t_cm_da *da, size_t pos_a, size_t pos_b);
/**
 * \brief swap n elements starting at pos_a and pos_b
 * \ingroup da
**/
bool da_nswap(const t_cm_da *da, size_t n, size_t pos_a, size_t pos_b);
/** @} **/

/**
 * \name Growth and shrink
 * Control the backing capacity.
 * @{
**/
/**
 * \brief grow the array capacity by the default growth factor
 * \ingroup da
**/
bool da_grow(t_cm_da *da);
/**
 * \brief grow the array until it has the requested free slots
 * \ingroup da
**/
bool da_grow_for_size(t_cm_da *da, size_t minimal_free_slots);

/**
 * \brief shrink the capacity to fit the current number of elements
 * \ingroup da
**/
bool da_shrink(t_cm_da *da);
/**
 * \brief shrink the capacity to fit at least keep_n elements
 * \ingroup da
**/
bool da_shrink_min(t_cm_da *da, size_t keep_n);
/**
 * \brief shrink the capacity when the array is sparsely populated
 * \ingroup da
**/
bool da_shrink_auto(t_cm_da *da);
/** @} **/

/**
 * \name Copy and export
 * Copy the live elements out in order.
 * @{
**/
/**
 * \brief allocate and return a copy of the live elements
 * \ingroup da
**/
void *da_to_array(const t_cm_da *da);
/**
 * \brief copy the live elements into a caller-owned buffer
 * \ingroup da
**/
void *da_to_loc_array(const t_cm_da *da, void *arr);
/** @} **/

/**
 * \name Iteration
 * Pull and reverse iteration plus stateless single-step moves.
 * @{
**/
/**
 * \brief walk the array from start to last
 * \ingroup da
**/
bool  da_iter(const t_cm_da *da, size_t start, size_t last, void **it_val);
/**
 * \brief walk the array backwards from last to start
 * \ingroup da
**/
bool  da_iter_rev(const t_cm_da *da, size_t start, size_t last, void **it_val);
/**
 * \brief advance a raw iterator pointer by one element
 * \ingroup da
**/
void *da_it_advance(const t_cm_da *da, void **it);
/**
 * \brief move a raw iterator pointer back by one element
 * \ingroup da
**/
void *da_it_back(const t_cm_da *da, void **it);
/** @} **/

/**
 * \name Callback algorithms
 * Apply callbacks, fold and reduce over the live elements.
 * @{
**/
/**
 * \brief apply a callback to every element
 * \ingroup da
**/
void *da_apply(const t_cm_da *da, t_cm_callback cb, void *u_data);
/**
 * \brief apply a callback to the first n elements
 * \ingroup da
**/
void *da_napply(const t_cm_da *da, size_t n, t_cm_callback c, void *u_data);
/**
 * \brief apply an iterator callback to every element
 * \ingroup da
**/
void *da_apply_it(const t_cm_da *da, t_cm_callback_it func, void *u_val);
/**
 * \brief apply an iterator callback to the first n elements
 * \ingroup da
**/
void *da_napply_it(const t_cm_da *da, size_t n, t_cm_callback_it func,
                   void *u_val);
/**
 * \brief apply an iterator callback over [start, end)
 * \ingroup da
**/
void *da_apply_range(const t_cm_da *da, size_t start, size_t end,
                     t_cm_callback_it func, void *u_val);

/**
 * \brief fold a merger over every element starting from u_start_val
 * \ingroup da
**/
void *da_fold(const t_cm_da *da, t_cm_merger c, void *u_start_val);
/**
 * \brief fold a merger over the first n elements
 * \ingroup da
**/
void *da_nfold(const t_cm_da *da, size_t n, t_cm_merger c, void *u_start_val);
/**
 * \brief reduce every element with a merger
 * \ingroup da
**/
void *da_reduce(const t_cm_da *da, t_cm_merger m);
/**
 * \brief reduce the first n elements with a merger
 * \ingroup da
**/
void *da_nreduce(const t_cm_da *da, size_t n, t_cm_merger m);
/** @} **/

/**
 * \name Map and filter
 * Build a transformed copy or remove elements in place.
 * @{
**/
/**
 * \brief map every element through fn into a new dynamic array
 * \ingroup da
**/
t_cm_da da_map(const t_cm_da *da, t_cm_mapper fn, size_t out_elem_size);
/**
 * \brief map the first n elements through fn into a new dynamic array
 * \ingroup da
**/
t_cm_da da_nmap(const t_cm_da *da, size_t n, t_cm_mapper fn,
                size_t out_elem_size);

/**
 * \brief keep only the elements accepted by the callback
 * \ingroup da
**/
bool da_filter(t_cm_da *da, t_cm_callback c, void *u_data,
               t_cm_callback deletor);
/**
 * \brief keep only the first n elements accepted by the callback
 * \ingroup da
**/
bool da_nfilter(t_cm_da *da, size_t n, t_cm_callback c, void *u_data,
                t_cm_callback deletor);
/**
 * \brief remove the elements accepted by the callback
 * \ingroup da
**/
bool da_filter_out(t_cm_da *da, t_cm_callback c, void *u_data,
                   t_cm_callback deletor);
/**
 * \brief remove the first n elements accepted by the callback
 * \ingroup da
**/
bool da_nfilter_out(t_cm_da *da, size_t n, t_cm_callback c, void *u_data,
                    t_cm_callback deletor);

/**
 * \brief drop the first n elements, calling deletor on each
 * \ingroup da
**/
bool da_advance(t_cm_da *da, size_t n, t_cm_callback deletor, void *u_data);
/** @} **/

/**
 * \name Reordering
 * Reverse elements in place.
 * @{
**/
/**
 * \brief reverse the whole array in place
 * \ingroup da
**/
void da_reverse(const t_cm_da *da);
/**
 * \brief reverse the first n elements in place
 * \ingroup da
**/
void da_nreverse(const t_cm_da *da, size_t n);
/**
 * \brief reverse the last n elements in place
 * \ingroup da
**/
void da_b_nreverse(const t_cm_da *da, size_t n);
/** @} **/

/**
 * \name Search and sorting
 * Comparator lookups and in-place sorts.
 * @{
**/
/**
 * \brief return a pointer to the first element matching the comparator
 * \ingroup da
**/
void *da_find(const t_cm_da *da, t_cm_comparator c, void *u_data);
/**
 * \brief return a pointer to the first of n elements matching the comparator
 * \ingroup da
**/
void *da_nfind(const t_cm_da *da, size_t n, t_cm_comparator c, void *u_data);
/**
 * \brief copy the first matching element into out_buffer
 * \ingroup da
**/
bool  da_find_get(const t_cm_da *da, t_cm_comparator c, void *u_data,
                  void *out_buffer);

/**
 * \brief sort the whole array in place
 * \ingroup da
**/
bool da_sort(t_cm_da *da, t_cm_comparator c);
/**
 * \brief sort the first n elements in place
 * \ingroup da
**/
bool da_nsort(t_cm_da *da, size_t n, t_cm_comparator c);
/** @} **/

/**
 * \name Predicates
 * Validate the array and query its fill state.
 * @{
**/
/**
 * \brief check that the array is internally consistent
 * \ingroup da
**/
bool da_is_valid(const t_cm_da *da);
/**
 * \brief check that the array pointer is not NULL
 * \ingroup da
**/
bool da_is_not_null(const t_cm_da *da);
/**
 * \brief check whether the array has no elements
 * \ingroup da
**/
bool da_is_empty(const t_cm_da *da);
/**
 * \brief check whether the array has no free slot
 * \ingroup da
**/
bool da_is_full(const t_cm_da *da);
/** @} **/

#define C_MINI__DA_SZ_ELEM_DFLT 1024
#define C_MINI__DA_NB_ELEM_DFLT 4
#define C_MINI__DA_GROWTH       1.5
/*
 * Define C_MINI__DA_AUTO_SHRINK to make the removal paths (da_rm*, da_pop and
 * da_filter*) halve the capacity whenever the array becomes at most 25% full.
 */
// #define C_MINI__DA_AUTO_SHRINK

#endif // !C_MINI__DA

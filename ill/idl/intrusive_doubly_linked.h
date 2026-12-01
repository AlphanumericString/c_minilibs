#ifndef C_MINI__IDL
#define C_MINI__IDL

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "common_base/log.h"
#ifdef C_MINI__TESTS

#	define C_MINI__IDL_LOG_ECB     C_MINI__LOG_F_PREFIX "Callback Fail."
#	define C_MINI__IDL_LOG_EARG    C_MINI__LOG_EARG
#	define C_MINI__IDL_LOG_EALLOC  C_MINI__LOG_EALLOC
#	define C_MINI__IDL_LOG_FAIL    C_MINI__LOG_FAIL
#	define C_MINI__IDL_LOG_SUCCESS C_MINI__LOG_SUCCESS

#	define C_MINI__IDL_CHECK_STRICT

#endif // !C_MINI__TESTS

#include "common_base/fptr.h"

/**
 * \defgroup idl Intrusive Doubly-linked Lists
**/

/**
 * \defgroup idl_internals Intrusive Doubly-linked List internals
 * \brief low-level tail-aware helpers, not part of the public API
**/

/* ************************************************************************** */
/* api shape                                                                  */
/*                                                                            */
/* description:                                                               */
/* the default api is element centric: functions take and return the user     */
/* payload (the struct that embeds a t_cm_idl) plus the offset of the node    */
/* inside that payload. the low level api keeps working on nodes and is       */
/* exposed under the _node suffix, it is the escape hatch for mixed payload   */
/* types or manual node management.                                           */
/*                                                                            */
/* the head pointer is an opaque list handle: read only traversals take a     */
/* const head, structural mutations that may replace the first node take      */
/* a t_cm_idl **head. the node version of a function is named _node, so       */
/* idl_push() takes an element while idl_push_node() takes a node.            */
/*                                                                            */
/* element helpers that build a list from several payloads assume every       */
/* payload in the chain uses the same offset. use the _node variants when     */
/* offsets differ.                                                            */
/*                                                                            */
/* nodes passed to insert helpers must be isolated (idl_is_isolated()).       */
/* inserting an already linked node, or an anchor equal to the inserted       */
/* node, is not detected and can create cycles.                               */
/*                                                                            */
/* idl_find_prev()/idl_get_prev() return NULL both when the target is the     */
/* head (no predecessor) and when it is not found; use idl_find() first to    */
/* distinguish the two cases.                                                 */
/*                                                                            */
/* idl_iter() keeps the current element in *iter and uses the offset of the   */
/* current element to step forward. idl_advance_it() is the stateless         */
/* equivalent of "it++": it takes the current element and returns the next    */
/* one. mixing the two is just a manual skip of one element.                  */
/*                                                                            */
/* idl_iter_range() and idl_apply_range() take an exclusive end element; a    */
/* NULL end means the tail. idl_iter_rev() walks from the tail through prev   */
/* links. idl_move() splices an inclusive [first, last] range to the tail of  */
/* the destination list. idl_concat() appends a second list to the first,     */
/* while idl_merge() aliases idl_sorted_merge().                              */
/*                                                                            */
/* mixed node offsets are supported by the iterators. validate does not       */
/* reject them: it checks head/tail isolation, prev/next agreement and that   */
/* the chain terminates.                                                      */
/*                                                                            */
/* the circular list api is exposed under the idl_circ_ prefix. a circular    */
/* list has no NULL terminator: head is the first node, head->prev is the     */
/* last node and the last node's next is head. empty lists are NULL.          */
/* circular functions assume a valid ring and do not run O(n) validation;     */
/* do not pass a circular list to the non-circular api.                       */
/* ************************************************************************** */

/**
 * \typedef t_cm_idl
 * \brief t_cm_idl struct represents an intrusive doubly linked list node
 * \param offset offset of the node in the element
 * \param next pointer to the next node
 * \param prev pointer to the previous node
 * \ingroup idl
**/
typedef struct s_cm_idl {
	struct s_cm_idl *prev;
	struct s_cm_idl *next;
	size_t           offset;
} t_cm_idl;

/**
 * \name Lifecycle
 * Initialize nodes and copy whole lists.
 * @{
**/
/**
 * \brief initialize the intrusive node embedded in elem
 * \ingroup idl
**/
void  idl_init(const void *elem, size_t offset);
/**
 * \brief initialize a standalone node with the given payload offset
 * \ingroup idl
**/
void  idl_init_node(t_cm_idl *node, size_t offset);
/**
 * \brief duplicate a whole list through a duplicator
 * \ingroup idl
**/
void *idl_copy(const t_cm_idl *head, t_cm_duplicator d, t_cm_dtor dtor);
/** @} **/

/**
 * \name Element and node conversion
 * Move between payload pointers and intrusive node pointers.
 * @{
**/
/**
 * \brief return the payload pointer that embeds node
 * \ingroup idl
**/
void     *idl_ntoe(const t_cm_idl *node);
/**
 * \brief return the node embedded in a payload pointer
 * \ingroup idl
**/
t_cm_idl *idl_eton(const void *e, size_t offset);
/** @} **/

/**
 * \name Predicates
 * Validate nodes and query list properties.
 * @{
**/
/**
 * \brief check whether an element's node is isolated
 * \ingroup idl
**/
bool idl_is_isolated(const void *elem, size_t offset);
/**
 * \brief check whether a node is isolated
 * \ingroup idl
**/
bool idl_is_isolated_node(const t_cm_idl *node);
/**
 * \brief check whether a list is circular
 * \ingroup idl
**/
bool idl_is_circular(const t_cm_idl *head);
/**
 * \brief check whether a list is sorted according to the comparator
 * \ingroup idl
**/
bool idl_is_sorted(const t_cm_idl *head, t_cm_comparator comparator);
/**
 * \brief check whether a list is empty
 * \ingroup idl
**/
bool idl_is_empty(const t_cm_idl *head);
/**
 * \brief check whether any element matches the callback
 * \ingroup idl
**/
bool idl_has(const t_cm_idl *head, t_cm_callback matcher, void *arg);
/**
 * \brief check the internal consistency of a list
 * \ingroup idl
**/
bool idl_validate(const t_cm_idl *head);
/** @} **/

/**
 * \name Producer side
 * Push, append, prepend and move nodes or payloads.
 * @{
**/
/**
 * \brief push an element at the head of the list
 * \ingroup idl
**/
void     *idl_push(t_cm_idl **head, const void *elem, size_t offset);
/**
 * \brief push a node at the head of the list
 * \ingroup idl
**/
t_cm_idl *idl_push_node(t_cm_idl **head, t_cm_idl *node);
/**
 * \brief push a chain of elements at the head of the list
 * \ingroup idl
**/
void     *idl_npush(t_cm_idl **head, const void *elems, size_t offset);
/**
 * \brief push a chain of nodes at the head of the list
 * \ingroup idl
**/
t_cm_idl *idl_npush_node(t_cm_idl **head, t_cm_idl *nodes);
/**
 * \brief append an element at the tail of the list
 * \ingroup idl
**/
void     *idl_push_back(t_cm_idl **head, const void *elem, size_t offset);
/**
 * \brief append a node at the tail of the list
 * \ingroup idl
**/
t_cm_idl *idl_push_back_node(t_cm_idl **head, t_cm_idl *node);

/**
 * \brief insert an element after an anchor element
 * \ingroup idl
**/
void idl_append(const void *anchor_elem, const void *elem, size_t offset);
/**
 * \brief insert a node after an anchor node
 * \ingroup idl
**/
void idl_append_node(t_cm_idl *anchor, t_cm_idl *node);
/**
 * \brief insert a chain of elements after an anchor element
 * \ingroup idl
**/
void idl_nappend(const void *anchor_elem, const void *elems, size_t offset);
/**
 * \brief insert a chain of nodes after an anchor node
 * \ingroup idl
**/
void idl_nappend_node(t_cm_idl *anchor, t_cm_idl *nodes);

/**
 * \brief insert an element before an anchor element
 * \ingroup idl
**/
void idl_prepend(const void *anchor_elem, const void *elem, size_t offset);
/**
 * \brief insert a node before an anchor node
 * \ingroup idl
**/
void idl_prepend_node(t_cm_idl *anchor, t_cm_idl *node);
/**
 * \brief insert a chain of elements before an anchor element
 * \ingroup idl
**/
void idl_nprepend(const void *anchor_elem, const void *elems, size_t offset);
/**
 * \brief insert a chain of nodes before an anchor node
 * \ingroup idl
**/
void idl_nprepend_node(t_cm_idl *anchor, t_cm_idl *nodes);

/**
 * \brief move the inclusive [first, last] element range to the tail of to
 * \ingroup idl
**/
bool idl_move(t_cm_idl **from, t_cm_idl **to, const void *first,
              const void *last, size_t offset);
/**
 * \brief move the inclusive [first, last] node range to the tail of to
 * \ingroup idl
**/
bool idl_move_node(t_cm_idl **from, t_cm_idl **to, t_cm_idl *first,
                   t_cm_idl *last);
/** @} **/

/**
 * \name Consumer side
 * Pop, remove and clear elements.
 * @{
**/
/**
 * \brief pop the head element
 * \ingroup idl
**/
void     *idl_pop(t_cm_idl **head);
/**
 * \brief pop the head node
 * \ingroup idl
**/
t_cm_idl *idl_pop_node(t_cm_idl **head);
/**
 * \brief pop the tail element
 * \ingroup idl
**/
void     *idl_pop_back(t_cm_idl **head);
/**
 * \brief pop the tail node
 * \ingroup idl
**/
t_cm_idl *idl_pop_back_node(t_cm_idl **head);

/**
 * \brief remove and return the element after prev_elem
 * \ingroup idl
**/
void     *idl_remove_after(const void *prev_elem, size_t offset);
/**
 * \brief remove and return the node after prev
 * \ingroup idl
**/
t_cm_idl *idl_remove_after_node(t_cm_idl *prev);
/**
 * \brief remove the matching element from the list
 * \ingroup idl
**/
bool      idl_remove(t_cm_idl **head, const void *elem, size_t offset);
/**
 * \brief remove a node from the list
 * \ingroup idl
**/
bool      idl_remove_node(t_cm_idl **head, t_cm_idl *target);
/**
 * \brief clear the list, calling dtor on every removed element
 * \ingroup idl
**/
void      idl_clear(t_cm_idl **head, t_cm_dtor dtor);
/** @} **/

/**
 * \name Access and search
 * Find nodes and payloads by position, value or comparator.
 * @{
**/
/**
 * \brief return the element preceding the matching one
 * \ingroup idl
**/
void     *idl_find_prev(const t_cm_idl *head, const void *elem, size_t offset);
/**
 * \brief return the node preceding the matching node
 * \ingroup idl
**/
t_cm_idl *idl_find_prev_node(const t_cm_idl *head, const t_cm_idl *target);
/**
 * \brief return the first element matching the key
 * \ingroup idl
**/
void     *idl_find(const t_cm_idl *head, const void *elem, size_t offset);
/**
 * \brief return the first node matching the key node
 * \ingroup idl
**/
t_cm_idl *idl_find_node(const t_cm_idl *head, const t_cm_idl *target);
/**
 * \brief return the element preceding the first comparator match
 * \ingroup idl
**/
void *idl_get_prev(const t_cm_idl *head, t_cm_comparator c, const void *arg);
/**
 * \brief return the node preceding the first comparator match
 * \ingroup idl
**/
t_cm_idl *idl_get_prev_node(const t_cm_idl *head, t_cm_comparator c,
                            const void *arg);
/**
 * \brief return the first element matching the comparator
 * \ingroup idl
**/
void     *idl_get(const t_cm_idl *head, t_cm_comparator c, const void *arg);
/**
 * \brief return the first node matching the comparator
 * \ingroup idl
**/
t_cm_idl *idl_get_node(const t_cm_idl *head, t_cm_comparator c,
                       const void *arg);
/**
 * \brief return the tail element of the list containing elem
 * \ingroup idl
**/
void     *idl_get_tail(const void *elem, size_t offset);
/**
 * \brief return the tail node of the list containing node
 * \ingroup idl
**/
t_cm_idl *idl_get_tail_node(const t_cm_idl *node);
/**
 * \brief return the head element of the list containing elem
 * \ingroup idl
**/
void     *idl_get_head(const void *elem, size_t offset);
/**
 * \brief return the head node of the list containing node
 * \ingroup idl
**/
t_cm_idl *idl_get_head_node(const t_cm_idl *node);

/**
 * \brief return the element with the minimum comparator value
 * \ingroup idl
**/
void     *idl_get_min(const t_cm_idl *head, t_cm_comparator c);
/**
 * \brief return the node with the minimum comparator value
 * \ingroup idl
**/
t_cm_idl *idl_get_min_node(const t_cm_idl *head, t_cm_comparator c);
/**
 * \brief return the element with the maximum comparator value
 * \ingroup idl
**/
void     *idl_get_max(const t_cm_idl *head, t_cm_comparator c);
/**
 * \brief return the node with the maximum comparator value
 * \ingroup idl
**/
t_cm_idl *idl_get_max_node(const t_cm_idl *head, t_cm_comparator c);
/**
 * \brief return the element at index k
 * \ingroup idl
**/
void     *idl_get_kth(const t_cm_idl *head, size_t k);
/**
 * \brief return the node at index k
 * \ingroup idl
**/
t_cm_idl *idl_get_kth_node(const t_cm_idl *head, size_t k);
/** @} **/

/**
 * \name State and length
 * Measure and count list elements.
 * @{
**/
/**
 * \brief return the number of elements in the list
 * \ingroup idl
**/
size_t idl_length(const t_cm_idl *head);
/**
 * \brief return min(n, number of elements) in the list
 * \ingroup idl
**/
size_t idl_nlength(const t_cm_idl *head, size_t n);
/**
 * \brief return the number of elements matching the callback
 * \ingroup idl
**/
size_t idl_match_nb(const t_cm_idl *head, t_cm_callback matcher, void *arg);
/** @} **/

/**
 * \name Callback algorithms
 * Apply callbacks, fold and reduce over the list.
 * @{
**/
/**
 * \brief apply a callback to every element
 * \ingroup idl
**/
void *idl_apply(const t_cm_idl *head, t_cm_callback c, void *u_data);
/**
 * \brief apply a callback to the first n elements
 * \ingroup idl
**/
void *idl_napply(const t_cm_idl *head, size_t n, t_cm_callback c, void *u_data);
/**
 * \brief apply an iterator callback to every element
 * \ingroup idl
**/
void *idl_apply_it(const t_cm_idl *head, t_cm_callback_it func, void *u_data);
/**
 * \brief apply an iterator callback to the first n elements
 * \ingroup idl
**/
void *idl_napply_it(const t_cm_idl *head, size_t n, t_cm_callback_it func,
                    void *u_data);
/**
 * \brief apply a callback over [head_elem, end_elem)
 * \ingroup idl
**/
void *idl_apply_range(const void *head_elem, const void *end_elem,
                      t_cm_callback c, void *u_data, size_t offset);

/**
 * \brief fold a merger over every element starting from u_start
 * \ingroup idl
**/
void *idl_fold(const t_cm_idl *head, t_cm_merger m, void *u_start);
/**
 * \brief fold a merger over the first n elements
 * \ingroup idl
**/
void *idl_nfold(const t_cm_idl *head, size_t n, t_cm_merger m, void *u_start);
/**
 * \brief reduce every element with a merger
 * \ingroup idl
**/
void *idl_reduce(const t_cm_idl *head, t_cm_merger m, size_t elem_size);
/**
 * \brief reduce the first n elements with a merger
 * \ingroup idl
**/
void *idl_nreduce(const t_cm_idl *head, size_t n, t_cm_merger m,
                  size_t elem_size);
/** @} **/

/**
 * \name Iteration
 * Forward, ranged and reverse iteration plus single-step moves.
 * @{
**/
/**
 * \brief walk the list forward
 * \ingroup idl
**/
bool  idl_iter(const t_cm_idl *head, void **iter, size_t offset);
/**
 * \brief walk the list from head_elem up to end_elem
 * \ingroup idl
**/
bool  idl_iter_range(const void *head_elem, const void *end_elem, void **iter,
                     size_t offset);
/**
 * \brief walk the list backwards from head_elem
 * \ingroup idl
**/
bool  idl_iter_rev(const void *head_elem, void **iter, size_t offset);
/**
 * \brief return the element following e
 * \ingroup idl
**/
void *idl_advance_it(const void *e, size_t offset);
/**
 * \brief return the node following it
 * \ingroup idl
**/
t_cm_idl *idl_advance_it_node(const t_cm_idl *it);
/**
 * \brief return the element preceding e
 * \ingroup idl
**/
void     *idl_recede_it(const void *e, size_t offset);
/**
 * \brief return the node preceding it
 * \ingroup idl
**/
t_cm_idl *idl_recede_it_node(const t_cm_idl *it);
/** @} **/

/**
 * \name Reordering and concatenation
 * Reverse, sort, merge and concatenate lists.
 * @{
**/
/**
 * \brief reverse the list in place
 * \ingroup idl
**/
void      idl_reverse(t_cm_idl **head);
/**
 * \brief merge two sorted lists into one sorted list
 * \ingroup idl
**/
t_cm_idl *idl_sorted_merge(t_cm_idl *list1, t_cm_idl *list2,
                           t_cm_comparator comp);
/**
 * \brief alias for idl_sorted_merge
 * \ingroup idl
**/
t_cm_idl *idl_merge(t_cm_idl *list1, t_cm_idl *list2, t_cm_comparator comp);
/**
 * \brief sort the list in place
 * \ingroup idl
**/
void      idl_sort(t_cm_idl **head, t_cm_comparator comp);

/**
 * \brief append list2 to list1 and return the resulting head
 * \ingroup idl
**/
void     *idl_concat(const void *list1, const void *list2, size_t offset);
/**
 * \brief append list2 to list1 and return the resulting node head
 * \ingroup idl
**/
t_cm_idl *idl_concat_node(t_cm_idl *list1, t_cm_idl *list2);
/** @} **/

/**
 * \name Filter and unique
 * Partition the list or drop duplicate neighbours.
 * @{
**/
/**
 * \brief move elements accepted by the callback into filtered
 * \ingroup idl
**/
size_t idl_filter(t_cm_idl **head, t_cm_callback cb, void *arg,
                  t_cm_idl **filtered);
/**
 * \brief move elements rejected by the callback into filtered
 * \ingroup idl
**/
size_t idl_filter_out(t_cm_idl **head, t_cm_callback cb, void *arg,
                      t_cm_idl **filtered);
/**
 * \brief move the first n accepted elements into filtered
 * \ingroup idl
**/
size_t idl_nfilter(t_cm_idl **head, size_t n, t_cm_callback cb, void *arg,
                   t_cm_idl **filtered);
/**
 * \brief move the first n rejected elements into filtered
 * \ingroup idl
**/
size_t idl_nfilter_out(t_cm_idl **head, size_t n, t_cm_callback cb, void *arg,
                       t_cm_idl **filtered);
/**
 * \brief filter the list and destroy the removed elements
 * \ingroup idl
**/
size_t idl_filter_dt(t_cm_idl **head, t_cm_callback cb, void *arg, t_cm_dtor d);
/**
 * \brief drop consecutive duplicate elements
 * \ingroup idl
**/
void   idl_unique(t_cm_idl *head, t_cm_comparator c, t_cm_dtor d);
/** @} **/

/**
 * \name Circular API
 * Operations on lists whose last node links back to the head.
 * \note head is the first node and head->prev is the last node. The handle is
 * not a sentinel; it is a real payload node.
 * @{
**/
/**
 * \brief return the number of elements in a circular list
 * \ingroup idl
**/
size_t    idl_circ_length(const t_cm_idl *head);
/**
 * \brief return the head node of a circular list
 * \ingroup idl
**/
t_cm_idl *idl_circ_get_head_node(const t_cm_idl *head);
/**
 * \brief return the head element of a circular list
 * \ingroup idl
**/
void     *idl_circ_get_head(const void *head_elem, size_t offset);
/**
 * \brief return the tail node of a circular list
 * \ingroup idl
**/
t_cm_idl *idl_circ_get_tail_node(const t_cm_idl *head);
/**
 * \brief return the tail element of a circular list
 * \ingroup idl
**/
void     *idl_circ_get_tail(const void *head_elem, size_t offset);

/**
 * \brief push a node at the front of a circular list
 * \ingroup idl
**/
t_cm_idl *idl_circ_push_node(t_cm_idl **head, t_cm_idl *node);
/**
 * \brief push an element at the front of a circular list
 * \ingroup idl
**/
void     *idl_circ_push(t_cm_idl **head, const void *elem, size_t offset);
/**
 * \brief push a node at the back of a circular list
 * \ingroup idl
**/
t_cm_idl *idl_circ_push_back_node(t_cm_idl **head, t_cm_idl *node);
/**
 * \brief push an element at the back of a circular list
 * \ingroup idl
**/
void     *idl_circ_push_back(t_cm_idl **head, const void *elem, size_t offset);
/**
 * \brief pop the front node of a circular list
 * \ingroup idl
**/
t_cm_idl *idl_circ_pop_node(t_cm_idl **head);
/**
 * \brief pop the front element of a circular list
 * \ingroup idl
**/
void     *idl_circ_pop(t_cm_idl **head);
/**
 * \brief pop the back node of a circular list
 * \ingroup idl
**/
t_cm_idl *idl_circ_pop_back_node(t_cm_idl **head);
/**
 * \brief pop the back element of a circular list
 * \ingroup idl
**/
void     *idl_circ_pop_back(t_cm_idl **head);

/**
 * \brief concatenate two circular lists and return the resulting node head
 * \ingroup idl
**/
t_cm_idl *idl_circ_concat_node(t_cm_idl *list1, t_cm_idl *list2);
/**
 * \brief concatenate two circular lists and return the resulting head element
 * \ingroup idl
**/
void     *idl_circ_concat(const void *list1, const void *list2, size_t offset);

/**
 * \brief remove a node from a circular list
 * \ingroup idl
**/
bool idl_circ_remove_node(t_cm_idl **head, t_cm_idl *target);
/**
 * \brief remove an element from a circular list
 * \ingroup idl
**/
bool idl_circ_remove(t_cm_idl **head, const void *elem, size_t offset);
/**
 * \brief clear a circular list, calling dtor on every removed element
 * \ingroup idl
**/
void idl_circ_clear(t_cm_idl **head, t_cm_dtor dtor);

/**
 * \brief apply a callback to every element of a circular list
 * \ingroup idl
**/
void *idl_circ_foreach(const t_cm_idl *head, t_cm_callback c, void *u_data);
/**
 * \brief apply a callback in reverse order over a circular list
 * \ingroup idl
**/
void *idl_circ_foreach_rev(const t_cm_idl *head, t_cm_callback c, void *u_data);
/**
 * \brief walk a circular list forward
 * \ingroup idl
**/
bool  idl_circ_iter(const t_cm_idl *head, void **iter, size_t offset);
/**
 * \brief walk a circular list backwards
 * \ingroup idl
**/
bool  idl_circ_iter_rev(const t_cm_idl *head, void **iter, size_t offset);
/** @} **/

#ifdef C_MINI__IDL_INTERNAL

/**
 * \name Internal tail-aware helpers
 * Low-level helpers that operate on explicit head and tail pointers.
 * @{
**/
/**
 * \brief append a node using explicit head and tail pointers
 * \ingroup idl_internals
**/
t_cm_idl *idli_push_back_node(t_cm_idl **head, t_cm_idl **tail, t_cm_idl *node);
/**
 * \brief pop the tail node using explicit head and tail pointers
 * \ingroup idl_internals
**/
t_cm_idl *idli_pop_back_node(t_cm_idl **head, t_cm_idl **tail);
/**
 * \brief concatenate two lists using explicit head and tail pointers
 * \ingroup idl_internals
**/
t_cm_idl *idli_concat_node(t_cm_idl **h1, t_cm_idl **t1, t_cm_idl **h2,
                           t_cm_idl **t2);
/**
 * \brief remove a node using explicit head and tail pointers
 * \ingroup idl_internals
**/
t_cm_idl *idli_remove_node(t_cm_idl **head, t_cm_idl **tail, t_cm_idl *target);
/** @} **/

#endif // !C_MINI__IDL_INTERNAL

#endif // !C_MINI__IDL

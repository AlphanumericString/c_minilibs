#ifndef C_MINI__ILL
#define C_MINI__ILL

#include <stdbool.h>
#include <stddef.h>

#include "common_base/log.h"
#ifdef C_MINI__TESTS

#	define C_MINI__ILL_LOG_ECB    C_MINI__LOG_F_PREFIX "Callback failed."
#	define C_MINI__ILL_LOG_EARG   C_MINI__LOG_EARG
#	define C_MINI__ILL_LOG_EALLOC C_MINI__LOG_EALLOC
#	define C_MINI__ILL_LOG_FAIL   C_MINI__LOG_FAIL

#	define C_MINI__ILL_LOG_SUCCESS C_MINI__LOG_SUCCESS

#endif // !C_MINI__TESTS

#include "common_base/fptr.h"

/**
 * \defgroup ill Intrusive Linked List
**/

/**
 * \defgroup ill_internals Intrusive Linked List internals
 * \brief low-level tail-aware helpers, not part of the public API
**/

/* ************************************************************************* */
/* api shape                                                                 */
/*                                                                           */
/* description:                                                              */
/* the default api is element centric: functions take and return the user    */
/* payload (the struct that embeds a t_cm_ill) plus the offset of the node   */
/* inside that payload. the low level api keeps working on nodes and is      */
/* exposed under the _node suffix, it is the escape hatch for mixed payload  */
/* types or manual node management.                                          */
/*                                                                           */
/* the head pointer is an opaque list handle: read only traversals take a    */
/* const head, structural mutations that may replace the first node take     */
/* a t_cm_ill **head. the node version of a function is named _node, so      */
/* ill_push() takes an element while ill_push_node() takes a node.           */
/*                                                                           */
/* element helpers that build a list from several payloads assume every      */
/* payload in the chain uses the same offset. use the _node variants when    */
/* offsets differ.                                                           */
/*                                                                           */
/* nodes passed to insert helpers must be isolated (ill_is_isolated()).      */
/* inserting an already linked node, or an anchor equal to the inserted      */
/* node, is not detected and can create cycles.                              */
/*                                                                           */
/* ill_find_prev()/ill_get_prev() return NULL both when the target is the    */
/* head (no predecessor) and when it is not found; use ill_find() first to   */
/* distinguish the two cases.                                                */
/*                                                                           */
/* ill_iter() keeps the current element in *iter and uses the offset of the  */
/* current element to step forward. ill_advance_it() is the stateless        */
/* equivalent of "it++": it takes the current element and returns the next   */
/* one. mixing the two is just a manual skip of one element.                 */
/*                                                                           */
/* ill_iter_range() and ill_apply_range() take an exclusive end element; a   */
/* NULL end means the tail. ill_move() splices an inclusive [first, last]    */
/* range to the tail of the destination list. ill_concat() appends a second  */
/* list to the first, while ill_merge() aliases ill_sorted_merge().          */
/*                                                                           */
/* mixed node offsets are supported by the iterators. validate does not      */
/* reject them: it only checks that the chain terminates.                    */
/*                                                                           */
/* the circular list api is exposed under the ill_circ_ prefix. a circular   */
/* list has no NULL terminator: the head argument is the last node and       */
/* head->next is the first node, so push at both ends and pop from the front */
/* are O(1); pop_back/remove need the predecessor and are O(n). empty lists  */
/* are NULL. circular functions assume a valid ring and do not run O(n)      */
/* validation; do not pass a circular list to the non-circular api.          */
/* ************************************************************************* */

/**
 * \typedef t_cm_ill
 * \brief the t_cm_ill struct represents an intrusive singly linked list node
 * \param offset offset of the node in the element
 * \param next pointer to the next node
 * \ingroup ill
**/
typedef struct s_cm_ill {
	size_t           offset;
	struct s_cm_ill *next;
} t_cm_ill;

/**
 * \name Lifecycle
 * Initialize nodes and copy whole lists.
 * @{
**/
/**
 * \brief initialize the intrusive node embedded in elem
 * \ingroup ill
**/
void  ill_init(const void *elem, size_t offset);
/**
 * \brief initialize a standalone node with the given payload offset
 * \ingroup ill
**/
void  ill_init_node(t_cm_ill *node, size_t offset);
/**
 * \brief duplicate a whole list through a duplicator
 * \ingroup ill
**/
void *ill_copy(const t_cm_ill *head, t_cm_duplicator d, t_cm_dtor dtor);
/** @} **/

/**
 * \name Element and node conversion
 * Move between payload pointers and intrusive node pointers.
 * @{
**/
/**
 * \brief return the payload pointer that embeds node
 * \ingroup ill
**/
void     *ill_ntoe(const t_cm_ill *node);
/**
 * \brief return the node embedded in a payload pointer
 * \ingroup ill
**/
t_cm_ill *ill_eton(const void *e, size_t offset);
/** @} **/

/**
 * \name Predicates
 * Validate nodes and query list properties.
 * @{
**/
/**
 * \brief check whether an element's node is isolated
 * \ingroup ill
**/
bool ill_is_isolated(const void *elem, size_t offset);
/**
 * \brief check whether a node is isolated
 * \ingroup ill
**/
bool ill_is_isolated_node(const t_cm_ill *node);
/**
 * \brief check whether a list is circular
 * \ingroup ill
**/
bool ill_is_circular(const t_cm_ill *head);
/**
 * \brief check whether a list is sorted according to the comparator
 * \ingroup ill
**/
bool ill_is_sorted(const t_cm_ill *head, t_cm_comparator comparator);
/**
 * \brief check whether a list is empty
 * \ingroup ill
**/
bool ill_is_empty(const t_cm_ill *head);
/**
 * \brief check whether any element matches the callback
 * \ingroup ill
**/
bool ill_has(const t_cm_ill *head, t_cm_callback matcher, void *arg);
/**
 * \brief check the internal consistency of a list
 * \ingroup ill
**/
bool ill_validate(const t_cm_ill *head);
/** @} **/

/**
 * \name Producer side
 * Push, append, prepend and move nodes or payloads.
 * @{
**/
/**
 * \brief push an element at the head of the list
 * \ingroup ill
**/
void     *ill_push(t_cm_ill **head, const void *elem, size_t offset);
/**
 * \brief push a node at the head of the list
 * \ingroup ill
**/
t_cm_ill *ill_push_node(t_cm_ill **head, t_cm_ill *node);
/**
 * \brief push a chain of elements at the head of the list
 * \ingroup ill
**/
void     *ill_npush(t_cm_ill **head, const void *elems, size_t offset);
/**
 * \brief push a chain of nodes at the head of the list
 * \ingroup ill
**/
t_cm_ill *ill_npush_node(t_cm_ill **head, t_cm_ill *nodes);
/**
 * \brief append an element at the tail of the list
 * \ingroup ill
**/
void     *ill_push_back(t_cm_ill **head, const void *elem, size_t offset);
/**
 * \brief append a node at the tail of the list
 * \ingroup ill
**/
t_cm_ill *ill_push_back_node(t_cm_ill **head, t_cm_ill *node);

/**
 * \brief insert an element after an anchor element
 * \ingroup ill
**/
void ill_append(const void *anchor_elem, const void *elem, size_t offset);
/**
 * \brief insert a node after an anchor node
 * \ingroup ill
**/
void ill_append_node(t_cm_ill *anchor, t_cm_ill *node);
/**
 * \brief insert a chain of elements after an anchor element
 * \ingroup ill
**/
void ill_nappend(const void *anchor_elem, const void *elems, size_t offset);
/**
 * \brief insert a chain of nodes after an anchor node
 * \ingroup ill
**/
void ill_nappend_node(t_cm_ill *anchor, t_cm_ill *nodes);

/**
 * \brief move the inclusive [first, last] element range to the tail of to
 * \ingroup ill
**/
bool ill_move(t_cm_ill **from, t_cm_ill **to, const void *first,
              const void *last, size_t offset);
/**
 * \brief move the inclusive [first, last] node range to the tail of to
 * \ingroup ill
**/
bool ill_move_node(t_cm_ill **from, t_cm_ill **to, t_cm_ill *first,
                   t_cm_ill *last);
/** @} **/

/**
 * \name Consumer side
 * Pop, remove and clear elements.
 * @{
**/
/**
 * \brief pop the head element
 * \ingroup ill
**/
void     *ill_pop(t_cm_ill **head);
/**
 * \brief pop the head node
 * \ingroup ill
**/
t_cm_ill *ill_pop_node(t_cm_ill **head);
/**
 * \brief pop the tail element
 * \ingroup ill
**/
void     *ill_pop_back(t_cm_ill **head);
/**
 * \brief pop the tail node
 * \ingroup ill
**/
t_cm_ill *ill_pop_back_node(t_cm_ill **head);

/**
 * \brief remove and return the element after prev_elem
 * \ingroup ill
**/
void     *ill_remove_after(const void *prev_elem, size_t offset);
/**
 * \brief remove and return the node after prev
 * \ingroup ill
**/
t_cm_ill *ill_remove_after_node(t_cm_ill *prev);
/**
 * \brief remove the matching element from the list
 * \ingroup ill
**/
bool      ill_remove(t_cm_ill **head, const void *elem, size_t offset);
/**
 * \brief remove a node from the list
 * \ingroup ill
**/
bool      ill_remove_node(t_cm_ill **head, t_cm_ill *target);
/**
 * \brief clear the list, calling dtor on every removed element
 * \ingroup ill
**/
void      ill_clear(t_cm_ill **head, t_cm_dtor dtor);
/** @} **/

/**
 * \name Access and search
 * Find nodes and payloads by position, value or comparator.
 * @{
**/
/**
 * \brief return the element preceding the matching one
 * \ingroup ill
**/
void     *ill_find_prev(const t_cm_ill *head, const void *elem, size_t offset);
/**
 * \brief return the node preceding the matching node
 * \ingroup ill
**/
t_cm_ill *ill_find_prev_node(const t_cm_ill *head, const t_cm_ill *target);
/**
 * \brief return the first element matching the key
 * \ingroup ill
**/
void     *ill_find(const t_cm_ill *head, const void *elem, size_t offset);
/**
 * \brief return the first node matching the key node
 * \ingroup ill
**/
t_cm_ill *ill_find_node(const t_cm_ill *head, const t_cm_ill *target);
/**
 * \brief return the element preceding the first comparator match
 * \ingroup ill
**/
void *ill_get_prev(const t_cm_ill *head, t_cm_comparator c, const void *arg);
/**
 * \brief return the node preceding the first comparator match
 * \ingroup ill
**/
t_cm_ill *ill_get_prev_node(const t_cm_ill *head, t_cm_comparator c,
                            const void *arg);
/**
 * \brief return the first element matching the comparator
 * \ingroup ill
**/
void     *ill_get(const t_cm_ill *head, t_cm_comparator c, const void *arg);
/**
 * \brief return the first node matching the comparator
 * \ingroup ill
**/
t_cm_ill *ill_get_node(const t_cm_ill *head, t_cm_comparator c,
                       const void *arg);
/**
 * \brief return the tail element of the list containing elem
 * \ingroup ill
**/
void     *ill_get_tail(const void *elem, size_t offset);
/**
 * \brief return the tail node of the list containing head
 * \ingroup ill
**/
t_cm_ill *ill_get_tail_node(const t_cm_ill *head);

/**
 * \brief return the element with the minimum comparator value
 * \ingroup ill
**/
void     *ill_get_min(const t_cm_ill *head, t_cm_comparator comp);
/**
 * \brief return the node with the minimum comparator value
 * \ingroup ill
**/
t_cm_ill *ill_get_min_node(const t_cm_ill *head, t_cm_comparator comp);
/**
 * \brief return the element with the maximum comparator value
 * \ingroup ill
**/
void     *ill_get_max(const t_cm_ill *head, t_cm_comparator comp);
/**
 * \brief return the node with the maximum comparator value
 * \ingroup ill
**/
t_cm_ill *ill_get_max_node(const t_cm_ill *head, t_cm_comparator comp);
/**
 * \brief return the element at index k
 * \ingroup ill
**/
void     *ill_get_kth(const t_cm_ill *head, size_t k);
/**
 * \brief return the node at index k
 * \ingroup ill
**/
t_cm_ill *ill_get_kth_node(const t_cm_ill *head, size_t k);
/** @} **/

/**
 * \name State and length
 * Measure and count list elements.
 * @{
**/
/**
 * \brief return the number of elements in the list
 * \ingroup ill
**/
size_t ill_length(const t_cm_ill *head);
/**
 * \brief return min(n, number of elements) in the list
 * \ingroup ill
**/
size_t ill_nlength(const t_cm_ill *head, size_t n);
/**
 * \brief return the number of elements matching the callback
 * \ingroup ill
**/
size_t ill_match_nb(const t_cm_ill *head, t_cm_callback matcher, void *arg);
/** @} **/

/**
 * \name Callback algorithms
 * Apply callbacks, fold and reduce over the list.
 * @{
**/
/**
 * \brief apply a callback to every element
 * \ingroup ill
**/
void *ill_apply(const t_cm_ill *head, t_cm_callback c, void *u_data);
/**
 * \brief apply a callback to the first n elements
 * \ingroup ill
**/
void *ill_napply(const t_cm_ill *head, size_t n, t_cm_callback c, void *u_data);
/**
 * \brief apply an iterator callback to every element
 * \ingroup ill
**/
void *ill_apply_it(const t_cm_ill *head, t_cm_callback_it func, void *u_data);
/**
 * \brief apply an iterator callback to the first n elements
 * \ingroup ill
**/
void *ill_napply_it(const t_cm_ill *head, size_t n, t_cm_callback_it func,
                    void *u_data);
/**
 * \brief apply a callback over [head_elem, end_elem)
 * \ingroup ill
**/
void *ill_apply_range(const void *head_elem, const void *end_elem,
                      t_cm_callback c, void *u_data, size_t offset);

/**
 * \brief fold a merger over every element starting from u_start
 * \ingroup ill
**/
void *ill_fold(const t_cm_ill *head, t_cm_merger m, void *u_start);
/**
 * \brief fold a merger over the first n elements
 * \ingroup ill
**/
void *ill_nfold(const t_cm_ill *head, size_t n, t_cm_merger m, void *u_start);
/**
 * \brief reduce every element with a merger
 * \ingroup ill
**/
void *ill_reduce(const t_cm_ill *head, t_cm_merger m, size_t elem_size);
/**
 * \brief reduce the first n elements with a merger
 * \ingroup ill
**/
void *ill_nreduce(const t_cm_ill *head, size_t n, t_cm_merger m,
                  size_t elem_size);
/** @} **/

/**
 * \name Iteration
 * Forward, ranged and reverse iteration plus single-step moves.
 * @{
**/
/**
 * \brief walk the list forward
 * \ingroup ill
**/
bool  ill_iter(const t_cm_ill *head, void **iter, size_t offset);
/**
 * \brief walk the list from head_elem up to end_elem
 * \ingroup ill
**/
bool  ill_iter_range(const void *head_elem, const void *end_elem, void **iter,
                     size_t offset);
/**
 * \brief return the element following e
 * \ingroup ill
**/
void *ill_advance_it(const void *e, size_t offset);
/**
 * \brief return the node following it
 * \ingroup ill
**/
t_cm_ill *ill_advance_it_node(const t_cm_ill *it);
/** @} **/

/**
 * \name Reordering and concatenation
 * Reverse, sort, merge and concatenate lists.
 * @{
**/
/**
 * \brief reverse the list in place
 * \ingroup ill
**/
void      ill_reverse(t_cm_ill **head);
/**
 * \brief merge two sorted lists into one sorted list
 * \ingroup ill
**/
t_cm_ill *ill_sorted_merge(t_cm_ill *list1, t_cm_ill *list2,
                           t_cm_comparator comp);
/**
 * \brief alias for ill_sorted_merge
 * \ingroup ill
**/
t_cm_ill *ill_merge(t_cm_ill *list1, t_cm_ill *list2, t_cm_comparator comp);
/**
 * \brief sort the list in place
 * \ingroup ill
**/
void      ill_sort(t_cm_ill **head, t_cm_comparator comp);

/**
 * \brief append list2 to list1 and return the resulting head
 * \ingroup ill
**/
void     *ill_concat(const void *list1, const void *list2, size_t offset);
/**
 * \brief append list2 to list1 and return the resulting node head
 * \ingroup ill
**/
t_cm_ill *ill_concat_node(t_cm_ill *list1, t_cm_ill *list2);
/** @} **/

/**
 * \name Filter and unique
 * Partition the list or drop duplicate neighbours.
 * @{
**/
/**
 * \brief move elements accepted by the callback into filtered
 * \ingroup ill
**/
size_t ill_filter(t_cm_ill **head, t_cm_callback cb, void *arg,
                  t_cm_ill **filtered);
/**
 * \brief move elements rejected by the callback into filtered
 * \ingroup ill
**/
size_t ill_filter_out(t_cm_ill **head, t_cm_callback cb, void *arg,
                      t_cm_ill **filtered);
/**
 * \brief move the first n accepted elements into filtered
 * \ingroup ill
**/
size_t ill_nfilter(t_cm_ill **head, size_t n, t_cm_callback cb, void *arg,
                   t_cm_ill **filtered);
/**
 * \brief move the first n rejected elements into filtered
 * \ingroup ill
**/
size_t ill_nfilter_out(t_cm_ill **head, size_t n, t_cm_callback cb, void *arg,
                       t_cm_ill **filtered);
/**
 * \brief filter the list and destroy the removed elements
 * \ingroup ill
**/
size_t ill_filter_dt(t_cm_ill **head, t_cm_callback cb, void *arg, t_cm_dtor d);
/**
 * \brief drop consecutive duplicate elements
 * \ingroup ill
**/
void   ill_unique(t_cm_ill *head, t_cm_comparator c, t_cm_dtor d);
/** @} **/

/**
 * \name Circular API
 * Operations on lists whose last node links back to the head.
 * \note the handle is the last node and head->next is the first node. The
 * handle is not a sentinel; it is a real payload node.
 * @{
**/
/**
 * \brief return the number of elements in a circular list
 * \ingroup ill
**/
size_t    ill_circ_length(const t_cm_ill *head);
/**
 * \brief return the head node of a circular list
 * \ingroup ill
**/
t_cm_ill *ill_circ_get_head_node(const t_cm_ill *head);
/**
 * \brief return the head element of a circular list
 * \ingroup ill
**/
void     *ill_circ_get_head(const void *head_elem, size_t offset);
/**
 * \brief return the tail node of a circular list
 * \ingroup ill
**/
t_cm_ill *ill_circ_get_tail_node(const t_cm_ill *head);
/**
 * \brief return the tail element of a circular list
 * \ingroup ill
**/
void     *ill_circ_get_tail(const void *head_elem, size_t offset);

/**
 * \brief push a node at the front of a circular list
 * \ingroup ill
**/
t_cm_ill *ill_circ_push_node(t_cm_ill **head, t_cm_ill *node);
/**
 * \brief push an element at the front of a circular list
 * \ingroup ill
**/
void     *ill_circ_push(t_cm_ill **head, const void *elem, size_t offset);
/**
 * \brief push a node at the back of a circular list
 * \ingroup ill
**/
t_cm_ill *ill_circ_push_back_node(t_cm_ill **head, t_cm_ill *node);
/**
 * \brief push an element at the back of a circular list
 * \ingroup ill
**/
void     *ill_circ_push_back(t_cm_ill **head, const void *elem, size_t offset);
/**
 * \brief pop the front node of a circular list
 * \ingroup ill
**/
t_cm_ill *ill_circ_pop_node(t_cm_ill **head);
/**
 * \brief pop the front element of a circular list
 * \ingroup ill
**/
void     *ill_circ_pop(t_cm_ill **head);
/**
 * \brief pop the back node of a circular list
 * \ingroup ill
**/
t_cm_ill *ill_circ_pop_back_node(t_cm_ill **head);
/**
 * \brief pop the back element of a circular list
 * \ingroup ill
**/
void     *ill_circ_pop_back(t_cm_ill **head);

/**
 * \brief concatenate two circular lists and return the resulting node head
 * \ingroup ill
**/
t_cm_ill *ill_circ_concat_node(t_cm_ill *list1, t_cm_ill *list2);
/**
 * \brief concatenate two circular lists and return the resulting head element
 * \ingroup ill
**/
void     *ill_circ_concat(const void *list1, const void *list2, size_t offset);

/**
 * \brief remove a node from a circular list
 * \ingroup ill
**/
bool ill_circ_remove_node(t_cm_ill **head, t_cm_ill *target);
/**
 * \brief remove an element from a circular list
 * \ingroup ill
**/
bool ill_circ_remove(t_cm_ill **head, const void *elem, size_t offset);
/**
 * \brief clear a circular list, calling dtor on every removed element
 * \ingroup ill
**/
void ill_circ_clear(t_cm_ill **head, t_cm_dtor dtor);

/**
 * \brief apply a callback to every element of a circular list
 * \ingroup ill
**/
void *ill_circ_foreach(const t_cm_ill *head, t_cm_callback c, void *u_data);
/**
 * \brief walk a circular list forward
 * \ingroup ill
**/
bool  ill_circ_iter(const t_cm_ill *head, void **iter, size_t offset);
/** @} **/

#ifdef C_MINI__ILL_INTERNAL

/**
 * \name Internal tail-aware helpers
 * Low-level helpers that operate on explicit head and tail pointers.
 * @{
**/
/**
 * \brief append a node using explicit head and tail pointers
 * \ingroup ill_internals
**/
t_cm_ill *illi_push_back_node(t_cm_ill **head, t_cm_ill **tail, t_cm_ill *node);
/**
 * \brief pop the tail node using explicit head and tail pointers
 * \ingroup ill_internals
**/
t_cm_ill *illi_pop_back_node(t_cm_ill **head, t_cm_ill **tail);
/**
 * \brief concatenate two lists using explicit head and tail pointers
 * \ingroup ill_internals
**/
t_cm_ill *illi_concat_node(t_cm_ill **h1, t_cm_ill **t1, t_cm_ill **h2,
                           t_cm_ill **t2);
/**
 * \brief remove a node using explicit head and tail pointers
 * \ingroup ill_internals
**/
t_cm_ill *illi_remove_node(t_cm_ill **head, t_cm_ill **tail, t_cm_ill *target);
/** @} **/

#endif // !C_MINI__ILL_INTERNAL

#endif // !C_MINI__ILL

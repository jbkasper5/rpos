#ifndef __DATASTRUCTURES_TYPES_H__
#define __DATASTRUCTURES_TYPES_H__

#include "macros.h"

/* ============= PRIORITY QUEUES ============= */
typedef struct pqnode_s{
    u64 priority;
    uintptr_t element; // generic element pointer
} pqnode_t;

typedef struct pq_s{
    pqnode_t* heap;
    int size;           // physical size
    int items;          // logical size
} pq_t;

/* ============= LINKED LISTS ============= */
typedef struct list_head_s{
    struct list_head_s* next;
    struct list_head_s* prev;
} list_head_t;

/* Raw node iteration: pos is a list_head_t* */
#define list_for_each(pos, head) \
    for (pos = (head)->next; pos != (head); pos = pos->next)

/* Entry iteration: pos is a pointer to your struct (pcb_t*, vma*, ...) */
#define list_first_entry(head, type, member) \
    list_entry((head)->next, type, member)

#define list_next_entry(pos, member) \
    list_entry((pos)->member.next, __typeof__(*(pos)), member)

#define list_for_each_entry(pos, head, member)                          \
    for (pos = list_first_entry(head, __typeof__(*pos), member);        \
         &pos->member != (head);                                        \
         pos = list_next_entry(pos, member))

/* Safe against removal of pos: n holds the next entry before the body runs */
#define list_for_each_entry_safe(pos, n, head, member)                  \
    for (pos = list_first_entry(head, __typeof__(*pos), member),        \
         n = list_next_entry(pos, member);                              \
         &pos->member != (head);                                        \
         pos = n, n = list_next_entry(n, member))


/* ============= SEARCH TRIES ============= */
typedef struct trie_s{
    struct trie_node_s* head;
    u32 keys;
} trie;

typedef struct trie_node_s{
    struct trie_node_s* next;
    struct trie_node_s* down;
    u64 value;
    char c;
    char reserved[7];
} trie_node;

#endif

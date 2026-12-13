/* interface.h - router interface record and interface manager API */
#ifndef INTERFACE_H
#define INTERFACE_H

#include <stddef.h>
#include <stdint.h>

#define IF_NAME_LEN 32

typedef struct interface {
    char     name[IF_NAME_LEN];
    uint32_t ip_addr;      /* host byte order */
    uint8_t  prefix_len;   /* 0..32 */
    int      admin_up;     /* 1 = UP, 0 = DOWN */
    int      oper_up;      /* 1 = UP, 0 = DOWN */
    uint64_t rx_packets;
    uint64_t rx_bytes;
    uint64_t tx_packets;
    uint64_t tx_bytes;
    struct interface *next;
} interface_t;

/* Append to the end of the list. Returns 0, or -1 if the name already exists. */
int          if_add(interface_t **head, interface_t *node);
interface_t *if_find(const interface_t *head, const char *name);
/* An interface is usable only when BOTH admin and oper states are UP. */
int          if_is_up(const interface_t *itf);
size_t       if_count(const interface_t *head);
void         if_free_all(interface_t *head);

#endif

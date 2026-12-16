/*
 * SPDX-FileCopyrightText: 2015-2016 Ken Bannister
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     examples
 * @{
 *
 * @file
 * @brief       gcoap example
 *
 * @author      Ken Bannister <kb2ma@runbox.com>
 *
 * @}
 */

#include <stdio.h>
#include "msg.h"

#include "net/gcoap.h"
#include "shell.h"

#include "server.h"

#include <string.h>
#include "net/cord/ep.h"
#include "net/gnrc/ipv6/nib/ft.h"
#include "ztimer.h"

#define MAIN_QUEUE_SIZE (4)
#define RD_PORT         (5000)
static msg_t _main_msg_queue[MAIN_QUEUE_SIZE];

/* Registers at the RD on the 6LBR, which is our default router */
static int register_at_6lbr(void)
{
    void *state = NULL;
    gnrc_ipv6_nib_ft_t route;

    while (gnrc_ipv6_nib_ft_iter(NULL, 0, &state, &route)) {
        if (route.dst_len != 0) {
            continue;       /* not the default route */
        }

        sock_udp_ep_t rd = { .family = AF_INET6, .port = RD_PORT };
        rd.netif = route.iface;
        memcpy(rd.addr.ipv6, &route.next_hop, sizeof(rd.addr.ipv6));

        return cord_ep_register(&rd, NULL);
    }
    return CORD_EP_NORD;    /* no default route yet */
}

int main(void)
{
    /* for the thread running the shell */
    msg_init_queue(_main_msg_queue, MAIN_QUEUE_SIZE);
    server_init();
    puts("gcoap saul handler app");

    while (register_at_6lbr() != CORD_EP_OK) {
        puts("RD not found, trying again");
        ztimer_sleep(ZTIMER_MSEC, 5000);
    }
    puts("registered at RD");

    /* start shell */
    puts("All up, running the shell now");
    char line_buf[SHELL_DEFAULT_BUFSIZE];
    shell_run(NULL, line_buf, SHELL_DEFAULT_BUFSIZE);

    /* should never be reached */
    return 0;
}

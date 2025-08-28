// EVL XBUF receiver example
// RT and non-RT threads

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <evl/xbuf.h>
#include <evl/thread.h>
#include <evl/clock.h>
#include <evl/sched.h>
#include <evl/evl.h>

#define XBUF_NAME "my-xbuf"  
#define BUF_SIZE 16384

pthread_t rt;
int xbuf_fd;  

static void *receiver_thread(void *arg)
{
    int is_rt = *(int *)arg;
    int ret;
    char buf[128];

    struct evl_sched_attrs sattr;
    if (is_rt) {
        sattr.sched_policy = SCHED_FIFO;
        sattr.sched_priority = 99;
    } else {
        sattr.sched_policy = SCHED_WEAK; // Forcing thread to be Inband (Can still access evl service if needed)
        sattr.sched_priority = 0;
    }

    if (evl_attach_self("evl-xbuf-recv") < 0) {
        perror("evl_attach_self");
        exit(EXIT_FAILURE);
    }

    if (evl_set_schedattr(evl_get_self(), &sattr) < 0) {
        perror("evl_set_schedattr");
        exit(EXIT_FAILURE);
    }

    while (1) {
        if (is_rt)
            evl_printf("Waiting for XBUF data...\n");
        else
            printf("Waiting for XBUF data...\n");

        fflush(stdout);
        memset(buf, 0, sizeof(buf));
        ret = is_rt ? oob_read(xbuf_fd, buf, sizeof(buf)) : read(xbuf_fd, buf, sizeof(buf));

        if (ret < 0) {
            perror("read xbuf");
        } else if (ret > 0) {
            if (is_rt)
                evl_printf("Received <%s> (%d bytes)\n", buf, ret);
            else
                printf("Received <%s> (%d bytes)\n", buf, ret);
        } else {
            if (is_rt)
                evl_printf("read returned 0\n");
            else
                printf("read returned 0\n");
        }
    }

    return NULL;
}

int main(int argc, char **argv)
{   
    int is_rt = (argc > 1 && strcmp(argv[1], "RT") == 0);
    // If the thread is RT, we need to only do real time safe fonctions as to not trigger a context switch
    // If the thread is not RT, we can use normal functions and be sure to not use evl functions as to not trigger a context switch
    printf("Creating or opening xbuf '%s'...\n", XBUF_NAME);
    xbuf_fd = evl_create_xbuf(BUF_SIZE, BUF_SIZE, EVL_CLONE_PUBLIC, "/%s", XBUF_NAME);
    if (xbuf_fd < 0) {
        perror("evl_create_xbuf");
        exit(EXIT_FAILURE);
    }
    printf("Receiver: xbuf created OK at fd=%d\n", xbuf_fd);

    if (pthread_create(&rt, NULL, receiver_thread, &is_rt) != 0) {
        perror("pthread_create");
        exit(EXIT_FAILURE);
    }

    pthread_join(rt, NULL);
    close(xbuf_fd);
    return 0;
}

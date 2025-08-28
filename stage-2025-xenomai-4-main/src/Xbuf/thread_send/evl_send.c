// EVL XBUF sender example
// RT and non-RT threads
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <fcntl.h>
#include <evl/evl.h>
#include <evl/thread.h>
#include <evl/sched.h>

#define XBUF_PATH "/dev/evl/xbuf/my-xbuf"

pthread_t sender;
int xbuf_fd;

static void *sender_thread(void *arg)
{
    int is_rt = *(int *)arg;
    const char *msg = "Ping from EVL sender";

    struct evl_sched_attrs sattr;
    if (is_rt) {
        sattr.sched_policy = SCHED_FIFO;
        sattr.sched_priority = 98;
    } else {
        sattr.sched_policy = SCHED_WEAK; // Forcing thread to be Inband (Can still access evl service if needed)
        sattr.sched_priority = 0;
    }

    if (evl_attach_self("evl-xbuf-send-thread") < 0) {
        perror("evl_attach_self");
        exit(EXIT_FAILURE);
    }

    if (evl_set_schedattr(evl_get_self(), &sattr) < 0) {
        perror("evl_set_schedattr");
        exit(EXIT_FAILURE);
    }

    while (1) {
        ssize_t ret;
        if (is_rt)
            ret = oob_write(xbuf_fd, msg, strlen(msg));
        else
            ret = write(xbuf_fd, msg, strlen(msg));

        if (ret < 0) {
            perror("write");
        } else {
            if (is_rt)
                evl_printf("RT Thread: sent %ld bytes: %s\n", ret, msg);
            else
                printf("Normal Thread: sent %ld bytes: %s\n", ret, msg);
        }

        if (is_rt)
            evl_usleep(500000);
        else
            usleep(500000);
    }

    return NULL;
}

int main(int argc, char **argv)
{
    int is_rt = (argc > 1 && strcmp(argv[1], "RT") == 0);
    // If the thread is RT, we need to only do real time safe fonctions as to not trigger a ISW 
    // If the thread is not RT, we can use normal functions and be sure to not use evl functions as to not trigger a ISW
    xbuf_fd = open(XBUF_PATH, O_WRONLY);
    if (xbuf_fd < 0) {
        perror("open xbuf");
        exit(EXIT_FAILURE);
    }
    printf("Sender: opened xbuf at fd=%d\n", xbuf_fd);

    if (pthread_create(&sender, NULL, sender_thread, &is_rt)) {
        perror("pthread_create");
        exit(EXIT_FAILURE);
    }

    pthread_join(sender, NULL);
    close(xbuf_fd);
    return 0;
}

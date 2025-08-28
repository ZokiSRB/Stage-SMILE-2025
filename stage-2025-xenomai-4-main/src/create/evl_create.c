#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <pthread.h>

#include <evl/evl.h>
#include <evl/thread.h>

void *thread_process(void *arg)
{
    const char *name = (const char *)arg;
    char thread_name[64];

    snprintf(thread_name, sizeof(thread_name), "/evl-%s", name);

    if (evl_attach_self(thread_name) < 0) {
        perror("evl_attach_self");
        exit(EXIT_FAILURE);
    }

    while (1) {
        // evl_is_inband() returns 1 if the thread is in the Linux domain
        // evl_is_inband() returns 0 if the thread is in the Xenomai domain
        evl_printf("Thread %x is running with arg \"%s\" and is %s\n",(unsigned int)pthread_self(),(char *)arg,evl_is_inband() ? "INBAND" : "OOB");
        evl_usleep(1000000);
    }

    return NULL;
}


int main(int argc, char **argv)
{
    pthread_attr_t attr;
    struct sched_param param;

    pthread_t th1, th2;

    // Thread attributes
    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_FIFO);

   // th1 -> p = 99
    param.sched_priority = 99;
    pthread_attr_setschedparam(&attr, &param);
    if (pthread_create(&th1, &attr, thread_process, argv[1]) < 0) {
        perror("pthread_create th1");
        return EXIT_FAILURE;
    }

    // th2 -> p = 98
    param.sched_priority = 98;
    pthread_attr_setschedparam(&attr, &param);
    // SCHED_WEAK -> Run in Linux domain but can still request EVL services
    // if (pthread_create(&th2, NULL, thread_process, argv[2]) < 0) {
    //     perror("pthread_create weak");
    //     return EXIT_FAILURE;
    // }

  // SCHED_FIFO -> RT in Xenomai
  //With evl ps -l you will see 2 threads, you will see 2 even with Sched_weak but it will be inband
  if (pthread_create(&th2, &attr, thread_process, argv[2]) < 0) {
    perror("pthread_create th2");
    return EXIT_FAILURE;
}

    pause();
    return 0;
}

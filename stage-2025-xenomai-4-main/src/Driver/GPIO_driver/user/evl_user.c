// Code user space for evl_gpio Driver
#define _GNU_SOURCE
#include <evl/evl.h> 
#include <evl/thread.h>     
#include <evl/clock.h>  
#include <evl/syscall.h>
#include <pthread.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/gpio.h> 
#include <stdint.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define DEV_PATH "/dev/evl_gpio0"
#define PERIOD_DEFAULT_NS 1000000
#define NSEC_PER_SEC 1000000000
unsigned long period_ns = PERIOD_DEFAULT_NS;
unsigned int test_loops = 0;
int loop_prt = 100;
static inline void tsnorm(struct timespec *ts)
{
    while (ts->tv_nsec >= NSEC_PER_SEC) {
        ts->tv_nsec -= NSEC_PER_SEC;
        ts->tv_sec++;
    }
}
struct thread_args {
    int fd;
};
static void *rt_thread(void *arg)
{
    struct timespec ts, tr;
    time_t t = 0, told = 0, jitter;
    static long jitter_max = 0;
    static long long jitter_sum = 0;

    int fd = ((struct thread_args *)arg)->fd;

    if (evl_attach_thread(0, "rt-gpio-test") < 0) {
        perror("evl_attach_thread");
        return NULL;
    }
    // We set the policy to FIFO and the priority to 99
    // So that we can call evl_set_schedattr to change the policy of our thread after attach thread
    // It will provoke an IN BAND context switch to OOB but its normal
    struct evl_sched_attrs s = {
        .sched_policy   = SCHED_FIFO,
        .sched_priority = 99,
    };
    if (evl_set_schedattr(evl_get_self(), &s) < 0) {
        perror("evl_set_schedattr");
        return NULL;
    }

    evl_read_clock(EVL_CLOCK_REALTIME, &ts);
    ts.tv_sec++;

    struct gpiohandle_data data = { .values = {0} };
    uint8_t val;
    for (;;) {

        if (evl_sleep_until(EVL_CLOCK_REALTIME, &ts) < 0) {
            perror("evl_sleep_until");
            break;
        }

        // Toggle the GPIO line
        data.values[0] ^= 1;
        
        if (oob_ioctl(fd, GPIOHANDLE_SET_LINE_VALUES_IOCTL, &data) < 0) {
            perror("oob_ioctl");
            break;
        }
        
        if (oob_read(fd, &val, sizeof(val)) != sizeof(val)) {
            perror("oob_read");
            break;
        }

        // wait period_ns
        ts.tv_nsec += period_ns;
        tsnorm(&ts);

        /* old_time <-- current_time */
        told = t;

        /* get current time */
        evl_read_clock(EVL_CLOCK_REALTIME, &tr);
        t = (tr.tv_sec * NSEC_PER_SEC) + tr.tv_nsec;

        // Calculate jitter + display
        jitter = llabs(t - told - period_ns);
        if (test_loops) {
            jitter_sum += jitter;
            if (jitter > jitter_max)
                jitter_max = jitter;
        }

        if (test_loops && !(test_loops % loop_prt)) {
            long jitter_avg = jitter_sum / loop_prt;
            evl_printf("Loop= %d sec= %ld nsec= %ld delta= %ld ns jitter current= %ld avg= %ld max= %ld\n",
                    test_loops, tr.tv_sec, tr.tv_nsec, t - told, jitter, jitter_avg, jitter_max);
            jitter_sum = 0;
        }
        test_loops++;
    }

    return NULL;
}

int main(int ac, char **av)

{
    int c;
    char *progname = basename(av[0]);
    while ((c = getopt (ac, av, "hp:g:")) != -1) {
        switch (c)
          {
          case 'p':
        period_ns = atoi(optarg);
        break;
          default:
        break;
          }
      }

    loop_prt = 2000000000 / period_ns;

    int fd = open(DEV_PATH, O_RDWR);
    if (fd < 0) {
        perror("open");
        return -1;
    }

    struct thread_args args = { .fd = fd };
    pthread_t th;
    // Create thread 
    // Even in xenomai 4 we need to call pthread_create and then attach it to the core
    
    if (pthread_create(&th, NULL, rt_thread, &args)) {
        perror("pthread_create");
        close(fd);
        return 1;
    }

    pthread_join(th, NULL);
    close(fd);
    return 0;
}

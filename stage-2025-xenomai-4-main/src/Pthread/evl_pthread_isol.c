/* 
 * Basic Xenomai 4 EVL pthread example
 */
#define _GNU_SOURCE
#include <evl/evl.h>
#include <evl/thread.h>
#include <evl/clock.h>

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <getopt.h>
#include <libgen.h>
#include <sched.h>
#include <sys/mman.h>

#define PERIOD_DEFAULT_NS 1000000
#define NSEC_PER_SEC 1000000000

pthread_t thid_square;
unsigned long period_ns = PERIOD_DEFAULT_NS;
int loop_prt = 100;
unsigned int test_loops = 0;
int ntest = 0, ntest_max = 0;
int quiet = 0;

/* the struct timespec consists of nanoseconds
 * and seconds. if the nanoseconds are getting
 * bigger than 1000000000 (= 1 second) the
 * variable containing seconds has to be
 * incremented and the nanoseconds decremented
 * by 1000000000.
 */
static inline void tsnorm(struct timespec *ts)
{
    while (ts->tv_nsec >= NSEC_PER_SEC) {
        ts->tv_nsec -= NSEC_PER_SEC;
        ts->tv_sec++;
    }
}

void pin_cpu(int cpu) {
    cpu_set_t mask;
    CPU_ZERO(&mask);
    CPU_SET(cpu, &mask);
    if (sched_setaffinity(0, sizeof(mask), &mask) < 0) {
        evl_printf("sched_setaffinity failed\n");
        exit(1);
    }
}

/* Thread function */
void *thread_square(void *arg)
{
    struct timespec ts, tr;
    time_t t = 0, told = 0, jitter;
    static long jitter_max = 0;
    static long long jitter_sum = 0;
    pin_cpu(3);
    // We set the policy to FIFO and the priority to 99
    // So that we can call evl_set_schedattr to change the policy of our thread after attach thread
    // It will provoke an IN BAND context switch to OOB but its normal
    struct evl_sched_attrs sattr = {
        .sched_policy = SCHED_FIFO,
        .sched_priority = 99
    };

    if (evl_attach_thread(0, "evl-square") < 0){
        evl_printf("evl_attach_thread failed\n");
        exit(1);
    }

    if (evl_set_schedattr(evl_get_self(), &sattr) < 0) {
        evl_printf("evl_set_schedattr failed\n");
        exit(1);
    }

    evl_read_clock(EVL_CLOCK_REALTIME, &ts);
    ts.tv_sec++;

    /* Main loop */
    for (;;) {
        // we wait for the next period
        if (evl_sleep_until(EVL_CLOCK_REALTIME, &ts)) {
            evl_printf("evl_sleep_until failed\n");
            exit(1);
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
            if (!quiet)
                evl_printf("Loop= %d sec= %ld nsec= %ld delta= %ld ns jitter current= %ld avg= %ld max= %ld\n",
                        test_loops, tr.tv_sec, tr.tv_nsec, t - told, jitter, jitter_avg, jitter_max);
            jitter_sum = 0;

            if (++ntest == ntest_max) {
                evl_printf("Normal exiting.\n");
                exit(0);
            }
        }

        test_loops++;
    }

    return NULL;
}

void cleanup_upon_sig(int sig)
{
    (void)sig;
    evl_printf("Got signal, exiting.\n");

    pthread_cancel(thid_square);
    pthread_join(thid_square, NULL);

    exit(0);
}

void usage(const char *prog)
{
    fprintf(stderr, "Usage: %s [-p period_ns] [-n loops] [-q]\n", prog);
    exit(1);
}

int main(int argc, char **argv)
{
    char *progname = basename(argv[0]);

    signal(SIGINT, cleanup_upon_sig);
    signal(SIGTERM, cleanup_upon_sig);
    signal(SIGHUP, cleanup_upon_sig);
    signal(SIGALRM, cleanup_upon_sig);

    while (--argc > 0) {
        char *arg = *++argv;
        if (*arg == '-') {
            switch (*++arg) {
            case 'p':
                period_ns = strtoul(*++argv, NULL, 10);
                argc--;
                break;
            case 'n':
                ntest_max = atoi(*++argv);
                argc--;
                break;
            case 'q':
                quiet = 1;
                break;
            default:
                usage(progname);
            }
        }
    }

    // Display every 2 sec
    loop_prt = 2000000000 / period_ns;

    evl_printf("Using period: %lu ns\n", period_ns);
    if (ntest_max)
        evl_printf("Exiting after %d loops\n", ntest_max);

    mlockall(MCL_CURRENT | MCL_FUTURE);
    // Create thread 
    // Even in xenomai 4 we need to call pthread_create and then attach it to the core
    pthread_create(&thid_square, NULL, thread_square, NULL);
    pthread_join(thid_square, NULL);

    return 0;
}

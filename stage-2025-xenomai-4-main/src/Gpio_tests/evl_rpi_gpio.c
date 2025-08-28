/* 
 * Basic Xenomai 4 EVL rpi gpio example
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
#include <fcntl.h>

#define PERIOD_DEFAULT_NS 1000000
#define NSEC_PER_SEC 1000000000

#define BCM2711_PERI_BASE 0xFE000000  /* GPIO controler */
#define GPIO_BASE (BCM2711_PERI_BASE + 0x200000)

pthread_t thid_square;
unsigned long period_ns = PERIOD_DEFAULT_NS;
int loop_prt = 100;
unsigned int test_loops = 0;
int gpio_nr = 21; // default GPIO
int  mem_fd;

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
// I/O access
volatile unsigned int *gpio;

// GPIO setup macros. Always use INP_GPIO(x) before using OUT_GPIO(x) 
// or SET_GPIO_ALT(x,y)
#define INP_GPIO(g) *(gpio+((g)/10)) &= ~(7<<(((g)%10)*3))
#define OUT_GPIO(g) *(gpio+((g)/10)) |=  (1<<(((g)%10)*3))
#define SET_GPIO_ALT(g,a) *(gpio+(((g)/10))) |= (((a)<=3?(a)+4:(a)==4?3:2)<<(((g)%10)*3))

#define GPIO_SET *(gpio+7)  // sets   bits which are 1 ignores bits which are 0
#define GPIO_CLR *(gpio+10) // clears bits which are 1 ignores bits which are 0
// For GPIO# >= 32 (RPi B+)
#define GPIO_SET_EXT *(gpio+8)  // sets   bits which are 1 ignores bits which are 0
#define GPIO_CLR_EXT *(gpio+11) // clears bits which are 1 ignores bits which are 0

void gpio_set (int g)
{
  if (g >= 32)
    GPIO_SET_EXT = (1 << (g % 32));
  else
    GPIO_SET = (1 << g);
}

void gpio_clr (int g)
{
  if (g >= 32)
    GPIO_CLR_EXT = (1 << (g % 32));
  else
    GPIO_CLR = (1 << g);
}

void setup_io()
{
  /* open /dev/mem */
  if ((mem_fd = open("/dev/mem", O_RDWR|O_SYNC) ) < 0) {
    perror ("open");
    exit(1);
  }

  /* mmap on GPIO register */
  gpio = (unsigned int *)mmap(
			  NULL,             //Any adddress in our space will do
			  4096,       //Map length
			  PROT_READ|PROT_WRITE,// Enable reading & writting to mapped memory
			  MAP_SHARED,       //Shared with other processes
			  mem_fd,           //File to map
			  GPIO_BASE         //Offset to GPIO peripheral
			  );

  close(mem_fd); // No need to keep mem_fd open after mmap

  if (gpio == MAP_FAILED) {
    perror ("mmap");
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
        
        /* Write to GPIO */
        if (test_loops % 2)
        gpio_set (gpio_nr);
            else
        gpio_clr (gpio_nr);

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

void cleanup_upon_sig(int sig)
{
    (void)sig;
    evl_printf("Got signal, exiting.\n");

    pthread_cancel(thid_square);
    pthread_join(thid_square, NULL);

    exit(0);
}

void usage(const char *s)
{
    fprintf(stderr, "Usage: %s [-p period_ns] [-n loops] [-g gpio#]\n", s);
    exit(1);
}

int main(int ac, char **av)
{
    int c;
    char *progname = basename(av[0]);

    signal(SIGINT, cleanup_upon_sig);
    signal(SIGTERM, cleanup_upon_sig);
    signal(SIGHUP, cleanup_upon_sig);
    signal(SIGALRM, cleanup_upon_sig);

    while ((c = getopt (ac, av, "hp:g:")) != -1) {
        switch (c)
          {
          case 'g':
        gpio_nr = atoi(optarg);
        break;
        
          case 'p':
        period_ns = atoi(optarg);
        break;
    
          case 'h':
        usage(progname);
        
          default:
        break;
          }
      }

    // Display every 2 sec
    loop_prt = 2000000000 / period_ns;

    evl_printf("Using GPIO %d and period %ld ns\n", gpio_nr, period_ns);
    // Set up gpi pointer for direct register access
    setup_io();
    // Set GPIO  as output
    OUT_GPIO(gpio_nr);

    // Create thread 
    // Even in xenomai 4 we need to call pthread_create and then attach it to the core
    pthread_create(&thid_square, NULL, thread_square, NULL);
    pthread_join(thid_square, NULL);

    return 0;
}

//
// SIGDEBUG test in Xenomai 4 with libevl
//
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <execinfo.h>
#include <pthread.h>
#include <evl/evl.h>
#include <evl/thread.h>
#include <evl/clock.h>
#include <evl/sched.h>
#include <sys/types.h> 


pthread_t thid_square;
static int (*my_printf)(const char *format, ...) = printf;
static const char *reason_str[] = {
    [EVL_HMDIAG_SYSDEMOTE]   = "invoked syscall",
    [EVL_HMDIAG_EXDEMOTE]    = "triggered fault",
    [EVL_HMDIAG_WATCHDOG]    = "watchdog timeout",
    [EVL_HMDIAG_LKDEPEND]    = "lock dependency",
    [EVL_HMDIAG_LKIMBALANCE] = "lock imbalance",
    [EVL_HMDIAG_LKSLEEP]     = "lock sleep",
    [EVL_HMDIAG_STAGEX]      = "stage exclusion",
    [EVL_HMDIAG_OVERRUN]     = "schedule overrun",
};


void warn_upon_switch(int sig, siginfo_t *si, void *context)
{
  unsigned int reason = sigdebug_cause(si);
  int nentries;
  void *bt[32];

  printf("Mode switch (SIGDEBUG received), reason is \"%s\"\n", reason <= EVL_HMDIAG_OVERRUN ? reason_str[reason] : "<unknown>");

  /* Dump a backtrace of the frame which caused the switch to
       secondary mode: */
  nentries = backtrace(bt,sizeof(bt) / sizeof(bt[0]));
  backtrace_symbols_fd(bt,nentries,fileno(stdout));
}

/* Thread function*/
void *thread_square (void *dummy)
{
  int err, mask_r;
  struct timespec ts, tr;
  int efd;
  struct evl_sched_attrs sattr = {
      .sched_policy = SCHED_FIFO,
      .sched_priority = 99
  };

  /* Attach this thread to EVL with observable disabled (0) */
  efd = evl_attach_thread(0, "evl-square");
  if (efd < 0) {
      evl_printf("evl_attach_thread failed: %d\n", efd);
      exit(1);
  }
  /* Enable Health-Monitoring signals */
  if (evl_set_thread_mode(efd, EVL_T_WOSS | EVL_T_HMSIG, NULL) < 0) {
      evl_printf("evl_set_thread_mode failed\n");
      return NULL;
  }
  /* Set real-time schedule attributes */
  if (evl_set_schedattr(efd, &sattr) < 0) {
      evl_printf("evl_set_schedattr failed\n");
      exit(1);
  }
  
  evl_read_clock(EVL_CLOCK_REALTIME, &ts);
  ts.tv_sec++;

  /* Main loop */
    for (;;)
        {
        if (evl_sleep_until(EVL_CLOCK_REALTIME, &ts)) {
            evl_printf("evl_sleep_until failed\n");
            exit(1);
            }
        my_printf("My task is running…\n");
        evl_printf("THREAD IS IN %s\n",evl_is_inband() ? "INBAND" : "OOB");
        ts.tv_sec++;
        }
}

void cleanup_upon_sig(int sig __attribute__((unused)))
{
  (void)sig;  
  evl_printf("Got signal, exiting.\n");
  pthread_cancel (thid_square);
  pthread_join (thid_square, NULL);
  exit(0);
}

int main (int ac, char **av)
{
  int err;
  struct sched_param param_square = {.sched_priority = 99 };
  pthread_attr_t thattr_square;
  char *cp;
  struct sigaction sa;
  my_printf = printf; //  use printf to provoke a mode switch
  while (--ac) {
    if ((cp = *++av) == NULL)
      break;
    if (*cp == '-' && *++cp) {
      switch(*cp) {
      case 'r' : // evl_print is OOB safe
    my_printf = evl_printf;
	break;

      default: 
	fprintf (stderr, "Usage: %s [-r]\n", av[0]);
	exit (1);
      }
    }
    else
      break;
  }

  signal(SIGINT, cleanup_upon_sig);
  signal(SIGTERM, cleanup_upon_sig);
  signal(SIGHUP, cleanup_upon_sig);
  signal(SIGALRM, cleanup_upon_sig);

  //signal(SIGDEBUG, got_sigdebug);

  sigemptyset(&sa.sa_mask);
  sa.sa_sigaction = warn_upon_switch;
  sa.sa_flags = SA_SIGINFO;
  sigaction(SIGDEBUG, &sa, NULL);


  pthread_create(&thid_square, NULL, thread_square, NULL);
  pthread_join(thid_square, NULL);

  pause();

  return 0;
}
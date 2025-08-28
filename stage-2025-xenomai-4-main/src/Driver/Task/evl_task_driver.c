#include <linux/module.h>
#include <linux/init.h>
#include <linux/ktime.h>
#include <evl/clock.h>      
#include <evl/sched.h>      
#include <evl/thread.h>     

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KRIVOKUCA ZORAN");
MODULE_DESCRIPTION("EVL periodic task example");

#define HT_PERIOD_NS 1000000000LL  /* 1 000 000 000 ns = 1 s */

static struct evl_kthread hello_kthread;

static void hello_task(void *cookie)
{
    unsigned long overruns = 0;
    int ret, count = 0;

    // Arm the periodic timer
    ret = evl_set_period(&evl_mono_clock,EVL_INFINITE,HT_PERIOD_NS);    
    if (ret) {
        pr_err("hello_task: evl_set_period failed: %d\n", ret);
        return;
    }
    // if the kthread is stopped then we should stop the task as the kthread served its purpose
    while (!evl_kthread_should_stop()) {
        ret = evl_wait_period(&overruns);
        if (ret == -EINTR)
            break;
        else if (ret) {
            pr_err("hello_task: evl_wait_period error: %d\n", ret);
            continue;
        }
        pr_info("hello_task %d overrun= %lu\n", count++, overruns);
    }

    pr_info("hello_task stopped!\n");
}

static int __init hello_init(void)
{
    int ret;
    // Initialize the kthread
    ret = evl_run_kthread(&hello_kthread,hello_task,NULL,99,EVL_CLONE_PUBLIC,"hello_task");
    if (ret) {
        pr_err("failed to start hello_task: %d\n", ret);
        return ret;
    }

    pr_info("hello_task started\n");
    return 0;
}

static void __exit hello_exit(void)
{
    evl_stop_kthread(&hello_kthread);
    pr_info("hello_task exited\n");
}

module_init(hello_init);
module_exit(hello_exit);

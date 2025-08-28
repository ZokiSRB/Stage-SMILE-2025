#include <stdio.h>
#include <stdlib.h>
#include <evl/clock.h>
#include <evl/sys.h>    

int main()
{
    struct timespec ts;
    int ret, mode;

    printf("Starting EVL example program...\n");

    mode = evl_get_current_mode();
    if (mode < 0) {
        fprintf(stderr, "Failed to get current mode: error %d\n", -mode);
        return EXIT_FAILURE;
    }
    printf("Current thread mode: %s\n", mode == 0 ? "In-band" : "Out-of-band");

    printf("Reading monotonic clock...\n");
    ret = evl_read_clock(EVL_CLOCK_MONOTONIC, &ts); 

        fprintf(stderr, "Failed to read clock: error %d\n", -ret);
        return EXIT_FAILURE;
    }
    printf("Monotonic time: %ld seconds, %ld nanoseconds\n", ts.tv_sec, ts.tv_nsec);

    return EXIT_SUCCESS;
}
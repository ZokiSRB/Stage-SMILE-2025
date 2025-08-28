#include <stdio.h>
#include <stdlib.h>
#include <evl/clock.h>

int main()
{
    struct timespec ts;
    int ret;

    printf("Reading monotonic clock...\n");

    ret = evl_read_clock(EVL_CLOCK_MONOTONIC, &ts);
    if (ret) {
        fprintf(stderr, "Failed to read clock: error %d\n", -ret);
        return EXIT_FAILURE;
    }

    printf("Current time: %ld seconds, %ld nanoseconds\n", ts.tv_sec, ts.tv_nsec);

    return EXIT_SUCCESS;
}
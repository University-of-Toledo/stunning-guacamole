#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <gpiod.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CHIP_PATH          "/dev/gpiochip0" // Check `gpiodetect` (may be /dev/gpiochip4 on Pi 5)
#define BUTTON_GPIO        23
#define LED_GPIO           17
#define SAMPLE_INTERVAL_NS 1000000L         // 1 ms fixed sampling interval
#define DEBOUNCE_MS        30               // 30 ms stability window

static volatile sig_atomic_t keep_running = 1;

static void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
}

static void timespec_add_ns(struct timespec *ts, long ns) {
    ts->tv_nsec += ns;
    while (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec += 1;
        ts->tv_nsec -= 1000000000L;
    }
}

static int64_t timespec_diff_ms(const struct timespec *start, const struct timespec *end) {
    return (int64_t)(end->tv_sec - start->tv_sec) * 1000LL +
           (int64_t)(end->tv_nsec - start->tv_nsec) / 1000000LL;
}

int main(void) {
    struct gpiod_chip *chip = NULL;
    struct gpiod_line_settings *btn_settings = NULL;
    struct gpiod_line_settings *led_settings = NULL;
    struct gpiod_line_config *line_cfg = NULL;
    struct gpiod_request_config *req_cfg = NULL;
    struct gpiod_line_request *request = NULL;
    int exit_code = EXIT_FAILURE;

    // Handle both Ctrl+C (SIGINT) and termination signals (SIGTERM) cleanly
    struct sigaction sa = {0};
    sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // 1. Open GPIO chip
    chip = gpiod_chip_open(CHIP_PATH);
    if (!chip) {
        perror("gpiod_chip_open failed");
        goto cleanup;
    }

    // 2. Allocate line and request configuration structures
    btn_settings = gpiod_line_settings_new();
    led_settings = gpiod_line_settings_new();
    line_cfg = gpiod_line_config_new();
    req_cfg = gpiod_request_config_new();
    if (!btn_settings || !led_settings || !line_cfg || !req_cfg) {
        perror("Failed to allocate libgpiod configuration objects");
        goto cleanup;
    }

    // 3. Configure GPIO23 as input with internal pull-up bias enabled
    gpiod_line_settings_set_direction(btn_settings, GPIOD_LINE_DIRECTION_INPUT);
    gpiod_line_settings_set_bias(btn_settings, GPIOD_LINE_BIAS_PULL_UP);

    // 4. Configure GPIO17 as output, initialized LOW/off (INACTIVE)
    gpiod_line_settings_set_direction(led_settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(led_settings, GPIOD_LINE_VALUE_INACTIVE);

    unsigned int btn_offset = BUTTON_GPIO;
    unsigned int led_offset = LED_GPIO;
    if (gpiod_line_config_add_line_settings(line_cfg, &btn_offset, 1, btn_settings) < 0 ||
        gpiod_line_config_add_line_settings(line_cfg, &led_offset, 1, led_settings) < 0) {
        perror("gpiod_line_config_add_line_settings failed");
        goto cleanup;
    }

    gpiod_request_config_set_consumer(req_cfg, "momentary-btn-led");

    // 5. Request both GPIO lines and check return value
    request = gpiod_chip_request_lines(chip, req_cfg, line_cfg);
    if (!request) {
        perror("gpiod_chip_request_lines failed");
        goto cleanup;
    }

    // Free temporary configuration structs now that the request is active
    gpiod_request_config_free(req_cfg);     req_cfg = NULL;
    gpiod_line_config_free(line_cfg);       line_cfg = NULL;
    gpiod_line_settings_free(led_settings); led_settings = NULL;
    gpiod_line_settings_free(btn_settings); btn_settings = NULL;

    // 6. Read initial button state and initialize CLOCK_MONOTONIC timestamps
    enum gpiod_line_value stable_val = gpiod_line_request_get_value(request, BUTTON_GPIO);
    if (stable_val == GPIOD_LINE_VALUE_ERROR) {
        perror("Initial gpiod_line_request_get_value failed");
        goto cleanup;
    }
    enum gpiod_line_value last_raw_val = stable_val;

    struct timespec sample_ts;
    struct timespec last_change_ts;
    struct timespec next_wake_ts;

    clock_gettime(CLOCK_MONOTONIC, &last_change_ts);
    next_wake_ts = last_change_ts;

    printf("Monitoring GPIO23 (Hold button = LED ON, Release = LED OFF). Press Ctrl+C to exit.\n");

    // 7. Fixed-interval sampling and time-based debounce loop
    while (keep_running) {
        timespec_add_ns(&next_wake_ts, SAMPLE_INTERVAL_NS);

        enum gpiod_line_value raw_val = gpiod_line_request_get_value(request, BUTTON_GPIO);
        clock_gettime(CLOCK_MONOTONIC, &sample_ts);

        if (raw_val == GPIOD_LINE_VALUE_ERROR) {
            perror("gpiod_line_request_get_value failed");
            goto cleanup;
        }

        if (raw_val != last_raw_val) {
            // Raw state changed: reset stability timer
            last_raw_val = raw_val;
            last_change_ts = sample_ts;
        } else if (raw_val != stable_val &&
                   timespec_diff_ms(&last_change_ts, &sample_ts) >= DEBOUNCE_MS) {
            // Raw state remained stable for >= DEBOUNCE_MS: accept state change
            stable_val = raw_val;

            // Pull-up wiring: INACTIVE (0) = pressed, ACTIVE (1) = released
            enum gpiod_line_value target_led = (stable_val == GPIOD_LINE_VALUE_INACTIVE)
                                                   ? GPIOD_LINE_VALUE_ACTIVE   // Press -> HIGH
                                                   : GPIOD_LINE_VALUE_INACTIVE; // Release -> LOW

            if (gpiod_line_request_set_value(request, LED_GPIO, target_led) < 0) {
                perror("gpiod_line_request_set_value failed");
                goto cleanup;
            }

            printf("[%ld.%06ld] Debounced %s -> GPIO17 %s\n",
                   (long)sample_ts.tv_sec,
                   sample_ts.tv_nsec / 1000L,
                   (stable_val == GPIOD_LINE_VALUE_INACTIVE) ? "PRESS" : "RELEASE",
                   (target_led == GPIOD_LINE_VALUE_ACTIVE) ? "HIGH (ON)" : "LOW (OFF)");
        }

        int rc;
        do {
            rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next_wake_ts, NULL);
        } while (rc == EINTR && keep_running);
    }

    // Normal exit requested via signal
    exit_code = EXIT_SUCCESS;

cleanup:
    // 8. Clean-exit path: turn LED off, release both GPIO lines, and close chip
    if (request) {
        if (gpiod_line_request_set_value(request, LED_GPIO, GPIOD_LINE_VALUE_INACTIVE) < 0) {
            perror("Cleanup: failed to set GPIO17 LOW");
            exit_code = EXIT_FAILURE;
        }
        gpiod_line_request_release(request); // Releases both GPIO23 and GPIO17
    }
    if (req_cfg)      gpiod_request_config_free(req_cfg);
    if (line_cfg)     gpiod_line_config_free(line_cfg);
    if (led_settings) gpiod_line_settings_free(led_settings);
    if (btn_settings) gpiod_line_settings_free(btn_settings);
    if (chip)         gpiod_chip_close(chip);

    printf("\nClean exit complete: LED off, GPIO lines released, chip closed.\n");
    return exit_code;
}

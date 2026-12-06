/*
 * Author: Fiza Shaikh
 * Exercise: Lab 14: Button with Debounce
 * Description: Reads an active-low push-button on GPIO23 with internal pull-up,
 *              debounces it using CLOCK_MONOTONIC, and drives an LED on GPIO17.
 */

#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <gpiod.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CHIP_PATH "/dev/gpiochip0"
#define LED_PIN 17
#define BTN_PIN 23
#define DEBOUNCE_MS 30L
#define POLL_NS 2000000L

static volatile sig_atomic_t keep_running = 1;

void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
}

long elapsed_ms(struct timespec start, struct timespec end) {
    long sec_diff = end.tv_sec - start.tv_sec;
    long nsec_diff = end.tv_nsec - start.tv_nsec;
    return (sec_diff * 1000L) + (nsec_diff / 1000000L);
}

int main(void) {
    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGINT, &sa, NULL) < 0) {
        perror("sigaction");
        return 1;
    }

    int result = 1;
    unsigned int led_offset = LED_PIN;
    unsigned int btn_offset = BTN_PIN;
    struct gpiod_chip *chip = NULL;
    struct gpiod_line_settings *led_settings = NULL;
    struct gpiod_line_settings *btn_settings = NULL;
    struct gpiod_line_config *line_cfg = NULL;
    struct gpiod_request_config *req_cfg = NULL;
    struct gpiod_line_request *req = NULL;

    chip = gpiod_chip_open(CHIP_PATH);
    if (!chip) {
        perror("gpiod_chip_open");
        goto cleanup;
    }

    led_settings = gpiod_line_settings_new();
    if (!led_settings) {
        perror("gpiod_line_settings_new");
        goto cleanup;
    }
    if (gpiod_line_settings_set_direction(led_settings, GPIOD_LINE_DIRECTION_OUTPUT) < 0) {
        perror("gpiod_line_settings_set_direction");
        goto cleanup;
    }
    if (gpiod_line_settings_set_output_value(led_settings, GPIOD_LINE_VALUE_INACTIVE) < 0) {
        perror("gpiod_line_settings_set_output_value");
        goto cleanup;
    }

    btn_settings = gpiod_line_settings_new();
    if (!btn_settings) {
        perror("gpiod_line_settings_new");
        goto cleanup;
    }
    if (gpiod_line_settings_set_direction(btn_settings, GPIOD_LINE_DIRECTION_INPUT) < 0) {
        perror("gpiod_line_settings_set_direction");
        goto cleanup;
    }
    if (gpiod_line_settings_set_bias(btn_settings, GPIOD_LINE_BIAS_PULL_UP) < 0) {
        perror("gpiod_line_settings_set_bias");
        goto cleanup;
    }

    line_cfg = gpiod_line_config_new();
    if (!line_cfg) {
        perror("gpiod_line_config_new");
        goto cleanup;
    }
    if (gpiod_line_config_add_line_settings(line_cfg, &led_offset, 1, led_settings) < 0) {
        perror("gpiod_line_config_add_line_settings");
        goto cleanup;
    }
    if (gpiod_line_config_add_line_settings(line_cfg, &btn_offset, 1, btn_settings) < 0) {
        perror("gpiod_line_config_add_line_settings");
        goto cleanup;
    }

    req_cfg = gpiod_request_config_new();
    if (!req_cfg) {
        perror("gpiod_request_config_new");
        goto cleanup;
    }
    gpiod_request_config_set_consumer(req_cfg, "button_debounce");

    req = gpiod_chip_request_lines(chip, req_cfg, line_cfg);
    if (!req) {
        perror("gpiod_chip_request_lines");
        goto cleanup;
    }

    int stable_pressed = 0;
    int last_raw_pressed = 0;
    struct timespec change_time;
    if (clock_gettime(CLOCK_MONOTONIC, &change_time) < 0) {
        perror("clock_gettime");
        goto cleanup;
    }

    struct timespec sleep_ts;
    sleep_ts.tv_sec = 0;
    sleep_ts.tv_nsec = POLL_NS;

    printf("Monitoring button on GPIO23 (Ctrl+C to exit)...\n");

    while (keep_running) {
        enum gpiod_line_value val = gpiod_line_request_get_value(req, btn_offset);
        if (val == GPIOD_LINE_VALUE_ERROR) {
            perror("gpiod_line_request_get_value");
            goto cleanup;
        }

        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) < 0) {
            perror("clock_gettime");
            goto cleanup;
        }

        int raw_pressed = (val == GPIOD_LINE_VALUE_INACTIVE) ? 1 : 0;

        if (raw_pressed != last_raw_pressed) {
            last_raw_pressed = raw_pressed;
            change_time = now;
        } else if (raw_pressed != stable_pressed && elapsed_ms(change_time, now) >= DEBOUNCE_MS) {
            stable_pressed = raw_pressed;
            enum gpiod_line_value led_val = stable_pressed ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE;

            if (gpiod_line_request_set_value(req, led_offset, led_val) < 0) {
                perror("gpiod_line_request_set_value");
                goto cleanup;
            }

            if (stable_pressed) {
                printf("Button PRESSED -> LED ON\n");
            } else {
                printf("Button RELEASED -> LED OFF\n");
            }
        }

        if (nanosleep(&sleep_ts, NULL) < 0 && errno != EINTR) {
            perror("nanosleep");
            goto cleanup;
        }
    }

    result = 0;

cleanup:
    if (req) {
        if (gpiod_line_request_set_value(req, led_offset, GPIOD_LINE_VALUE_INACTIVE) < 0) {
            perror("gpiod_line_request_set_value");
            result = 1;
        }
        gpiod_line_request_release(req);
    }
    if (req_cfg) {
        gpiod_request_config_free(req_cfg);
    }
    if (line_cfg) {
        gpiod_line_config_free(line_cfg);
    }
    if (btn_settings) {
        gpiod_line_settings_free(btn_settings);
    }
    if (led_settings) {
        gpiod_line_settings_free(led_settings);
    }
    if (chip) {
        gpiod_chip_close(chip);
    }

    return result;
}

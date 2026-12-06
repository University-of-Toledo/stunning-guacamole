/*
 * Author: Fiza Shaikh
 * Exercise: Lab 16: Morse Code Blinker
 * Description: Translates a command-line string into Morse code and blinks
 *              an LED on GPIO17 using libgpiod and nanosleep.
 */

#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <gpiod.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CHIP_PATH "/dev/gpiochip0"
#define LED_PIN 17
#define DEFAULT_UNIT_MS 200L

struct MorseCode {
    char symbol;
    const char *pattern;
};

static const struct MorseCode MORSE_TABLE[] = {
    {'A', ".-"},    {'B', "-..."},  {'C', "-.-."},  {'D', "-.."},
    {'E', "."},     {'F', "..-."},  {'G', "--."},   {'H', "...."},
    {'I', ".."},    {'J', ".---"},  {'K', "-.-"},   {'L', ".-.."},
    {'M', "--"},    {'N', "-."},    {'O', "---"},   {'P', ".--."},
    {'Q', "--.-"},  {'R', ".-."},   {'S', "..."},   {'T', "-"},
    {'U', "..-"},   {'V', "...-"},  {'W', ".--"},   {'X', "-..-"},
    {'Y', "-.--"},  {'Z', "--.."},
    {'0', "-----"}, {'1', ".----"}, {'2', "..---"}, {'3', "...--"},
    {'4', "....-"}, {'5', "....."}, {'6', "-...."}, {'7', "--..."},
    {'8', "---.."}, {'9', "----."}
};

static const int TABLE_SIZE = 36;

int delay_units(int units, long unit_ms) {
    long total_ms = units * unit_ms;
    struct timespec req;
    req.tv_sec = total_ms / 1000;
    req.tv_nsec = (total_ms % 1000) * 1000000L;

    while (nanosleep(&req, &req) == -1) {
        if (errno != EINTR) {
            perror("nanosleep");
            return -1;
        }
    }
    return 0;
}

const char *find_pattern(char ch) {
    char upper = (char)toupper((unsigned char)ch);
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (MORSE_TABLE[i].symbol == upper) {
            return MORSE_TABLE[i].pattern;
        }
    }
    return NULL;
}

int blink_pattern(struct gpiod_line_request *req, unsigned int pin,
                  const char *pattern, long unit_ms) {
    int len = (int)strlen(pattern);

    for (int i = 0; i < len; i++) {
        int on_units = 1;
        if (pattern[i] == '-') {
            on_units = 3;
        }

        if (gpiod_line_request_set_value(req, pin, GPIOD_LINE_VALUE_ACTIVE) < 0) {
            perror("gpiod_line_request_set_value");
            return -1;
        }
        if (delay_units(on_units, unit_ms) < 0) {
            return -1;
        }
        if (gpiod_line_request_set_value(req, pin, GPIOD_LINE_VALUE_INACTIVE) < 0) {
            perror("gpiod_line_request_set_value");
            return -1;
        }

        if (i < len - 1) {
            if (delay_units(1, unit_ms) < 0) {
                return -1;
            }
        }
    }
    return 0;
}

int transmit_text(struct gpiod_line_request *req, unsigned int pin,
                  const char *text, long unit_ms) {
    int has_prev_letter = 0;
    int need_word_gap = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        char c = text[i];

        if (c == ' ' || c == '\t' || c == '\n') {
            if (has_prev_letter) {
                need_word_gap = 1;
            }
            continue;
        }

        const char *pattern = find_pattern(c);
        if (pattern == NULL) {
            fprintf(stderr, "Warning: unsupported character '%c' skipped\n", c);
            continue;
        }

        if (need_word_gap) {
            if (delay_units(7, unit_ms) < 0) {
                return -1;
            }
            need_word_gap = 0;
        } else if (has_prev_letter) {
            if (delay_units(3, unit_ms) < 0) {
                return -1;
            }
        }

        printf("%c: %s\n", (char)toupper((unsigned char)c), pattern);
        if (blink_pattern(req, pin, pattern, unit_ms) < 0) {
            return -1;
        }
        has_prev_letter = 1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "Usage: %s <message> [unit_ms]\n", argv[0]);
        return 1;
    }

    const char *message = argv[1];
    long unit_ms = DEFAULT_UNIT_MS;

    if (argc == 3) {
        char *end = NULL;
        errno = 0;
        unit_ms = strtol(argv[2], &end, 10);
        if (errno != 0 || end == argv[2] || *end != '\0' || unit_ms <= 0) {
            fprintf(stderr, "Error: unit_ms must be a positive number\n");
            return 1;
        }
    }

    int result = 1;
    unsigned int pin = LED_PIN;
    struct gpiod_chip *chip = NULL;
    struct gpiod_line_settings *settings = NULL;
    struct gpiod_line_config *line_cfg = NULL;
    struct gpiod_request_config *req_cfg = NULL;
    struct gpiod_line_request *req = NULL;

    chip = gpiod_chip_open(CHIP_PATH);
    if (!chip) {
        perror("gpiod_chip_open");
        goto cleanup;
    }

    settings = gpiod_line_settings_new();
    if (!settings) {
        perror("gpiod_line_settings_new");
        goto cleanup;
    }
    if (gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT) < 0) {
        perror("gpiod_line_settings_set_direction");
        goto cleanup;
    }
    if (gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_INACTIVE) < 0) {
        perror("gpiod_line_settings_set_output_value");
        goto cleanup;
    }

    line_cfg = gpiod_line_config_new();
    if (!line_cfg) {
        perror("gpiod_line_config_new");
        goto cleanup;
    }
    if (gpiod_line_config_add_line_settings(line_cfg, &pin, 1, settings) < 0) {
        perror("gpiod_line_config_add_line_settings");
        goto cleanup;
    }

    req_cfg = gpiod_request_config_new();
    if (!req_cfg) {
        perror("gpiod_request_config_new");
        goto cleanup;
    }
    gpiod_request_config_set_consumer(req_cfg, "morse_blinker");

    req = gpiod_chip_request_lines(chip, req_cfg, line_cfg);
    if (!req) {
        perror("gpiod_chip_request_lines");
        goto cleanup;
    }

    if (transmit_text(req, pin, message, unit_ms) == 0) {
        result = 0;
    }

cleanup:
    if (req) {
        if (gpiod_line_request_set_value(req, pin, GPIOD_LINE_VALUE_INACTIVE) < 0) {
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
    if (settings) {
        gpiod_line_settings_free(settings);
    }
    if (chip) {
        gpiod_chip_close(chip);
    }

    return result;
}

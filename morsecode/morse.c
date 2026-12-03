#include <ctype.h>
#include <gpiod.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHIP_PATH "/dev/gpiochip0"
#define LINE_OFFSET 17          // GPIO17 (Physical Pin 11)
#define UNIT_US 200000          // Base time unit: 200ms in microseconds

// Morse code lookup tables for A-Z and 0-9
const char *LETTERS[] = {
    ".-",   "-...", "-.-.", "-..",  ".",    "..-.", "--.",  "....", "..",    // A-I
    ".---", "-.-",  ".-..", "--",   "-.",   "---",  ".--.", "--.-", ".-.",   // J-R
    "...",  "-",    "..-",  "...-", ".--",  "-..-", "-.--", "--.."           // S-Z
};

const char *NUMBERS[] = {
    "-----", ".----", "..---", "...--", "....-", // 0-4
    ".....", "-....", "--...", "---..", "----."  // 5-9
};

struct gpiod_line_request *request_output_line(const char *chip_path, unsigned int offset, const char *consumer) {
    struct gpiod_chip *chip = gpiod_chip_open(chip_path);
    if (!chip) {
        perror("Failed to open GPIO chip");
        return NULL;
    }

    struct gpiod_line_settings *settings = gpiod_line_settings_new();
    if (!settings) {
        gpiod_chip_close(chip);
        return NULL;
    }
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_INACTIVE);

    struct gpiod_line_config *line_cfg = gpiod_line_config_new();
    if (!line_cfg) {
        gpiod_line_settings_free(settings);
        gpiod_chip_close(chip);
        return NULL;
    }
    gpiod_line_config_add_line_settings(line_cfg, &offset, 1, settings);

    struct gpiod_request_config *req_cfg = gpiod_request_config_new();
    if (req_cfg) {
        gpiod_request_config_set_consumer(req_cfg, consumer);
    }

    struct gpiod_line_request *request = gpiod_chip_request_lines(chip, req_cfg, line_cfg);

    if (req_cfg) gpiod_request_config_free(req_cfg);
    gpiod_line_config_free(line_cfg);
    gpiod_line_settings_free(settings);
    gpiod_chip_close(chip);

    return request;
}

void blink_dot(struct gpiod_line_request *req) {
    putchar('.');
    fflush(stdout); // Force terminal to show '.' right as LED turns on
    gpiod_line_request_set_value(req, LINE_OFFSET, GPIOD_LINE_VALUE_ACTIVE);
    usleep(UNIT_US);
    gpiod_line_request_set_value(req, LINE_OFFSET, GPIOD_LINE_VALUE_INACTIVE);
}

void blink_dash(struct gpiod_line_request *req) {
    putchar('-');
    fflush(stdout); // Force terminal to show '-' right as LED turns on
    gpiod_line_request_set_value(req, LINE_OFFSET, GPIOD_LINE_VALUE_ACTIVE);
    usleep(UNIT_US * 3);
    gpiod_line_request_set_value(req, LINE_OFFSET, GPIOD_LINE_VALUE_INACTIVE);
}

void flash_sequence(struct gpiod_line_request *req, const char *sequence) {
    for (int i = 0; sequence[i] != '\0'; i++) {
        if (sequence[i] == '.') {
            blink_dot(req);
        } else if (sequence[i] == '-') {
            blink_dash(req);
        }

        // 1-unit pause between dots/dashes in the same character
        if (sequence[i + 1] != '\0') {
            usleep(UNIT_US);
        }
    }
}

void encode_and_blink(struct gpiod_line_request *req, char c) {
    c = toupper((unsigned char)c);

    if (c >= 'A' && c <= 'Z') {
        flash_sequence(req, LETTERS[c - 'A']);
        putchar(' '); // Visual space between letters
        fflush(stdout);
        usleep(UNIT_US * 3);
    } else if (c >= '0' && c <= '9') {
        flash_sequence(req, NUMBERS[c - '0']);
        putchar(' '); // Visual space between numbers
        fflush(stdout);
        usleep(UNIT_US * 3);
    } else if (c == ' ') {
        printf("/ "); // Standard slash separator for word breaks
        fflush(stdout);
        usleep(UNIT_US * 4);
    }
}

int main(void) {
    struct gpiod_line_request *request = request_output_line(CHIP_PATH, LINE_OFFSET, "morse-led");
    if (!request) {
        fprintf(stderr, "Error: Could not request GPIO line %d on %s\n", LINE_OFFSET, CHIP_PATH);
        return EXIT_FAILURE;
    }

    char input[256];
    printf("Enter text to blink in Morse code (Ctrl+C to exit):\n");

    while (fgets(input, sizeof(input), stdin) != NULL) {
        for (size_t i = 0; input[i] != '\0'; i++) {
            if (input[i] == '\n') continue;
            encode_and_blink(request, input[i]);
        }
        printf("\nReady for next message:\n");
    }

    gpiod_line_request_set_value(request, LINE_OFFSET, GPIOD_LINE_VALUE_INACTIVE);
    gpiod_line_request_release(request);
    return EXIT_SUCCESS;
}


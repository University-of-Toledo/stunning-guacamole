/* Author Connor Rademaker
 * morse.c
 * CSET 3150
 * Translates text into Morse code and flashes an LED
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h> 
#include <stdlib.h> 
#include <ctype.h> 
#include <gpiod.h> 
#include <time.h> 

#define CHIP_PATH "/dev/gpiochip0"
#define GPIO_LINE 17
#define DEFAULT_UNIT_MS 200

struct MorseCode {
    char symbol;
    const char *pattern;
};

const struct MorseCode morse_table[] = {
    {'A', ".-"},    {'B', "-..."},  {'C', "-.-."},
    {'D', "-.."},   {'E', "."},     {'F', "..-."},
    {'G', "--."},   {'H', "...."},  {'I', ".."},
    {'J', ".---"},  {'K', "-.-"},   {'L', ".-.."},
    {'M', "--"},    {'N', "-."},    {'O', "---"},
    {'P', ".--."},  {'Q', "--.-"},  {'R', ".-."},
    {'S', "..."},   {'T', "-"},     {'U', "..-"},
    {'V', "...-"},  {'W', ".--"},   {'X', "-..-"},
    {'Y', "-.--"},  {'Z', "--.."},

    {'0', "-----"}, {'1', ".----"}, {'2', "..---"},
    {'3', "...--"}, {'4', "....-"}, {'5', "....."},
    {'6', "-...."}, {'7', "--..."}, {'8', "---.."},
    {'9', "----."}
};

void sleep_ms(unsigned int milliseconds)
{
    struct timespec delay;

    delay.tv_sec = milliseconds / 1000;
    delay.tv_nsec = (milliseconds % 1000) * 1000000L;

    nanosleep(&delay, NULL);
}

void set_led(struct gpiod_line_request *request, enum gpiod_line_value value)
{
    gpiod_line_request_set_value(request, GPIO_LINE, value);
}

const char *translate_character(char c)
{
    c = (char)toupper((unsigned char)c);

    for (size_t i = 0; i < sizeof(morse_table) / sizeof(morse_table[0]); i++) {

        if (morse_table[i].symbol == c) {
            return morse_table[i].pattern;
        }
    }

    return NULL;
}

struct gpiod_line_request *setup_gpio(void)
{
    struct gpiod_chip *chip;
    struct gpiod_line_settings *settings;
    struct gpiod_line_config *line_cfg;
    struct gpiod_request_config *req_cfg;
    struct gpiod_line_request *request;

    unsigned int offset = GPIO_LINE; 

    chip = gpiod_chip_open(CHIP_PATH); 

    settings = gpiod_line_settings_new(); 
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_INACTIVE);

    line_cfg = gpiod_line_config_new(); 
    gpiod_line_config_add_line_settings(line_cfg, &offset, 1, settings);

    req_cfg = gpiod_request_config_new();
    gpiod_request_config_set_consumer(req_cfg, "morse-led"); 

    request = gpiod_chip_request_lines(chip, req_cfg, line_cfg); 

    gpiod_request_config_free(req_cfg);
    gpiod_line_config_free(line_cfg); 
    gpiod_line_settings_free(settings); 
    gpiod_chip_close(chip);

    return request;
}

void transmit_message(struct gpiod_line_request *request, const char *message, unsigned int unit_ms)
{
    int previous_character = 0;
    int word_gap = 0;

    for (size_t i = 0; message[i] != '\0'; i++) {

        if (message[i] == ' ') {
            if (previous_character) {
                word_gap = 1;
            }
            continue;
        }

        const char *pattern = translate_character(message[i]);

        if (pattern == NULL) {
            continue;
        }

        if (previous_character) {
            if (word_gap) {
		sleep_ms(unit_ms * 7);
            } else {
                sleep_ms(unit_ms * 3);
            }
        }

        for (size_t j = 0; pattern[j] != '\0'; j++) {

            unsigned int duration;

            if (pattern[j] == '.') {
                duration = unit_ms;
                putchar('.');
            } else {
                duration = unit_ms * 3;
                putchar('-');
            }

            fflush(stdout);

            set_led(request, GPIOD_LINE_VALUE_ACTIVE);
            sleep_ms(duration);

            set_led(request, GPIOD_LINE_VALUE_INACTIVE);

            if (pattern[j + 1] != '\0') {
                sleep_ms(unit_ms);
            }
        }

        previous_character = 1;
        word_gap = 0;

        putchar(' ');
        fflush(stdout);
    }

    printf("\n");
}

int main(int argc, char *argv[])
{
    unsigned int unit_ms = DEFAULT_UNIT_MS;

    if (argc >= 3) {
        unit_ms = (unsigned int)atoi(argv[2]);
    }

    struct gpiod_line_request *request = setup_gpio();

    transmit_message(request, argv[1], unit_ms);

    set_led(request, GPIOD_LINE_VALUE_INACTIVE);
    gpiod_line_request_release(request);

    return 0;
}
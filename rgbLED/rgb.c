/*
 * rgb.c
 *
 * Author:      Jeremias Ortiz (borrowed from Instructor)
 * Exercise:    CSET 3150 Lab 13 - Multi-Color LED
 * Description: Drives a common-cathode RGB LED from three GPIO output
 *              lines using libgpiod. Each color channel (red, green,
 *              blue) is switched fully on or off, which gives eight
 *              colors: off, red, green, blue, yellow, cyan, magenta,
 *              and white.
 *
 *              Modes:
 *                ./rgb                   cycle through all colors
 *                ./rgb -c <color>        show one color until Ctrl+C
 *                ./rgb -d <ms> -n <N>    cycle with a custom delay,
 *                                        N times (0 = until Ctrl+C)
 *                ./rgb -a                common-anode LED (inverts
 *                                        every output)
 *                ./rgb -g /dev/gpiochipN use a specific GPIO chip
 *
 *              Boards: Raspberry Pi 4 and Raspberry Pi 5. The program
 *              finds the chip that drives the 40-pin header by its
 *              label (pinctrl-bcm2711 on the Pi 4, pinctrl-rp1 on the
 *              Pi 5), so it works no matter which /dev/gpiochipN
 *              number the kernel assigns.
 *
 *              Wiring (BCM numbering, physical pin in parentheses):
 *                GPIO17 (pin 11) -> 330 ohm -> red anode
 *                GPIO27 (pin 13) -> 330 ohm -> green anode
 *                GPIO22 (pin 15) -> 330 ohm -> blue anode
 *                GND    (pin 9)  -> common cathode (longest lead)
 *
 *              Builds against either libgpiod API:
 *                v1 (1.6.x): default
 *                v2 (2.x):   compile with -DGPIOD_API_V2 (the
 *                            Makefile detects this automatically)
 *
 *              Every fallible call is checked, and the LED is turned
 *              off and all GPIO resources are released on every exit
 *              path, including Ctrl+C (SIGINT) and SIGTERM.
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <gpiod.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

/* ---- Hardware configuration ------------------------------------------ */

#define CONSUMER    "lab13-rgb"
#define NUM_LINES   3
#define MAX_CHIPS   16
#define PATH_LEN    32

/*
 * The 40-pin header is driven by a different GPIO controller on each Pi:
 *   Pi 4 (BCM2711): label "pinctrl-bcm2711", usually /dev/gpiochip0
 *   Pi 5 (RP1):     label "pinctrl-rp1", /dev/gpiochip4 on older
 *                   kernels and /dev/gpiochip0 on newer ones
 * Rather than hardcode a path, we scan /dev/gpiochip* and pick the chip
 * whose label matches. On both boards the line offset equals the BCM
 * GPIO number, so GPIO17 is offset 17.
 */
static const char *const HEADER_LABELS[] = {
	"pinctrl-rp1",          /* Pi 5     */
	"pinctrl-bcm2711",      /* Pi 4     */
	"pinctrl-bcm2835",      /* Pi 3 and earlier */
};
#define NUM_HEADER_LABELS (sizeof(HEADER_LABELS) / sizeof(HEADER_LABELS[0]))

/* Line offsets match BCM GPIO numbers on the header chip. */
static const unsigned int LINE_OFFSETS[NUM_LINES] = { 17, 27, 22 };
enum { CH_RED = 0, CH_GREEN = 1, CH_BLUE = 2 };

#define DEFAULT_DELAY_MS 500L
#define MAX_DELAY_MS     60000L

/* ---- Colors ------------------------------------------------------------ */

/* Bit 0 = red, bit 1 = green, bit 2 = blue. */
#define C_R 0x1u
#define C_G 0x2u
#define C_B 0x4u

struct color {
	const char  *name;
	unsigned int mask;
};

static const struct color COLORS[] = {
	{ "off",     0u                },
	{ "red",     C_R               },
	{ "green",   C_G               },
	{ "blue",    C_B               },
	{ "yellow",  C_R | C_G         },
	{ "cyan",    C_G | C_B         },
	{ "magenta", C_R | C_B         },
	{ "white",   C_R | C_G | C_B   },
};
#define NUM_COLORS (sizeof(COLORS) / sizeof(COLORS[0]))

/* ---- Signal handling --------------------------------------------------- */

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int sig)
{
	(void)sig;
	g_stop = 1;
}

static int install_handlers(void)
{
	struct sigaction sa;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = on_signal;
	if (sigemptyset(&sa.sa_mask) != 0) {
		perror("sigemptyset");
		return -1;
	}
	/* No SA_RESTART: we want nanosleep() to return early on Ctrl+C. */
	sa.sa_flags = 0;

	if (sigaction(SIGINT, &sa, NULL) != 0) {
		perror("sigaction(SIGINT)");
		return -1;
	}
	if (sigaction(SIGTERM, &sa, NULL) != 0) {
		perror("sigaction(SIGTERM)");
		return -1;
	}
	return 0;
}

/* ---- GPIO abstraction (hides v1 / v2 differences) ---------------------- */

struct rgb_led {
	struct gpiod_chip *chip;
#ifdef GPIOD_API_V2
	struct gpiod_line_request *request;
#else
	struct gpiod_line_bulk bulk;
	int requested;
#endif
	int common_anode;              /* 1 = invert outputs            */
};

/* Convert a logical on/off into the electrical value for this LED type. */
static int level(const struct rgb_led *led, int on)
{
	return led->common_anode ? !on : on;
}

/* ---- Chip discovery (Pi 4 and Pi 5) -------------------------------------- */

static int is_header_label(const char *label)
{
	size_t i;

	if (label == NULL)
		return 0;
	for (i = 0; i < NUM_HEADER_LABELS; i++) {
		if (strcmp(label, HEADER_LABELS[i]) == 0)
			return 1;
	}
	return 0;
}

/*
 * Return the label of the chip at path in buf, or -1 if the chip cannot
 * be opened. A missing /dev/gpiochipN is normal while scanning, so only
 * unexpected errors are reported.
 */
static int chip_label(const char *path, char *buf, size_t len)
{
	struct gpiod_chip *chip;
	const char *label;
	int ret = -1;
#ifdef GPIOD_API_V2
	struct gpiod_chip_info *info;
#endif

	chip = gpiod_chip_open(path);
	if (chip == NULL) {
		if (errno != ENOENT)
			perror(path);
		return -1;
	}
#ifdef GPIOD_API_V2
	info = gpiod_chip_get_info(chip);
	if (info == NULL) {
		perror("gpiod_chip_get_info");
	} else {
		label = gpiod_chip_info_get_label(info);
		if (label != NULL) {
			snprintf(buf, len, "%s", label);
			ret = 0;
		}
		gpiod_chip_info_free(info);
	}
#else
	label = gpiod_chip_label(chip);
	if (label != NULL) {
		snprintf(buf, len, "%s", label);
		ret = 0;
	}
#endif
	gpiod_chip_close(chip);
	return ret;
}

/* Find the /dev/gpiochipN that drives the 40-pin header (Pi 4 or Pi 5). */
static int find_header_chip(char *path, size_t len)
{
	char label[64];
	int n;

	for (n = 0; n < MAX_CHIPS; n++) {
		snprintf(path, len, "/dev/gpiochip%d", n);
		if (chip_label(path, label, sizeof(label)) != 0)
			continue;
		if (is_header_label(label)) {
			printf("Using %s (%s)\n", path, label);
			return 0;
		}
	}
	fprintf(stderr,
		"No GPIO header chip found. Run gpiodetect, then pass the\n"
		"chip with -g, for example: -g /dev/gpiochip0\n");
	return -1;
}

#ifdef GPIOD_API_V2

static int rgb_open(struct rgb_led *led, const char *path)
{
	struct gpiod_line_settings *settings = NULL;
	struct gpiod_line_config *line_cfg = NULL;
	struct gpiod_request_config *req_cfg = NULL;
	int ret = -1;

	led->chip = NULL;
	led->request = NULL;

	led->chip = gpiod_chip_open(path);
	if (led->chip == NULL) {
		perror(path);
		return -1;
	}

	settings = gpiod_line_settings_new();
	if (settings == NULL) {
		perror("gpiod_line_settings_new");
		goto out;
	}
	if (gpiod_line_settings_set_direction(settings,
			GPIOD_LINE_DIRECTION_OUTPUT) != 0) {
		perror("gpiod_line_settings_set_direction");
		goto out;
	}
	/* Start with the LED off. */
	if (gpiod_line_settings_set_output_value(settings,
			level(led, 0) ? GPIOD_LINE_VALUE_ACTIVE
				      : GPIOD_LINE_VALUE_INACTIVE) != 0) {
		perror("gpiod_line_settings_set_output_value");
		goto out;
	}

	line_cfg = gpiod_line_config_new();
	if (line_cfg == NULL) {
		perror("gpiod_line_config_new");
		goto out;
	}
	if (gpiod_line_config_add_line_settings(line_cfg, LINE_OFFSETS,
			NUM_LINES, settings) != 0) {
		perror("gpiod_line_config_add_line_settings");
		goto out;
	}

	req_cfg = gpiod_request_config_new();
	if (req_cfg == NULL) {
		perror("gpiod_request_config_new");
		goto out;
	}
	gpiod_request_config_set_consumer(req_cfg, CONSUMER);

	led->request = gpiod_chip_request_lines(led->chip, req_cfg, line_cfg);
	if (led->request == NULL) {
		perror("gpiod_chip_request_lines");
		goto out;
	}
	ret = 0;

out:
	/* Config objects are only needed for the request; free them now. */
	if (req_cfg != NULL)
		gpiod_request_config_free(req_cfg);
	if (line_cfg != NULL)
		gpiod_line_config_free(line_cfg);
	if (settings != NULL)
		gpiod_line_settings_free(settings);
	if (ret != 0) {
		gpiod_chip_close(led->chip);
		led->chip = NULL;
	}
	return ret;
}

static int rgb_write(struct rgb_led *led, unsigned int mask)
{
	enum gpiod_line_value values[NUM_LINES];
	int i;

	for (i = 0; i < NUM_LINES; i++) {
		int on = (mask >> i) & 1u;
		values[i] = level(led, on) ? GPIOD_LINE_VALUE_ACTIVE
					   : GPIOD_LINE_VALUE_INACTIVE;
	}
	if (gpiod_line_request_set_values(led->request, values) != 0) {
		perror("gpiod_line_request_set_values");
		return -1;
	}
	return 0;
}

static void rgb_close(struct rgb_led *led)
{
	if (led->request != NULL) {
		gpiod_line_request_release(led->request);
		led->request = NULL;
	}
	if (led->chip != NULL) {
		gpiod_chip_close(led->chip);
		led->chip = NULL;
	}
}

#else /* libgpiod v1 */

static int rgb_open(struct rgb_led *led, const char *path)
{
	unsigned int offsets[NUM_LINES];
	int defaults[NUM_LINES];
	int i;

	led->chip = NULL;
	led->requested = 0;

	/* v1 takes a non-const offsets array, so pass a local copy. */
	for (i = 0; i < NUM_LINES; i++)
		offsets[i] = LINE_OFFSETS[i];

	led->chip = gpiod_chip_open(path);
	if (led->chip == NULL) {
		perror(path);
		return -1;
	}

	if (gpiod_chip_get_lines(led->chip, offsets, NUM_LINES,
			&led->bulk) != 0) {
		perror("gpiod_chip_get_lines");
		gpiod_chip_close(led->chip);
		led->chip = NULL;
		return -1;
	}

	/* Start with the LED off. */
	for (i = 0; i < NUM_LINES; i++)
		defaults[i] = level(led, 0);

	if (gpiod_line_request_bulk_output(&led->bulk, CONSUMER,
			defaults) != 0) {
		perror("gpiod_line_request_bulk_output");
		gpiod_chip_close(led->chip);
		led->chip = NULL;
		return -1;
	}
	led->requested = 1;
	return 0;
}

static int rgb_write(struct rgb_led *led, unsigned int mask)
{
	int values[NUM_LINES];
	int i;

	for (i = 0; i < NUM_LINES; i++)
		values[i] = level(led, (mask >> i) & 1u);

	if (gpiod_line_set_value_bulk(&led->bulk, values) != 0) {
		perror("gpiod_line_set_value_bulk");
		return -1;
	}
	return 0;
}

static void rgb_close(struct rgb_led *led)
{
	if (led->requested) {
		gpiod_line_release_bulk(&led->bulk);
		led->requested = 0;
	}
	if (led->chip != NULL) {
		gpiod_chip_close(led->chip);
		led->chip = NULL;
	}
}

#endif /* GPIOD_API_V2 */

/* ---- Helpers ------------------------------------------------------------ */

/* Sleep for ms milliseconds. Returns early (0) if a stop signal arrives. */
static int sleep_ms(long ms)
{
	struct timespec req;
	struct timespec rem;

	req.tv_sec = ms / 1000L;
	req.tv_nsec = (ms % 1000L) * 1000000L;

	while (nanosleep(&req, &rem) != 0) {
		if (errno != EINTR) {
			perror("nanosleep");
			return -1;
		}
		if (g_stop)
			return 0;
		req = rem;
	}
	return 0;
}

static const struct color *find_color(const char *name)
{
	size_t i;

	for (i = 0; i < NUM_COLORS; i++) {
		if (strcasecmp(COLORS[i].name, name) == 0)
			return &COLORS[i];
	}
	return NULL;
}

/* Parse a decimal long in [min, max]. Returns 0 on success. */
static int parse_long(const char *s, long min, long max, long *out)
{
	char *end = NULL;
	long v;

	errno = 0;
	v = strtol(s, &end, 10);
	if (errno != 0 || end == s || *end != '\0' || v < min || v > max)
		return -1;
	*out = v;
	return 0;
}

static void usage(const char *prog)
{
	size_t i;

	fprintf(stderr,
		"Usage: %s [-c color] [-d delay_ms] [-n cycles] [-a] [-g chip] [-h]\n"
		"  -c color     show one color until Ctrl+C\n"
		"  -d delay_ms  time per color when cycling (1-%ld, default %ld)\n"
		"  -n cycles    full cycles to run, 0 = until Ctrl+C (default 0)\n"
		"  -a           common-anode LED (invert outputs)\n"
		"  -g chip      GPIO chip path (default: auto-detect Pi 4 / Pi 5)\n"
		"  -h           show this help\n"
		"Colors:",
		prog, MAX_DELAY_MS, DEFAULT_DELAY_MS);
	for (i = 0; i < NUM_COLORS; i++)
		fprintf(stderr, " %s", COLORS[i].name);
	fputc('\n', stderr);
}

/* ---- Main ---------------------------------------------------------------- */

int main(int argc, char *argv[])
{
	struct rgb_led led;
	const struct color *single = NULL;
	const char *chip_arg = NULL;
	char chip_path[PATH_LEN];
	long delay_ms = DEFAULT_DELAY_MS;
	long cycles = 0;
	long done = 0;
	int status = EXIT_FAILURE;
	int opt;

	memset(&led, 0, sizeof(led));

	while ((opt = getopt(argc, argv, "c:d:n:ag:h")) != -1) {
		switch (opt) {
		case 'c':
			single = find_color(optarg);
			if (single == NULL) {
				fprintf(stderr, "Unknown color: %s\n", optarg);
				usage(argv[0]);
				return EXIT_FAILURE;
			}
			break;
		case 'd':
			if (parse_long(optarg, 1, MAX_DELAY_MS, &delay_ms) != 0) {
				fprintf(stderr, "Invalid delay: %s\n", optarg);
				return EXIT_FAILURE;
			}
			break;
		case 'n':
			if (parse_long(optarg, 0, 1000000L, &cycles) != 0) {
				fprintf(stderr, "Invalid cycle count: %s\n", optarg);
				return EXIT_FAILURE;
			}
			break;
		case 'a':
			led.common_anode = 1;
			break;
		case 'g':
			chip_arg = optarg;
			break;
		case 'h':
			usage(argv[0]);
			return EXIT_SUCCESS;
		default:
			usage(argv[0]);
			return EXIT_FAILURE;
		}
	}
	if (optind != argc) {
		usage(argv[0]);
		return EXIT_FAILURE;
	}

	if (install_handlers() != 0)
		return EXIT_FAILURE;

	if (chip_arg != NULL) {
		if (strlen(chip_arg) >= sizeof(chip_path)) {
			fprintf(stderr, "Chip path too long: %s\n", chip_arg);
			return EXIT_FAILURE;
		}
		snprintf(chip_path, sizeof(chip_path), "%s", chip_arg);
	} else if (find_header_chip(chip_path, sizeof(chip_path)) != 0) {
		return EXIT_FAILURE;
	}

	if (rgb_open(&led, chip_path) != 0)
		return EXIT_FAILURE;

	if (single != NULL) {
		/* Single-color mode: hold the color until a stop signal. */
		printf("Showing %s. Press Ctrl+C to stop.\n", single->name);
		if (fflush(stdout) == EOF)
			perror("fflush");
		if (rgb_write(&led, single->mask) != 0)
			goto cleanup;
		while (!g_stop) {
			if (sleep_ms(100) != 0)
				goto cleanup;
		}
	} else {
		/* Cycle mode: step through every color except "off". */
		printf("Cycling colors every %ld ms. Press Ctrl+C to stop.\n",
		       delay_ms);
		if (fflush(stdout) == EOF)
			perror("fflush");
		while (!g_stop && (cycles == 0 || done < cycles)) {
			size_t i;

			for (i = 1; i < NUM_COLORS && !g_stop; i++) {
				printf("  %s\n", COLORS[i].name);
				if (fflush(stdout) == EOF)
					perror("fflush");
				if (rgb_write(&led, COLORS[i].mask) != 0)
					goto cleanup;
				if (sleep_ms(delay_ms) != 0)
					goto cleanup;
			}
			done++;
		}
	}
	status = EXIT_SUCCESS;

cleanup:
	/* Always leave the LED dark, then release lines and close the chip. */
	if (led.chip != NULL && rgb_write(&led, 0u) != 0)
		status = EXIT_FAILURE;
	rgb_close(&led);
	if (g_stop)
		printf("\nStopped. LED off, GPIO released.\n");
	return status;
}

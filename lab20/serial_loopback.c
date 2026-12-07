/*
 * Author: Fiza Shaikh
 * Exercise: Lab 20: Serial Loopback
 * Description: Configures /dev/serial0 in raw mode using termios and verifies
 *              TX-to-RX loopback integrity across multiple baud rates and message sizes.
 */

#define _DEFAULT_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define SERIAL_DEV "/dev/serial0"

int setup_serial(int fd, speed_t baud) {
    struct termios tty;

    if (tcgetattr(fd, &tty) < 0) {
        perror("tcgetattr");
        return -1;
    }

    cfmakeraw(&tty);

    if (cfsetispeed(&tty, baud) < 0) {
        perror("cfsetispeed");
        return -1;
    }
    if (cfsetospeed(&tty, baud) < 0) {
        perror("cfsetospeed");
        return -1;
    }

    tty.c_cflag |= (CLOCAL | CREAD);
    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    if (tcflush(fd, TCIOFLUSH) < 0) {
        perror("tcflush");
        return -1;
    }

    if (tcsetattr(fd, TCSANOW, &tty) < 0) {
        perror("tcsetattr");
        return -1;
    }

    return 0;
}

int write_all(int fd, const unsigned char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = write(fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("write");
            return -1;
        }
        if (n == 0) {
            fprintf(stderr, "write returned 0 bytes\n");
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

int read_all(int fd, unsigned char *buf, size_t len) {
    size_t total = 0;
    while (total < len) {
        ssize_t n = read(fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("read");
            return -1;
        }
        if (n == 0) {
            fprintf(stderr, "read returned EOF early\n");
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

int run_test(int fd, speed_t baud, const char *baud_name, const char *msg) {
    size_t len = strlen(msg);
    unsigned char *rx_buf = malloc(len + 1);
    if (!rx_buf) {
        perror("malloc");
        return 0;
    }
    memset(rx_buf, 0, len + 1);

    if (setup_serial(fd, baud) < 0) {
        free(rx_buf);
        return 0;
    }

    if (write_all(fd, (const unsigned char *)msg, len) < 0) {
        free(rx_buf);
        return 0;
    }

    if (read_all(fd, rx_buf, len) < 0) {
        free(rx_buf);
        return 0;
    }

    int passed = (memcmp(msg, rx_buf, len) == 0);
    printf("[%s] (%zu bytes): %s\n", baud_name, len, passed ? "PASS" : "FAIL");

    free(rx_buf);
    return passed;
}

int main(void) {
    int fd = open(SERIAL_DEV, O_RDWR | O_NOCTTY);
    if (fd < 0) {
        perror("open /dev/serial0");
        return 1;
    }

    struct termios orig_tty;
    int has_orig = (tcgetattr(fd, &orig_tty) == 0);

    const char *short_msg = "Hello UART!";
    const char *long_msg =
        "The quick brown fox jumps over the lazy dog 0123456789! "
        "Testing multi-byte serial loopback transfer across /dev/serial0.";

    int passed = 0;
    int total = 4;

    passed += run_test(fd, B9600, "9600 baud", short_msg);
    passed += run_test(fd, B9600, "9600 baud", long_msg);
    passed += run_test(fd, B115200, "115200 baud", short_msg);
    passed += run_test(fd, B115200, "115200 baud", long_msg);

    printf("\nSummary: %d/%d tests passed.\n", passed, total);

    if (has_orig) {
        if (tcsetattr(fd, TCSANOW, &orig_tty) < 0) {
            perror("tcsetattr restore");
        }
    }

    if (close(fd) < 0) {
        perror("close");
        return 1;
    }

    return (passed == total) ? 0 : 1;
}

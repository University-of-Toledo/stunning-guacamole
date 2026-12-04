//Serial Loopback lab #20 by Jeremias Ortiz.
//This lab is meant to demonstrate that a serial port is configured 
//entirely through the termios API: the c_iflag, c_oflag, c_cflag,
//and c_lflag fields of a struct termios control input processing,
//output processing, hardware-level settings like baud rate,
//character size,and line-discipline behavior.

#include <errno.h>       // errno, EINTR
#include <fcntl.h>       // open(), O_RDWR, O_NOCTTY
#include <signal.h>      // sigaction(), SIGINT, sig_atomic_t
#include <stdbool.h>     // bool, true, false
#include <stddef.h>      // size_t
#include <stdint.h>      // uint8_t
#include <stdio.h>       // perror(), printf(), fprintf()
#include <stdlib.h>      // malloc(), free()
#include <string.h>      // memcmp(), memset()
#include <sys/select.h>  // select(), fd_set, struct timeval
#include <termios.h>     // termios functions and speed_t
#include <unistd.h>      // write(), read(), close()

// Global flag modified safely inside the SIGINT handler
static volatile sig_atomic_t g_keep_running = 1;

static void handle_sigint(int sig) {
    (void)sig; // Unused parameter
    g_keep_running = 0;
}

typedef enum {
    RESULT_NOT_RUN,
    RESULT_PASS,
    RESULT_FAIL,
    RESULT_ABORTED
} TestStatus;

typedef struct {
    speed_t baud_const;
    unsigned int baud_label;
    size_t msg_size;
    TestStatus status;
} TestCase;

static bool configure_serial(int fd, speed_t baud) {
    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        perror("  tcgetattr");
        return false;
    }

    cfmakeraw(&tty);

    if (cfsetispeed(&tty, baud) != 0 || cfsetospeed(&tty, baud) != 0) {
        perror("  cfsetispeed/cfsetospeed");
        return false;
    }

    tty.c_cc[VMIN]  = 1;
    tty.c_cc[VTIME] = 0;
    tty.c_cflag |= (CLOCAL | CREAD);

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("  tcsetattr");
        return false;
    }

    if (tcflush(fd, TCIOFLUSH) != 0) {
        perror("  tcflush");
        return false;
    }
    usleep(10000);
    return true;
}

static TestStatus run_loopback_test(int fd, const TestCase *tc) {
    if (!configure_serial(fd, tc->baud_const)) {
        return RESULT_FAIL;
    }

    uint8_t *tx_buf = (uint8_t *)malloc(tc->msg_size);
    uint8_t *rx_buf = (uint8_t *)malloc(tc->msg_size);
    if (!tx_buf || !rx_buf) {
        fprintf(stderr, "  Memory allocation failed for %zu bytes\n", tc->msg_size);
        free(tx_buf);
        free(rx_buf);
        return RESULT_FAIL;
    }

    for (size_t i = 0; i < tc->msg_size; i++) {
        tx_buf[i] = (uint8_t)((i * 31 + 0x55) & 0xFF);
    }

    // 1. Write loop (checks g_keep_running so Ctrl+C aborts immediately)
    size_t written = 0;
    while (written < tc->msg_size && g_keep_running) {
        ssize_t res = write(fd, tx_buf + written, tc->msg_size - written);
        if (res < 0) {
            if (errno == EINTR) continue; // Will re-check g_keep_running at top of loop
            perror("  write");
            free(tx_buf);
            free(rx_buf);
            return RESULT_FAIL;
        }
        written += (size_t)res;
    }

    if (!g_keep_running) {
        free(tx_buf);
        free(rx_buf);
        return RESULT_ABORTED;
    }

    // 2. Read loop with select() (returns EINTR immediately when Ctrl+C is pressed)
    size_t received = 0;
    while (received < tc->msg_size && g_keep_running) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(fd, &read_fds);

        struct timeval timeout = { .tv_sec = 2, .tv_usec = 0 };
        int ready = select(fd + 1, &read_fds, NULL, NULL, &timeout);
        if (ready < 0) {
            if (errno == EINTR) continue; // Interrupted by Ctrl+C; loop exits cleanly
            perror("  select");
            free(tx_buf);
            free(rx_buf);
            return RESULT_FAIL;
        }
        if (ready == 0) {
            fprintf(stderr, "  Timeout: received %zu/%zu bytes\n", received, tc->msg_size);
            free(tx_buf);
            free(rx_buf);
            return RESULT_FAIL;
        }

        ssize_t res = read(fd, rx_buf + received, tc->msg_size - received);
        if (res < 0) {
            if (errno == EINTR) continue;
            perror("  read");
            free(tx_buf);
            free(rx_buf);
            return RESULT_FAIL;
        }
        if (res == 0) {
            fprintf(stderr, "  Unexpected EOF\n");
            free(tx_buf);
            free(rx_buf);
            return RESULT_FAIL;
        }
        received += (size_t)res;
    }

    if (!g_keep_running) {
        free(tx_buf);
        free(rx_buf);
        return RESULT_ABORTED;
    }

    // 3. Byte-for-byte verification
    bool match = (memcmp(tx_buf, rx_buf, tc->msg_size) == 0);
    if (!match) {
        for (size_t i = 0; i < tc->msg_size; i++) {
            if (tx_buf[i] != rx_buf[i]) {
                fprintf(stderr, "  Mismatch at byte %zu: sent 0x%02X, got 0x%02X\n",
                        i, tx_buf[i], rx_buf[i]);
                break;
            }
        }
    }

    free(tx_buf);
    free(rx_buf);
    return match ? RESULT_PASS : RESULT_FAIL;
}

static const char *status_to_str(TestStatus status) {
    switch (status) {
        case RESULT_PASS:    return "PASS";
        case RESULT_FAIL:    return "FAIL";
        case RESULT_ABORTED: return "ABORTED";
        default:             return "SKIPPED";
    }
}

int main() {
    // Register SIGINT (Ctrl+C) handler without SA_RESTART so blocking calls wake up immediately
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) != 0) {
        perror("Error setting SIGINT handler");
        return 1;
    }

    int serial_fd = open("/dev/serial0", O_RDWR | O_NOCTTY);
    if (serial_fd == -1) {
        perror("Error opening /dev/serial0");
        return 1;
    }

    TestCase tests[] = {
        { B9600,   9600,   16,   RESULT_NOT_RUN },
        { B9600,   9600,   256,  RESULT_NOT_RUN },
        { B115200, 115200, 16,   RESULT_NOT_RUN },
        { B115200, 115200, 1024, RESULT_NOT_RUN },
        { B115200, 115200, 4096, RESULT_NOT_RUN },
        { B921600, 921600, 4096, RESULT_NOT_RUN },
    };
    const size_t num_tests = sizeof(tests) / sizeof(tests[0]);
    size_t passed_count = 0;

    printf("Running %zu serial loopback tests on /dev/serial0 (Press Ctrl+C to stop)...\n\n", num_tests);

    for (size_t i = 0; i < num_tests && g_keep_running; i++) {
        printf("[Test %zu/%zu] Baud rate: %-7u | Message size: %-5zu bytes -> ",
               i + 1, num_tests, tests[i].baud_label, tests[i].msg_size);
        fflush(stdout);

        tests[i].status = run_loopback_test(serial_fd, &tests[i]);
        printf("%s\n", status_to_str(tests[i].status));

        if (tests[i].status == RESULT_PASS) {
            passed_count++;
        }
    }

    if (!g_keep_running) {
        printf("\nCtrl+C detected! Cleaning up and closing /dev/serial0...\n");
    }


    printf("Total Passed: %zu / %zu\n", passed_count, num_tests);

    tcflush(serial_fd, TCIOFLUSH);
    close(serial_fd);

    if (!g_keep_running) {
        return 130; // Standard POSIX exit code for SIGINT (128 + 2)
    }
    return (passed_count == num_tests) ? 0 : 1;
}

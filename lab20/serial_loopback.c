/*
Author: Ozzy Finnegan
Lab 20: Serial Loopback
Description: Transmit and receive serial data using
a physical UART loopback at different  baud rates.
*/

#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <errno.h>
#include <poll.h>

#define SERIAL_PORT "/dev/ttyAMA0"

static int configure_serial(int fd, speed_t baud)
{
    struct termios tty;

    if (tcgetattr(fd, &tty) == -1)
    {
        perror("tcgetattr");
        return -1;
    }

    cfmakeraw(&tty);

    if (cfsetispeed(&tty, baud) == -1)
    {
        perror("cfsetispeed");
        return -1;
    }

    if (cfsetospeed(&tty, baud) == -1)
    {
        perror("cfsetospeed");
        return -1;
    }

    tty.c_cflag |= CLOCAL | CREAD;
    tty.c_cflag &= ~CRTSCTS;
    tty.c_cflag &= ~CSTOPB;

    tty.c_cc[VMIN] = 1;
    tty.c_cc[VTIME] = 0;

    if (tcsetattr(fd, TCSANOW, &tty) == -1)
    {
        perror("tcsetattr");
        return -1;
    }

    if (tcflush(fd, TCIOFLUSH) == -1)
    {
        perror("tcflush");
        return -1;
    }

    return 0;
}

static int write_all(int fd, const char *message, size_t length)
{
    size_t total_written = 0;

    while (total_written < length)
    {
        ssize_t bytes_written = write(fd,
            message + total_written,
            length - total_written);

        if (bytes_written < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("write");
            return -1;
        }

        if (bytes_written == 0)
        {
            fprintf(stderr, "No bytes written.\n");
            return -1;
        }

        total_written += (size_t)bytes_written;
    }

    return 0;
}

static int read_all(int fd, char *buffer, size_t length)
{
    size_t total_read = 0;

    struct pollfd serial_poll;

    serial_poll.fd = fd;
    serial_poll.events = POLLIN;

    while (total_read < length)
    {
        int ready = poll(&serial_poll, 1, 2000);

        if (ready < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("poll");
            return -1;
        }

        if (ready == 0)
        {
            fprintf(stderr, "Serial read timed out.\n");
            return -1;
        }

        if (!(serial_poll.revents & POLLIN))
        {
            fprintf(stderr, "Serial port error.\n");
            return -1;
        }

        ssize_t bytes_read = read(fd,
            buffer + total_read,
            length - total_read);

        if (bytes_read < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("read");
            return -1;
        }

        if (bytes_read == 0)
        {
            fprintf(stderr, "No bytes received.\n");
            return -1;
        }

        total_read += (size_t)bytes_read;
    }

    return 0;
}

static int test_loopback(int fd, speed_t baud, int baud_rate)
{
    const char message[] = "Hello from Raspberry Pi!";
    char received[sizeof(message)] = {0};

    size_t length = strlen(message);

    printf("\nTesting baud rate: %d\n", baud_rate);

    if (configure_serial(fd, baud) != 0)
    {
        printf("Result: FAIL\n");
        return -1;
    }

    if (write_all(fd, message, length) != 0)
    {
        printf("Result: FAIL\n");
        return -1;
    }

    printf("Sent:     %s\n", message);

    if (read_all(fd, received, length) != 0)
    {
        printf("Result: FAIL\n");
        return -1;
    }

    received[length] = '\0';

    printf("Received: %s\n", received);
    printf("Bytes transferred: %zu\n", length);

    if (memcmp(message, received, length) == 0)
    {
        printf("Result: PASS\n");
        return 0;
    }

    printf("Result: FAIL\n");
    return -1;
}

int main(void)
{
    int passed = 0;
    int failed = 0;

    int fd = open(SERIAL_PORT, O_RDWR | O_NOCTTY);

    if (fd == -1)
    {
        perror("open serial port");
        return EXIT_FAILURE;
    }

    printf("Lab 20 - Serial Loopback\n");
    printf("Serial port: %s\n", SERIAL_PORT);

    speed_t baud_settings[] = {B9600, B57600, B115200};
    int baud_rates[] = {9600, 57600, 115200};

    for (int i = 0; i < 3; i++)
    {
        if (test_loopback(fd, baud_settings[i],
                          baud_rates[i]) == 0)
        {
            passed++;
        }
        else
        {
            failed++;
        }
    }

    printf("\n----- Test Summary -----\n");
    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);

    if (close(fd) == -1)
    {
        perror("close");
        return EXIT_FAILURE;
    }

    if (failed != 0)
    {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

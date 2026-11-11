/*
 * stoplight.c  --  Bitwise operators with a 5-LED traffic light
 * EET Lab, University of Toledo
 *
 * The whole traffic light is ONE variable. Each bit is one LED:
 *
 *     bit:    4         3        2      1       0
 *     LED:  G_ARROW  Y_ARROW   GREEN  YELLOW   RED
 *
 * Wiring (Raspberry Pi 1, 2, 3, 4, or Zero):
 *     RED      GPIO 17  (pin 11)
 *     YELLOW   GPIO 27  (pin 13)
 *     GREEN    GPIO 22  (pin 15)
 *     Y_ARROW  GPIO 23  (pin 16)
 *     G_ARROW  GPIO 24  (pin 18)
 *     Each LED: GPIO pin -> 330 ohm resistor -> LED -> GND
 *
 * Build and run:
 *     gcc -Wall -o stoplight stoplight.c
 *     ./stoplight
 *
 * On a computer without GPIO (or an online compiler), the program
 * still runs and prints the LED bits on screen.
 */

#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define NUM_LEDS  5

/* One bit per LED */
#define RED       (1u << 0)    /* 00001 */
#define YELLOW    (1u << 1)    /* 00010 */
#define GREEN     (1u << 2)    /* 00100 */
#define Y_ARROW   (1u << 3)    /* 01000 */
#define G_ARROW   (1u << 4)    /* 10000 */
#define ARROWS    (Y_ARROW | G_ARROW)

/* Raspberry Pi GPIO registers (word offsets) */
#define GPFSEL0   0     /* pin function select: input/output */
#define GPSET0    7     /* write a 1 here to turn a pin ON   */
#define GPCLR0    10    /* write a 1 here to turn a pin OFF  */

/* led_pins[n] is the GPIO pin for bit n */
const int led_pins[NUM_LEDS] = { 17, 27, 22, 5, 6 }; //PIN 11, 13, 15, 29, 31 respectively//

// Points to the GPIO registers. Stays NULL if there is no Pi. //
volatile uint32_t *gpio = NULL;

void gpio_setup(void);
void show(const char *step, unsigned int signal, int seconds);


int main(void)
{
    unsigned int signal;
    int cycle;
    int i;

    gpio_setup();

    signal = RED;
    for (cycle = 0; cycle < 2; cycle++) {
        show("Red", signal, 2);

        signal = signal | G_ARROW;                  /* OR turns a bit on   */
        show("signal | G_ARROW", signal, 3);

        signal = (signal & ~ARROWS) | Y_ARROW;      /* clear arrows, add Y */
        show("(signal & ~ARROWS) | Y_ARROW", signal, 2);

        signal = signal & ~Y_ARROW;                 /* AND NOT turns it off */
        show("signal & ~Y_ARROW", signal, 1);

        signal = signal ^ (RED | GREEN);            /* XOR flips both bits */
        show("signal ^ (RED | GREEN)", signal, 3);

        signal = signal ^ (GREEN | YELLOW);         /* green -> yellow     */
        show("signal ^ (GREEN | YELLOW)", signal, 2);

        signal = signal ^ (YELLOW | RED);           /* yellow -> red       */
        show("signal ^ (YELLOW | RED)", signal, 1);
    }

    /* Flashing red: XOR the same bit over and over */
    for (i = 0; i < 6; i++) {
        signal = signal ^ RED;
        show("Flashing: signal ^ RED", signal, 1);
    }

    show("All off", 0, 0);
    return 0;
}


/* Open the Pi's GPIO registers and make the 5 LED pins outputs */
void gpio_setup(void)
{
    int fd;
    int i;
    int reg;
    int shift;

    fd = open("/dev/gpiomem", O_RDWR | O_SYNC);
    if (fd < 0) {
        printf("No Raspberry Pi GPIO found - showing LEDs on screen only.\n\n");
        return;
    }

    gpio = mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    if (gpio == MAP_FAILED) {
        gpio = NULL;
        printf("Could not map GPIO - showing LEDs on screen only.\n\n");
        return;
    }

    /* Each pin has 3 function bits. 10 pins per register.
     * 000 = input, 001 = output. */
    for (i = 0; i < NUM_LEDS; i++) {
        reg   = led_pins[i] / 10;
        shift = (led_pins[i] % 10) * 3;

        gpio[GPFSEL0 + reg] &= ~(7u << shift);   /* clear the 3 bits   */
        gpio[GPFSEL0 + reg] |=  (1u << shift);   /* set them to 001    */
    }
}


/* Print the step and the bits, light the LEDs, then wait */
void show(const char *step, unsigned int signal, int seconds)
{
    int i;
    unsigned int bit;

    printf("%-30s ", step);
    for (i = NUM_LEDS - 1; i >= 0; i--) {
        bit = (signal >> i) & 1u;                /* read bit i */
        printf("%u", bit);
    }
    printf("\n");

    if (gpio != NULL) {
        for (i = 0; i < NUM_LEDS; i++) {
            bit = (signal >> i) & 1u;
            if (bit == 1) {
                gpio[GPSET0] = 1u << led_pins[i];
            } else {
                gpio[GPCLR0] = 1u << led_pins[i];
            }
        }
    }

    sleep(seconds);
}

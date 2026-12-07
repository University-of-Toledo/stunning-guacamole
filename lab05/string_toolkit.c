/*
 * Author: Fiza Shaikh
 * Exercise: Lab 5: String Toolkit
 * Description: Writes my_strlen, my_strcpy, my_strncpy, my_strcat, and
 *              my_strcmp from scratch without using <string.h>.
 *              This file must not include <string.h>.
 */

#include <stddef.h>
#include <stdio.h>

size_t my_strlen(const char *s) {
    size_t len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

/* Assumes dest is big enough to hold src and '\0'. */
char *my_strcpy(char *dest, const char *src) {
    size_t i = 0;
    while (src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
    return dest;
}

char *my_strncpy(char *dest, const char *src, size_t dest_size) {
    if (dest_size == 0) {
        return dest;
    }

    size_t i = 0;
    while (i < dest_size - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
    return dest;
}

/*
 * Assumes dest has enough space for both strings and '\0'.
 * We must find '\0' at the end of the existing string in dest (not index 0)
 * so src gets added after dest instead of overwriting it.
 */
char *my_strcat(char *dest, const char *src) {
    size_t dest_len = 0;
    while (dest[dest_len] != '\0') {
        dest_len++;
    }

    size_t i = 0;
    while (src[i] != '\0') {
        dest[dest_len + i] = src[i];
        i++;
    }
    dest[dest_len + i] = '\0';
    return dest;
}

int my_strcmp(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] != '\0' && a[i] == b[i]) {
        i++;
    }
    return (int)((unsigned char)a[i]) - (int)((unsigned char)b[i]);
}

int main(void) {
    printf("=== my_strlen tests ===\n");
    printf("Empty string length: %zu\n", my_strlen(""));
    printf("\"Hello\" length: %zu\n\n", my_strlen("Hello"));

    printf("=== my_strcpy test ===\n");
    char copy_buf[16];
    my_strcpy(copy_buf, "Toledo");
    printf("Copied string: \"%s\" (len=%zu)\n\n", copy_buf, my_strlen(copy_buf));

    printf("=== my_strncpy tests ===\n");
    char fit_buf[10];
    my_strncpy(fit_buf, "CSEC", sizeof(fit_buf));
    printf("Full copy into 10-byte buffer: \"%s\" (len=%zu)\n", fit_buf, my_strlen(fit_buf));

    char small_buf[6];
    my_strncpy(small_buf, "RaspberryPi", sizeof(small_buf));
    printf("Truncated copy of \"RaspberryPi\" into 6-byte buffer: \"%s\" (len=%zu)\n\n",
           small_buf, my_strlen(small_buf));

    printf("=== my_strcat test ===\n");
    char cat_buf[20] = "Hello";
    my_strcat(cat_buf, ", World!");
    printf("Concatenated string: \"%s\" (len=%zu)\n\n", cat_buf, my_strlen(cat_buf));

    printf("=== my_strcmp tests ===\n");
    printf("my_strcmp(\"apple\", \"apple\")   = %d (expected 0)\n", my_strcmp("apple", "apple"));
    printf("my_strcmp(\"apple\", \"banana\")  = %d (expected < 0)\n", my_strcmp("apple", "banana"));
    printf("my_strcmp(\"banana\", \"apple\")  = %d (expected > 0)\n", my_strcmp("banana", "apple"));
    printf("my_strcmp(\"cat\", \"cater\")     = %d (expected < 0)\n", my_strcmp("cat", "cater"));
    printf("my_strcmp(\"\", \"\")             = %d (expected 0)\n", my_strcmp("", ""));

    return 0;
}

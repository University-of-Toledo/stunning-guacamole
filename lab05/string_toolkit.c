/*
Author: Ozzy Finnegan
Lab 05: String Toolkit
Description: Implement and test custom string functions.
This file must not include <string.h>.
*/

#include <stdio.h>
#include <stddef.h>

size_t my_strlen(const char *s)
{
    size_t length = 0;

    while (s[length] != '\0')
    {
        length++;
    }

    return length;
}

char *my_strcpy(char *dest, const char *src)
{
    // Assumes dest has enough space for src and its null terminator.
    size_t i = 0;

    while (src[i] != '\0')
    {
        dest[i] = src[i];
        i++;
    }

    dest[i] = '\0';

    return dest;
}

char *my_strncpy(char *dest, const char *src, size_t dest_size)
{
    size_t i = 0;

    if (dest_size == 0)
    {
        return dest;
    }

    while (i < dest_size - 1 && src[i] != '\0')
    {
        dest[i] = src[i];
        i++;
    }

    dest[i] = '\0';

    return dest;
}

char *my_strcat(char *dest, const char *src)
{
    // Assumes dest has enough space for both strings and the null terminator.
    //Locate the end of dest so src is appended instead of overwritten.
    size_t dest_length = my_strlen(dest);
    size_t i = 0;

    while (src[i] != '\0')
    {
        dest[dest_length + i] = src[i];
        i++;
    }

    dest[dest_length + i] = '\0';

    return dest;
}

int my_strcmp(const char *a, const char *b)
{
    size_t i = 0;

    while (a[i] == b[i] && a[i] != '\0')
    {
        i++;
    }

    return (unsigned char)a[i] - (unsigned char)b[i];
}

int main(void)
{
    char copied[32];
    char bounded[16];
    char small[5];
    char combined[32] = "Hello";
    char unchanged[1] = {'X'};

    printf("Lab 05 - String Toolkit\n");

    printf("\n--- my_strlen ---\n");

    printf("Length of Hello: %zu\n", my_strlen("Hello"));
    printf("Length of empty string: %zu\n", my_strlen(""));

    printf("\n--- my_strcpy ---\n");

    my_strcpy(copied, "Raspberry Pi");
    printf("Copied string: %s\n", copied);

    my_strcpy(copied, "");
    printf("Empty copy: \"%s\"\n", copied);

    printf("\n--- my_strncpy ---\n");

    my_strncpy(bounded, "Raspberry Pi", sizeof(bounded));
    printf("Normal copy: %s\n", bounded);

    my_strncpy(small, "Raspberry Pi", sizeof(small));
    printf("Original string: Raspberry Pi\n");
    printf("Buffer capacity: %zu bytes\n", sizeof(small));
    printf("Truncated string: %s\n", small);
    printf("Truncated length: %zu\n", my_strlen(small));

    printf("Null terminated: %s\n",
           small[sizeof(small) - 1] == '\0' ? "YES" : "NO");

    my_strncpy(unchanged, "Hello", 0);
    printf("Zero capacity unchanged: %s\n",
           unchanged[0] == 'X' ? "YES" : "NO");

    printf("\n--- my_strcat ---\n");

    my_strcat(combined, " World");
    printf("Combined string: %s\n", combined);

    my_strcat(combined, "");
    printf("After appending empty string: %s\n", combined);

    printf("\n--- my_strcmp ---\n");

    printf("Apple vs Apple: %d\n",
           my_strcmp("Apple", "Apple"));

    printf("Apple vs Banana: %d\n",
           my_strcmp("Apple", "Banana"));

    printf("Banana vs Apple: %d\n",
           my_strcmp("Banana", "Apple"));

    printf("App vs Apple: %d\n",
           my_strcmp("App", "Apple"));

    printf("Empty vs Empty: %d\n",
           my_strcmp("", ""));

    return 0;
}

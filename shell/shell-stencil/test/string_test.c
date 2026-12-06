#include "util/string.h"
#include "input.h"

#include <errno.h>    // to dump error message
#include <stdio.h>    // to print output
#include <stdlib.h>   // for malloc, realloc, free
#include <sys/wait.h> // for waitpid

int
main(int argc, char **argv)
{
    // TESTS FOR STRLEN
    long len1 = strlen("hello");
    printf("Length of 'hello': %ld\n", len1);
    long len2 = strlen("");
    printf("Length of '': %ld\n", len2);
    long len3 = strlen("hello, world!");
    printf("Length of 'hello, world!': %ld\n", len3);
    long len4 = strlen(" ");
    printf("Length of ' ': %ld\n", len4);
    long len5 = strlen("aaa\0");
    printf("Length of 'aaa\\0': %ld\n", len5);
    long len6 = strlen("aaa\0bbb");
    printf("Length of 'aaa\\0bbb': %ld\n", len6);

    // TESTS FOR STRSTR
    char *result1 = strstr("hello, world!", "world");
    printf("\n\nResult of strstr('hello, world!', 'world'): %s\n", result1);
    char *result2 = strstr("hello, world!", "hi");
    printf("Result of strstr('hello, world!', 'hi'): %s\n", result2);
    char *result3 = strstr("hello, world!", "");
    printf("Result of strstr('hello, world!', ''): %s\n", result3);
    char *result4 = strstr("hello, world!", "hello hello, world!");
    printf("Result of strstr('hello, world!', 'hello hello, world!'): %s\n", result4);
    char *result5 = strstr("\0", "hello hello, world!");
    printf("Result of strstr('\\\\0', 'hello hello, world!'): %s\n", result5);

    // TESTS FOR STRSTR
    char dest1[50] = "Hello";
    char *src1 = " World!";
    long n1 = 7;
    char *result6 = strncat(dest1, src1, n1);
    printf("\n\nResult of strncat('Hello', ' World!', 7): %s\n", result6);

    char dest2[50] = "Hello";
    char *src2 = " World!";
    long n2 = 3;
    char *result7 = strncat(dest2, src2, n2);
    printf("Result of strncat('Hello', ' World!', 3): %s\n", result7);

    char dest3[50] = "Hello";
    char *src3 = " World!";
    long n3 = 0;
    char *result8 = strncat(dest3, src3, n3);
    printf("Result of strncat('Hello', ' World!', 0): %s\n", result8);

    char dest4[50] = "";
    char *src4 = " World!";
    long n4 = 7;
    char *result9 = strncat(dest4, src4, n4);
    printf("Result of strncat('', ' World!', 7): %s\n", result9);

    char dest5[50] = "\0";
    char *src5 = " World!";
    long n5 = 20;
    char *result10 = strncat(dest5, src5, n5);
    printf("Result of strncat('', ' World!', 20): %s\n", result10);

     // TESTS FOR STRNCMP
    int cmp1 = strncmp("hello", "hello", 5);
    printf("\n\nResult of strncmp('hello', 'hello', 5): %d\n", cmp1);

    int cmp2 = strncmp("hello", "world", 5);
    printf("Result of strncmp('hello', 'world', 5): %d\n", cmp2);

    int cmp3 = strncmp("hello", "hello", 10);
    printf("Result of strncmp('hello', 'hello', 10): %d\n", cmp3);

    int cmp4 = strncmp("hello", "world", 10);
    printf("Result of strncmp('hello', 'world', 10): %d\n", cmp4);

    int cmp9 = strncmp("hello", "world", 3);
    printf("Result of strncmp('hello', 'world', 3): %d\n", cmp9);

    int cmp10 = strncmp("helio", "helld", 3);
    printf("Result of strncmp('helio', 'helld', 3): %d\n", cmp10);

    int cmp5 = strncmp("hi", "hello", 10);
    printf("Result of strncmp('hi', 'hello', 10): %d\n", cmp5);

    int cmp6 = strncmp("hello", "hi", 10);
    printf("Result of strncmp('hello', 'hi', 10): %d\n", cmp6);

    int cmp7 = strncmp("hi", "hello", 1);
    printf("Result of strncmp('hi', 'hello', 1): %d\n", cmp7);

    int cmp8 = strncmp("hi", "hello", 3);
    printf("Result of strncmp('hi', 'hello', 3): %d\n", cmp8);

    int cmp11 = strncmp("hi", "aello", 3);
    printf("Result of strncmp('hi', 'aello', 3): %d\n", cmp11);

    const char *messy = "   hello   world    hi  abc  ";
    // handle_user_input cleans in place, so command must start as a copy of
    // the messy string (the same way the shell calls it)
    char *command = malloc(strlen(messy) + 1);
    for (long i = 0; i <= strlen(messy); i++) {
        command[i] = messy[i];
    }
    long command_length = handle_user_input(messy, strlen(messy), &command);
    printf("\n\nResult of handle_user_input('   hello   world    hi  abc  '): %s\n", command);

    free(command);
}

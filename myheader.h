#include <stdio.h>
#include "myheader.h"

// Object-like macro
#define SIZE 10

// Function-like macro
#define SQUARE(x) ((x) * (x))

#define ENABLE_FEATURE

int main(void)
{
    int number = SIZE;
    int result = SQUARE(5);

#ifdef ENABLE_FEATURE
    printf("Feature enabled\n");
#else
    printf("Feature disabled\n");
#endif

    printf("Number = %d\n", number);
    printf("Square = %d\n", result);
    printf("Sum = %d\n", add_numbers(2, 3));

    return 0;
}


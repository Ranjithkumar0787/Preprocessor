#include <stdio.h>
#include "myheader.h"

int add_numbers(int a, int b)
{
    return a + b;
}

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

#include <stdio.h>


int add_numbers(int a, int b);



int add_numbers(int a, int b)
{
    return a + b;
}

int main(void)
{
    int number = 10;
    int result = ((5) * (5));

    printf("Feature enabled\n");

    printf("Number = %d\n", number);
    printf("Square = %d\n", result);
    printf("Sum = %d\n", add_numbers(2, 3));

    return 0;
}

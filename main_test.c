#include <stdio.h>
#include "./munit/munit.h"

int add(int a, int b){
    return a + b;
}

int main(){
    munit_assert_int(add(2,2), ==, 4);
    printf("All test passed!\n");
    return 0;
}
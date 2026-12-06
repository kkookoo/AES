#include <stdio.h>

typedef unsigned char byte;

void print_byte(byte b) {
    printf("Hex: %02x\n", b);
    printf("int: %d\n", b);
    printf("char: %c\n", b);

    printf("Binary: ");
    for(int i = 7; i >=0; i--) {
        putchar((b >> i) & 1 ? '1' : '0');
    }
    printf("\n");
}

int main() 
{
    print_byte(0x30);
    
    return 0;
}
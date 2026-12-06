#pragma once

#include <stdio.h>

typedef unsigned char byte;

int isHex(char ch);
byte Hex2Digit(char ch);
byte Hex2Byte(const char h[2]);
void Hex2Array(const char hex_str[], int hex_len, byte barr[]);
void print_b_array(byte b_arr[], int len, const char* pStr);
void copy_b_array(byte src[], int len, byte dest[]);
int compare_b_array(byte arr1[], byte arr2[], int len);
void compare_file(const char* filePT, const char* fileDecPT);
void xor_b_array(byte data[], int len, byte xor_arr[]);

void hex_fin_test();

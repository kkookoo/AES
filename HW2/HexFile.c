#define _CRT_SECURE_NO_WARININGS

// 매크로로 처리 => 컴파일러가 아니라, preprocessor가 처리
#define MAX_LINE_LENGTH 2048 // 한 줄의 최대 길이
#define MAX_DATA_LENGTH 1024 // 한 줄을 나눠서 입력 받는 길이

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "HexByte.h"
#include "AES32.h"

typedef struct {
    int count;
    char key[MAX_DATA_LENGTH];
    char iv[MAX_DATA_LENGTH];
    char plaintext[MAX_DATA_LENGTH];
    char ciphertext[MAX_DATA_LENGTH];
    int key_len;
    int iv_len;
    int plaintext_len;
} TestVector;

// 사용법 : read_test_vector("test-file.txt", &test-vec);
void read_test_vector(const char *file, TestVector *tv) {
    FILE* fp = fopen(file, "r");
    if (fp == NULL) {
        perror("fopen");
        return;
    }

    char line[MAX_LINE_LENGTH];
    char name[MAX_DATA_LENGTH];
    char value[MAX_DATA_LENGTH];

    while (fgets(line, sizeof(line), fp)) {

        //printf("%s\n", line);
        if (sscanf(line, "%63[^=] = %2047s", name, value) == 2) {
            // printf("%s, %s, len = %d\n", name, value, strlen(value));
            if (strcmp(name , "COUNT ") == 0) { // 공백까지 있어야 함 (COUNT )
                tv->count = atoi(value); // atoi (ascii to integer)
                // 구조체 변수 tv_struct.count
                // 구조체 포인터 tv_pointer->count // 시험에 나올수도
            }
            else if (strcmp(name, "KEY ") == 0) {
                strcpy(tv->key, value); // key[] 배열 이름 key: key[0]의 주소를 가리키는 포인터
                tv->key_len = strlen(value) / 2;
            }
            else if (strcmp(name, "IV ") == 0) {
                strcpy(tv->iv, value);
                tv->iv_len = strlen(value) / 2;
            }
            else if (strcmp(name, "PLAINTEXT ") == 0) {
                strcpy(tv->plaintext, value);
                tv->plaintext_len = strlen(value) / 2;
            }
            else if (strcmp(name, "CIPHERTEXT ") == 0) {
                strcpy(tv->ciphertext, value);
            }
        }
    }
}

void read_test_vector_test() {
    TestVector tv;
    read_test_vector("test-vector-CBC.txt", &tv);

    printf("COUNT      = %d\n", tv.count);
    printf("KEY        = %s, (%d bytes)\n", tv.key, tv.key_len);
    printf("IV         = %s, (%d bytes)\n", tv.iv, tv.iv_len);
    printf("PLAINTEXT  = %s (%d bytes)\n", tv.plaintext, tv.plaintext_len);
    printf("CIPHERTEXT = %s\n", tv.ciphertext);
}

// 과제랑 비교해서 찾거나 채우기
void CBC_TV_test() {

}

void read_test_vector_ctr_test() {

}

void CTR_TV_test() {

}

int main()
{
    // hex_test();
    read_test_vector_test();
    // CBC_TV_test();
    // read_test_vector_ctr_test();
    // CTR_TV_test();

    return 0;
}
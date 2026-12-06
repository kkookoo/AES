#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h> // malloc()
#include <errno.h>
#include <string.h> // memcpy(), memset()

typedef unsigned char byte;

// // 파일 크기 구하기
// int get_file_size(const char* file_name) {
//     FILE* f;
//     errno_t errcode = fopen_s(&f, file_name, "rb");
//     if (errcode != 0) {
//         printf("File open error (code = %d)\n", errcode);
//         return errcode; // 오류 코드 반환
//     }

//     fseek(f, 0, SEEK_END); // 파일 포인터를 끝으로
//     int file_size = ftell(f); // 현재 파일 포인터의 위치
//     fclose(f);

//     return file_size;
// }

// Linux/GCC version
int get_file_size(const char* file_name) {
    FILE* f = fopen(file_name, "rb");
    if (f == NULL) {
        printf("File open error (code = %d)\n", errno);
        return -1;
    }

    fseek(f, 0, SEEK_END); // 파일 포인터를 끝으로
    int file_size = ftell(f); // 현재 파일 포인터의 위치
    fclose(f);

    return file_size;
}

// 파일 복사
void file_copy(const char* src, const char* dst) {
    FILE* fsrc = fopen(src, "rb");
    if (!fsrc) { // 오류이면
        printf("Source file error\n");
        return;
    }
    FILE* fdst = fopen(dst, "wb");
    if (!fdst) {
        printf("Destination file error\n");
        fclose(fsrc);
        return;
    }

    byte buffer[1024];
    int bytesRead;

    // fsrc로부터 1byte씩 buffer 크기(1KB)만큼씩 읽어서 buffer에 넣고 길이 반환
    while((bytesRead = fread(buffer, 1, sizeof(buffer), fsrc)) > 0) {
        printf("Read %d bytes\n", bytesRead);
        fwrite(buffer, 1, bytesRead, fdst);
    }
    fclose(fsrc);
    fclose(fdst);
}

// 패딩함수 (80 00 00 ... 00)
void gen_data_padding(const byte* input, size_t input_bytes, byte** output, size_t* output_bytes) {
    // 패딩결과가 몇 블록인지 계산하기
    // 입력바이트(input_bytes): 15->1, 16->2, 17->2, ... , 32->3, ...
    int num_block = input_bytes / 16 + 1;
    int padded_data_bytes = num_block * 16; // 패딩결과(바이트)
    int padding_bytes = padded_data_bytes - input_bytes; // 패딩할 바이트 수
    *output = (byte*)malloc(padded_data_bytes);
    if (!*output) {
        printf("malloc error\n");
        *output_bytes = 0;
        return;
    }
    // 패딩결과 = (입력데이터) + (패딩)
    memcpy(*output, input, input_bytes);
    (*output)[input_bytes] = 0x80; // 1000 0000 : 패딩의 시작점
    // *(*output + input_bytes) = 0x80; (윗줄과 같음)
    memset(*output + input_bytes + 1, 0x00, padding_bytes - 1);
    *output_bytes = padded_data_bytes;
}

void file_io_test() 
{
    const char* file = "LEA128(ECB)KAT.txt";
    printf("file %s (%d bytes)\n", file, get_file_size(file));

    const char* dest_file = "LEA128(ECB)KAT_copy.txt";
    file_copy(file, dest_file);
}

// unpadding 함수 ==> 각자 구현하기
void data_unpadding(const byte* input, size_t input_bytes, byte** output, size_t* output_bytes) {
    // 입력된 데이터의 길이가 0이거나 16의 배수가 아닐 경우 오류를 출력하고 NULL을 반환
    if ((input_bytes == 0) || (input_bytes % 16 != 0)) {
        printf("Invalid padded data length\n");
        *output = NULL;
        *output_bytes = 0;
        return;
    }
    // 패딩된 데이터의 마지막 바이트로부터 0x00이 아닌 바이트를 찾을 때까지 반복
    // 예상되는 출력 바이트 수를 조정하여 unpadded_len에 저장
    size_t unpadded_len = input_bytes;
    while ((unpadded_len > 0) && (input[unpadded_len - 1] == 0x00)) {
        unpadded_len--;
    }
    // 패딩된 데이터의 마지막 바이트가 0x80인 경우, 이를 제거하여 원래의 데이터 길이를 얻음
    // 만약 0x80이 아닌 경우, 패딩 형식이 잘못되었다고 판단하고 오류를 출력
    if ((unpadded_len > 0) && (input[unpadded_len - 1] == 0x80)) {
        unpadded_len--;
    }
    else {
        printf("Invalid padding format\n");
        *output = NULL;
        *output_bytes = 0;
        return;
    }
    // 패딩을 제거한 데이터를 저장할 메모리를 동적으로 할당하고 계산된 길이만큼 데이터를 복사
    *output = (byte*)malloc(unpadded_len);
    if (!*output) {
        printf("malloc error\n");
        *output_bytes = 0;
        return;
    }
    memcpy(*output, input, unpadded_len);
    *output_bytes = unpadded_len;
    // free() 메모리 해제는 data_unpadding() 함수를 호출한 곳 마지막에 함
}

void padding_example() {
    const byte input1[] = "0123456789abcdef";
    byte input2[32];
    for(int i = 0; i < 20; i++) {
        input2[i] = 'a' + i;
    }
    byte* padded1 = NULL;
    byte* padded2 = NULL;
    size_t out_bytes1, out_bytes2;
    // 패딩을 얼마나 할지 모르므로 함수한테 주소를 전달
    // &를 사용해 주소를 줘야함 (값만 주면 함수가 끝나면 없어짐)
    // padded1은 주소를 가리킴 (주소의 주소 -> 이중포인터)
    gen_data_padding(input1, 16, &padded1, &out_bytes1);
    gen_data_padding(input2, 20, &padded2, &out_bytes2);

    printf("padded1 = ");
    for(size_t i = 0; i < out_bytes1; i++) {
        printf("%02x ", padded1[i]);
    }
    printf("\n");

    printf("padded2 = ");
    for(size_t i = 0; i < out_bytes2; i++) {
        printf("%02x ", padded2[i]);
    }
    printf("\n");

    // unpadding
    byte* unpadded1 = NULL;
    byte* unpadded2 = NULL;
    size_t unpadded_bytes1, unpadded_bytes2;
    data_unpadding(padded1, out_bytes1, &unpadded1, &unpadded_bytes1);
    data_unpadding(padded2, out_bytes2, &unpadded2, &unpadded_bytes2);

    printf("unpadded1 = ");
    for (size_t i = 0; i < unpadded_bytes1; i++) {
        printf("%02x ", unpadded1[i]);
    }
    printf("\n");

    printf("unpadded2 = ");
    for (size_t i = 0; i < unpadded_bytes2; i++) {
        printf("%02x ", unpadded2[i]);
    }
    printf("\n");
    
    free(padded1);
    free(padded2);

    free(unpadded1);
    free(unpadded2);
}

int main() {
    // file_io_test();

    padding_example();
}
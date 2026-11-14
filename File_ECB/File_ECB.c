#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "AES32.h"

typedef unsigned char byte;

// 파일 내용을 출력하기
void print_file_contents(const char* path) {
    FILE* f = fopen(path, "rb");
    // if (!f) {
    if (f == NULL) {
        fprintf(stderr, "File cannot be opened: %s\n", path);
        return;
    }

    byte buf[16];
    size_t offset = 0;
    while (1) { // while (TRUE)
        size_t n = fread(buf, 1, sizeof(buf), f);
        if (n == 0) break; // while 종료하기

        // 오프셋 출력
        printf("%08zx  ", offset); // z가 있건 없건 큰 차이 없음

        // 헥사 출력 (16바이트 칸 유지)
        for (size_t i = 0; i < 16; ++i) {
            if (i < n) {
                printf("%02x ", buf[i]);
            }
            else {
                printf("   ");
            }
            if (i == 7) printf(" ");
        }

        // ASCII 표현
        printf(" |");
        for (size_t i = 0; i < n; ++i) {
            unsigned char c = buf[i];
            putchar((c >= 32 && c < 127) ? c : '.'); // 볼 수 있는 문자
        }
        printf("|\n");

        offset += n;
    }
    
    fclose(f);
}

void print_file_contents_test()
{
    print_file_contents("NIST-AES-testvector.txt");
}

void AES_ECB_Enc_File(const char* filePT, byte key[16], const char* fileCT) {
    FILE* fsrc = fopen(filePT, "rb");
    if (!fsrc) {
        printf("Source file error.\n");
        return;
    }
    FILE* fdst = fopen(fileCT, "wb");
    if (!fdst) {
        printf("Destination file error.\n");
        fclose(fsrc); // fsrc 파일은 열기 성공
        return;
    }
    
    int byteRead; // 실제로 읽은 바이트 수
    int flag_padded = 0; // 패딩을 아직 하지 않음(0)
    
    u32 rk[11][4]; // 라운드 키
    AES32_Enc_KeySchedule(key, rk);

    byte buffer[16]; // 한블록용 버퍼(평문)
    byte ct[16]; // 한블록 암호문

    while ((byteRead = fread(buffer, 1, sizeof(buffer), fsrc)) > 0) {
        if (byteRead < 16) { // 패딩필요
            // buffer : [0], [1], ... [byteRead - 1], [byteRead] <- 80, ... [15] <- 00
            buffer[byteRead] = 0x80;
            // buffer[byteRead + 1] 부터 buffer[15]까지 0x00으로 채운다 (buffer + byteRead + 1 : buffer의 시작 주소에서 byteRead + 1만큼 이동, 16 - byteRead - 1 : 0x00을 채우는 개수)
            memset(buffer + byteRead + 1, 0x00, 16 - byteRead - 1);
            flag_padded = 1; // 패딩했음
        }
        AES32_Encrypt(buffer, rk, ct);
        fwrite(ct, 1, sizeof(buffer), fdst);
    }
    // 패딩을 아직 하지 않았으면...
    if(!flag_padded) { // 패딩 한블록을 추가 [80 00 ... 00] 16바이트
        buffer[0] = 0x80;
        memset(buffer + 1, 0x00, 15);
        AES32_Encrypt(buffer, rk, ct);
        fwrite(ct, 1, sizeof(buffer), fdst);
    }
    fclose(fsrc);
    fclose(fdst);
}

// void AES_ECB_Dec_File(...) ==> 각자 해보자 
void AES_ECB_Dec_File(const char* fileCT, byte key[16], const char* filePT) {
    FILE* fsrc = fopen(fileCT, "rb");
    if (!fsrc) {
        printf("Source file error.\n");
        return;
    }
    FILE* fdst = fopen(filePT, "wb");
    if (!fdst) {
        printf("Destination file error.\n");
        fclose(fsrc);
        return;
    }

    // 입력파일(암호파일 fileCT) 크기가 16바이트 배수인지 확인
    size_t fileCT_size;
    fseek(fsrc, 0, SEEK_END);
    fileCT_size = ftell(fsrc);
    if (fileCT_size % 16 != 0) {
        printf("Ciphertext file size is not a multiple of 16 bytes: %s\n", fileCT);
        fclose(fsrc);
        fclose(fdst);
        return;
    }

    fseek(fsrc, 0, SEEK_SET); // 파일 처음으로 이동 (SEEK_SET : 파일의 시작 지점)

    u32 rk[11][4];
    AES32_Dec_KeySchedule(key, rk);

    byte buffer[16];
    byte pt[16];

    // 전체 길이 없이 Enc처럼 16바이트씩 앞에서부터 읽으면, 언제 패딩이 나오는지 모름
    int total_blocks = fileCT_size / 16;
    for (int i = 0; i < total_blocks - 1; i++) { // 패딩한 부분까지 출력하려면 - 1 없애고, 아래 마지막 블록 코드 제거
        fread(buffer, 1, sizeof(buffer), fsrc);
        AES32_EqDecrypt(buffer, rk, pt);
        fwrite(pt, 1, 16, fdst);
    }

    // 마지막 블록의 복호화 (패딩이 포함되어 있음)
    size_t bytesRead; // size_t = unsigned long long
    // for문에서 파일포인터를 마지막 블록의 시작 위치로 옮겨 놓음
    bytesRead = fread(buffer, 1, sizeof(buffer), fsrc);
    AES32_EqDecrypt(buffer, rk, pt);

    // 마지막 블록에서 패딩을 제외한 길이 구하기
    int unpadded_len;
    unpadded_len = 15;
    for (int i = 15; i > 0; i--) {
        if (pt[i] != 0x00) break;
        unpadded_len--;
    }
    if (pt[unpadded_len] != 0x80) {
        printf("Padding error: 0x80 not found.\n");
        unpadded_len = -1;
    }
    fwrite(pt, 1, unpadded_len, fdst);

    fclose(fsrc);
    fclose(fdst);
}

void File_ECB_test() {
    const char* pt_file = "PT-ECB.bin";
    const char* ct_file = "CT-ECB.bin";
    const char* dec_pt_file = "Dec-PT-ECB.bin";
    
    byte key[16];
    for(int i = 0; i < 16; i++) key[i] = (byte)i;
    printf("Plaintext File: %s\n", pt_file);
    print_file_contents(pt_file);
    AES_ECB_Enc_File(pt_file, key, ct_file);
    printf("Ciphertext File: %s\n", ct_file);
    print_file_contents(ct_file);
    AES_ECB_Dec_File(ct_file, key, dec_pt_file);
    printf("Plaintext File: %s\n", dec_pt_file);
    print_file_contents(dec_pt_file);
}

int main() {
    File_ECB_test();
}
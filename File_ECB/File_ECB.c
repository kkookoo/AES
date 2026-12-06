#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "AES32.h"
#include "HexByte.h"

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

void print_file_contents_test() {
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

void AES_CBC_Enc_File(const char* filePT, byte key[16], byte IV[16], const char* fileCT) {
    FILE* fsrc = fopen(filePT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Failed to open source file: %s\n", filePT);
        return;
    }
    FILE* fdst = fopen(fileCT, "wb");
    if (!fdst) {
        fprintf(stderr, "Failed to open destination file: %s\n", fileCT);
        fclose(fsrc);
        return;
    }

    size_t bytesRead; // size_t (unsigned long long)
    int flag_padded = 0; // 패딩을 확인하는 플래그 (0: 패딩됨, 1: 패딩안됨)

    u32 rk[11][4]; // 라운드키
    AES32_Enc_KeySchedule(key, rk); //AES32 키스케줄

    byte buffer[16]; // 한 블록 평문
    byte ct[16]; // 한 블록 암호문
    byte prev_ct[16]; // 이전 블록 암호문 (CBC 모드에서 필요)

    copy_b_array(IV, 16, prev_ct); // 초기화 벡터(IV)를 이전 블록 암호문으로 설정

    while ((bytesRead = fread(buffer, 1, sizeof(buffer), fsrc)) > 0) {
        if (bytesRead < 16) { // 패딩이 필요한 경우
            buffer[bytesRead] = 0x80; // Append '1' bit (0x80)
            memset(buffer + bytesRead + 1, 0x00, 16 - bytesRead - 1); // Append 0s
            flag_padded = 1; // 패딩이 추가되었음을 표시
        }
        // 현재 블록에 대해서 AES32 암호화 수행
        xor_b_array(buffer, 16, prev_ct); // CBC 모드 : 평문 블록 XOR 이전 암호문 블록
        AES32_Encrypt(buffer, rk, ct);
        fwrite(ct, 1, 16, fdst);
        copy_b_array(ct, 16, prev_ct); // 현재 암호문 블록을 이전 암호문 블록으로 저장
    }
    if (!flag_padded) {
        // 아직 패딩되지 않은 경우 (파일크기가 블록 크기의 배수인 경우) -> 패딩 블록 추가
        buffer[0] = 0x80; // Append '1' bit (0x80)
        memset(buffer + 1, 0x00, 15); // Append 0s
        // 마지막 블록의 AES32 암호화 수행
        xor_b_array(buffer, 16, prev_ct); // CBC 모드: 평문 블록 XOR 이전 암호문 블록
        AES32_Encrypt(buffer, rk, ct);
        fwrite(ct, 1, 16, fdst);
    }
    fclose(fsrc);
    fclose(fdst);
}
 
void AES_CBC_Dec_File(const char* fileCT, byte key[16], byte IV[16], const char* filePT) {
    FILE* fsrc = fopen(fileCT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Failed to open source file: %s\n", filePT);
        return;
    }
    FILE* fdst = fopen(filePT, "wb");
    if (!fdst) {
        fprintf(stderr, "Failed to open destination file: %s\n", filePT);
        fclose(fsrc);
        return;
    }

    // 입력파일(암호파일) 크기가 16바이트 배수인지 확인 (아니면 오류임)
    size_t fileCT_size;
    fseek(fsrc, 0, SEEK_END);
    fileCT_size = ftell(fsrc);
    if (fileCT_size % 16 != 0) {
        fprintf(stderr, "Ciphertext file size is not a multiple of 16 bytes: %s\n", fileCT);
        fclose(fsrc);
        fclose(fdst);
        return;
    }

    fseek(fsrc, 0, SEEK_SET); // 파일 포인터를 처음으로 이동 (SEEK_SET : 파일의 시작 지점)

    u32 rk[11][4];
    AES32_Dec_KeySchedule(key, rk); // AES32 키스케줄

    byte buffer[16]; // 한 블록 평문
    byte pt[16]; // 한 블록 암호문
    byte prev_ct[16]; // 이전 블록 암호문

    copy_b_array(IV, 16, prev_ct); // 초기화 벡터(IV)를 이전 블록 암호문으로 설정

    int total_blocks = fileCT_size / 16;
    for (int i = 0; i < total_blocks - 1; i++) {
        // 마지막 블록을 제외한 모든 블록을 복호화
        fread(buffer, 1, sizeof(buffer), fsrc);
        AES32_EqDecrypt(buffer, rk, pt); // 32비트 고속구현의 복호화 함수
        xor_b_array(pt, 16, prev_ct); // CBC 모드: 복호화된 블록 XOR 이전 암호문 블록
        copy_b_array(buffer, 16, prev_ct); // 현재 암호문 블록을 이전 암호문 블록으로
        fwrite(pt, 1, 16, fdst);
    }

    // 마지막 블록의 복호화 (패딩이 포함되어 있음)
    size_t bytesRead; // size_t = unsigned long long
    bytesRead = fread(buffer, 1, sizeof(buffer), fsrc);
    if (bytesRead < 16) {
        // 앞에서 파일 크기를 확인했기 때문에 이런 경우는 발생하지 않음
        fprintf(stderr, "Ciphertext file size is not a multiple of 16 bytes: %s\n", fileCT);
        fclose(fsrc);
        fclose(fdst);
        return;
    }
    AES32_EqDecrypt(buffer, rk, pt);
    xor_b_array(pt, 16, prev_ct); // CBC 모드: 복호화된 블록 XOR 이전 암호문 블록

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
    printf("Dec Plaintext File: %s\n", dec_pt_file);
    print_file_contents(dec_pt_file);
}

void File_CBC_test() {
    const char* pt_file = "PT-CBC.bin";
    const char* ct_file = "CT-CBC.bin";
    const char* dec_pt_file = "Dec-PT-CBC.bin";

    const char* hex_key = "0700d603a1c514e46b6191ba430a3a0c";
    const char* hex_iv = "aad1583cd91365e3bb2f0c3430d065bb";

    byte key[16];
    byte IV[16];
    Hex2Array(hex_key, 32, key);
    Hex2Array(hex_iv, 32, IV);

    printf("AES CBC Encrypt...\n");
    AES_CBC_Enc_File(pt_file, key, IV, ct_file);

    printf("AES CBC Decrypt...\n");
    AES_CBC_Dec_File(ct_file, key, IV, dec_pt_file);

    printf("Plaintext File: %s\n", pt_file);
    print_file_contents(pt_file);
    printf("Ciphertext File: %s\n", ct_file);
    print_file_contents(ct_file);
    printf("Dec Plaintext File: %s\n", dec_pt_file);
    print_file_contents(dec_pt_file);

    compare_file(pt_file, dec_pt_file);
}

int main() {
    // File_ECB_test();
    File_CBC_test();
}

// 추가 구현 (OFB, CFB, CTR)

void AES_OFB_Enc_File(const char *filePT, byte key[16], byte IV[16], const char *fileCT)
{
    FILE *fsrc = fopen(filePT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Source file error: %s\n", filePT);
        return;
    }

    FILE *fdst = fopen(fileCT, "wb");
    if (!fdst) {
        fprintf(stderr, "Destination file error: %s\n", fileCT);
        fclose(fsrc);
        return;
    }

    u32 rk[11][4];
    byte pt[16];        // 평문 블록
    byte ct[16];        // 암호문 블록
    byte feedback[16];  // 처음에는 IV, 이후에는 직전 AES 출력
    byte stream[16];    // 이번 AES 출력
    size_t bytesRead;

    AES32_Enc_KeySchedule(key, rk);
    memcpy(feedback, IV, sizeof(feedback));

    while ((bytesRead = fread(pt, 1, sizeof(pt), fsrc)) > 0 && !ferror(fsrc)) {
        AES32_Encrypt(feedback, rk, stream); // IV 암호화

        for (size_t i = 0; i < bytesRead; i++) // 핵심부분
            ct[i] = pt[i] ^ stream[i];

        if (fwrite(ct, 1, bytesRead, fdst) != bytesRead) {
            fprintf(stderr, "Destination file write error: %s\n", fileCT);
            break;
        }

        memcpy(feedback, stream, sizeof(feedback));
    }

    if (ferror(fsrc))
        fprintf(stderr, "Source file read error: %s\n", filePT);

    fclose(fsrc);
    if (fclose(fdst) != 0)
        fprintf(stderr, "Destination file close error: %s\n", fileCT);
}

void AES_CFB_Enc_File(const char *filePT, byte key[16], byte IV[16], const char *fileCT)
{
    FILE *fsrc = fopen(filePT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Source file error: %s\n", filePT);
        return;
    }

    FILE *fdst = fopen(fileCT, "wb");
    if (!fdst) {
        fprintf(stderr, "Destination file error: %s\n", fileCT);
        fclose(fsrc);
        return;
    }

    u32 rk[11][4];
    byte pt[2];         // CFB-16 평문 세그먼트
    byte ct[2];         // CFB-16 암호문 세그먼트
    byte feedback[16];  // AES 입력 레지스터
    byte stream[16];    // AES 출력
    size_t bytesRead;

    AES32_Enc_KeySchedule(key, rk);
    memcpy(feedback, IV, sizeof(feedback));

    while ((bytesRead = fread(pt, 1, sizeof(pt), fsrc)) > 0 && !ferror(fsrc)) {
        AES32_Encrypt(feedback, rk, stream);

        for (size_t i = 0; i < bytesRead; i++)
            ct[i] = pt[i] ^ stream[i];

        if (fwrite(ct, 1, bytesRead, fdst) != bytesRead) {
            fprintf(stderr, "Destination file write error: %s\n", fileCT);
            break;
        }

        if (bytesRead == sizeof(pt)) { // 핵심 부분
            // 기존 레지스터의 앞 2바이트를 버리고 암호문 2바이트를 붙인다.
            memmove(feedback, feedback + 2, 14);
            memcpy(feedback + 14, ct, sizeof(ct));
        }
    }

    if (ferror(fsrc))
        fprintf(stderr, "Source file read error: %s\n", filePT);

    fclose(fsrc);
    if (fclose(fdst) != 0)
        fprintf(stderr, "Destination file close error: %s\n", fileCT);
}

void AES_CTR_Enc_File(const char *filePT, byte key[16], byte initial_counter[16], const char *fileCT)
{
    FILE *fsrc = fopen(filePT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Source file error: %s\n", filePT);
        return;
    }

    FILE *fdst = fopen(fileCT, "wb");
    if (!fdst) {
        fprintf(stderr, "Destination file error: %s\n", fileCT);
        fclose(fsrc);
        return;
    }

    u32 rk[11][4];
    byte pt[16];       // 평문 블록
    byte ct[16];       // AES 출력을 담고, XOR한 뒤에는 암호문을 담는다
    byte counter[16];  // 앞 8바이트는 nonce, 뒤 8바이트는 카운터
    size_t bytesRead;
    int counter_exhausted = 0;

    AES32_Enc_KeySchedule(key, rk);
    memcpy(counter, initial_counter, sizeof(counter));

    while ((bytesRead = fread(pt, 1, sizeof(pt), fsrc)) > 0 && !ferror(fsrc)) {
        if (counter_exhausted) {
            fprintf(stderr, "CTR counter exhausted.\n");
            break;
        }

        AES32_Encrypt(counter, rk, ct); // 핵심 부분

        for (size_t i = 0; i < bytesRead; i++) // 핵심 부분
            ct[i] ^= pt[i];

        if (fwrite(ct, 1, bytesRead, fdst) != bytesRead) {
            fprintf(stderr, "Destination file write error: %s\n", fileCT);
            break;
        }

        // 뒤 8바이트를 빅 엔디언 정수로 보고 1을 더한다. (카운터 + 1)
        int i = 15;
        while (i >= 8 && counter[i] == 0xFF) {
            counter[i] = 0;
            i--;
        }

        if (i >= 8)
            counter[i]++;
        else
            counter_exhausted = 1;
    }

    if (ferror(fsrc))
        fprintf(stderr, "Source file read error: %s\n", filePT);

    fclose(fsrc);
    if (fclose(fdst) != 0)
        fprintf(stderr, "Destination file close error: %s\n", fileCT);
}

void AES_OFB_Dec_File(const char *fileCT, byte key[16], byte IV[16], const char *filePT)
{
    FILE *fsrc = fopen(fileCT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Source file error: %s\n", fileCT);
        return;
    }

    FILE *fdst = fopen(filePT, "wb");
    if (!fdst) {
        fprintf(stderr, "Destination file error: %s\n", filePT);
        fclose(fsrc);
        return;
    }

    u32 rk[11][4];
    byte ct[16];
    byte pt[16];
    byte feedback[16];
    size_t bytesRead;

    AES32_Enc_KeySchedule(key, rk);
    memcpy(feedback, IV, sizeof(feedback));

    while ((bytesRead = fread(ct, 1, sizeof(ct), fsrc)) > 0 && !ferror(fsrc)) {
        AES32_Encrypt(feedback, rk, pt);
        memcpy(feedback, pt, sizeof(feedback)); // 여기만 다름

        for (size_t i = 0; i < bytesRead; i++) // 여기랑
            pt[i] ^= ct[i];

        if (fwrite(pt, 1, bytesRead, fdst) != bytesRead) {
            fprintf(stderr, "Destination file write error: %s\n", filePT);
            break;
        }
    }

    if (ferror(fsrc))
        fprintf(stderr, "Source file read error: %s\n", fileCT);

    fclose(fsrc);
    if (fclose(fdst) != 0)
        fprintf(stderr, "Destination file close error: %s\n", filePT);
}

void AES_CFB_Dec_File(const char *fileCT, byte key[16], byte IV[16], const char *filePT)
{
    FILE *fsrc = fopen(fileCT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Source file error: %s\n", fileCT);
        return;
    }

    FILE *fdst = fopen(filePT, "wb");
    if (!fdst) {
        fprintf(stderr, "Destination file error: %s\n", filePT);
        fclose(fsrc);
        return;
    }

    u32 rk[11][4];
    byte ct[2];
    byte pt[2];
    byte feedback[16];
    byte stream[16];
    size_t bytesRead;

    AES32_Enc_KeySchedule(key, rk);
    memcpy(feedback, IV, sizeof(feedback));

    while ((bytesRead = fread(ct, 1, sizeof(ct), fsrc)) > 0 && !ferror(fsrc)) {
        AES32_Encrypt(feedback, rk, stream);

        for (size_t i = 0; i < bytesRead; i++)
            pt[i] = ct[i] ^ stream[i];

        if (fwrite(pt, 1, bytesRead, fdst) != bytesRead) {
            fprintf(stderr, "Destination file write error: %s\n", filePT);
            break;
        }

        if (bytesRead == sizeof(ct)) {
            memmove(feedback, feedback + 2, 14);
            memcpy(feedback + 14, ct, sizeof(ct));
        }
    }

    if (ferror(fsrc))
        fprintf(stderr, "Source file read error: %s\n", fileCT);

    fclose(fsrc);
    if (fclose(fdst) != 0)
        fprintf(stderr, "Destination file close error: %s\n", filePT);
}

void AES_CTR_Dec_File(const char *fileCT, byte key[16], byte initial_counter[16], const char *filePT)
{
    FILE *fsrc = fopen(fileCT, "rb");
    if (!fsrc) {
        fprintf(stderr, "Source file error: %s\n", fileCT);
        return;
    }

    FILE *fdst = fopen(filePT, "wb");
    if (!fdst) {
        fprintf(stderr, "Destination file error: %s\n", filePT);
        fclose(fsrc);
        return;
    }

    u32 rk[11][4];
    byte ct[16];
    byte pt[16];
    byte counter[16];
    size_t bytesRead;
    int counter_exhausted = 0;

    AES32_Enc_KeySchedule(key, rk);
    memcpy(counter, initial_counter, sizeof(counter));

    while ((bytesRead = fread(ct, 1, sizeof(ct), fsrc)) > 0 && !ferror(fsrc)) {
        if (counter_exhausted) {
            fprintf(stderr, "CTR counter exhausted.\n");
            break;
        }

        AES32_Encrypt(counter, rk, pt);

        for (size_t i = 0; i < bytesRead; i++)
            pt[i] ^= ct[i];

        if (fwrite(pt, 1, bytesRead, fdst) != bytesRead) {
            fprintf(stderr, "Destination file write error: %s\n", filePT);
            break;
        }

        int i = 15;
        while (i >= 8 && counter[i] == 0xFF) {
            counter[i] = 0;
            i--;
        }

        if (i >= 8)
            counter[i]++;
        else
            counter_exhausted = 1;
    }

    if (ferror(fsrc))
        fprintf(stderr, "Source file read error: %s\n", fileCT);

    fclose(fsrc);
    if (fclose(fdst) != 0)
        fprintf(stderr, "Destination file close error: %s\n", filePT);
}
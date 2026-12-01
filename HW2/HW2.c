#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HexByte.h"
#include "AES32.h"

typedef unsigned char byte;
typedef unsigned int u32;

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

// SEED
static byte SEED[16]; // global variable

void RBG_SetSeed(byte iv[16]) {
    for (int i = 0; i < 16; i++) {
        SEED[i] = iv[i];
    }
}

u32 RBG_Getrand32() {
    u32 rk[11][4] = {0, };
    byte pt[16], ct[16];
    for (int i = 0; i < 16; i++) {
        pt[i] = SEED[i];
    }
    AES32_Encrypt(pt, rk, ct);
    u32 rand32 = GETU32(ct);
    for (int i = 0; i < 16; i++) {
        pt[i] = ct[i];
    }
    AES32_Encrypt(pt, rk, ct);
    for (int i = 0; i < 16; i++) {
        SEED[i] = ct[i];
    }
    return rand32;
}

// 1번 문제-(a)
void HW2_1_a() {
    byte seed[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
    
    RBG_SetSeed(seed);

    int num = 0;

    for (int i = 0; i < 500000; i++) {
        double x = RBG_Getrand32() / 4294967296.0;
        double y = RBG_Getrand32() / 4294967296.0;

        if (x * x + y * y < 1.0) {
            num++;
        }
    }

    double pi_estimate = 4.0 * num / 500000;

    printf("전체 점: %d\n", 500000);
    printf("사분원 안의 점: %d\n", num);
    printf("pi 추정값: %.8f\n", pi_estimate);
}

// -1 <= z <= 0에서 e^z를 테일러 급수로 근사
static double my_exp(double z) {
    double term = 1.0;
    double sum = 1.0;

    for (int n = 1; n <= 12; n++) {
        term *= z / n;
        sum += term;
    }

    return sum;
}

// 1번 문제-(b)
void HW2_1_b() {
    byte seed[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
    
    RBG_SetSeed(seed);

    int num = 0;

    for (int i = 0; i < 500000; i++) {
        double x = RBG_Getrand32() / 4294967296.0;
        double y = RBG_Getrand32() / 4294967296.0;

        if (y < my_exp(-(x * x))) {
            num++;
        }
    }

    double integral_estimate = (double)num / 500000;

    printf("전체 점: %d\n", 500000);
    printf("곡선 아래의 점: %d\n", num);
    printf("적분 추정값: %.8f\n", integral_estimate);
}

// 2번 문제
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

    size_t bytesRead;
    int flag_padded = 0;

    u32 rk[11][4];
    AES32_Enc_KeySchedule(key, rk);

    byte buffer[16];
    byte ct[16];
    byte prev_ct[16];

    copy_b_array(IV, 16, prev_ct);

    while ((bytesRead = fread(buffer, 1, sizeof(buffer), fsrc)) > 0) {
        if (bytesRead < 16) {
            buffer[bytesRead] = 0x80;
            memset(buffer + bytesRead + 1, 0x00, 16 - bytesRead - 1);
            flag_padded = 1;
        }
        xor_b_array(buffer, 16, prev_ct);
        AES32_Encrypt(buffer, rk, ct);
        fwrite(ct, 1, 16, fdst);
        copy_b_array(ct, 16, prev_ct);
    }
    if (!flag_padded) {
        buffer[0] = 0x80;
        memset(buffer + 1, 0x00, 15);
        xor_b_array(buffer, 16, prev_ct);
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

    size_t fileCT_size;
    fseek(fsrc, 0, SEEK_END);
    fileCT_size = ftell(fsrc);
    if (fileCT_size % 16 != 0) {
        fprintf(stderr, "Ciphertext file size is not a multiple of 16 bytes: %s\n", fileCT);
        fclose(fsrc);
        fclose(fdst);
        return;
    }

    fseek(fsrc, 0, SEEK_SET);

    u32 rk[11][4];
    AES32_Dec_KeySchedule(key, rk);

    byte buffer[16];
    byte pt[16];
    byte prev_ct[16];

    copy_b_array(IV, 16, prev_ct);

    int total_blocks = fileCT_size / 16;
    for (int i = 0; i < total_blocks - 1; i++) {
        fread(buffer, 1, sizeof(buffer), fsrc);
        AES32_EqDecrypt(buffer, rk, pt);
        xor_b_array(pt, 16, prev_ct);
        copy_b_array(buffer, 16, prev_ct);
        fwrite(pt, 1, 16, fdst);
    }

    size_t bytesRead;
    bytesRead = fread(buffer, 1, sizeof(buffer), fsrc);
    if (bytesRead < 16) {
        fprintf(stderr, "Ciphertext file size is not a multiple of 16 bytes: %s\n", fileCT);
        fclose(fsrc);
        fclose(fdst);
        return;
    }
    AES32_EqDecrypt(buffer, rk, pt);
    xor_b_array(pt, 16, prev_ct);

    size_t unpadded_len = sizeof(pt);

    while (unpadded_len > 0 && pt[unpadded_len - 1] == 0x00) {
        unpadded_len--;
    }

    if (unpadded_len == 0 || pt[unpadded_len - 1] != 0x80) {
        fprintf(stderr, "Padding error: 0x80 not found.\n");
        fclose(fsrc);
        fclose(fdst);
        return;
    }

    unpadded_len--;
    fwrite(pt, 1, unpadded_len, fdst);

    fclose(fsrc);
    fclose(fdst);
}

// 첫 번째 블록의 1비트 바꿈
void flip_first_bit() {
    const char *filename = "CT-CBC-modified_1bit.bin";
    FILE *fp = fopen(filename, "r+b");
    if (fp == NULL) {
        perror(filename);
        return;
    }

    int first = fgetc(fp);
    if (first == EOF || fseek(fp, 0, SEEK_SET) != 0 || fputc(first ^ 0x01, fp) == EOF) {
        fprintf(stderr, "Failed to modify: %s\n", filename);
        fclose(fp);
        return;
    }

    fclose(fp);
}

// 2번 문제-(c) 추가
void File_CBC_test() {
    const char* pt_file = "PT-CBC.bin";
    const char* ct_file = "CT-CBC.bin";

    byte key[16];
    byte iv[16];

    for (int i = 0; i < 16; i++) {
        key[i] = (byte)i;
        iv[i] = (byte)(15 - i);
    }

    printf("Plaintext File: %s\n", pt_file);
    print_file_contents(pt_file);
    AES_CBC_Enc_File(pt_file, key, iv, ct_file);
    printf("Ciphertext File: %s\n", ct_file);
    print_file_contents(ct_file);

    const char* dec_pt_file = "PT-CBC-decrypt.bin";
    AES_CBC_Dec_File(ct_file, key, iv, dec_pt_file);
    printf("Decrypted File: %s\n", dec_pt_file);
    print_file_contents(dec_pt_file);

    AES_CBC_Dec_File("CT-CBC-modified_1bit.bin", key, iv, "PT-CBC-modified_1bit-decrypt.bin");
    printf("Change 1-bit Decrypted File: PT-CBC-modified_1bit-decrypt.bin\n");
    print_file_contents("PT-CBC-modified_1bit-decrypt.bin");
    
    // 암호문의 1비트를 수정하여 복호화하면 어느 범위의 평문에 영향을 주는지
    printf("0x00 ~ 0x0F 첫 번째 블록 전부 바뀌었다. (첫 바이트 1b는 우연히 같다.)\n");
    printf("0x10 ~ 0x1F 두 번째 블록 첫 바이트만 같은 위치의 1비트만 바뀌었다.\n");
    printf("0x20 ~ 세 번째 블록부터는 영향을 받지 않는다.\n");
}

#define MAX_LINE_LENGTH 2048
#define MAX_DATA_LENGTH 1024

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

void read_test_vector(char *file, TestVector *tv) {
    FILE *fp = fopen(file, "r");

    if (fp == NULL) {
        perror("fopen");
        return;
    }

    char line[MAX_LINE_LENGTH];
    char name[MAX_DATA_LENGTH];
    char value[MAX_DATA_LENGTH];

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%63[^=] = %1023s", name, value) == 2) {
            if (strcmp(name, "COUNT ") == 0) {
                tv->count = atoi(value);
            } else if (strcmp(name, "KEY ") == 0) {
                strcpy(tv->key, value);
                tv->key_len = strlen(value) / 2;
            } else if (strcmp(name, "IV ") == 0) {
                strcpy(tv->iv, value);
                tv->iv_len = strlen(value) / 2;
            } else if (strcmp(name, "PLAINTEXT ") == 0) {
                strcpy(tv->plaintext, value);
                tv->plaintext_len = strlen(value) / 2;
            } else if (strcmp(name, "CIPHERTEXT ") == 0) {
                strcpy(tv->ciphertext, value);
            }
        }
    }

    fclose(fp);
}

void print_hex_short(const char *hex) {
    size_t len = strlen(hex);

    if (len > 46) {
        printf("%.32s...%s", hex, hex + len - 14);
    } else {
        printf("%s", hex);
    }
}

// 3번 문제-(a)
void HW2_3_a() {
    char filename[] = "test-vector-CBC.txt";
    TestVector tv = {0};

    read_test_vector(filename, &tv);

    if (tv.key[0] == '\0' || tv.iv[0] == '\0' || tv.plaintext[0] == '\0' || tv.ciphertext[0] == '\0') {
        fprintf(stderr, "Failed to read test vector: %s\n", filename);
        return;
    }

    printf("COUNT      = %d\n", tv.count);
    printf("KEY        = %s, (%d bytes)\n", tv.key, tv.key_len);
    printf("IV         = %s, (%d bytes)\n", tv.iv, tv.iv_len);

    printf("PLAINTEXT  = ");
    print_hex_short(tv.plaintext);
    printf(" (%d bytes)\n", tv.plaintext_len);

    printf("CIPHERTEXT = ");
    print_hex_short(tv.ciphertext);
    printf("\n");
}

// 3번 문제-(b)
void HW2_3_b() {
    char filename[] = "test-vector-CBC.txt";
    TestVector tv = {0};
    read_test_vector(filename, &tv);

    int plaintext_hex_len = (int)strlen(tv.plaintext);
    if (strlen(tv.key) != 32 || strlen(tv.iv) != 32 || plaintext_hex_len == 0 || plaintext_hex_len % 32 != 0 || strlen(tv.ciphertext) != strlen(tv.plaintext)) {
        fprintf(stderr, "Invalid AES-128-CBC test vector: %s\n", filename);
        return;
    }

    const char* fields[] = {tv.key, tv.iv, tv.plaintext, tv.ciphertext};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; fields[i][j] != '\0'; j++) {
            if (!isHex(fields[i][j])) {
                fprintf(stderr, "Invalid hex character in test vector.\n");
                return;
            }
        }
    }

    byte key[16], iv[16];
    byte plaintext[MAX_DATA_LENGTH / 2];
    byte expected[MAX_DATA_LENGTH / 2];
    byte ciphertext[MAX_DATA_LENGTH / 2];
    Hex2Array(tv.key, 32, key);
    Hex2Array(tv.iv, 32, iv);
    Hex2Array(tv.plaintext, plaintext_hex_len, plaintext);
    Hex2Array(tv.ciphertext, plaintext_hex_len, expected);

    u32 rk[11][4];
    AES32_Enc_KeySchedule(key, rk);

    byte prev_ct[16], block[16];
    copy_b_array(iv, 16, prev_ct);

    for (int offset = 0; offset < tv.plaintext_len; offset += 16) {
        copy_b_array(plaintext + offset, 16, block);
        xor_b_array(block, 16, prev_ct);
        AES32_Encrypt(block, rk, ciphertext + offset);
        copy_b_array(ciphertext + offset, 16, prev_ct);
    }

    printf("COUNT = %d\n", tv.count);
    print_b_array(expected, tv.plaintext_len, "Expected ciphertext");
    print_b_array(ciphertext, tv.plaintext_len, "Computed ciphertext");
    if (memcmp(ciphertext, expected, tv.plaintext_len) == 0) {
        printf("CBC encryption test: PASS (%d bytes match)\n", tv.plaintext_len);
    } else {
        printf("CBC encryption test: FAIL\n");
    }
}

// 3번 문제-(c)
void HW2_3_c() {
    char filename[] = "test-vector-CTR.txt";
    TestVector tv = {0};
    read_test_vector(filename, &tv);

    int hex_len = (int)strlen(tv.plaintext);
    if (strlen(tv.key) != 32 || strlen(tv.iv) != 32 || hex_len == 0 || hex_len % 2 != 0 || strlen(tv.ciphertext) != strlen(tv.plaintext)) {
        fprintf(stderr, "Invalid AES-128-CTR test vector: %s\n", filename);
        return;
    }

    const char* fields[] = {tv.key, tv.iv, tv.plaintext, tv.ciphertext};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; fields[i][j] != '\0'; j++) {
            if (!isHex(fields[i][j])) {
                fprintf(stderr, "Invalid hex character in test vector.\n");
                return;
            }
        }
    }

    byte key[16], counter[16];
    byte plaintext[MAX_DATA_LENGTH / 2];
    byte expected[MAX_DATA_LENGTH / 2];
    byte ciphertext[MAX_DATA_LENGTH / 2];
    Hex2Array(tv.key, 32, key);
    Hex2Array(tv.iv, 32, counter);
    Hex2Array(tv.plaintext, hex_len, plaintext);
    Hex2Array(tv.ciphertext, hex_len, expected);

    u32 rk[11][4];
    AES32_Enc_KeySchedule(key, rk);

    int plaintext_len = hex_len / 2;
    for (int offset = 0; offset < plaintext_len; offset += 16) {
        byte stream[16];
        AES32_Encrypt(counter, rk, stream);

        int block_len = plaintext_len - offset;
        if (block_len > 16) block_len = 16;
        copy_b_array(plaintext + offset, block_len, ciphertext + offset);
        xor_b_array(ciphertext + offset, block_len, stream);

        for (int i = 15; i >= 12; i--) {
            counter[i]++;
            if (counter[i] != 0) break;
        }
    }

    printf("COUNT = %d\n", tv.count);
    print_b_array(expected, plaintext_len, "Expected ciphertext");
    print_b_array(ciphertext, plaintext_len, "Computed ciphertext");
    if (memcmp(ciphertext, expected, plaintext_len) == 0) {
        printf("CTR encryption test: PASS (%d bytes match)\n", plaintext_len);
    } else {
        printf("CTR encryption test: FAIL\n");
    }
}

// 4번 문제-(a)
void HW2_4_a() {
    byte key[16];
    byte pt[16];
    byte ct[16];
    u32 rk[11][4];

    Hex2Array("8d2e60365f17c7df1040d7501b4a7b5a", 32, key);
    Hex2Array("59b5088e6dadc3ad5f27a460872d5929", 32, pt);

    for (int i = 0; i < 100; i++) {
        printf("COUNT = %d\n", i);
        print_b_array(key, 16, "KEY");
        print_b_array(pt, 16, "PLAINTEXT");

        // 한 묶음의 1,000번 암호화에는 같은 키를 사용
        AES32_Enc_KeySchedule(key, rk);

        for (int j = 0; j < 1000; j++) {
            AES32_Encrypt(pt, rk, ct);
            copy_b_array(ct, 16, pt);
        }

        print_b_array(ct, 16, "CIPHERTEXT");
        printf("\n");

        xor_b_array(key, 16, ct);
    }
}

void HW2_4_b() {
    byte key[16];
    byte iv[16];
    byte pt[16];
    byte ct[16];
    byte prev_ct[16];
    u32 rk[11][4];

    Hex2Array("9dc2c84a37850c11699818605f47958c", 32, key);
    Hex2Array("256953b2feab2a04ae0180d8335bbed6", 32, iv);
    Hex2Array("2e586692e647f5028ec6fa47a55a2aab", 32, pt);

    for (int i = 0; i < 100; i++) {
        printf("COUNT = %d\n", i);
        print_b_array(key, 16, "KEY");
        print_b_array(iv, 16, "IV");
        print_b_array(pt, 16, "PLAINTEXT");

        AES32_Enc_KeySchedule(key, rk);
        copy_b_array(iv, 16, prev_ct);

        for (int j = 0; j < 1000; j++) {
            xor_b_array(pt, 16, prev_ct);
            AES32_Encrypt(pt, rk, ct);

            copy_b_array(prev_ct, 16, pt);
            copy_b_array(ct, 16, prev_ct);
        }

        print_b_array(ct, 16, "CIPHERTEXT");
        printf("\n");

        xor_b_array(key, 16, ct);
        copy_b_array(ct, 16, iv);
    }
}

int main()
{
    // HW2_1_a();
    // HW2_1_b();
    // File_CBC_test();
    // HW2_3_a();
    // HW2_3_b();
    // HW2_3_c();
    // HW2_4_a();
    // HW2_4_b();

    return 0;
}

#include "HexByte.h"

// GF(2^128) 데이터 : byte p[16] = p0 p1 p2 ... p127 = [p0...p7] [p8...p15] ... [p120..p127]
// 원소 p(x) = p0 + p1*x  + p2*x^2 + ... + p127*x^127
// 원시다항식 m(x) = 1 + x + x^2 + x^7 + x^128
// x*p(x) = p0*x + p1*x^2 + ... + p126*x^127 + p127*x^128
//        = p0*x + p1*x^2 + ... + p126*x^127 + p127*(1 + x + x^2 + x^7)
//        = [0p0...p6] [p7...p14] ... [p119..p126] xor p127*[1110 0001] [0...0] ... [0...0]
// [1110 0001] = 0xe1 (첫번째 바이트[0p0...p6]에만 xor 해주면 됨)

// p(x) --> x*p(x) 로 업데이트 함수
void GF128_xtime(byte p[16]) {
    byte msb; // p127 (최고차항의 계수)
    msb = (byte)(p[15] & 0x01);
    // i = 15, 14, 13, ..., 1 (0부터 시작하면 right shift라 다음 바이트의 lsb가 덮어써져서 없어짐)
    for (int i = 15; i > 0; i--) {
        // [...a] [bcde fghi] [...] ==> [...] [abcd efgh] [...]
        p[i] = (p[i] >> 1) | ((p[i - 1] & 0x01) << 7); // 여기 원리 잘 보기
    }
    p[0] = p[0] >> 1;
    if (msb != 0) { // p127 = 1
        p[0] ^= 0xe1;
    }
}

// p(x) ==> p(x)*q(x) 로 업데이트하는 곱셉 ---> p(x)를 업데이트
// p(x)*q(x) = p(x)*(q0 + q1*x + q2*x^2 + ... + q127*x^127)
//           = q0*p(x) + q1*p(x)*x + q2*p(x)*x^2 + ... + q127*p(x)*x^127
// p(x) --> p(x)*x --> p(x)*x^2 --> ... --> p(x)*x^127 각각에 q0~q127 곱하기
// qi가 0 or 1인지에 따라서 xtime(p)을 할지말지만 결정
void GF128_mul(byte p[16], byte q[16]) {
    byte z[16] = { 0, }; // 0으로 초기화
    byte qi; // q0, q1, q2, ..., q127 (계수)
    for (int i = 0; i < 16; i++) { // 바이트 단위
        for (int j = 0; j < 8; j++) { // 비트 단위
            qi = q[i] & (1 << (7 - j)); // [q0 000 0000], [0 q1 00 0000], ... , [0000 000 q7]
            if (qi != 0) { // 0인지 1인지만 알고 싶음 => 0인지만 보기
                for (int k = 0; k < 16; k++) z[k] ^= p[k];
            }
            GF128_xtime(p); // p(x), x*p(x), ... , x^127*p(x)
        }
    }
    for (int k = 0; k < 16; k++) p[k] = z[k];
}

// msg[] : 메시지 블록 (바이트 배열)
// num_blocks : 블록 개수
// H[16] : 다항식 h(x) 
void GHASH_ver0(byte msg[], int num_blocks, byte H[16], byte tag[16]) {
    byte x[16];
    byte out[16] = { 0, };

    for (int i = 0; i < num_blocks; i++) {
        for (int j = 0; j < 16; j++) x[j] = msg[i * 16 + j];
        xor_b_array(out, 16, x); // out => out ^ x;
        GF128_mul(out, H); // out => out * H
    }

    for (int i = 0; i < 16; i++) tag[i] = out[i];
}

// 주어진 H(x)에 대하여 H(x)*q(x)의 곱을 계산하기 (q(x) : 7차 이하 다항식)
void Make_GHASH_H_table(byte H[16], byte HT[256][16]) {
    byte Z[16]; // 중간 계산 결과를 저장
    byte H_mul[16]; // H(x), H(x)*x, ... , H(x)*x^7
    byte qj; // q0, q1, ... , q7
    for (int i = 0; i < 256; i++) { // i는 7차 이하 다항식 [0000 0000] ~ [1111 1111]
        // H(x)*[i 다항식] ==> HT[i][0] ... HT[i][15]
        for (int j = 0; j < 16; j++) { // 초기화
            Z[j] = 0x00; // Z = 0
            H_mul[j] = H[j]; // H(x)
        } // 7분 35초

    }
}

void GHASH_test() {
    byte H[16];
    byte Msg[16] = { 0, };
    byte tag[16];

    for (int j = 0; j < 16; j++) H[j] = j; // H(x)
    for (int j = 0; j < 16; j++) Msg[j] = 0; // H(x)
    Msg[1] = 0x01;

    GHASH_ver0(Msg, 1, H, tag);

    // 예상 출력: GHASH Tag1 = 152ebc020406080a0c0e10121416181a
    printf("tag(corret) = 152ebc020406080a0c0e10121416181a\n");
    print_b_array(tag, 16, "tag");
}

int main() 
{
    GHASH_test();

    return 0;
}
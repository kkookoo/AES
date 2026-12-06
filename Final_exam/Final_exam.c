typedef unsigned char byte;

// CMAC 보조키 생성 
// bit 순서 반대 [p0p1p2...p7][p8p9...p15]...[p121...p127]
void GF128_xtime(byte p[16]) {
    byte msb;
    msb = (byte)(p[15] & 0x01);
    for (int i = 15; i > 0; i--) {
        p[i] = (p[i] >> 1) | ((p[i - 1] & 0x01) << 7);
    }
    p[0] = p[0] >> 1;
    if (msb != 0) {
        p[0] ^= 0xe1; // Rb = x^7 + x^2 + x + 1
    }
}
// CMAC 보조기 생성 bit 순서를 아래처럼 할 수도 있음 (Rb = 0x87)

// 기존 xtime [a7a6a5a4a3a2a1a0] -> 1 byte
byte GF256_xtime(byte a)
{
    int msb; 
    byte result;
    msb = (a >> 7) & 0x01;
    if (msb == 0) {
        result = a << 1;
    }
    else {
        result = (a << 1) ^ 0x1b; 
    }
    return result;
}

// xtime을 두 번하지 않고 한 번에 보조키 K2를 구하는 방법
// [p0p1p2...p7][p8p9...p15]...[p121...p127]
void GF128_mul_x2(byte p[16])
{
    byte dropped = (byte)(p[15] & 0x03);

    for (int i = 15; i > 0; i--) {
        p[i] = (byte)((p[i] >> 2) | ((p[i - 1] & 0x03) << 6));
    }
    p[0] >>= 2;

    if (dropped & 0x02) {
        p[0] ^= 0xE1; // Rb = 1110 0001 0000 0000 ...
    }

    if (dropped & 0x01) {
        p[0] ^= 0x70; // (Rb >> 1) = [0111 0000] 1000 0000 ....
        p[1] ^= 0x80; // (Rb >> 1) = 0111 0000 [1000 0000] ....
    }
}


// GCM 모드
// GF(2^128) 곱셈 [p0p1p2...p7][p8p9...p15]...[p121...p127]
void GF128_mul(byte p[16], byte q[16]) { // p[16]에 업데이트
    byte z[16] = { 0, };
    byte qi; // q0, q1, q2, ..., q127 (계수)
    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 8; j++) {
            qi = q[i] & (1 << (7 - j)); // [q0 000 0000], [0 q1 00 0000], ... , [0000 000 q7]
            if (qi != 0) { // 0인지 1인지만 알고 싶음 => 0인지만 보기
                for (int k = 0; k < 16; k++) z[k] ^= p[k]; // z[16]에 누적
            }
            GF128_xtime(p); // p(x), x*p(x), ... , x^127*p(x)
        }
    }
    for (int k = 0; k < 16; k++) p[k] = z[k];
}

// GF(2^256)과 비교 
// 비트 순서가 다름 [a7a6a5a4a3a2a1a0]
byte GF256_mul(byte a, byte b)
{
    byte h; // 결과를 저장할 변수
    int coef; // 계수 저장
    h = 0x00; // h(x) <- 0
    for(int i = 7; i >= 0; i--) { // a7a6...a0 순서로
        coef = (a >> i) & 0x01; // 계수를 순서대로 저장하기 a7, a6, ..., a0
        h = GF256_xtime(h);
        if (coef == 1) { // 계수(ai)가 1이면
            h ^= b;
        }
    }
    return h;
}

// GF(2^128) 방식으로 수정 (비트 순서와 연산 순서는 GF256_mul과 동일)
byte GF256_mul(byte a, byte b)
{
    byte h;
    int coef;
    h = 0x00;
    for(int i = 0; i < 8; i++) {
        coef = a & (1 << (7 - i));
        h = GF256_xtime(h);
        if (coef != 0) {
            h ^= b;
        }
    }
    return h;
}

// x8time() 함수
void GF128_x8time(byte p[16], const byte R0[256], const byte R1[256])
{
    byte temp = p[15]; // p120*x^120 + ... + p127+x^127

    for (int i = 15; i > 0; i--) {
        p[i] = p[i - 1];
    }

    p[0] = R0[temp]; // ^= 도 가능
    p[1] ^= R1[temp];
}

// x8time()을 이용한 H(x) * q(x) 테이블 구현
void GF128_Hmul(byte state[16], byte HT[256][16], byte R0[256], byte R1[256])
{
    byte W[16] = { 0, };
    for (int i = 15; i > 0; i--) {
        xor_b_array(W, 16, HT[state[i]]);
        GF128_x8time(W, R0, R1);
    }
    for (int j = 0; j < 16; j++) {
        state[j] = W[j] ^ HT[state[0]][j];
    }
}

// 같은 코드
void GF128_Hmul_x8time(byte state[16], byte HT[256][16], byte R0[256], byte R1[256])
{
    byte temp;
    byte W[16] = {0};
    for (int i = 0; i < 15; i++) {
        temp = state[15 - i];
        xor_b_array(W, 16, HT[temp]);
        GF128_x8time(W, R0, R1);
    }
    temp = state[0];
    for (int j = 0; j < 16; j++) state[j] = W[j] ^ HT[temp][j];
}

// 마지막 4비트만 증가시키는 함수
void counter_inc32(byte counter[16]) {
    for (int i = 15; i >= 12; i--) {
        if (counter[i] != 0xff) {
            counter[i]++;
            break;
        }
        counter[i] = 0x00;  // 자리올림을 왼쪽 바이트로 전달
    }
}
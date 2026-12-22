// Quern: bare-metal firmware for a matrix accelerator.
#include <stdint.h>

#define N 8
#define UART (*(volatile uint8_t *)0x10000000)   // serial port of the QEMU "virt" board

static void print(const char *s) {
    while (*s) UART = *s++;
}

static void print_int(int32_t n) {
    if (n < 0) { UART = '-'; n = -n; }
    if (n >= 10) print_int(n / 10);
    UART = '0' + n % 10;
}

// out = in x weights. In software for now: the accelerator will replace this function.
static void multiply(const int8_t in[N], const int8_t weights[N][N], int32_t out[N]) {
    for (int c = 0; c < N; c++) {
        int32_t sum = 0;
        for (int r = 0; r < N; r++) sum += in[r] * weights[r][c];
        out[c] = sum;
    }
}

int main(void) {
    static int8_t in[N], weights[N][N];
    static int32_t out[N];

    for (int r = 0; r < N; r++) {
        in[r] = r + 1;
        for (int c = 0; c < N; c++) weights[r][c] = r == c ? 2 : 0;   // doubles its input
    }

    multiply(in, weights, out);

    print("quern:");
    for (int i = 0; i < N; i++) { print(" "); print_int(out[i]); }
    print("\n");
    return 0;
}
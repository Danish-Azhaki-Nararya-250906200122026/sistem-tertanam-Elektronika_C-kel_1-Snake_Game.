/*
 * timer_test.c -- Uji periferal timer (cycle_timer) dan pengukuran waktu
 *
 * Mengukur dan menampilkan jumlah siklus clock untuk:
 *   1. satu periode frame (wait_vsync ke wait_vsync)  -> harapan sekitar 420.000
 *   2. 1000 penjumlahan dalam loop
 *   3. 100 perkalian (RV32I: memanggil __mulsi3 lewat software)
 * Jalankan:  make pc APP=timer_test   (angka di PC hanya perkiraan)
 *            make rv APP=timer_test   (angka sebenarnya di Basys 3)
 */
#include "hal.h"

static volatile int sink;

static uint32_t measure_frame(void)
{
    wait_vsync();
    cycle_reset();
    wait_vsync();
    return cycle_count();
}

static uint32_t measure_add(void)
{
    volatile int a = 0;
    cycle_reset();
    for (int i = 0; i < 1000; i++)
        a = a + i;
    uint32_t c = cycle_count();
    sink = a;
    return c;
}

static uint32_t measure_mul(void)
{
    volatile int a = 3, b = 7, r = 0;
    cycle_reset();
    for (int i = 0; i < 100; i++)
        r = a * b + i;
    uint32_t c = cycle_count();
    sink = r;
    return c;
}

int main(void)
{
    hal_init();
    fb_clear(COLOR_BLACK);
    fb_text(4, 4, "UJI TIMER (SIKLUS 25 MHZ)", COLOR_YELLOW);
    fb_text(4, 24, "1 FRAME", COLOR_WHITE);
    fb_text(4, 40, "1000 ADD", COLOR_WHITE);
    fb_text(4, 56, "100 MUL", COLOR_WHITE);
    fb_text(4, 76, "ARAH BAWAH = ULANGI", COLOR_GRAY);

    for (;;) {
        uint32_t f = measure_frame();
        uint32_t a = measure_add();
        uint32_t m = measure_mul();

        fb_rect(70, 24, 90, 40, COLOR_BLACK);
        fb_number(70, 24, (int)f, COLOR_GREEN);
        fb_number(70, 40, (int)a, COLOR_GREEN);
        fb_number(70, 56, (int)m, COLOR_GREEN);

        seg7_hex((uint16_t)(f & 0xFFFF));      /* 7-segment: 16 bit bawah periode frame */
        led_set((uint16_t)(m >> 4));

        for (int i = 0; i < 60; i++)
            wait_vsync();
    }
}

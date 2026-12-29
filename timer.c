#include "config.h"
#include "timer.h"

volatile uint8_t g_ticks = 0;
static volatile uint8_t g_secs = 0;

void timer2_init(void)
{
    PR2   = (uint8_t)(_XTAL_FREQ / (4UL * 16UL * 250UL * 5UL) - 1);
    T2CON = 0x26;
    TMR2  = 0;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 1;
    INTCONbits.PEIE = 1;
    INTCONbits.GIE  = 1;
}

void __interrupt() isr(void)
{
    static uint8_t cnt = 0;

    if (PIR1bits.TMR2IF) {
        PIR1bits.TMR2IF = 0;
        g_ticks++;
        if (++cnt >= 250) {
            cnt = 0;
            if (g_secs < 250) g_secs++;
        }
    }
}

uint8_t timer_take_seconds(void)
{
    uint8_t n;
    INTCONbits.GIE = 0;
    n = g_secs;
    g_secs = 0;
    INTCONbits.GIE = 1;
    return n;
}
#include "config.h"
#include "keypad.h"
#include "timer.h"

/* PICSimLab PICGenios 3x4 keypad:
 *   rows    (outputs, driven low one at a time): RD0..RD3
 *   columns (inputs, read low when pressed)    : RB0..RB2
 *   RD0 = bottom row (* 0 #) ... RD3 = top row (1 2 3)
 */

static const char keymap[4][3] = {
    { '*', '0', '#' },   /* RD0 */
    { '7', '8', '9' },   /* RD1 */
    { '4', '5', '6' },   /* RD2 */
    { '1', '2', '3' }    /* RD3 */
};

void keypad_init(void)
{
    TRISD &= 0xF0;                  /* RD0-RD3 outputs (rows)   */
    PORTD |= 0x0F;                  /* all rows idle (high)     */
    TRISB |= 0x07;                  /* RB0-RB2 inputs (columns) */
    OPTION_REGbits.nRBPU = 0;       /* PORTB weak pull-ups on   */
}

static char keypad_scan_raw(void)
{
    uint8_t r, c, cols;
    char    key = 0;

    for (r = 0; r < 4 && !key; r++) {
        PORTD = (uint8_t)((PORTD & 0xF0) | (0x0F & ~(1 << r)));
        __delay_us(30);
        cols = (uint8_t)(~PORTB & 0x07);      /* pressed = low */
        for (c = 0; c < 3; c++) {
            if (cols & (1 << c)) { key = keymap[r][c]; break; }
        }
    }
    PORTD |= 0x0F;
    return key;
}

char keypad_get(void)
{
    static uint8_t last_tick = 0;
    static char    last_raw  = 0;
    static char    reported  = 0;
    static uint8_t stable    = 0;
    uint8_t t = g_ticks;
    char    raw;

    if (t == last_tick) return 0;
    last_tick = t;

    raw = keypad_scan_raw();
    if (raw == last_raw) {
        if (stable < 255) stable++;
    } else {
        last_raw = raw;
        stable   = 0;
    }

    if (stable == 2) {
        if (raw && raw != reported) { reported = raw; return raw; }
        if (!raw) reported = 0;
    }
    return 0;
}
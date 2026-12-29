#include "config.h"
#include "lcd.h"
#include "keypad.h"
#include "timer.h"

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

/*
 * Flow (from the mentor's video):
 *   Power on -> MENU (1.Micro 2.Convection 3.Grill 4.Start)
 *   1 Micro      -> SET TIME            -> back to menu
 *   2 Convection -> SET TEMP -> SET TIME -> back to menu
 *   3 Grill      -> SET TIME            -> back to menu
 *   4 Start      -> (Convection: Pre-heating first) -> RUN
 *   RUN keys: 4 START/RESUME, 5 PAUSE, 6 STOP
 *   Set screens: * = CLEAR, # = ENTER
 *   Finish: buzzer 2 s, then back to menu
 *   Pressing 4 with nothing set = quick start (micro, 30 s)
 */

typedef enum { S_MENU, S_SETTEMP, S_SETTIME, S_PREHEAT, S_RUN, S_DONE } state_t;

static state_t  state;
static uint8_t  mode;        /* 0 none, 1 micro, 2 convection, 3 grill */
static uint16_t set_secs;    /* cooking time chosen */
static uint16_t set_temp;    /* convection temperature */
static uint16_t entry;
static uint8_t  digits;
static uint16_t remaining;
static uint8_t  paused;
static uint8_t  phase;

static void line(uint8_t row, const char *s)
{
    uint8_t n = 0;
    lcd_goto(row, 0);
    while (*s) { lcd_putc(*s++); n++; }
    while (n < 16) { lcd_putc(' '); n++; }
}

static void put3(uint16_t v)
{
    lcd_putc((char)('0' + (v / 100)));
    lcd_put2((uint8_t)(v % 100));
}

static void outputs_off(void)
{
    MAGNETRON = 0;
    HEATER    = 0;
    FAN       = 0;
    BUZZER    = 0;
}

static void cook_outputs(uint8_t on)
{
    FAN = on;
    if (mode == 1) MAGNETRON = on;
    else           HEATER    = on;
}

/* ---------- screens ---------- */
static void show_menu(void)
{
    line(0, "1.MICRO");
    line(1, "2.CONVECTION");
    line(2, "3.GRILL");
    line(3, "4.START");
}

static void show_time_entry(void)
{
    line(0, "SET TIME <MM:SS>");
    lcd_goto(1, 0);
    lcd_puts("TIME:");
    lcd_put2((uint8_t)(entry / 100));
    lcd_putc(':');
    lcd_put2((uint8_t)(entry % 100));
    lcd_puts("      ");
    line(2, "");
    line(3, "*:CLEAR #:ENTER");
}

static void show_temp_entry(void)
{
    line(0, "SET TEMP <C>");
    lcd_goto(1, 0);
    lcd_puts("TEMP = ");
    put3(entry);
    lcd_puts("      ");
    line(2, "");
    line(3, "*:CLEAR #:ENTER");
}

static void show_run_time(void)
{
    lcd_goto(0, 0);
    lcd_puts("TIME = ");
    lcd_put2((uint8_t)(remaining / 60));
    lcd_putc(':');
    lcd_put2((uint8_t)(remaining % 60));
    lcd_puts(paused ? " II" : "   ");
}

static void show_run(void)
{
    show_run_time();
    line(1, " 4.START/RESUME");
    line(2, " 5.PAUSE");
    line(3, " 6.STOP");
}

static void show_preheat(void)
{
    line(0, "Pre-heating...");
    lcd_goto(1, 0);
    lcd_puts("Time left: ");
    put3(remaining);
    lcd_putc('s');
    lcd_puts("  ");
    lcd_goto(2, 0);
    lcd_puts("Temp: ");
    put3(set_temp);
    lcd_puts("C       ");
    line(3, "6.STOP");
}

/* ---------- state changes ---------- */
static void go_menu(void)
{
    outputs_off();
    state = S_MENU;
    show_menu();
}

static void go_time_entry(void)
{
    entry = 0; digits = 0;
    state = S_SETTIME;
    show_time_entry();
}

static void go_temp_entry(void)
{
    entry = 0; digits = 0;
    state = S_SETTEMP;
    show_temp_entry();
}

static void go_run(void)
{
    remaining = set_secs;
    paused    = 0;
    cook_outputs(1);
    state = S_RUN;
    show_run();
}

static void go_preheat(void)
{
    remaining = PREHEAT_SECS;
    cook_outputs(1);
    state = S_PREHEAT;
    line(0, "");
    show_preheat();
}

static void go_done(void)
{
    cook_outputs(0);
    BUZZER = 1;               /* buzzer on for DONE_BUZZ_SECS */
    phase  = 0;
    state  = S_DONE;
    line(0, "");
    line(1, "  FOOD READY");
    line(2, "");
    line(3, "");
}

static void start_pressed(void)
{
    if (mode == 0) {           /* quick start */
        mode = 1;
        set_secs = QUICK_START_SECS;
    }
    if (set_secs == 0) return; /* nothing to cook */
    if (mode == 2) go_preheat();
    else           go_run();
}

void main(void)
{
    char    key;
    uint8_t secs;

    ADCON1 = 0x06;
    TRISB  = 0xFF;  PORTB = 0x00;   /* RB0-RB2 keypad columns (in) */
    TRISC  = 0xF8;  PORTC = 0x00;   /* RC0 magnetron, RC1 buzzer, RC2 fan */
    TRISD  = 0x00;  PORTD = 0x0F;   /* RD0-RD3 keypad rows (out), RD4-RD7 LCD */
    TRISE  = 0x00;  PORTE = 0x00;   /* RE0 heater, RE1/RE2 LCD */

    lcd_init();
    keypad_init();
    timer2_init();

    mode = 0; set_secs = 0; set_temp = 0;
    go_menu();

    while (1) {
        key  = keypad_get();
        secs = timer_take_seconds();

        switch (state) {

        case S_MENU:
            if (key == '1')      { mode = 1; go_time_entry(); }
            else if (key == '2') { mode = 2; go_temp_entry(); }
            else if (key == '3') { mode = 3; go_time_entry(); }
            else if (key == '4') { start_pressed(); }
            break;

        case S_SETTEMP:
            if (key >= '0' && key <= '9') {
                if (digits < 3) {
                    entry = (uint16_t)(entry * 10 + (key - '0'));
                    digits++;
                    show_temp_entry();
                }
            } else if (key == '*') {
                entry = 0; digits = 0;
                show_temp_entry();
            } else if (key == '#') {
                if (entry > MAX_TEMP) entry = MAX_TEMP;
                set_temp = entry;
                go_time_entry();
            }
            break;

        case S_SETTIME:
            if (key >= '0' && key <= '9') {
                if (digits < 4) {
                    entry = (uint16_t)(entry * 10 + (key - '0'));
                    digits++;
                    show_time_entry();
                }
            } else if (key == '*') {
                entry = 0; digits = 0;
                show_time_entry();
            } else if (key == '#') {
                set_secs = (uint16_t)((entry / 100) * 60 + (entry % 100));
                if (set_secs > 5999) set_secs = 5999;
                go_menu();
            }
            break;

        case S_PREHEAT:
            if (key == '6') { mode = 0; set_secs = 0; go_menu(); break; }
            if (secs) {
                if (secs >= remaining) go_run();
                else { remaining -= secs; show_preheat(); }
            }
            break;

        case S_RUN:
            if (key == '6') { mode = 0; set_secs = 0; go_menu(); break; }
            if (key == '5' && !paused) { paused = 1; cook_outputs(0); show_run_time(); }
            if (key == '4' &&  paused) { paused = 0; cook_outputs(1); show_run_time(); }
            if (secs && !paused) {
                if (secs >= remaining) go_done();
                else { remaining -= secs; show_run_time(); }
            }
            break;

        case S_DONE:
            phase += secs;
            if (phase >= DONE_BUZZ_SECS) BUZZER = 0;
            if (phase >= DONE_SHOW_SECS) { mode = 0; set_secs = 0; go_menu(); }
            break;
        }
    }
}
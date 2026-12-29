#ifndef CONFIG_H
#define CONFIG_H

#include <xc.h>
#include <stdint.h>

#define _XTAL_FREQ 20000000UL

#define LCD_DATA        PORTD
#define LCD_RS          PORTEbits.RE2
#define LCD_EN          PORTEbits.RE1
#define LCD_RS_TRIS     TRISEbits.TRISE2
#define LCD_EN_TRIS     TRISEbits.TRISE1

#define KEYPAD_ACTIVE_LOW   1

#define FAN         PORTCbits.RC2
#define BUZZER      PORTCbits.RC1
#define MAGNETRON   PORTCbits.RC0
#define HEATER      PORTEbits.RE0

#define QUICK_START_SECS    30
#define PREHEAT_SECS        120
#define MAX_TEMP            250
#define SPLASH_SECS         2
#define DONE_BUZZ_SECS      2
#define DONE_SHOW_SECS      3

#endif
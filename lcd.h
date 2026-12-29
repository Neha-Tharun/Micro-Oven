#ifndef LCD_H
#define LCD_H
#include <stdint.h>

void lcd_init(void);
void lcd_putc(char c);
void lcd_puts(const char *s);
void lcd_goto(uint8_t row, uint8_t col);
void lcd_clear(void);
void lcd_print(uint8_t row, uint8_t col, const char *s);
void lcd_put2(uint8_t v);
#endif
#include "config.h"
#include "lcd.h"

static const uint8_t line_addr[4] = { 0x80, 0xC0, 0x90, 0xD0 };

#define LCD_PULSE()  do { LCD_EN = 1; __delay_us(2); LCD_EN = 0; __delay_us(2); } while (0)

static void lcd_nibble(uint8_t n)
{
    LCD_DATA = (uint8_t)((LCD_DATA & 0x0F) | (uint8_t)(n << 4));
    LCD_PULSE();
}

static void lcd_send(uint8_t v, uint8_t rs)
{
    LCD_RS = rs;
    LCD_DATA = (uint8_t)((LCD_DATA & 0x0F) | (v & 0xF0));
    LCD_PULSE();
    LCD_DATA = (uint8_t)((LCD_DATA & 0x0F) | (uint8_t)(v << 4));
    LCD_PULSE();
    __delay_us(50);
}

void lcd_putc(char c)
{
    lcd_send((uint8_t)c, 1);
}

void lcd_puts(const char *s)
{
    while (*s) lcd_send((uint8_t)*s++, 1);
}

void lcd_goto(uint8_t row, uint8_t col)
{
    lcd_send((uint8_t)(line_addr[row & 3] + col), 0);
}

void lcd_clear(void)
{
    lcd_send(0x01, 0);
    __delay_ms(2);
}

void lcd_print(uint8_t row, uint8_t col, const char *s)
{
    lcd_send((uint8_t)(line_addr[row & 3] + col), 0);
    while (*s) lcd_send((uint8_t)*s++, 1);
}

void lcd_put2(uint8_t v)
{
    lcd_send((uint8_t)('0' + (v / 10)), 1);
    lcd_send((uint8_t)('0' + (v % 10)), 1);
}

void lcd_init(void)
{
    LCD_RS_TRIS = 0;
    LCD_EN_TRIS = 0;
    TRISD &= 0x0F;
    LCD_RS = 0;
    LCD_EN = 0;

    __delay_ms(50);
    lcd_nibble(0x03);  __delay_ms(5);
    lcd_nibble(0x03);  __delay_us(150);
    lcd_nibble(0x03);  __delay_us(150);
    lcd_nibble(0x02);  __delay_us(150);

    lcd_send(0x28, 0);
    lcd_send(0x0C, 0);
    lcd_send(0x06, 0);
    lcd_clear();
}
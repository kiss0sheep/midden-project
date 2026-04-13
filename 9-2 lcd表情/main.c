#include <REGX52.H>
#include <intrins.h>

typedef unsigned char u8;
typedef unsigned int  u16;

/* LCD12864 parallel bus: D0-D7 -> P0, RS -> P2.6, RW -> P2.5, EN -> P2.7 */
sbit LCD_RS = P2^6;
sbit LCD_RW = P2^5;
sbit LCD_EN = P2^7;

static void DelayUs(u8 t)
{
    while (t--)
    {
        _nop_();
    }
}

static void DelayMs(u16 ms)
{
    u16 i, j;
    for (i = 0; i < ms; i++)
    {
        for (j = 0; j < 120; j++)
        {
            _nop_();
        }
    }
}

static void LCD_WriteByte(u8 value, bit isData)
{
    LCD_EN = 0;
    LCD_RS = isData;
    LCD_RW = 0;
    P0 = value;
    DelayUs(3);
    LCD_EN = 1;
    DelayUs(25);
    LCD_EN = 0;
    DelayUs(25);
    P0 = 0xFF;
}

static void LCD_WriteCmd(u8 cmd)
{
    LCD_WriteByte(cmd, 0);
}

static void LCD_WriteData(u8 dat)
{
    LCD_WriteByte(dat, 1);
}

static void LCD_Init(void)
{
    LCD_RS = 0;
    LCD_RW = 0;
    LCD_EN = 0;
    P0 = 0xFF;

    DelayMs(50);
    LCD_WriteCmd(0x30);
    DelayMs(5);
    LCD_WriteCmd(0x30);
    DelayUs(120);
    LCD_WriteCmd(0x0C);
    LCD_WriteCmd(0x01);
    DelayMs(5);
    LCD_WriteCmd(0x06);

    /* Extended instruction set + Graphic ON */
    LCD_WriteCmd(0x34);
    LCD_WriteCmd(0x36);
}

static void LCD_SetGdramAddress(u8 y)
{
    if (y < 32)
    {
        LCD_WriteCmd(0x80 | y);
        LCD_WriteCmd(0x80);
    }
    else
    {
        LCD_WriteCmd(0x80 | (y - 32));
        LCD_WriteCmd(0x88);
    }
}

static void LCD_ClearGdram(void)
{
    u8 y, x;

    LCD_WriteCmd(0x34);
    LCD_WriteCmd(0x36);

    for (y = 0; y < 64; y++)
    {
        LCD_SetGdramAddress(y);
        for (x = 0; x < 16; x++)
        {
            LCD_WriteData(0x00);
        }
    }
}

static bit SmileyPixelOn(u8 x, u8 y)
{
    int dx;
    int dy;
    int d2;
    int y_mouth;

    /* Face outline: center(64,32), radius around 28 */
    dx = (int)x - 64;
    dy = (int)y - 32;
    d2 = dx * dx + dy * dy;
    if ((d2 >= 27 * 27) && (d2 <= 29 * 29))
    {
        return 1;
    }

    /* Left eye */
    dx = (int)x - 46;
    dy = (int)y - 23;
    d2 = dx * dx + dy * dy;
    if (d2 <= 3 * 3)
    {
        return 1;
    }

    /* Right eye */
    dx = (int)x - 82;
    dy = (int)y - 23;
    d2 = dx * dx + dy * dy;
    if (d2 <= 3 * 3)
    {
        return 1;
    }

    /* Smile curve: U-shape parabola */
    if ((x >= 40) && (x <= 88))
    {
        dx = (int)x - 64;
        y_mouth = 46 - (dx * dx) / 48;
        if ((y >= (u8)(y_mouth - 1)) && (y <= (u8)(y_mouth + 1)) && (y >= 34) && (y <= 47))
        {
            return 1;
        }
    }

    return 0;
}

static void LCD_DrawSmiley(void)
{
    u8 y;
    u8 byteIndex;
    u8 bitIndex;
    u8 x;
    u8 outByte;

    LCD_WriteCmd(0x34);
    LCD_WriteCmd(0x36);

    for (y = 0; y < 64; y++)
    {
        LCD_SetGdramAddress(y);
        for (byteIndex = 0; byteIndex < 16; byteIndex++)
        {
            outByte = 0x00;
            for (bitIndex = 0; bitIndex < 8; bitIndex++)
            {
                x = (byteIndex << 3) + bitIndex;
                if (SmileyPixelOn(x, y))
                {
                    outByte |= (0x80 >> bitIndex);
                }
            }
            LCD_WriteData(outByte);
        }
    }
}

void main(void)
{
    LCD_Init();
    LCD_ClearGdram();
    LCD_DrawSmiley();

    while (1)
    {
        ;
    }
}

#ifndef __WRITE_H__
#define __WRITE_H__

void fb_putchar(char c, int col, int row);
void fb_puts(char *s, int len, int col, int row);
void fb_putchar_small(char c, int col, int row);
void fb_puts_small(char *s, int len, int col, int row);

#endif /* __WRITE_H__ */
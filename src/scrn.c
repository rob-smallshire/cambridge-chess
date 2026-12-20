/*
    Screen, keyboard and clock for CHESS, in place of curses and time().

    As curses does, this keeps the screen as the program wants it and as it
    is, and refresh() sends only the differences: every byte has to cross
    the Tube and be drawn by a 2 MHz 6502.

    Under Panos the screen is the device rawvdu:, because vdu: prints
    control characters as [16] and so on, and the clock is the Panos
    procedure BinaryTime. Define HOST for a Unix terminal instead.

    This is the C of 1978, for Acorn's 32000 C compiler: no prototypes.
*/

#include <stdio.h>

#define ROWS 24
#define COLS 79         /* never write column 80, which would scroll */
#define INVERSE 0x80    /* added to a character to show it in inverse */
#define UNKNOWN 1       /* a cell whose contents on the screen are not known */

#ifdef HOST
#include <stdlib.h>
#include <string.h>
#include <time.h>
#else
extern int BinaryTime() asm;
#endif

int batch;              /* true if there is to be no display */

static unsigned char want[ROWS][COLS], shown[ROWS][COLS], dirty[ROWS];
static int cury, curx, attr, inverse;
static FILE *vdu;


static goxy(y,x)
int y,x;
{
#ifdef HOST
  fprintf(vdu,"\033[%d;%dH",y+1,x+1);
#else
  putc(31,vdu); putc(x,vdu); putc(y,vdu);
#endif
}


static colour(on)
int on;
{
  if (on == inverse) return(0);
  inverse = on;
#ifdef HOST
  fprintf(vdu,on ? "\033[7m" : "\033[0m");
#else
  putc(17,vdu); putc(on ? 0 : 1,vdu);
  putc(17,vdu); putc(on ? 129 : 128,vdu);
#endif
  return(0);
}


/*
    The time in hundredths of a second since some fixed moment. It goes back
    to zero every 497 days, so only differences mean anything.
*/

unsigned int centisecs()
{
#ifdef HOST
  struct timespec now;
  clock_gettime(CLOCK_REALTIME,&now);
  return((unsigned int)(now.tv_sec*100 + now.tv_nsec/10000000));
#else
  struct { unsigned int low,high; } now;
  BinaryTime(&now);
  return(now.low);
#endif
}


move(y,x)
int y,x;
{
  cury = y; curx = x;
}


standout() { attr = INVERSE; }

standend() { attr = 0; }


/* Arguments left out of a call are passed on as rubbish, but not used. */

printw(fmt,a,b,c,d)
char *fmt;
long a,b,c,d;
{
  char buf[200];
  register char *p;

  if (batch) return(0);
  sprintf(buf,fmt,a,b,c,d);
  for (p = buf; *p; p++)
    if (*p == '\n') { cury++; curx = 0; }
    else
      {
        if (cury >= 0 && cury < ROWS && curx >= 0 && curx < COLS)
          {
            want[cury][curx] = (*p & 0x7F) | attr;
            dirty[cury] = 1;
          }
        curx++;
      }
  return(0);
}


clrtoeol()
{
  register int x;
  if (batch || cury < 0 || cury >= ROWS) return(0);
  for (x = curx; x < COLS; x++) want[cury][x] = ' ';
  dirty[cury] = 1;
  return(0);
}


clear()
{
  register int x,y;
  if (batch) return(0);
  colour(0);
#ifdef HOST
  fprintf(vdu,"\033[2J");
#else
  putc(12,vdu);
#endif
  for (y = 0; y < ROWS; y++)
    {
      for (x = 0; x < COLS; x++) want[y][x] = shown[y][x] = ' ';
      dirty[y] = 0;
    }
  cury = curx = 0;
  return(0);
}


refresh()
{
  register int x,c,at;
  int y;

  if (batch) return(0);
  for (y = 0; y < ROWS; y++)
    if (dirty[y])
      {
        at = -1;
        for (x = 0; x < COLS; x++)
          if ((c = want[y][x]) != shown[y][x])
            {
              if (x != at) goxy(y,x);
              colour((c & INVERSE) != 0);
              putc(c & 0x7F,vdu);
              shown[y][x] = c; at = x+1;
            }
        dirty[y] = 0;
      }
  colour(0);
  fflush(vdu);
  return(0);
}


initscr()
{
#ifdef HOST
  vdu = stdout;
#else
  if (!batch && (vdu = fopen("rawvdu:","w")) == NULL)
    {
      printf("CHESS cannot open rawvdu:\n"); exit(1);
    }
#endif
  if (batch) return(0);
#ifndef HOST
  putc(22,vdu); putc(3,vdu);      /* MODE 3: 80 columns by 25 lines */
#endif
  return(clear());
}


endwin()
{
  if (batch) return(0);
  colour(0); goxy(ROWS-1,0);
  fflush(vdu);
#ifndef HOST
  fclose(vdu);
#endif
  return(0);
}


/*
    Ask for a line at row y, column x (from 1), and put at most size-1
    characters of it in s. The line is read by the operating system, with
    its own echo and editing. At the end of the input s is "quit".
*/

readline(y,x,prompt,s,size)
int y,x,size;
char *prompt,*s;
{
  register int c,n;

  move(y-1,x-1);
  standout(); printw("%s",(long)prompt); standend();
  clrtoeol(); refresh();
  if (!batch) { goxy(cury,curx); fflush(vdu); }
  n = 0;
  while ((c = getchar()) != EOF && c != '\n' && c != '\r')
    if (n < size-1) s[n++] = c;
  s[n] = '\0';
  if (c == EOF && n == 0) strcpy(s,"quit");
  if (!batch)
    {
      /* what was typed is on the screen, though it was not sent from here */
      for (n = curx; n < COLS; n++) shown[cury][n] = UNKNOWN;
      clrtoeol(); refresh();
    }
  return(0);
}

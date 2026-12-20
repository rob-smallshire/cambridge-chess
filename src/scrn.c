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

#define ROWS 32         /* the most there can be */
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
int graphic;            /* true to draw the board in MODE 0, see squares.c */
int panel = 50, under = 23;     /* where text goes, beside and under it */
FILE *vduout;

static unsigned char want[ROWS][COLS], shown[ROWS][COLS], dirty[ROWS];
static int cury, curx, attr, inverse;
static int rows = 24;

#define vdu vduout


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


#ifndef HOST
static cursor(on)
int on;
{
  register int i;
  putc(23,vdu); putc(1,vdu); putc(on,vdu);
  for (i = 0; i < 7; i++) putc(0,vdu);
}
#endif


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
        if (cury >= 0 && cury < rows && curx >= 0 && curx < COLS)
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
  if (batch || cury < 0 || cury >= rows) return(0);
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
  for (y = 0; y < rows; y++)
    {
      for (x = 0; x < COLS; x++) want[y][x] = shown[y][x] = ' ';
      dirty[y] = 0;
    }
  cury = curx = 0;
  if (graphic) newsquares();
  return(0);
}


refresh()
{
  register int x,c,at;
  int y;

  if (batch) return(0);
  for (y = 0; y < rows; y++)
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
  putc(22,vdu); putc(graphic ? 0 : 3,vdu);  /* 80 columns, 32 or 25 lines */
  if (graphic) { rows = 32; panel = 53; under = 29; }
  cursor(0);
#endif
  return(clear());
}


endwin()
{
  if (batch) return(0);
  colour(0); goxy(rows-1,0);
  fflush(vdu);
#ifndef HOST
  cursor(1);
  fclose(vdu);
#endif
  return(0);
}


/*
    Ask for a line at row y, column x (from 1), and put at most size-1
    characters of it in s. The line is read by the operating system, with
    its own echo and editing. At the end of the input s is "quit".

    A text window two rows high keeps a long line from running on over the
    board. The system scrolls it at the end of a second row, so afterwards
    all of it is drawn again.
*/

readline(y,x,prompt,s,size)
int y,x,size;
char *prompt,*s;
{
  register int c,n;

  move(y-1,x-1);
  standout(); printw("%s",(long)prompt); standend();
  clrtoeol(); refresh();
  if (!batch)
    {
#ifdef HOST
      goxy(cury,curx);
#else
      putc(28,vdu); putc(x-1,vdu); putc(y,vdu); putc(COLS-1,vdu); putc(y-1,vdu);
      goxy(0,curx-x+1); cursor(1);
#endif
      fflush(vdu);
    }
  n = 0;
  while ((c = getchar()) != EOF && c != '\n' && c != '\r')
    if (n < size-1) s[n++] = c;
  s[n] = '\0';
  if (c == EOF && n == 0) strcpy(s,"quit");
  if (!batch)
    {
#ifndef HOST
      putc(26,vdu); cursor(0);
#endif
      /* what was typed is on the screen, though it was not sent from here */
      for (n = x-1; n < COLS; n++)
        {
          shown[y-1][n] = UNKNOWN;
          if (y < rows) shown[y][n] = UNKNOWN;
        }
      clrtoeol();
      if (y < rows) dirty[y] = 1;
      refresh();
    }
  return(0);
}

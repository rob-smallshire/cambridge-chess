/*
    squares.c: the graphical board, for the VDU drivers of a BBC Micro.

    In MODE 0 a square is 6 characters by 3, and the pieces are drawn with
    characters defined as they are needed: defining one again does not alter
    what is on the screen already. With a second processor 128 to 255 can
    all be defined, as the operating system then has memory for a whole
    font. That is too few for every piece on both colours of square, which
    takes 288, so the character used longest ago makes way for a new one.

    What every square shows is remembered, and only changes are drawn.
*/

#include <stdio.h>

#define LEFT 2          /* the text column and row of the board's corner */
#define TOP 1
#define FIRST 128       /* the characters used */
#define NCHARS 128
#define NHASH 64
#define NONE (-1)

extern FILE *vduout;
extern unsigned int cover[],ink[],rim[];        /* pieces.c */

/*
    The characters, by number from 0. Each is on a list of those with the
    same hash, and on one of all in order of use. Entry NCHARS is the head
    of the latter: newer[NCHARS] is the one used longest ago.
*/

static unsigned int defn[NCHARS][2];
static short hashed[NHASH],chain[NCHARS];
static short newer[NCHARS+1],older[NCHARS+1];
static int ready;

static short showing[8][8];             /* 0 if not known */


/* Forget what is on the screen: it has been cleared. */

newsquares()
{
  register int i,x;

  for (i = 0; i < 8; i++)
    for (x = 0; x < 8; x++) showing[i][x] = 0;
  if (ready) return(0);
  ready = 1;
  for (i = 0; i < NHASH; i++) hashed[i] = NONE;
  for (i = 0; i <= NCHARS; i++)
    {
      newer[i] = i == NCHARS ? 0 : i+1;
      older[i] = i == 0 ? NCHARS : i-1;
    }
  for (i = 0; i < NCHARS; i++)
    {
      /* a hash of 0, for a pattern which is never looked for */
      defn[i][0] = defn[i][1] = 0;
      chain[i] = hashed[0]; hashed[0] = i;
    }
  return(0);
}


static hash(a,b)
unsigned int a,b;
{
  a ^= b >> 3;
  a ^= a >> 16;
  return((int)((a ^ (a >> 7)) & (NHASH-1)));
}


/* Print a character whose rows of pixels are the bytes of a, then b. */

static cell(a,b)
unsigned int a,b;
{
  register int i,n;
  int h,g;

  if (a == 0 && b == 0) { putc(' ',vduout); return(0); }
  h = hash(a,b);
  for (i = hashed[h]; i != NONE; i = chain[i])
    if (defn[i][0] == a && defn[i][1] == b) break;
  if (i == NONE)
    {
      i = newer[NCHARS];
      g = hash(defn[i][0],defn[i][1]);
      if (hashed[g] == i) hashed[g] = chain[i];
      else
        {
          for (n = hashed[g]; chain[n] != i; n = chain[n]) ;
          chain[n] = chain[i];
        }
      chain[i] = hashed[h]; hashed[h] = i;
      defn[i][0] = a; defn[i][1] = b;
      putc(23,vduout); putc(FIRST+i,vduout);
      for (n = 24; n >= 0; n -= 8) putc((int)((a >> n) & 255),vduout);
      for (n = 24; n >= 0; n -= 8) putc((int)((b >> n) & 255),vduout);
    }
  putc(FIRST+i,vduout);
  /* it is now the newest */
  n = older[i]; g = newer[i];
  newer[n] = g; older[g] = n;
  n = older[NCHARS];
  newer[n] = i; older[i] = n;
  newer[i] = NCHARS; older[NCHARS] = i;
  return(0);
}


/*
    Draw the square y down and x across. The kind of piece is 0 for none,
    1 to 6 for white's pawn to king and 7 to 12 for black's. A marked square
    has a black line round it.
*/

drawsquare(y,x,kind,marked)
int y,x,kind,marked;
{
  unsigned int back,v[2];
  register int i,n,half;

  n = 1 + 2*kind + (marked != 0);
  if (showing[y][x] == n) return(0);
  showing[y][x] = n;
  back = (x+y) % 2 == 0 ? 0xFFFFFFFF : 0xAA55AA55;
  n = 36*(kind-1);
  for (i = 0; i < 36; i += 2)
    {
      if (i % 12 == 0)
        {
          putc(31,vduout); putc(LEFT+6*x,vduout); putc(TOP+3*y+i/12,vduout);
        }
      for (half = 0; half < 2; half++)
        {
          v[half] = back;
          if (marked) v[half] &= ~rim[i+half];
          if (kind) v[half] = (v[half] & ~cover[n+i+half]) | ink[n+i+half];
        }
      cell(v[0],v[1]);
    }
  return(0);
}


static plot(k,x,y)
int k,x,y;
{
  putc(25,vduout); putc(k,vduout);
  putc(x & 255,vduout); putc((x >> 8) & 255,vduout);
  putc(y & 255,vduout); putc((y >> 8) & 255,vduout);
}


/* Draw two lines round the board, the outer one thick. */

drawframe()
{
  register int i,l,r,b,t;

  for (i = 1; i <= 4; i++)
    if (i != 2)
      {
        /* a pixel is 2 units wide and 4 high */
        l = 16*LEFT - 4*i; r = 16*(LEFT+48) + 4*i - 2;
        t = 1023 - 32*TOP + 4*i; b = 1023 - 32*(TOP+24) - 4*i + 4;
        plot(4,l,b); plot(5,r,b); plot(5,r,t); plot(5,l,t); plot(5,l,b);
        plot(4,l+2,b); plot(5,l+2,t); plot(4,r-2,t); plot(5,r-2,b);
      }
}

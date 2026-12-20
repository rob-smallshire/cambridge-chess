/*
    title.c: the title screen. The picture is in shapes.c, cut into
    characters, and printed as the pieces on the board are: see squares.c.
*/

#include <stdio.h>
#include "version.h"

extern FILE *vduout;
extern unsigned int shapes[];
extern short places[];
extern int nplaces;


/* Show what is drawn in white as another colour: 0 black, 7 white. */

static palette(c)
int c;
{
  putc(19,vduout); putc(1,vduout); putc(c,vduout);
  putc(0,vduout); putc(0,vduout); putc(0,vduout);
}


static centre(y,s)
int y;
char *s;
{
  move(y,40-strlen(s)/2); printw("%s",s);
}


/* The screen must be clear, and the cursor at its top left. */

title()
{
  register int i,n;
  register unsigned int *p;
  char line[40];

  palette(0);                   /* draw it unseen, black on black */
  for (i = 0; i < nplaces; i++)
    {
      n = 1;
      if (places[i] < 0) n = -places[i++];
      p = &shapes[2*places[i]];
      while (n-- > 0) cell(p[0],p[1]);
    }
  centre(4,"F O R   T H E   A C O R N   3 2 0 1 6   A N D   P A N O S");
  strcpy(line,"Version "); strcat(line,VERSION);
  centre(5,line);
  centre(26,"Written by John Stanback, 1987");
  centre(27,"Patches for BSD Unix by Rich Salz, 1987");
  centre(28,"Panos version by Dr Robert Smallshire and Claude Opus, 2026");
  refresh();
  palette(7);
  fflush(vduout);
}

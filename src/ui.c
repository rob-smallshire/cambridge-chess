/*
    ui.c: the commands, the display and the files. See chess.c.
*/

#include "chess.h"

VerifyMove(s,ok)
char s[];
short *ok;

/*
    See if the opponents move is legal, if so, make it.
*/

{
short x,pnt,cnt,tempb,tempc;
unsigned short nxtline[MAXPLY];
struct leaf *node,*xnode;

  *ok = false; cnt = 0;
  MoveList(opponent,2);
  pnt = TrPnt[2];
  while (pnt < TrPnt[3])
    {
      node = &Tree[pnt]; pnt++;
      algbrnot(node->f,node->t);
      if (strcmp(s,mvstr1) == 0 || strcmp(s,mvstr2) == 0)
        {
          xnode = node; cnt++;
        }
    }
  if (cnt == 1)
    {
      MakeMove(opponent,xnode,&tempb,&tempc);
      CaptureSearch(computer,opponent,3,1,-9999,9999,0,&x,nxtline);
      if (x == 10000) UnmakeMove(opponent,xnode,&tempb,&tempc);
      else
        {
          *ok = true; PrintBoard(opponent,xnode->f,xnode->t,0);
          if (xnode->f == 255 || xnode->t == 255) Game50 = GameCnt;
          else if (board[xnode->t] == pawn || (xnode->flags & capture)) 
            Game50 = GameCnt;
        } 
    }
}

 
/* Whether s is written as a move: e2e4, ne4 (a piece and a square), o-o or o-o-o. */

looks_like_move(s)
char s[];
{
  if (s[0] == 'o' && s[1] == '-') return(true);
  if (s[0] >= 'a' && s[0] <= 'h' && s[1] >= '1' && s[1] <= '8') return(true);
  if ((s[0] == 'p' || s[0] == 'n' || s[0] == 'b' || s[0] == 'r' ||
       s[0] == 'q' || s[0] == 'k') &&
      s[1] >= 'a' && s[1] <= 'h' && s[2] >= '1' && s[2] <= '8') return(true);
  return(false);
}


input_command()
{
short ok,i,f,t;
char s[LINELEN],fname[LINELEN];
FILE *fd;

  ok=quit=false;
  while (!(ok || quit))
    {
      readline(21,panel,"Your move is? ",s,LINELEN);
      player = opponent;
      /* After mate the original took moves for the winner, with no reply. */
      if (!mate) VerifyMove(s,&ok);
      else if (looks_like_move(s))
        {
          gotoXY(panel,14); printw("game over: undo, get, quit"); ClrEoln();
        }
      if (strcmp(s,"prt") == 0)
        {
          ClrScreen();  PrintBoard(white,0,0,1);
        }
      if (strcmp(s,"quit") == 0) quit = true;
      if (strcmp(s,"post") == 0) post = !post;
      if (strcmp(s,"set") == 0) SetBoard();
      if (strcmp(s,"go") == 0) ok = true;
      if (strcmp(s,"help") == 0) help();
      if (strcmp(s, "redraw") == 0)
	{
	  ClrScreen();
	  PrintBoard(white,0,0,1);
	}
      if (strcmp(s,"hint") == 0)
        {
          algbrnot(prvar[2]>>8,prvar[2] & 0xFF);
          gotoXY(panel,13); printw("try %5s",mvstr1); ClrEoln();
        }
      if (strcmp(s,"both") == 0)
        {
          bothsides = !bothsides;
          select_move(opponent);
          ok = true;
        }
      if (strcmp(s,"reverse") == 0)
        {
          reverse = !reverse;
          ClrScreen();
          PrintBoard(white,0,0,1);
        }
      if (strcmp(s,"switch") == 0)
        {
          computer = otherside[computer];
          opponent = otherside[opponent];
          ok = true;
        }
      if (strcmp(s,"save") == 0)
        {
	  readline(21,panel,"file name?  ",fname,LINELEN);
          SaveGame(fname);
        }
      if (strcmp(s,"get") == 0)
        {
	  readline(21,panel,"file name?  ",fname,LINELEN);
          if (!GetGame(fname))
            {
              gotoXY(panel,13); printw("cannot open file"); ClrEoln();
            }
          InitializeStats(); mate = false;
          gotoXY(panel,14); ClrEoln();
          PrintBoard(white,0,0,1);
        }
      if (strcmp(s,"time") == 0)
        {
	  readline(21,panel,"enter time:  ",fname,LINELEN);
	  response_time = atoi(fname);
        }
      if (strcmp(s,"undo") == 0 && GameCnt >= 0)
        {
          f = GameList[GameCnt]>>8; t = GameList[GameCnt] & 0xFF;
          if (f == 255 || t == 255) castle(GameClr[GameCnt],f,t,2,&ok);
          else
            {
              if (board[t] == king) --kingmoved[color[t]];
              board[f] = board[t]; color[f] = color[t];
              board[t] = GamePc[GameCnt]; color[t] = GameClr[GameCnt];
            }
          ok = mate = false;
          gotoXY(panel,13); ClrEoln(); gotoXY(panel,14); ClrEoln();
          gotoXY(panel,16); ClrEoln();
          GameCnt--;
          PrintBoard(white,0,0,1);
          InitializeStats();
        }
      if (strcmp(s,"list") == 0)
        {
          fd = fopen(LISTNAME,"w");
          if (fd == NULL) continue;
          for (i = 0; i <= GameCnt; i++)
            {
              f = GameList[i]>>8; t = (GameList[i] & 0xFF);
              algbrnot(f,t);
              if ((i % 2) == 0) fprintf(fd,"\n");
              fprintf(fd," %5s  %6d     ",mvstr1,GameScore[i]);
            }
          fprintf(fd,"\n");
          fclose(fd);
        }
    }
  ElapsedTime(1);
}


gotoXY(x,y)
short x,y;
{
  move(y-1,x-1);
}


ClrScreen()
{
  clear(); refresh();
}


ClrEoln()
{
  clrtoeol(); refresh();
}


algbrnot(f,t)
short f,t;
{
  if (f == 255)
    { strcpy(mvstr1,"o-o"); strcpy(mvstr2,"o-o"); }
  else if (t == 255)
    { strcpy(mvstr1,"o-o-o"); strcpy(mvstr2,"o-o-o"); }
  else
    {
      mvstr1[0] = cx[col[f]]; mvstr1[1] = rx[row[f]];
      mvstr1[2] = cx[col[t]]; mvstr1[3] = rx[row[t]];
      mvstr2[0] = qx[board[f]];
      mvstr2[1] = mvstr1[2]; mvstr2[2] = mvstr1[3];
      mvstr1[4] = '\0'; mvstr2[3] = '\0';
    }
}


parse(s,m)
unsigned short *m; char s[];
{
short r1,r2,c1,c2;
  if (s[3] == '-' && s[4] == 'o') *m = 0x00FF;
  else if (s[0] == 'o') *m = 0xFF00;
  else
    {
      c1 = s[0] - 'a'; r1 = s[1] - '1';
      c2 = s[2] - 'a'; r2 = s[3] - '1';
      *m = (locn[r1][c1]<<8) + locn[r2][c2];
    }
}


GetOpenings()
{
FILE *fd;
int c,j;
char s[80],*p;
  BookSize = 0; BookDepth = 24; j = -1; c = '?';
  fd = NULL;
  if (!batch && (fd = fopen(bookname,"r")) == NULL) fd = fopen(BOOKNAME,"r");
  if (fd == NULL)
    {
      BookDepth = -1; return(0);
    }
  while (c != EOF)
    {
      p = s;
      while ((c=getc(fd)) != EOF)
        if (c == '\n') break; else *(p++) = c;
      *p = '\0';
      if (c != EOF)
        if (s[0] == '!')
          {
            while (j < BookDepth) Book[BookSize][j++] = 0; 
            BookSize++; j = -1;
          }
        else if (j < 0) j++;
        else
          {
            parse(&s[0],&Book[BookSize][j]); j++;
            parse(&s[6],&Book[BookSize][j]); j++;
          } 
    }
  fclose(fd);
  return(0);
}


GetGame(fname)
char fname[];
{
FILE *fd;
int c;
short loc;
unsigned short m;

  if (fname[0] == '\0') strcpy(fname,GAMENAME);
  if ((fd = fopen(fname,"r")) == NULL) return(false);
  else
    {
      fscanf(fd,"%hd%hd",&castld[white],&castld[black]);
      fscanf(fd,"%hd%hd",&kingmoved[white],&kingmoved[black]);
      for (loc = 0; loc < 64; loc++)
        {
          fscanf(fd,"%hd",&m); board[loc] = (m >> 8); color[loc] = (m & 0xFF);
        }
      GameCnt = -1; c = '?';
      while (c != EOF && GameCnt < MAXGAME-1)
        {
          ++GameCnt;
          c = fscanf(fd,"%hd%hd%hd%hd",&GameList[GameCnt],&GameScore[GameCnt],
                     &GamePc[GameCnt],&GameClr[GameCnt]);
          if (c != 4) { --GameCnt; c = EOF; }
        }
      Game50 = -1; BookDepth = -1;
      fclose(fd);
      return(true);
    }
}


SaveGame(fname)
char fname[];
{
FILE *fd;
short loc,i;

  if (fname[0] == '\0') strcpy(fname,GAMENAME);
  if ((fd = fopen(fname,"w")) == NULL)
    {
      gotoXY(panel,13); printw("cannot open file"); ClrEoln();
      return(0);
    }
  fprintf(fd,"%d %d\n",castld[white],castld[black]);
  fprintf(fd,"%d %d\n",kingmoved[white],kingmoved[black]);
  for (loc = 0; loc < 64; loc++)
    fprintf(fd,"%d\n",256*board[loc] + color[loc]);
  for (i = 0; i <= GameCnt; i++)
    fprintf(fd,"%d %d %d %d\n",(int)GameList[i],GameScore[i],GamePc[i],GameClr[i]);
  fclose(fd);
  return(0);
}


ElapsedTime(iop)
short iop;
{
int minute,second;
  if (batch) return(0);
  et = (centisecs() - time0)/100;
  if (et < et0) et0 = 0;
  if (et > et0 || iop == 1)
    {
      if (et > response_time+extra_time) timeout = true;
      et0 = et;
      if (iop == 1)
        {
          et0 = 0; time0 = centisecs();
        }
      minute = et/60; second = (et - 60*minute);
      if (player == computer) gotoXY(panel,18); else gotoXY(panel,23);
      printw("%d:%d",minute,second); ClrEoln();
      if (et > 0) srate = NodeCnt/et; else srate = 0;
      if (post)
        {
          gotoXY(18,under+1); printw("Nodes/Sec= %d",srate); ClrEoln();
        }
    }
  return(0);
}


post_move(node)
struct leaf *node;
{
short d,e,ply;
  d = 4; ply = 1;
  gotoXY(panel+10,d); printw("%6d  ",node->score);
  while ((int)prvar[ply] > 0)
    {
      algbrnot(prvar[ply]>>8,prvar[ply] & 0x00FF);
      gotoXY(panel,d); printw("%5s",mvstr1);
      ply++; d++;
    }
  e = d;
  while (d < lpost)
    {
      gotoXY(panel,d++); ClrEoln();
    }
  lpost = e;
  refresh();
}


static short markf = -1, markt = -1;    /* the squares of the last move */

DrawPiece(loc)
short loc;
{
short r,c; char x;
  if (reverse) r = 7-row[loc]; else r = row[loc];
  if (reverse) c = 7-col[loc]; else c = col[loc];
  if (graphic)
    {
      drawsquare(7-r,c,color[loc] == black ? board[loc]+6 : board[loc],
                 loc == markf || loc == markt);
      return(0);
    }
  if (color[loc] == black) x = '*'; else x = ' ';
  gotoXY(5+5*c,4+2*(7-r)); printw("%c%c",x,px[board[loc]]," ");
  return(0);
}


/* The edge of the board, and the names of the rows and columns. */

DrawEdge()
{
short i,z;

  if (graphic)
    {
      drawframe();
      for (i = 0; i < 8; i++)
        {
          gotoXY(1,3+3*i); printw("%c",rx[reverse ? i : 7-i]);
          gotoXY(6+6*i,27); printw("%c",cx[reverse ? 7-i : i]);
        }
      return(0);
    }
  i = 2;
  gotoXY(3,++i);
  printw("|----|----|----|----|----|----|----|----|");
  while (i<19)
    {
      gotoXY(1,++i);
      if (reverse) z = (i/2)-1; else z = 10-(i/2);
      printw("%d |    |    |    |    |    |    |    |    |",z);
      gotoXY(3,++i);
      printw("|----|----|----|----|----|----|----|----|");
    }
  gotoXY(3,20);
  if (reverse) printw("   h    g    f    e    d    c    b    a");
          else printw("   a    b    c    d    e    f    g    h");
  return(0);
}


/*
    Show the board: all of it if flag is set, or else after side's move from
    f to t. Every square is considered, because a pawn taken en passant is
    on neither, but only those which have changed are sent to the screen.
*/

PrintBoard(side,f,t,flag)
short side,f,t,flag;
{
short l,c;

  if (batch) return(0);
  if (side == white) c = 0; else c = 56;
  if (flag) { DrawEdge(); markf = markt = -1; }
  else if (f == 255) { markf = c+4; markt = c+6; }
  else if (t == 255) { markf = c+4; markt = c+2; }
  else { markf = f; markt = t; }
  for (l = 0; l < 64; l++) DrawPiece(l);
  refresh();
  return(0);
}


SetBoard()
{
short a,r,c,loc;
char s[LINELEN];

  ClrScreen(); PrintBoard(white,0,0,1);
  a = white;
  do
  {
    gotoXY(panel,2); printw(".    Exit to Main");
    gotoXY(panel,3); printw("#    Clear Board");
    readline(5,panel-1,"Piece & location: ",s,LINELEN);
    if (s[0] == '#')
      {
        for (loc = 0; loc < 64; loc++)
          { board[loc] = no_piece; color[loc] = neutral; }
        PrintBoard(white,0,0,1);
      }
    if (s[0] == 'c' || s[0] == 'C') a = otherside[a];
    c = s[1]-'a'; r = s[2]-'1';
    if ((c >= 0) && (c < 8) && (r >= 0) && (r < 8))
      {
        loc = locn[r][c];
        color[loc] = a;
        if (s[0] == 'p') board[loc] = pawn;
        else if (s[0] == 'n') board[loc] = knight;
        else if (s[0] == 'b') board[loc] = bishop;
        else if (s[0] == 'r') board[loc] = rook;
        else if (s[0] == 'q') board[loc] = queen;
        else if (s[0] == 'k') board[loc] = king;
        else { board[loc] = no_piece; color[loc] = neutral; }
        DrawPiece(loc); refresh();
      }
  }
  while (s[0] != '.' && strcmp(s,"quit") != 0);
  if (board[4] != king) kingmoved[white] = 10;
  if (board[60] != king) kingmoved[black] = 10;
  GameCnt = -1; Game50 = -1; BookDepth = 0; mate = false;
  InitializeStats(); ClrScreen(); PrintBoard(white,0,0,1);
}
  

help()
{
char buff[LINELEN];

ClrScreen();
printw("\n");
printw("This program attempts to play CHESS\n\n");
printw("To make a move, enter the column (labelled 'a' - 'h') and\n");
printw("row (labelled '1' - '8') of the 'from' and 'to' squares.\n");
printw("For example, to move the kings pawn forward 2 squares, type e2e4.\n");
printw("Other commands are:\n\n");
printw("o-o           castle king side\n");
printw("o-o-o         castle queen side\n");
printw("set           set up a board position\n");
printw("switch        switch sides with computer\n");
printw("go            skip your move\n");
printw("reverse       reverse board display\n");
printw("redraw        re-paint display\n");
printw("both          computer plays both sides\n");
printw("time          change response time\n");
printw("post          post best line of play\n");
printw("hint          computer suggests your move\n");
printw("list          list moves to file "); printw(LISTNAME); printw("\n");
printw("save          save game to disk\n");
printw("get           get game from disk\n");
printw("quit          exit CHESS\n");
refresh();
readline(24,10,"Type return:",buff,LINELEN);
ClrScreen();
PrintBoard(white,0,0,1);
}

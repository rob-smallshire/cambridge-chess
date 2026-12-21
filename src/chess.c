/*
    C source for CHESS               Rev. 3-10-87

    Written by John Stanback (hplabs!hpfcla!hpisla!hpltca!jhs)

    Patches for BSD Unix by Rich Salz (rs@mirror.TMC.COM) - 5/3/87

    Ported to Panos on the Acorn 32016 Second Processor, December 2026,
    by Dr Robert Smallshire and Claude Opus.
    See PORTING.md for what was changed and why; scrn.c has the screen,
    the keyboard and the clock. Define HOST to compile it for Unix.

*/

#include "chess.h"
#include "version.h"

char mvstr1[6],mvstr2[6];
struct leaf Tree[2000],*root;
short TrPnt[MAXPLY];
short row[64],col[64],locn[8][8],Index[64],svalue[64];
short PieceList[3][16],PieceCnt[3];
short castld[3],kingmoved[3],mtl[3],pmtl[3],emtl[3],hung[3];
short mate,post,xkillr,ykillr,opponent,computer,Sdepth;
unsigned int time0;
int maxdepth;
char bookname[80];
int response_time,extra_time,timeout,et,et0;
short quit,reverse,bothsides,InChk,player;
int NodeCnt,srate;
short atak[3][64],PawnCnt[3][8];
short ChkFlag[MAXPLY],CptrFlag[MAXPLY],PawnThreat[MAXPLY],PPscore[MAXPLY];
short BookSize,BookDepth;
short GameCnt,Game50,epsquare,lpost;
/* The search adds its moves to the game's, so there is room for both */
unsigned short GameList[MAXGAME+MAXPLY],Book[80][24];
short GameScore[MAXGAME+MAXPLY],GamePc[MAXGAME+MAXPLY],GameClr[MAXGAME+MAXPLY];
short value[8]={0,100,330,330,500,950,999};
short otherside[3]={0,2,1};
short passed_pawn1[8]={0,3,4,8,14,24,40,80};
short passed_pawn2[8]={0,2,3,4,6,9,13,80};
short passed_pawn3[8]={0,1,2,3,4,5,6,80};
short map[64]=
   {26,27,28,29,30,31,32,33,38,39,40,41,42,43,44,45,
    50,51,52,53,54,55,56,57,62,63,64,65,66,67,68,69,
    74,75,76,77,78,79,80,81,86,87,88,89,90,91,92,93,
    98,99,100,101,102,103,104,105,110,111,112,113,114,115,116,117};
short unmap[144]=
   {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
    -1,-1,0,1,2,3,4,5,6,7,-1,-1,-1,-1,8,9,10,11,12,13,14,15,-1,-1,
    -1,-1,16,17,18,19,20,21,22,23,-1,-1,-1,-1,24,25,26,27,28,29,30,31,-1,-1,
    -1,-1,32,33,34,35,36,37,38,39,-1,-1,-1,-1,40,41,42,43,44,45,46,47,-1,-1,
    -1,-1,48,49,50,51,52,53,54,55,-1,-1,-1,-1,56,57,58,59,60,61,62,63,-1,-1,
    -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
short edge[64]=
   {0,1,2,3,3,2,1,0,1,2,3,4,4,3,2,1,2,3,4,5,5,4,3,2,3,4,5,6,6,5,4,3,
    3,4,5,6,6,5,4,3,2,3,4,5,5,4,3,2,1,2,3,4,4,3,2,1,0,1,2,3,3,2,1,0};
short pknight[64]=
   {0,6,11,14,14,11,6,0,6,12,22,25,25,22,12,6,
    11,20,30,36,36,30,20,11,14,25,36,44,44,36,25,14,
    14,25,36,44,44,36,25,14,11,20,30,36,36,30,20,11,
    6,12,22,25,25,22,12,6,0,6,11,14,14,11,6,0};
short pbishop[64]=
   {14,14,14,14,14,14,14,14,14,18,18,18,18,18,18,14,
    14,18,22,22,22,22,18,14,14,18,22,22,22,22,18,14,
    14,18,22,22,22,22,18,14,14,18,22,22,22,22,18,14,
    14,18,18,18,18,18,18,14,14,14,14,14,14,14,14,14};
short board[64]=
   {rook,knight,bishop,queen,king,bishop,knight,rook,
    pawn,pawn,pawn,pawn,pawn,pawn,pawn,pawn,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    pawn,pawn,pawn,pawn,pawn,pawn,pawn,pawn,
    rook,knight,bishop,queen,king,bishop,knight,rook};
short color[64]=
   {white,white,white,white,white,white,white,white,
    white,white,white,white,white,white,white,white,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    black,black,black,black,black,black,black,black,
    black,black,black,black,black,black,black,black};
short sweep[7]= {false,false,false,true,true,true,false};
short Dstpwn[3]={0,4,6};
short Dstart[7]={6,4,8,4,0,0,0};
short Dstop[7]={7,5,15,7,3,7,7};
short Dir[16]={1,12,-1,-12,11,13,-11,-13,10,-10,14,-14,23,-23,25,-25};
unsigned short PV,Swag1,Swag2,killr1[MAXPLY],killr2[MAXPLY],killr3[MAXPLY];
unsigned short Qkillr[MAXPLY],Ckillr[3],prvar[MAXPLY];


main(argc,argv)
int argc;
char *argv[];
{
  maxdepth = MAXDEPTH;
  strcpy(bookname,BOOKNAME);
#ifndef HOST
  graphic = true;
  /* the book is beside the program: dfs::0.chess has dfs::0.chess-dat */
  if (argc > 0 && strlen(argv[0]) < 70)
    {
      strcpy(bookname,argv[0]); strcat(bookname,"-dat");
    }
#endif
  if (argc > 1 && strcmp(argv[1],"text") == 0) graphic = false;
  else if (argc > 1)
    {
      batch = true;
      if (argc > 2) maxdepth = atoi(argv[2]);
      if (maxdepth < 1 || maxdepth > MAXDEPTH) maxdepth = 1;
      NewGame();
      if (strcmp(argv[1],"bench") == 0) Bench(argc > 3 ? argv[3] : "");
      else if (strcmp(argv[1],"play") == 0)
        SelfPlay(argc > 3 ? atoi(argv[3]) : 10);
      else printf("Cambridge Chess %s\nusage: chess [text | bench depth [game] | play depth moves]\n",VERSION);
      return(0);
    }
  initscr();
  NewGame();
  while (!(quit))
    {
      if (bothsides && !mate) select_move(opponent); else input_command();
      if (!quit && !mate) select_move(computer);
    }
  endwin();
  return(0);
}


/*
    Two ways to run without a display or a clock, so that what the program
    does depends only on its arguments and can be compared between machines.
    Neither uses the opening book, which is consulted at random.
*/

Bench(fname)
char fname[];
{
unsigned int t;
  if (fname[0] != '\0')
    {
      if (!GetGame(fname)) { printf("cannot open %s\n",fname); return(0); }
      InitializeStats();
    }
  post = true;
  t = centisecs();
  select_move(opponent);
  t = centisecs() - t;
  algbrnot(root->f,root->t);
  printf("move %s  score %d  nodes %d\n",mvstr1,root->score,NodeCnt);
  printf("time %u.%02u s",t/100,t%100);
  if (t > 0) printf("  %u nodes/s",(unsigned)NodeCnt*100/t);
  printf("\n");
  return(0);
}


SelfPlay(moves)
int moves;
{
short side;
  side = white;
  while (moves-- > 0 && !mate && !quit)
    {
      select_move(side);
      printf("%3d %-5s %6d %7d\n",GameCnt+1,mvstr1,root->score,NodeCnt);
      if (root->flags & draw) { printf("draw\n"); return(0); }
      side = otherside[side];
    }
  if (mate) printf("mate\n");
  return(0);
}


OpeningBook(side)
short side;
{
short i,j,pnt;
unsigned m,r,r0;
  srand(centisecs() & 0x7FFF);
  r0 = m = 0;
  for (i = 0; i < BookSize; i++)
    {
      for (j = 0; j <= GameCnt; j++)
        if (GameList[j] != Book[i][j]) break;
      if (j > GameCnt)
        if ((r=rand()) > r0)
          {
            r0 = r; m = Book[i][GameCnt+1];
          }
    }
  for (pnt = TrPnt[1]; pnt < TrPnt[2]; pnt++)
    if ((Tree[pnt].f<<8) + Tree[pnt].t == m) Tree[pnt].score = 0;
  sort(TrPnt[1],TrPnt[2]-1);
  if (Tree[TrPnt[1]].score < 0) BookDepth = -1;
}


select_move(side)
short side;

/*
     Select a move by calling function search() at progressively deeper
     ply until time is up or a mate or draw is reached. An alpha-beta 
     window of -0, +75 points is set around the score returned from the
     previous iteration. 
*/

{
short i,alpha,beta,tempb,tempc;

  timeout = false; player = side;
  for (i = 0; i < MAXPLY; i++)
    prvar[i] = killr1[i] = killr2[i] = killr3[i] = 0;
  PPscore[0] = -5000;
  alpha = -9999; beta = 9999;
  NodeCnt = Sdepth = extra_time = 0;
  ataks(white,atak[white]); ataks(black,atak[black]);
  TrPnt[1] = 0; root = &Tree[0];
  MoveList(side,1);
  if (GameCnt < BookDepth) OpeningBook(side); else BookDepth = -1;
  if (BookDepth > 0) timeout = true;
  while (!timeout && Sdepth<maxdepth)
    {
      Sdepth++;
      gotoXY(panel+20,1); printw("%d ",Sdepth); ClrEoln();
      search(side,1,Sdepth,alpha,beta,prvar);
      if (root->score < alpha)
        search(side,1,Sdepth,-12000,alpha,prvar);
      if (root->score > beta && !(root->flags & exact))
        {
          gotoXY(panel+20,1); printw("%d+",Sdepth); ClrEoln();
          search(side,1,Sdepth,beta,12000,prvar);
        }
      beta = root->score+75;
      if (root->flags & exact) timeout = true;
      if (batch) ShowDepth();
    }
  if (root->score > -9999)
    {
      MakeMove(side,root,&tempb,&tempc);
      algbrnot(root->f,root->t);
      PrintBoard(side,root->f,root->t,0);
      gotoXY(panel,16); printw("My move is: %s",mvstr1); ClrEoln();
    }
  ElapsedTime(1);
  gotoXY(18,under); printw("Nodes= %d",NodeCnt); ClrEoln();
  gotoXY(18,under+1); printw("Nodes/Sec= %d",srate); ClrEoln();
  gotoXY(panel,13);
  if (root->flags & draw) printw("draw game!");
  if (root->score < -9000) printw("opponent will soon mate!");
  if (root->score > 9000)  printw("computer will soon mate!");
  if (root->score == -9999)
    {
      gotoXY(panel,13);
      printw("opponent mates!!"); mate = true;
    }
  if (root->score == 9998)
    {
      gotoXY(panel,13);
      printw("computer mates!!"); mate = true;
    }
  ClrEoln();
  if (post) post_move(root);
  if (root->f == 255 || root->t == 255) Game50 = GameCnt;
  else if (board[root->t] == pawn || (root->flags & capture)) 
    Game50 = GameCnt;
  GameScore[GameCnt] = root->score;
  if (GameCnt > MAXGAME-2) quit = true;
  player = otherside[side];
}


ShowDepth()
{
short ply;
  if (!post) return(0);
  printf("depth %d  score %d  nodes %d ",Sdepth,root->score,NodeCnt);
  for (ply = 1; ply < MAXPLY && (int)prvar[ply] > 0; ply++)
    {
      algbrnot(prvar[ply]>>8,prvar[ply] & 0x00FF);
      printf(" %s",mvstr1);
    }
  printf("\n");
  return(0);
}


NewGame()
{
short l,r,c;
char buff[LINELEN];

  mate = quit = reverse = bothsides = post = false;
  lpost =  NodeCnt = epsquare = xkillr = 0;
  GameCnt = Game50 = -1;
  castld[white] = castld[black] = false;
  kingmoved[white] = kingmoved[black] = 0;
  opponent = white; computer = black;
  for (r = 0; r < 8; r++)
    for (c = 0; c < 8; c++)
      {
        l = 8*r+c; locn[r][c] = l;
        row[l] = r; col[l] = c;
      }
  ClrScreen();
  buff[0] = '\0';
  if (!batch)
    {
      if (graphic) title();
      readline(graphic ? 31 : 20,graphic ? 12 : 1,
               "Seconds to think about a move (30 is good, RETURN for 400): ",
               buff,LINELEN);
    }
  response_time = buff[0] ? atoi(buff) : DEF_TIME;
  ClrScreen(); PrintBoard(white,0,0,1);
  InitializeStats();
  time0 = centisecs(); et0 = 0;
  ElapsedTime(1);
  GetOpenings();
}

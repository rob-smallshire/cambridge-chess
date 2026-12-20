/*
    chess.h: what the modules of CHESS share. The program was one file, but
    Acorn's C compiler fails on a file of that size; see PORTING.md.
    The variables are defined in chess.c.
*/

#include <stdio.h>

#ifdef HOST
#include <stdlib.h>
#include <string.h>
#define BOOKNAME "chess.opn"
#define GAMENAME "chess.000"
#define LISTNAME "chess.lst"
#else
#define BOOKNAME "chess-dat"
#define GAMENAME "game-dat"
#define LISTNAME "chess-lis"
#endif

/* scrn.c */
extern int batch,graphic;
extern int panel;       /* the column for text beside the board */
extern int under;       /* the row for text under it */
extern unsigned int centisecs();

#define MAXPLY 40
#define MAXDEPTH 20     /* leaves MAXPLY room for extensions and captures */
#define MAXGAME 240
#define LINELEN 40

#define DEF_TIME 400
#define neutral 0
#define white 1
#define black 2 
#define no_piece 0
#define pawn 1
#define knight 2
#define bishop 3
#define rook 4
#define queen 5
#define king 6
#define px " PNBRQK"
#define qx " pnbrqk"
#define rx "12345678"
#define cx "abcdefgh"
#define check 0x0001
#define capture 0x0002
#define draw 0x0004
#define promote 0x0010
#define incheck 0x0020
#define epmask 0x0040
#define exact 0x0100
#define pwnthrt 0x0200
#define true 1
#define false 0

struct leaf
  {
    short f,t,score,reply;
    unsigned short flags;
  };

extern char mvstr1[6],mvstr2[6];
extern struct leaf Tree[2000],*root;
extern short TrPnt[MAXPLY];
extern short row[64],col[64],locn[8][8],Index[64],svalue[64];
extern short PieceList[3][16],PieceCnt[3];
extern short castld[3],kingmoved[3],mtl[3],pmtl[3],emtl[3],hung[3];
extern short mate,post,xkillr,ykillr,opponent,computer,Sdepth;
extern unsigned int time0;
extern int maxdepth;
extern char bookname[80];
extern int response_time,extra_time,timeout,et,et0;
extern short quit,reverse,bothsides,InChk,player;
extern int NodeCnt,srate;
extern short atak[3][64],PawnCnt[3][8];
extern short ChkFlag[MAXPLY],CptrFlag[MAXPLY],PawnThreat[MAXPLY],PPscore[MAXPLY];
extern short BookSize,BookDepth;
extern short GameCnt,Game50,epsquare,lpost;
extern unsigned short GameList[MAXGAME+MAXPLY],Book[80][24];
extern short GameScore[MAXGAME+MAXPLY],GamePc[MAXGAME+MAXPLY],GameClr[MAXGAME+MAXPLY];
extern short value[8];
extern short otherside[3];
extern short passed_pawn1[8];
extern short passed_pawn2[8];
extern short passed_pawn3[8];
extern short map[64];
extern short unmap[144];
extern short edge[64];
extern short pknight[64];
extern short pbishop[64];
extern short board[64];
extern short color[64];
extern short sweep[7];
extern short Dstpwn[3];
extern short Dstart[7];
extern short Dstop[7];
extern short Dir[16];
extern unsigned short PV,Swag1,Swag2,killr1[MAXPLY],killr2[MAXPLY],killr3[MAXPLY];
extern unsigned short Qkillr[MAXPLY],Ckillr[3],prvar[MAXPLY];

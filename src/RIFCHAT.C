#ifdef GCWINNT
/*
 * RIFCHAT.C - Rifster's Global Teleconference (Global Chatter) V2.90 for Worldgroup NT.
 *
 * Gives every user 36 chat channels, each tuned to one of two billion
 * frequencies, that work from anywhere on the system.
 * HANDOFF.md records the toolchain and the byte-identical rebuild contract.
 */
#else
/*
 * RIFCHAT.C - Rifster's Global Teleconference (Global Chatter) V2.90 for DOS.
 *
 * Gives every user 36 chat channels, each tuned to one of two billion
 * frequencies, that work from anywhere on the system.
 * HANDOFF.md records the toolchain and the byte-identical rebuild contract.
 */
#endif

#ifndef GCWINNT
/* The module passes opnbtv() a third argument, which the function ignores.
   The SDK's two-parameter prototype would reject it. */
#define opnbtv opnbtv_prototype
#endif
#include "gcomm.h"
#include "majorbbs.h"
#ifndef GCWINNT
#undef opnbtv
BTVFILE *opnbtv();
#endif

#ifdef GCWINNT
#include "RIFCHATM.H"              /* message numbers, from RIFCHAT.MSG    */
#include "LICENSE.H"               /* constants of the activation check    */
#else
#include "rifchatm.h"              /* message numbers, from RIFCHAT.MSG    */
#include "license.h"               /* constants of the activation check    */
#endif

#define VERSION  "v2.90"
#define VENDOR   "Rifster Enterprises (C)1997"
#define EMPTY    "\0"

#define NCHANS   36                /* channels of a user: 0-9 and A-Z      */
#define NDIGIT   10                /*   of which with a digit as the name  */
#define NLISTR   18                /* rows of the channel list             */
#define NOFREQ   -1L               /* frequency of a channel not in use    */
#define MAXFRQ   2000000000L       /* highest frequency                    */
#define WORDSZ   12                /* size of an action word               */
#define TXTSIZ   500               /* size of a composed text              */
#define NAMSIZ   256               /* size of the start of a user-id       */
#define DEMODAYS 30                /* length of the demo                   */
#define SHORTDEM 5                 /*   and if its record was deleted      */
#define NMSGACT  6                 /* messages of an action word           */

                                   /* user-id of the demo countdown record */
#define DEMOUID  "\1\1\1\1\1\1\1\1\1\1"

                                   /* chanusr.flags, gcrec.flags           */
#define GCECHO   0x0001            /*   echo the user's own messages       */
#define GCSENT   0x0002            /*   echo is only "message sent"        */
#define GCNOAN   0x0004            /*   no announcements                   */
#define GCAUTO   0x0008            /*   current channel is the last used   */
#define GCINCH   0x0010            /*   in "inchat" mode                   */
#define GCOFF    0x0020            /*   chatter channels are off           */
#define GCSEEI   0x0040            /*   sees invisible users               */

                                   /* what announce() announces            */
#define ANCEXIT  0                 /*   user leaves the system             */
#define ANCENTR  1                 /*   user enters the system             */
#define ANCLEAV  2                 /*   user leaves a channel              */
#define ANCJOIN  3                 /*   user enters a channel              */

#define chnchr(chn) ((chn) < NDIGIT ? (chn)+'0' : (chn)+'A'-NDIGIT)
#define isname(chr) (((chr) > '/' && (chr) < ':') || ((chr) >= 'A' && (chr) <= 'Z') \
                     || ((chr) >= 'a' && (chr) <= 'z'))

struct gcrec {                     /* RIFCHAT.DAT record                   */
#ifdef GCWINNT
     CHAR userid[UIDSIZ];          /* +0x00 user-id, or DEMOUID            */
     LONG freqs[NDIGIT];           /* +0x20 frequencies of channels 0-9    */
     SHORT flags;                  /* +0x48 GCxxxx, or demo days left      */
     CHAR unused[4];               /* +0x4A                                */
     CHAR curchn;                  /* +0x4E current channel                */
     LONG lfreqs[NCHANS-NDIGIT];   /* +0x50 frequencies of channels A-Z    */
     CHAR nick[UIDSIZ];            /* +0xB8 nickname                       */
     CHAR spare[101];              /* +0xD6                                */
#else
     char userid[UIDSIZ];          /* +0x00 user-id, or DEMOUID            */
     long freqs[NDIGIT];           /* +0x1E frequencies of channels 0-9    */
     int flags;                    /* +0x46 GCxxxx, or demo days left      */
     char unused[4];               /* +0x48                                */
     char curchn;                  /* +0x4C current channel                */
     long lfreqs[NCHANS-NDIGIT];   /* +0x4D frequencies of channels A-Z    */
     char nick[UIDSIZ];            /* +0xB5 nickname                       */
     char spare[101];              /* +0xD3                                */
#endif
};

struct chanusr {                   /* per-user data                        */
#ifdef GCWINNT
     LONG freq[NCHANS];            /* +0x00 frequency of each channel      */
     INT flags;                    /* +0x90 GCxxxx                         */
     CHAR unused[4];               /* +0x94                                */
     CHAR curchn;                  /* +0x98 current channel                */
     CHAR busy;                    /* +0x99 announced as busy              */
     CHAR nick[UIDSIZ];            /* +0x9A nickname                       */
#else
     long freq[NCHANS];            /* +0x00 frequency of each channel      */
     int flags;                    /* +0x90 GCxxxx                         */
     char unused[4];               /* +0x92                                */
     char curchn;                  /* +0x96 current channel                */
     char busy;                    /* +0x97 announced as busy              */
     char nick[UIDSIZ];            /* +0x98 nickname                       */
#endif
};

struct action {                    /* action word                          */
#ifdef GCWINNT
     CHAR word[WORDSZ];            /* +0x00 the word                       */
     CHAR type;                    /* +0x0C S)imple D)irected B)oth Y)typed*/
     INT msgno;                    /* +0x10 its first message              */
#else
     char word[WORDSZ];            /* +0x00 the word                       */
     char type;                    /* +0x0C S)imple D)irected B)oth Y)typed*/
     int msgno;                    /* +0x0D its first message              */
#endif
};

#ifdef GCWINNT
INT gclogon(VOID);
VOID gchangup(VOID);
VOID gcmidnt(VOID);
VOID gcdelact(CHAR *userid);
VOID gcfinish(VOID);
VOID EXPORT init__rifchat(VOID);
VOID EXPORT reload__rifchat(VOID);
VOID chkreg(VOID);
VOID loadacts(VOID);
VOID swapchn(INT chn1,INT chn2);
VOID toone(INT unum,INT msgnum,CHAR *insert1,CHAR *insert2,CHAR *insert3);
INT doaction(VOID);
INT simple(VOID);
INT directed(VOID);
INT either(VOID);
VOID typed(VOID);
CHAR *hisher(INT unum);
VOID goahead(VOID);
INT mayuse(VOID);
struct action *findact(CHAR *word);
INT findusr(CHAR *name,INT exact);
CHAR *tvcmd(VOID);
CHAR *tvinch(VOID);
CHAR *tvsuper(VOID);
CHAR *tvpow0(VOID);
CHAR *tvpow1(VOID);
CHAR *tvpow2(VOID);
CHAR *tvmaxpub(VOID);
CHAR *tvdirect(VOID);
VOID dirmsg(VOID);
#else
int gclogon(void);
void gchangup(void);
void gcmidnt(void);
void gcdelact(char *userid);
void gcfinish(void);
void EXPORT init__rifchat(void);
void EXPORT reload__rifchat(void);
void chkreg(void);
void loadacts(void);
void swapchn(int chn1,int chn2);
void toone(int unum,int msgnum,char *insert1,char *insert2,char *insert3);
int doaction(void);
int simple(void);
int directed(void);
int either(void);
void typed(void);
char *hisher(int unum);
void goahead(void);
int mayuse(void);
struct action *findact(char *word);
int findusr(char *name,int exact);
char *tvcmd(void);
char *tvinch(void);
char *tvsuper(void);
char *tvpow0(void);
char *tvpow1(void);
char *tvpow2(void);
char *tvmaxpub(void);
char *tvdirect(void);
void dirmsg(void);
#endif

#ifdef GCWINNT
SHORT codacc=CODSEED;              /* accumulator of codidx()              */
#else
int codacc=CODSEED;                /* accumulator of codidx()              */
#endif

struct module rifchat={            /* module interface block               */
     "",                           /*    description for main menu         */
     gclogon,                      /*    user logon supplemental routine   */
     NULL,                         /*    input routine if selected         */
     dfsthn,                       /*    status-input routine if selected  */
     NULL,                         /*    "injoth" routine for this module  */
     NULL,                         /*    user logoff supplemental routine  */
     gchangup,                     /*    hangup (lost carrier) routine     */
     gcmidnt,                      /*    midnight cleanup routine          */
     gcdelact,                     /*    delete-account routine            */
     gcfinish                      /*    finish-up (sys shutdown) routine  */
};

#ifdef GCWINNT
struct uidxrf uidxrf;              /* WGSXRF2.DAT record buffer             */
CHAR codchr[NCODCH];               /* characters of an activation code     */
SHORT actok;                       /* the activation code is right         */
SHORT actreq;                      /* what actok is when registered        */
CHAR *actcode;                     /* ACTCOD: activation code              */
HMCVFILE gcmb;                     /* RIFCHAT.MCV                          */
DFAFILE *gcbb;                     /* RIFCHAT.DAT                          */
DFAFILE *xrfbb;                    /* WGSXRF2.DAT                           */
#else
struct uidxrf uidxrf;              /* BBSXRF.DAT record buffer             */
char codchr[NCODCH];               /* characters of an activation code     */
int actok;                         /* the activation code is right         */
int actreq;                        /* what actok is when registered        */
char *actcode;                     /* ACTCOD: activation code              */
FILE *gcmb;                        /* RIFCHAT.MCV                          */
BTVFILE *gcbb;                     /* RIFCHAT.DAT                          */
BTVFILE *xrfbb;                    /* BBSXRF.DAT                           */
#endif
struct chanusr *chnusr;            /* one per user number                  */
struct chanusr *cuptr;             /*   and that of the current user       */
struct gcrec nickrec;              /* record of a user who is not online   */
#ifdef GCWINNT
CHAR inccmd[11];                   /* INCCMD: BBS command in inchat mode   */
CHAR chatky[KEYSIZ];               /* CHATKY: key to use the module        */
CHAR invstr[25];                   /* INVSTR: the module's command         */
CHAR sprcmd[3];                    /* SPRCMD: speaks on current channel    */
CHAR pwcmd0[3];                    /* PWCMDn: speaks on channel n          */
CHAR pwcmd1[3];
CHAR pwcmd2[3];
CHAR annent;                       /* announce users who enter             */
CHAR annext;                       /*   who leave                          */
CHAR annbsy;                       /*   who go busy                        */
CHAR wordno;                       /* margv[] index of the first word      */
CHAR dircmd[3];                    /* DIRECM: starts a directed message    */
INT chan;                          /* channel in use                       */
INT newoff;                        /* NUMODE: channels off for new users   */
INT newnoan;                       /* NUANNC: no announcements for them    */
INT invlen;                        /* length of invstr                     */
INT sprlen;                        /*   of sprcmd                          */
INT pwlen0;                        /*   of pwcmd0 to pwcmd2                */
INT pwlen1;
INT pwlen2;
LONG deffrq0;                      /* DEFAULTn: frequency for new users    */
LONG deffrq1;
LONG deffrq2;
LONG maxpub;                       /* MAXPUBF: highest public frequency    */
INT savothusn;                     /* othusn while a message is injected   */
#else
char inccmd[11];                   /* INCCMD: BBS command in inchat mode   */
char chatky[KEYSIZ];               /* CHATKY: key to use the module        */
char invstr[25];                   /* INVSTR: the module's command         */
char sprcmd[3];                    /* SPRCMD: speaks on current channel    */
char pwcmd0[3];                    /* PWCMDn: speaks on channel n          */
char pwcmd1[3];
char pwcmd2[3];
char annent;                       /* announce users who enter             */
char annext;                       /*   who leave                          */
char annbsy;                       /*   who go busy                        */
char wordno;                       /* margv[] index of the first word      */
char dircmd[3];                    /* DIRECM: starts a directed message    */
int chan;                          /* channel in use                       */
int newoff;                        /* NUMODE: channels off for new users   */
int newnoan;                       /* NUANNC: no announcements for them    */
int invlen;                        /* length of invstr                     */
int sprlen;                        /*   of sprcmd                          */
int pwlen0;                        /*   of pwcmd0 to pwcmd2                */
int pwlen1;
int pwlen2;
long deffrq0;                      /* DEFAULTn: frequency for new users    */
long deffrq1;
long deffrq2;
long maxpub;                       /* MAXPUBF: highest public frequency    */
int savothusn;                     /* othusn while a message is injected   */
#endif
struct gcrec gcrec;                /* RIFCHAT.DAT record buffer            */
struct action *actions;            /* action words, in order               */
#ifdef GCWINNT
INT nactions;                      /* NACTNS: how many                     */
INT actmsg;                        /* first message of the action word     */
CHAR actword[WORDSZ];              /* action word typed, in lower case     */
#else
int nactions;                      /* NACTNS: how many                     */
int actmsg;                        /* first message of the action word     */
char actword[WORDSZ];              /* action word typed, in lower case     */
#endif
struct action *actptr;             /* action word found                    */

#ifdef GCWINNT
/*
 * Get the next character of the activation code.
 * Returns the index in codchr[].
 * Original address: 0x0040115C.
 */
SHORT
codidx(
CHAR digit,                        /* digit of the registration number     */
SHORT acc)                         /* accumulator so far                   */
#else
/*
 * Get the next character of the activation code.
 * Returns the index in codchr[].
 * Original address: 0002:0000.
 */
int
codidx(
char digit,                        /* digit of the registration number     */
int acc)                           /* accumulator so far                   */
#endif
{
#ifdef GCWINNT
     UINT code,idx;
     INT i,parts=0,sum=0,rem;
#else
     long parts;
     unsigned long idx;
     int sum;
     int rem;
     int i;
#endif

#ifndef GCWINNT
     parts=0L;
     sum=0;
#endif
     rem=codacc%CODMOD;
     for (i=0 ; i < ALPHSZ-1 ; i++) {
          if (codchr[i+1]-codchr[i] != 1) {
               catastro(EMPTY);
          }
     }
     for (i=0 ; i < NCODCH ; i++) {
#ifdef GCWINNT
          sum+=codchr[i];
#else
          sum=sum+codchr[i];
#endif
     }
     if (sum != CODSUM) {
          catastro(EMPTY);
     }
     for (i=1 ; i < 5 ; i++) {
#ifdef GCWINNT
          parts+=acc/i;
#else
          parts=parts+acc/i;
#endif
     }
#ifdef GCWINNT
     code=digit*parts+rem;
     while (code > CODMOD) {
          code=code%CODMOD;
#else
     idx=parts*digit+rem;
     while (idx > CODMOD) {
          idx%=CODMOD;
#endif
     }
#ifdef GCWINNT
     idx=code;
     codacc+=code;
     return(idx);
#else
     codacc=codacc+(int)idx;
     return((int)idx);
#endif
}

#ifdef GCWINNT
VOID busychk(VOID);
INT command(VOID);
#else
/* Redeclared: the functions from here on address codchr[] as external data */
extern char codchr[];
#endif

#ifdef GCWINNT
/*
 * Initialize the module.
 * Open the message and data files, count the demo days, check the activation
 * code and register the global command, text variables and busy check.
 * Original address: 0x0040120B.
 */
VOID EXPORT
init__rifchat(VOID)
#else
void busychk(void);
int command(void);

/*
 * Initialize the module.
 * Open the message and data files, count the demo days, check the activation
 * code and register the global command, text variables and busy check.
 * Original address: 0002:010A.
 */
void EXPORT
init__rifchat(void)
#endif
{
#ifdef GCWINNT
     INT i;
     INT letter;
#else
     int i;
     int letter;
#endif

     for (i=0 ; i < ALPHSZ ; i++) {
          letter=i;
          codchr[letter]=letter+'A';
     }
     codchr[26]='$';
     codchr[27]='^';
     codchr[28]='&';
     codchr[29]='?';
     codchr[30]='*';
     codchr[31]='!';
     codchr[32]='#';
     codchr[33]='.';
     codchr[34]='\\';
     codchr[35]='+';
     codchr[36]='=';
     codchr[37]='1';
     codchr[38]='2';
     codchr[39]='3';
     codchr[40]='4';
     codchr[41]='5';
     codchr[42]='6';
     codchr[43]='7';
     codchr[44]='8';
     codchr[45]='9';
     codchr[46]='\0';
     stzcpy(rifchat.descrp,gmdnam("RIFCHAT.MDF"),MNMSIZ);
     register_module(&rifchat);
     gcmb=opnmsg("rifchat.mcv");
#ifdef GCWINNT
     gcbb=dfaOpen("rifchat.dat",sizeof(struct gcrec),NULL);
     xrfbb=dfaOpen("wgsxrf2.dat",sizeof(struct uidxrf),NULL);
#else
     gcbb=opnbtv("rifchat.dat",sizeof(struct gcrec),NULL);
     xrfbb=opnbtv("bbsxrf.dat",sizeof(struct uidxrf),NULL);
#endif
     chnusr=(struct chanusr *)alczer(nterms*sizeof(struct chanusr));
#ifdef GCWINNT
     dfaSetBlk(gcbb);
     if (!dfaAcqEQ(&gcrec,DEMOUID,0)) {
#else
     setbtv(gcbb);
     if (!acqbtv(&gcrec,DEMOUID,0)) {
#endif
          memset(&gcrec,0,sizeof(struct gcrec));
          strcpy(gcrec.userid,DEMOUID);
          gcrec.flags=DEMODAYS;
#ifdef GCWINNT
          dfaInsert(&gcrec);
#else
          insbtv(&gcrec);
#endif
     }
     chkreg();
     if (gcrec.flags > DEMODAYS) {
          catastro("Rifsters GloTelConf Hack Attempt Detected!");
     }
     if (actok != actreq) {
          if (gcrec.flags > 0) {
               shocst(spr("Rifsters Glo-Telecon %s Demo",VERSION),VENDOR);
               shocst(spr("Day %d of 30",DEMODAYS+1-gcrec.flags),
                      "%d days left in demo",gcrec.flags);
               globalcmd(command);
          }
          else {
               shocst(spr("Rifsters Glo-Telecon %s Expired",VERSION),VENDOR);
          }
     }
     else {
          shocst(spr("Rifsters Glo-Telecon %s Reg.",VERSION),VENDOR);
          globalcmd(command);
     }
#ifdef GCWINNT
     dfaRstBlk();
#else
     rstbtv();
#endif
     reload__rifchat();
     register_textvar("GCHAT_COMMAND",tvcmd);
     register_textvar("GCHAT_INCHAT",tvinch);
     register_textvar("GCHAT_SUPERCMD",tvsuper);
     register_textvar("GCHAT_POWCMD0",tvpow0);
     register_textvar("GCHAT_POWCMD1",tvpow1);
     register_textvar("GCHAT_POWCMD2",tvpow2);
     register_textvar("GCHAT_MAXPUBF",tvmaxpub);
     register_textvar("GCHAT_DIRECT",tvdirect);
     loadacts();
     if (!ynopt(ANBUSY)) {
          rtkick(10,busychk);
     }
}

#ifdef GCWINNT
/*
 * Make a user the "other" user.
 * Original address: 0x0040151A.
 */
VOID
setother(
INT unum)
#else
/*
 * Make a user the "other" user.
 * Original address: 0002:047A.
 */
void
setother(
int unum)
#endif
{
     othusn=unum;
     othuap=uacoff(unum);
#ifdef GCWINNT
     othusp=usroff(unum);
#else
     othusp=&user[unum];
#endif
}

#ifdef GCWINNT
/*
 * Send what is in the output buffer to a user who may chat, and clear it.
 * Original address: 0x00401549.
 */
VOID
sendusr(
INT unum)
#else
/*
 * Send what is in the output buffer to a user who may chat, and clear it.
 * Original address: 0002:04D4.
 */
void
sendusr(
int unum)
#endif
{
#ifdef GCWINNT
     if (usroff(unum)->usrcls < SUPLON) {
#else
     if (user[unum].class < SUPLON) {
#endif
          clrprf();
          return;
     }
#ifdef GCWINNT
     if (gen_haskey(chatky,unum,usroff(unum))) {
#else
     if (gen_haskey(chatky,unum,&user[unum])) {
#endif
          savothusn=othusn;
          setother(unum);
          injoth();
          clrmlt();
          setother(savothusn);
     }
     clrprf();
}

#ifdef GCWINNT
/*
 * Send what is in the output buffer to a user who may chat, and keep it.
 * Original address: 0x004015B1.
 */
VOID
sendkeep(
INT unum)
#else
/*
 * Send what is in the output buffer to a user who may chat, and keep it.
 * Original address: 0002:0551.
 */
void
sendkeep(
int unum)
#endif
{
#ifdef GCWINNT
     if (usroff(unum)->usrcls >= SUPLON && gen_haskey(chatky,unum,usroff(unum))) {
#else
     if (user[unum].class >= SUPLON && gen_haskey(chatky,unum,&user[unum])) {
#endif
          savothusn=othusn;
          setother(unum);
          injoth();
          clrmlt();
          setother(savothusn);
     }
}

#ifdef GCWINNT
/*
 * Tell the users on a frequency that the current user enters or leaves.
 * Returns 1 if anybody was told.
 * Original address: 0x0040160C.
 */
INT
announce(
INT chn,                           /* channel of the current user          */
INT what)                          /* ANCxxxx                              */
#else
/*
 * Tell the users on a frequency that the current user enters or leaves.
 * Returns 1 if anybody was told.
 * Original address: 0002:05C9.
 */
int
announce(
int chn,                           /* channel of the current user          */
int what)                          /* ANCxxxx                              */
#endif
{
#ifdef GCWINNT
     INT unum;
     INT told;
     INT i;
#else
     int unum;
     int told;
     int i;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     told=0;
     for (unum=0 ; unum < nterms ; unum++) {
#ifdef GCWINNT
          if (usroff(unum)->usrcls > SUPIPG) {
#else
          if (user[unum].class > SUPIPG) {
#endif
               for (i=0 ; i < NCHANS ; i++) {
#ifdef GCWINNT
                    if (chnusr[unum].freq[i] == cuptr->freq[chn] && cuptr->freq[chn] > 0L
                     && usrnum != unum
                     && (!(usroff(usrnum)->flags&INVISB) || chnusr[unum].flags&GCSEEI)
                     && !(chnusr[unum].flags&GCNOAN) && !(chnusr[unum].flags&GCOFF)) {
#else
                    if (chnusr[unum].freq[i] == cuptr->freq[chn] && cuptr->freq[chn] > 0L
                     && usrnum != unum
                     && (!(user[usrnum].flags&INVISB) || chnusr[unum].flags&GCSEEI)
                     && !(chnusr[unum].flags&GCNOAN) && !(chnusr[unum].flags&GCOFF)) {
#endif
                         switch (what) {
                         case ANCEXIT:
                              prfmsg(CHTEXT,usaptr->userid);
                              break;
                         case ANCENTR:
                              prfmsg(CHTENT,usaptr->userid);
                              break;
                         case ANCLEAV:
                              prfmsg(CHNEXT,usaptr->userid,chnchr(i));
                              break;
                         case ANCJOIN:
                              prfmsg(CHNENT,usaptr->userid,chnchr(i));
                              break;
                         }
                         sendusr(unum);
                         i=NCHANS;
                         told=1;
                    }
               }
          }
     }
     clrprf();
     rstmbk();
     return(told);
}

#ifdef GCWINNT
/*
 * Tell the users on a frequency that the "other" user goes busy or is back.
 * Returns 1 if anybody was told.
 * Original address: 0x004017A2.
 */
INT
annbusy(
INT chn,                           /* channel of the "other" user          */
INT busy)                          /* 1=goes busy, 0=is back               */
#else
/*
 * Tell the users on a frequency that the "other" user goes busy or is back.
 * Returns 1 if anybody was told.
 * Original address: 0002:07CF.
 */
int
annbusy(
int chn,                           /* channel of the "other" user          */
int busy)                          /* 1=goes busy, 0=is back               */
#endif
{
#ifdef GCWINNT
     INT unum;
     INT told=0;
     INT i;
#else
     int unum;
     int told=0;
     int i;
#endif

     setmbk(gcmb);
     for (unum=0 ; unum < nterms ; unum++) {
#ifdef GCWINNT
          if (usroff(unum)->usrcls > SUPIPG) {
#else
          if (user[unum].class > SUPIPG) {
#endif
               for (i=0 ; i < NCHANS ; i++) {
#ifdef GCWINNT
                    if (chnusr[unum].freq[i] == cuptr->freq[chn] && cuptr->freq[chn] > 0L
                     && othusn != unum
                     && (!(usroff(othusn)->flags&INVISB) || chnusr[unum].flags&GCSEEI)
                     && !(chnusr[unum].flags&GCNOAN) && !(chnusr[unum].flags&GCOFF)) {
#else
                    if (chnusr[unum].freq[i] == cuptr->freq[chn] && cuptr->freq[chn] > 0L
                     && othusn != unum
                     && (!(user[othusn].flags&INVISB) || chnusr[unum].flags&GCSEEI)
                     && !(chnusr[unum].flags&GCNOAN) && !(chnusr[unum].flags&GCOFF)) {
#endif
                         if (busy) {
                              prfmsg(CHTBSY,othuap->userid);
                         }
                         else {
                              prfmsg(CHTENT,othuap->userid);
                         }
                         sendusr(unum);
                         i=NCHANS;
                         told=1;
                    }
               }
          }
     }
     clrprf();
     rstmbk();
     return(told);
}

#ifdef GCWINNT
/*
 * Announce the users who went busy or came back; runs every two seconds.
 * Original address: 0x004018C7.
 */
VOID
busychk(VOID)
#else
/*
 * Announce the users who went busy or came back; runs every two seconds.
 * Original address: 0002:093F.
 */
void
busychk(void)
#endif
{
#ifdef GCWINNT
     INT i;
     INT told;
#else
     int i;
     int told;
#endif

     setmbk(gcmb);
     for (othusn=0 ; othusn < nterms ; othusn++) {
#ifdef GCWINNT
          othusp=usroff(othusn);
          if (othusp->usrcls > SUPIPG) {
#else
          othusp=&user[othusn];
          if (othusp->class > SUPIPG) {
#endif
               othuap=uacoff(othusn);
               cuptr=&chnusr[othusn];
               told=0;
               if (told) {
               }
               if (othusp->flags&NOINJO) {
                    if (!cuptr->busy && annext) {
                         cuptr->busy=1;
                         for (i=0 ; i < NCHANS ; i++) {
                              if (cuptr->freq[i] != NOFREQ) {
                                   told=annbusy(i,1);
                                   if (told) {
                                        i=NCHANS;
                                   }
                              }
                         }
                    }
               }
               else {
                    if (cuptr->busy && annent) {
                         cuptr->busy=0;
                         for (i=0 ; i < NCHANS ; i++) {
                              if (cuptr->freq[i] != NOFREQ) {
                                   told=annbusy(i,0);
                                   if (told) {
                                        i=NCHANS;
                                   }
                              }
                         }
                    }
               }
          }
     }
     rstmbk();
     rtkick(2,busychk);
}

#define finish() outprf(usrnum); clrmlt(); rstmbk(); return(-1)
#define done()   outprf(usrnum); clrmlt(); rstmbk(); return(1)
#define notset(chn) name=chnchr(chn); prfmsg(CHNSET,name,name); finish()

#ifdef GCWINNT
/*
 * Global command handler: the module's commands, and messages to a channel.
 * Returns 1 or -1 if the input was for this module, 0 if not.
 * Original address: 0x004019F2.
 */
INT
command(VOID)
#else
/*
 * Global command handler: the module's commands, and messages to a channel.
 * Returns 1 or -1 if the input was for this module, 0 if not.
 * Original address: 0002:0AF2.
 */
int
command(void)
#endif
{
#ifdef GCWINNT
     INT i;
     INT cnt;
     INT unum;
     INT col;
     INT nearby;
     INT num;
     INT chan2;
     INT ok;
     INT total;
     INT sides;
     INT name;
     LONG freq;
     CHAR *cp;
     INT master;
     CHAR userid[UIDSIZ];
#else
     int i;
     int cnt;
     int unum;
     int col;
     int nearby;
     int num;
     int chan2;
     int ok;
     int total;
     int sides;
     int name;
     long freq;
     char *cp;
     int master;
     char userid[UIDSIZ];
#endif

     master=(usrptr->flags&MASTER) ? 1 : 0;
     cuptr=&chnusr[usrnum];
     setmbk(gcmb);
     if (!haskey(chatky)) {
          return(0);
     }
     if (cuptr->flags&GCOFF) {
          if (!sameas(margv[0],invstr)) {
               return(0);
          }
          if (margc != 2) {
               prfmsg(CHOFF);
               outprf(usrnum);
               clrmlt();
               return(-1);
          }
          if (!sameas(margv[1],"ON") && !sameas(margv[1],"?") && !sameas(margv[1],"HELP")) {
               prfmsg(CHOFF);
               outprf(usrnum);
               clrmlt();
               return(-1);
          }
     }
     num=-1;
     if (sprcmd[0] != '\0' && sameto(sprcmd,margv[0])) {
          num=3;
          cnt=sprlen;
     }
     else if (pwcmd0[0] != '\0' && sameto(pwcmd0,margv[0])) {
          num=0;
          cnt=pwlen0;
     }
     else if (pwcmd1[0] != '\0' && sameto(pwcmd1,margv[0])) {
          num=1;
          cnt=pwlen1;
     }
     else if (pwcmd2[0] != '\0' && sameto(pwcmd2,margv[0])) {
          num=2;
          cnt=pwlen2;
     }
     if (num > -1) {
          rstrin();
          if (num == 3) {
               strcpy(vdatmp,spr("%s ",invstr));
          }
          else {
               strcpy(vdatmp,spr("%s%d ",invstr,num));
          }
          strcat(vdatmp,input+cnt);
          stzcpy(input,vdatmp,INPSIZ);
          parsin();
     }
     if (margc >= 1 && sameto(invstr,margv[0]) && strlen(invstr) > 0) {
          if (sameas(margv[0],invstr)) {
               chan=cuptr->curchn;
          }
          else if (isname(margv[0][invlen])) {
               chan=margv[0][invlen]-'0';
               if (chan < 0 || chan >= NDIGIT) {
                    chan=margv[0][invlen]-'A'+NDIGIT;
               }
               if (chan > NCHANS-1) {
                    chan-='a'-'A';
               }
               if (cuptr->flags&GCAUTO && cuptr->freq[chan] > 0L) {
                    cuptr->curchn=chan;
               }
          }
          else {
               prfmsg(GBLBAD);
               finish();
          }
          if (margc == 1) {
               if (cuptr->freq[chan] > 0L) {
                    prfmsg(ONCHNL,chnchr(chan),spr("%ld",cuptr->freq[chan]));
                    for (i=0 ; i < NCHANS ; i++) {
                         for (othusn=0 ; othusn < nterms ; othusn++) {
#ifdef GCWINNT
                              othusp=usroff(othusn);
#else
                              othusp=&user[othusn];
#endif
                              if (chnusr[othusn].freq[i] == cuptr->freq[chan] && othusn != usrnum) {
                                   othuap=uacoff(othusn);
                                   if ((!(othusp->flags&INVISB) || hasmkey(INVKEY))
                                    && gen_haskey(chatky,othusn,othusp)) {
#ifdef GCWINNT
                                        if (!(usroff(othusn)->flags&NOINJO)
                                         && !(chnusr[othusn].flags&GCOFF)) {
#else
                                        if (!(user[othusn].flags&NOINJO)
                                         && !(chnusr[othusn].flags&GCOFF)) {
#endif
                                             prfmsg(SHWLST,othuap->userid);
                                        }
#ifdef GCWINNT
                                        else if (usroff(othusn)->flags&NOINJO) {
#else
                                        else if (user[othusn].flags&NOINJO) {
#endif
                                             prfmsg(SHWBSY,othuap->userid);
                                        }
                                        else if (chnusr[othusn].flags&GCOFF) {
                                             prfmsg(SHWOFF,othuap->userid);
                                        }
                                   }
                              }
                         }
                    }
                    prfmsg(SHWLST,"You");
                    prf("\r");
               }
               else {
                    name=chnchr(chan);
                    prfmsg(CHNSET,name,name);
               }
               finish();
          }
          if (sameas(margv[1],"nick")) {
               if (margc == 3 && (sameas("reset",margv[2]) || sameas("clear",margv[2]))) {
                    cuptr=&chnusr[usrnum];
                    memset(cuptr->nick,0,UIDSIZ);
                    prfmsg(NICKCL,"Your");
                    done();
               }
               if (margc >= 3 && (sameas("reset",margv[2]) || sameas("clear",margv[2]))
                && hasmkey(ALLCHN)) {
#ifdef GCWINNT
                    dfaSetBlk(gcbb);
#else
                    setbtv(gcbb);
#endif
                    rstrin();
                    stzcpy(userid,margv[3],UIDSIZ);
#ifdef GCWINNT
                    dfaSetBlk(xrfbb);
                    if (dfaAcqGE(&uidxrf,userid,0)) {
#else
                    setbtv(xrfbb);
                    if (agebtv(&uidxrf,userid,0)) {
#endif
                         if (sameto(userid,uidxrf.userid) == 1) {
                              strcpy(userid,uidxrf.userid);
                         }
                         else {
                              memset(userid,0,UIDSIZ);
                         }
                    }
                    else {
                         memset(userid,0,UIDSIZ);
                    }
#ifdef GCWINNT
                    dfaRstBlk();
#else
                    rstbtv();
#endif
                    parsin();
                    if (!sameas(EMPTY,userid) && onsysn(userid,1)) {
                         cuptr=&chnusr[othusn];
                         memset(cuptr->nick,0,UIDSIZ);
                         prfmsg(NICKCL,userid);
                         outprf(usrnum);
                         clrmlt();
                         rstmbk();
#ifdef GCWINNT
                         dfaRstBlk();
#else
                         rstbtv();
#endif
                         return(1);
                    }
#ifdef GCWINNT
                    if (!sameas(EMPTY,userid) && dfaAcqEQ(&nickrec,userid,0)) {
#else
                    if (!sameas(EMPTY,userid) && acqbtv(&nickrec,userid,0)) {
#endif
                         memset(nickrec.nick,0,UIDSIZ);
#ifdef GCWINNT
                         dfaUpdate(&nickrec);
#else
                         updbtv(&nickrec);
#endif
                         prfmsg(NICKCL,userid);
                         outprf(usrnum);
                         clrmlt();
                         rstmbk();
#ifdef GCWINNT
                         dfaRstBlk();
#else
                         rstbtv();
#endif
                         return(1);
                    }
                    prfmsg(NICKCLE);
                    outprf(usrnum);
                    clrmlt();
                    rstmbk();
#ifdef GCWINNT
                    dfaRstBlk();
#else
                    rstbtv();
#endif
                    return(1);
               }
               if (margc >= 3) {
                    rstrin();
#ifdef GCWINNT
                    dfaSetBlk(accbb);
#else
                    setbtv(accbb);
#endif
                    if (master == 0) {
                         memset(userid,0,UIDSIZ);
                         stzcpy(userid,margv[2],UIDSIZ);
#ifdef GCWINNT
                         if (!dfaAcqEQ(NULL,strupr(margv[2]),0) && !samein("Sysop",margv[2])) {
#else
                         if (!acqbtv(NULL,strupr(margv[2]),0) && !samein("Sysop",margv[2])) {
#endif
                              cuptr=&chnusr[usrnum];
                              stzcpy(cuptr->nick,userid,UIDSIZ);
                              prfmsg(NICKST,userid);
                              outprf(usrnum);
                              clrmlt();
                              rstmbk();
                              parsin();
#ifdef GCWINNT
                              dfaRstBlk();
#else
                              rstbtv();
#endif
                              return(1);
                         }
                    }
                    if (master == 1) {
                         memset(userid,0,UIDSIZ);
                         stzcpy(userid,margv[2],UIDSIZ);
                         cuptr=&chnusr[usrnum];
                         stzcpy(cuptr->nick,userid,UIDSIZ);
                         prfmsg(NICKST,userid);
                         outprf(usrnum);
                         clrmlt();
                         rstmbk();
                         parsin();
#ifdef GCWINNT
                         dfaRstBlk();
#else
                         rstbtv();
#endif
                         return(1);
                    }
#ifdef GCWINNT
                    dfaRstBlk();
#else
                    rstbtv();
#endif
               }
               prfmsg(NICKHL);
               done();
          }
          if (sameas(margv[1],"roll")) {
               if (cuptr->freq[chan] <= 0L) {
                    notset(chan);
               }
               if (margc == 2) {
                    prfmsg(HOWMDIC);
                    finish();
               }
               if ((freq=atoi(margv[2])) > 0L && freq < 21L) {
                    clrprf();
                    for (cp=margv[2] ; *cp != 'd' && *cp != 'D' && *cp != '\0' ; cp++) {
                    }
                    if (*cp == '\0' || (sides=atoi(cp+1)) < 1 || sides > 1000) {
                         prfmsg(HOWMDIC);
                         finish();
                    }
                    for (cnt=0,total=0 ; cnt < freq ; cnt++) {
                         num=genrdn(1,sides+1);
                         prf("%d ",num);
                         total+=num;
                    }
                    strcpy(vdatmp,prfbuf);
                    clrprf();
                    for (i=0 ; i < NCHANS ; i++) {
                         for (unum=0 ; unum < nterms ; unum++) {
                              if (chnusr[unum].freq[i] == cuptr->freq[chan]
                               && cuptr->freq[chan] > 0L) {
                                   prfmsg(DICERLA,chnchr(i),spr("%ld",chnusr[unum].freq[i]),
                                          usaptr->userid,freq);
                                   prfmsg(DICER2A,sides,vdatmp,total);
                                   if (!(chnusr[unum].flags&GCOFF)) {
                                        sendusr(unum);
                                   }
                              }
                         }
                    }
                    rstmbk();
                    return(-1);
               }
               prfmsg(HOWMDIC);
               finish();
          }
          if (sameas(margv[1],"quick") && margc == 2) {
               prfmsg(QWKCMD);
               finish();
          }
          if (sameas(margv[1],"alist") && margc == 2) {
               prfmsg(ACTLST);
               finish();
          }
          if (sameas(margv[1],"=")) {
               freq=atol(margv[2]);
               if (sameas(margv[2],"?")) {
                    if (cuptr->freq[chan] > 0L) {
                         prfmsg(CHANIS,chnchr(chan),spr("%ld",cuptr->freq[chan]));
                    }
                    else {
                         name=chnchr(chan);
                         prfmsg(CHNSET,name,name);
                    }
                    finish();
               }
               if (sameas(margv[2],"clear") || (sameas(margv[2],"reset") && margc == 3)) {
                    if (cuptr->flags&GCINCH) {
                         prfmsg(NCINMD);
                         finish();
                    }
                    if (annext) {
                         announce(chan,ANCLEAV);
                    }
                    cuptr->freq[chan]=NOFREQ;
                    prfmsg(CHNCLR,chnchr(chan));
                    finish();
               }
               if (freq > 0L && freq < MAXFRQ+1L) {
                    for (i=0 ; i < NCHANS ; i++) {
                         if (cuptr->freq[i] == freq) {
                              prfmsg(ALRDCH,chnchr(i),spr("%ld",freq));
                              finish();
                         }
                    }
                    if (annext) {
                         announce(chan,ANCLEAV);
                    }
                    cuptr->freq[chan]=freq;
                    if (annent) {
                         announce(chan,ANCJOIN);
                    }
                    prfmsg(NEWCHN,chnchr(chan),spr("%ld",freq));
               }
               else {
                    prfmsg(NOTVAL);
               }
               finish();
          }
          if (sameas(margv[1],"?") || (sameas(margv[1],"HELP") && margc == 2)) {
               prfmsg(GLOMNU2,spr("%sUser",dircmd));
               finish();
          }
          if (sameas(margv[1],"list") && margc == 2) {
               prfmsg(CHLTOP);
               for (i=0 ; i < NLISTR ; i++) {
                    for (col=i ; col < NCHANS ; col+=NLISTR) {
                         if (cuptr->freq[col] <= 0L) {
                              prfmsg(FRQNST,chnchr(col));
                         }
                         else {
                              prfmsg(FRQEQL,chnchr(col),spr("%ld",cuptr->freq[col]));
                         }
                         prf("        ");
                    }
                    prf("\r");
               }
               finish();
          }
          if (sameas(margv[1],"sort") && margc == 2) {
               for (i=0 ; i < NCHANS ; i++) {
                    for (col=i+1 ; col < NCHANS ; col++) {
                         if (cuptr->freq[col] < cuptr->freq[i]) {
                              swapchn(i,col);
                         }
                    }
               }
               for (i=0,col=0 ; i < NCHANS ; i++) {
                    if (cuptr->freq[i] > 0L) {
                         swapchn(i,col);
                         col++;
                    }
               }
               prfmsg(CHLTOP);
               for (i=0 ; i < NLISTR ; i++) {
                    for (col=i ; col < NCHANS ; col+=NLISTR) {
                         if (cuptr->freq[col] <= 0L) {
                              prfmsg(FRQNST,chnchr(col));
                         }
                         else {
                              prfmsg(FRQEQL,chnchr(col),spr("%ld",cuptr->freq[col]));
                         }
                         prf("        ");
                    }
                    prf("\r");
               }
               finish();
          }
          if (sameas(margv[1],"swap")) {
               if (margc == 4) {
                    ok=0;
                    if (isname(margv[2][0])) {
                         chan=margv[2][0]-'0';
                         if (chan < 0 || chan >= NDIGIT) {
                              chan=margv[2][0]-'A'+NDIGIT;
                         }
                         if (chan > NCHANS-1) {
                              chan-='a'-'A';
                         }
                         ok=1;
                    }
                    if (isname(margv[3][0])) {
                         chan2=margv[3][0]-'0';
                         if (chan2 < 0 || chan2 >= NDIGIT) {
                              chan2=margv[3][0]-'A'+NDIGIT;
                         }
                         if (chan2 > NCHANS-1) {
                              chan2-='a'-'A';
                         }
                         ok=1;
                    }
                    if (ok) {
                         if (cuptr->freq[chan2] <= 0L) {
                              notset(chan2);
                         }
                         if (cuptr->freq[chan] <= 0L) {
                              notset(chan);
                         }
                         prfmsg(SWPCHN,chnchr(chan),spr("%ld",cuptr->freq[chan]),
                                chnchr(chan2),spr("%ld",cuptr->freq[chan2]));
                         swapchn(chan,chan2);
#ifndef GCWINNT
                         finish();
#endif
                    }
#ifdef GCWINNT
                    else {
                         prfmsg(OUTRNG);
                    }
#else
                    prfmsg(OUTRNG);
                    finish();
#endif
               }
#ifdef GCWINNT
               else {
                    prfmsg(SWHLP);
               }
#else
               prfmsg(SWHLP);
#endif
               finish();
          }
          if (sameas(margv[1],"show") && margc == 2) {
               prfmsg(SHCHDR);
               ok=hasmkey(ALLCHN);
               for (othusn=0 ; othusn < nterms ; othusn++) {
#ifdef GCWINNT
                    othusp=usroff(othusn);
                    if (othusp->usrcls == ACTUSR) {
#else
                    othusp=&user[othusn];
                    if (othusp->class == ACTUSR) {
#endif
                         othuap=uacoff(othusn);
                         if ((!(othusp->flags&INVISB) || hasmkey(INVKEY))
                          && gen_haskey(chatky,othusn,othusp)
                          && !(chnusr[othusn].flags&GCOFF)) {
                              prfmsg(SHCUID,othuap->userid);
                              unum=0;
                              for (i=0 ; i < NCHANS ; i++) {
                                   if (chnusr[othusn].freq[i] > 0L
                                    && (ok || chnusr[othusn].freq[i] <= maxpub)) {
                                        unum++;
                                        prfmsg(SHCCHN,l2as(chnusr[othusn].freq[i]));
                                   }
                              }
                              if (unum == 0) {
                                   prfmsg(SHCNON);
                              }
                              prf("\x1b[0m\r");
                         }
                    }
               }
               finish();
          }
          if (sameas(margv[1],"echo") && margc == 2) {
               if (cuptr->flags&GCECHO) {
                    prfmsg(GCECON);
                    cuptr->flags&=~GCECHO;
                    finish();
               }
               else {
                    cuptr->flags|=GCECHO;
                    prfmsg(GCECOF);
               }
               finish();
          }
          if (sameas(margv[1],"off") && margc == 2) {
               cuptr->flags|=GCOFF;
               prfmsg(CHATOF);
               finish();
          }
          if (sameas(margv[1],"on") && margc == 2) {
               cuptr->flags&=~GCOFF;
               prfmsg(CHATON);
               finish();
          }
          if (sameas(margv[1],"announce") && margc == 2) {
               if (cuptr->flags&GCNOAN) {
                    prfmsg(ANNOON,invstr);
                    cuptr->flags&=~GCNOAN;
                    finish();
               }
               else {
                    cuptr->flags|=GCNOAN;
                    prfmsg(ANNOFF,invstr);
               }
               finish();
          }
          if (sameas(margv[1],"auto") && margc == 2) {
               if (cuptr->flags&GCAUTO) {
                    prfmsg(AMODEOF);
                    cuptr->flags&=~GCAUTO;
                    finish();
               }
               else {
                    cuptr->flags|=GCAUTO;
                    prfmsg(AMODEON);
               }
               finish();
          }
          if (sameas(margv[1],"msgsent") && margc == 2) {
               if (cuptr->flags&GCSENT) {
                    prfmsg(MSGOFF);
                    cuptr->flags&=~GCSENT;
                    finish();
               }
               else {
                    cuptr->flags|=GCSENT;
                    prfmsg(MSGSON);
               }
               finish();
          }
          if (cuptr->freq[chan] <= 0L) {
               notset(chan);
          }
          if (sameas(margv[1],"inchat")) {
               if (cuptr->flags&GCINCH && cuptr->curchn == chan) {
                    prfmsg(INCHIN,chan);
               }
               else {
                    cuptr->flags|=GCINCH;
                    prfmsg(INCHON,chan,spr("%ld",cuptr->freq[chan]));
                    cuptr->curchn=chan;
               }
               finish();
          }
          if (sameas(margv[1],"inhelp")) {
               prfmsg(ICHTHLP);
               finish();
          }
          if (sameas(margv[1],"popular") && margc == 2) {
               prfmsg(POPFREQ);
               finish();
          }
          wordno=1;
          if (!doaction()) {
               for (othusn=0 ; othusn < nterms ; othusn++) {
                    for (col=0 ; col < NCHANS ; col++) {
                         if (chnusr[othusn].freq[col] == cuptr->freq[chan]) {
                              nearby=0;
                              for (cnt=0 ; cnt < NCHANS ; cnt++) {
                                   for (num=0 ; num < nterms ; num++) {
                                        if (chnusr[num].freq[cnt] == cuptr->freq[chan]
                                         && usrnum != num) {
                                             nearby++;
                                        }
                                   }
                              }
                              if (nearby == 0) {
                              }
                              if (!(usrptr->flags&NOINJO)) {
#ifdef GCWINNT
                                   if (!(usroff(othusn)->flags&NOINJO)
                                    && (!(cuptr->flags&GCECHO) || othusn != usrnum)) {
#else
                                   if (!(user[othusn].flags&NOINJO)
                                    && (!(cuptr->flags&GCECHO) || othusn != usrnum)) {
#endif
                                        rstrin();
                                        clrprf();
                                        if (othusn == usrnum && cuptr->flags&GCSENT) {
                                             prfmsg(MSGSNT,chnchr(col),spr("%ld",chnusr[othusn].freq[col]));
                                        }
                                        else if (!sameas(EMPTY,chnusr[usrnum].nick)) {
                                             prfmsg(GLBLINN,chnchr(col),spr("%ld",chnusr[othusn].freq[col]),
                                                    chnusr[usrnum].nick,margv[1]);
                                        }
                                        else {
                                             prfmsg(GLBLIN,chnchr(col),spr("%ld",chnusr[othusn].freq[col]),
                                                    margv[1]);
                                        }
                                        if (!(chnusr[othusn].flags&GCOFF)) {
                                             sendusr(othusn);
                                        }
                                   }
                              }
                              else {
                                   prfmsg(NOBTLK,usaptr->userid);
                                   finish();
                              }
                         }
                    }
               }
               rstmbk();
               return(-1);
          }
          else {
               finish();
          }
     }
     if (cuptr->flags&GCINCH) {
          if (margc == 0) {
               rstmbk();
               return(-1);
          }
          if (margc == 1 && sameas(margv[0],"x")) {
               prfmsg(INCHOF);
               cuptr->flags&=~GCINCH;
               cuptr->curchn=chan;
               done();
          }
          if (margc == 1 && sameas(margv[0],"list")) {
               chan=cuptr->curchn;
               if (cuptr->freq[chan] >= 0L) {
                    prfmsg(ONCHNL,chnchr(chan),spr("%ld",cuptr->freq[chan]));
                    for (i=0 ; i < NCHANS ; i++) {
                         for (othusn=0 ; othusn < nterms ; othusn++) {
#ifdef GCWINNT
                              othusp=usroff(othusn);
#else
                              othusp=&user[othusn];
#endif
                              if (chnusr[othusn].freq[i] == cuptr->freq[chan] && othusn != usrnum) {
                                   othuap=uacoff(othusn);
                                   if ((!(othusp->flags&INVISB) || hasmkey(INVKEY))
                                    && gen_haskey(chatky,othusn,othusp)) {
#ifdef GCWINNT
                                        if (!(usroff(othusn)->flags&NOINJO)
                                         && !(chnusr[othusn].flags&GCOFF)) {
#else
                                        if (!(user[othusn].flags&NOINJO)
                                         && !(chnusr[othusn].flags&GCOFF)) {
#endif
                                             prfmsg(SHWLST,othuap->userid);
                                        }
#ifdef GCWINNT
                                        else if (usroff(othusn)->flags&NOINJO) {
#else
                                        else if (user[othusn].flags&NOINJO) {
#endif
                                             prfmsg(SHWBSY,othuap->userid);
                                        }
                                        else if (chnusr[othusn].flags&GCOFF) {
                                             prfmsg(SHWOFF,othuap->userid);
                                        }
                                   }
                              }
                         }
                    }
                    prfmsg(SHWLST,"You");
                    prf("\r");
#ifndef GCWINNT
                    finish();
#endif
               }
               else {
#ifdef GCWINNT
                    name=chnchr(chan);
                    prfmsg(CHNSET,name,name);
#else
                    notset(chan);
#endif
               }
#ifdef GCWINNT
               finish();
#endif
          }
          if (sameas(margv[0],inccmd)) {
               if (sameas(margv[1],"/GO")) {
                    prfmsg(NOGOALL);
                    finish();
               }
               if (margc >= 2) {
                    rstrin();
                    strcpy(input,margv[1]);
                    parsin();
                    return(0);
               }
          }
          wordno=0;
          if (!doaction()) {
               chan=cuptr->curchn;
               for (othusn=0 ; othusn < nterms ; othusn++) {
                    for (col=0 ; col < NCHANS ; col++) {
                         if (chnusr[othusn].freq[col] == cuptr->freq[chan]) {
                              nearby=0;
                              for (cnt=0 ; cnt < NCHANS ; cnt++) {
                                   for (num=0 ; num < nterms ; num++) {
                                        if (chnusr[num].freq[cnt] == cuptr->freq[chan]
                                         && usrnum != num) {
                                             nearby++;
                                        }
                                   }
                              }
                              if (nearby == 0) {
                              }
                              if (!(usrptr->flags&NOINJO)) {
#ifdef GCWINNT
                                   if (!(usroff(othusn)->flags&NOINJO)
                                    && (!(cuptr->flags&GCECHO) || othusn != usrnum)) {
#else
                                   if (!(user[othusn].flags&NOINJO)
                                    && (!(cuptr->flags&GCECHO) || othusn != usrnum)) {
#endif
                                        rstrin();
                                        clrprf();
                                        if (othusn == usrnum && cuptr->flags&GCSENT) {
                                             prfmsg(MSGSNT,chnchr(col),spr("%ld",chnusr[othusn].freq[col]));
                                        }
                                        else if (!sameas(EMPTY,chnusr[usrnum].nick)) {
                                             prfmsg(GLBLINN,chnchr(col),spr("%ld",chnusr[othusn].freq[col]),
                                                    chnusr[usrnum].nick,margv[0]);
                                        }
                                        else {
                                             prfmsg(GLBLIN,chnchr(col),spr("%ld",chnusr[othusn].freq[col]),
                                                    margv[0]);
                                        }
                                        if (!(chnusr[othusn].flags&GCOFF)) {
                                             sendusr(othusn);
                                        }
                                   }
                              }
                              else {
                                   prfmsg(NOBTLK,usaptr->userid);
                                   finish();
                              }
                         }
                    }
               }
          }
          else {
               finish();
          }
          rstmbk();
          return(-1);
     }
     return(0);
}

#ifdef GCWINNT
/*
 * Exchange the frequencies of two channels of the current user.
 * Original address: 0x0040401F.
 */
VOID
swapchn(
INT chn1,
INT chn2)
#else
/*
 * Exchange the frequencies of two channels of the current user.
 * Original address: 0002:2ED1.
 */
void
swapchn(
int chn1,
int chn2)
#endif
{
#ifdef GCWINNT
     LONG freq;
#else
     long freq;
#endif

     freq=cuptr->freq[chn2];
     cuptr->freq[chn2]=cuptr->freq[chn1];
     cuptr->freq[chn1]=freq;
}

#ifdef GCWINNT
/*
 * Log a user on: load the record, or make one, and announce the user.
 * Original address: 0x00404052.
 */
INT
gclogon(VOID)
#else
/*
 * Log a user on: load the record, or make one, and announce the user.
 * Original address: 0002:2F3B.
 */
int
gclogon(void)
#endif
{
#ifdef GCWINNT
     INT i;
     INT told;
#else
     int i;
     int told;
#endif

#ifdef GCWINNT
     dfaSetBlk(gcbb);
#else
     setbtv(gcbb);
#endif
     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     told=0;
#ifdef GCWINNT
     if (!dfaAcqEQ(&gcrec,usaptr->userid,0)) {
#else
     if (!acqbtv(&gcrec,usaptr->userid,0)) {
#endif
          memset(&gcrec,0,sizeof(struct gcrec));
          strcpy(gcrec.userid,usaptr->userid);
          gcrec.freqs[0]=deffrq0;
          gcrec.freqs[1]=deffrq1;
          gcrec.freqs[2]=deffrq2;
          for (i=3 ; i < NDIGIT ; i++) {
               gcrec.freqs[i]=NOFREQ;
          }
          for (i=0 ; i < NCHANS-NDIGIT ; i++) {
               gcrec.lfreqs[i]=NOFREQ;
          }
          gcrec.flags=0;
          gcrec.curchn=0;
          if (newoff) {
               gcrec.flags|=GCOFF;
          }
          if (newnoan) {
               gcrec.flags|=GCNOAN;
          }
          memset(gcrec.nick,0,UIDSIZ);
#ifdef GCWINNT
          dfaInsert(&gcrec);
#else
          insbtv(&gcrec);
#endif
     }
     cuptr->curchn=gcrec.curchn;
     cuptr->flags=gcrec.flags;
     strcpy(cuptr->nick,gcrec.nick);
     for (i=0 ; i < NCHANS ; i++) {
          if (i < NDIGIT) {
               cuptr->freq[i]=gcrec.freqs[i];
          }
          else {
               cuptr->freq[i]=gcrec.lfreqs[i-NDIGIT];
          }
          if (haskey(chatky) && cuptr->freq[i] > 0L && annent && !told) {
               told=announce(i,ANCENTR);
          }
          if (cuptr->freq[i] <= 0L) {
               cuptr->freq[i]=NOFREQ;
          }
     }
     if (hasmkey(INVKEY)) {
          cuptr->flags|=GCSEEI;
     }
     else {
          cuptr->flags&=~GCSEEI;
     }
     if (haskey(chatky)) {
          prfmsg(GTCWELC);
          outprf(usrnum);
          clrmlt();
     }
     rstmbk();
     return(0);
}

#ifdef GCWINNT
/*
 * Close the files when the system shuts down.
 * Original address: 0x0040425D.
 */
VOID
gcfinish(VOID)
#else
/*
 * Close the files when the system shuts down.
 * Original address: 0002:31D5.
 */
void
gcfinish(void)
#endif
{
     clsmsg(gcmb);
#ifdef GCWINNT
     dfaClose(gcbb);
#else
     clsbtv(gcbb);
#endif
}

#ifdef GCWINNT
/*
 * Announce that a user leaves, and save the user's record.
 * Original address: 0x00404276.
 */
VOID
gchangup(VOID)
#else
/*
 * Announce that a user leaves, and save the user's record.
 * Original address: 0002:3201.
 */
void
gchangup(void)
#endif
{
#ifdef GCWINNT
     INT i;
     INT told;
#else
     int i;
     int told;
#endif

#ifdef GCWINNT
     dfaSetBlk(gcbb);
#else
     setbtv(gcbb);
#endif
     cuptr=&chnusr[usrnum];
     told=0;
     memset(&gcrec,0,sizeof(struct gcrec));
     strcpy(gcrec.userid,usaptr->userid);
     for (i=0 ; i < NCHANS ; i++) {
          if (haskey(chatky) && annext && !told) {
               told=announce(i,ANCEXIT);
          }
          if (i < NDIGIT) {
               gcrec.freqs[i]=cuptr->freq[i];
          }
          else {
               gcrec.lfreqs[i-NDIGIT]=cuptr->freq[i];
          }
          cuptr->freq[i]=NOFREQ;
     }
     cuptr->flags&=~GCINCH;
     gcrec.flags=cuptr->flags;
     gcrec.curchn=cuptr->curchn;
     strcpy(gcrec.nick,cuptr->nick);
#ifdef GCWINNT
     if (dfaAcqEQ(NULL,usaptr->userid,0)) {
          dfaUpdate(&gcrec);
#else
     if (acqbtv(NULL,usaptr->userid,0)) {
          updbtv(&gcrec);
#endif
     }
}

#ifdef GCWINNT
/*
 * Count down the demo days at midnight.
 * Original address: 0x00404388.
 */
VOID
gcmidnt(VOID)
#else
/*
 * Count down the demo days at midnight.
 * Original address: 0002:337A.
 */
void
gcmidnt(void)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(gcbb);
     if (!dfaAcqEQ(&gcrec,DEMOUID,0)) {
#else
     setbtv(gcbb);
     if (!acqbtv(&gcrec,DEMOUID,0)) {
#endif
          memset(&gcrec,0,sizeof(struct gcrec));
          strcpy(gcrec.userid,DEMOUID);
          gcrec.flags=SHORTDEM;
#ifdef GCWINNT
          dfaInsert(&gcrec);
#else
          insbtv(&gcrec);
#endif
     }
     else {
          gcrec.flags=gcrec.flags-1;
#ifdef GCWINNT
          dfaUpdate(&gcrec);
#else
          updbtv(&gcrec);
#endif
     }
}

#ifdef GCWINNT
/*
 * Delete the record of a deleted account.
 * Original address: 0x004043FF.
 */
VOID
gcdelact(
CHAR *userid)
#else
/*
 * Delete the record of a deleted account.
 * Original address: 0002:33F5.
 */
void
gcdelact(
char *userid)
#endif
{
#ifdef GCWINNT
     dfaSetBlk(gcbb);
     if (dfaAcqEQ(NULL,userid,0)) {
          dfaDelete();
#else
     setbtv(gcbb);
     if (acqbtv(NULL,userid,0)) {
          delbtv();
#endif
     }
}

#ifdef GCWINNT
/*
 * Compare the activation code with that of this system.
 * Original address: 0x0040442D.
 */
VOID
chkreg(VOID)
#else
/*
 * Compare the activation code with that of this system.
 * Original address: 0002:3436.
 */
void
chkreg(void)
#endif
{
#ifdef GCWINNT
     INT i;
     CHAR code[CODSIZ+2];
     CHAR regno[CODSIZ+2];
     CHAR *cp=code;
#else
     int i;
     char code[CODSIZ+2];
     char regno[CODSIZ+2];
     char *cp=code;
#endif

     actok=0;
     actcode=strupr(stgopt(ACTCOD));
     stzcpy(regno,bturno,CODSIZ+1);
     for (i=0 ; i < CODSIZ ; i++) {
          code[i]=codchr[codidx(regno[i]-'0',codacc)];
     }
     code[CODSIZ]='\0';
     if (sameas(cp,actcode) == 1) {
          actok=1;
     }
     actreq=1;
}

#ifdef GCWINNT
/*
 * Send a message to everybody else on the current channel's frequency.
 * Original address: 0x004044C6.
 */
VOID
toothers(
INT msgnum,
CHAR *insert1,
CHAR *insert2,
CHAR *insert3)
#else
/*
 * Send a message to everybody else on the current channel's frequency.
 * Original address: 0002:34E9.
 */
void
toothers(
int msgnum,
char *insert1,
char *insert2,
char *insert3)
#endif
{
#ifdef GCWINNT
     INT i;
     INT unum;
#else
     int i;
     int unum;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     for (i=0 ; i < NCHANS ; i++) {
          for (unum=0 ; unum < nterms ; unum++) {
               if (chnusr[unum].freq[i] == cuptr->freq[chan] && cuptr->freq[chan] > 0L
                && usrnum != unum) {
                    prfmsg(GLBHDR,chnchr(i),spr("%ld",chnusr[unum].freq[i]));
                    prfmsg(msgnum,insert1,insert2,insert3);
                    prf("\r");
                    if (!(chnusr[unum].flags&GCOFF)) {
                         sendkeep(unum);
                    }
                    clrprf();
               }
          }
     }
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send a text to everybody on the current channel's frequency.
 * Original address: 0x004045C1.
 */
VOID
texttoall(
CHAR *text)
#else
/*
 * Send a text to everybody on the current channel's frequency.
 * Original address: 0002:3658.
 */
void
texttoall(
char *text)
#endif
{
#ifdef GCWINNT
     INT i;
     INT unum;
#else
     int i;
     int unum;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     for (i=0 ; i < NCHANS ; i++) {
          for (unum=0 ; unum < nterms ; unum++) {
               if (chnusr[unum].freq[i] == cuptr->freq[chan] && cuptr->freq[chan] > 0L) {
                    prfmsg(GLBHDR,chnchr(i),spr("%ld",chnusr[unum].freq[i]));
                    prf(text);
                    if (!(chnusr[unum].flags&GCOFF)) {
                         sendkeep(unum);
                    }
                    clrprf();
               }
          }
     }
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send a message to one user, on every channel with the current frequency.
 * Original address: 0x00404698.
 */
VOID
toone(
INT unum,
INT msgnum,
CHAR *insert1,
CHAR *insert2,
CHAR *insert3)
#else
/*
 * Send a message to one user, on every channel with the current frequency.
 * Original address: 0002:3795.
 */
void
toone(
int unum,
int msgnum,
char *insert1,
char *insert2,
char *insert3)
#endif
{
#ifdef GCWINNT
     INT i;
#else
     int i;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     for (i=0 ; i < NCHANS ; i++) {
          if (chnusr[unum].freq[i] == cuptr->freq[chan]) {
               prfmsg(GLBHDR,chnchr(i),spr("%ld",cuptr->freq[chan]));
               prfmsg(msgnum,insert1,insert2,insert3);
               prf("\r");
               if (!(chnusr[unum].flags&GCOFF)) {
                    sendkeep(unum);
               }
               clrprf();
          }
     }
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send a message about a secret action to one user.
 * Original address: 0x0040476D.
 */
VOID
tosecret(
INT sender,                        /* 1=to the user who did the action     */
INT unum,
INT msgnum,
CHAR *insert1,
CHAR *insert2,
CHAR *insert3)
#else
/*
 * Send a message about a secret action to one user.
 * Original address: 0002:38B0.
 */
void
tosecret(
int sender,                        /* 1=to the user who did the action     */
int unum,
int msgnum,
char *insert1,
char *insert2,
char *insert3)
#endif
{
#ifdef GCWINNT
     INT i;
#else
     int i;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     for (i=0 ; i < NCHANS ; i++) {
          if (chnusr[unum].freq[i] == cuptr->freq[chan]) {
               prfmsg(GLBHDR,chnchr(i),spr("%ld",cuptr->freq[chan]));
               prfmsg(msgnum,insert1,insert2,insert3);
               if (sender) {
                    prf("... and just to %s!\r",uacoff(othusn)->userid);
               }
               else {
                    prf("... secretly!\r");
               }
               if (!(chnusr[unum].flags&GCOFF)) {
                    sendkeep(unum);
               }
               clrprf();
          }
     }
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send the start of an action to one user.
 * Original address: 0x00404868.
 */
VOID
begone(
INT unum)
#else
/*
 * Send the start of an action to one user.
 * Original address: 0002:39F1.
 */
void
begone(
int unum)
#endif
{
     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     if (!(chnusr[unum].flags&GCOFF)) {
          sendkeep(unum);
     }
     clrprf();
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send the start of an action to everybody on the frequency.
 * Original address: 0x004048B8.
 */
VOID
begall(VOID)
#else
/*
 * Send the start of an action to everybody on the frequency.
 * Original address: 0002:3A57.
 */
void
begall(void)
#endif
{
#ifdef GCWINNT
     INT i;
     INT unum;
#else
     int i;
     int unum;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     for (i=0 ; i < NCHANS ; i++) {
          for (unum=0 ; unum < nterms ; unum++) {
               if (chnusr[unum].freq[i] == cuptr->freq[chan] && cuptr->freq[chan] > 0L) {
                    if (!(chnusr[unum].flags&GCOFF)) {
                         sendkeep(unum);
                    }
               }
          }
     }
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send a message to everybody on the frequency but two users: the current
 * one and another.
 * Original address: 0x00404942.
 */
VOID
torest(
INT notunum,
INT msgnum,
CHAR *insert1,
CHAR *insert2,
CHAR *insert3)
#else
/*
 * Send a message to everybody on the frequency but two users: the current
 * one and another.
 * Original address: 0002:3B2E.
 */
void
torest(
int notunum,
int msgnum,
char *insert1,
char *insert2,
char *insert3)
#endif
{
#ifdef GCWINNT
     INT i;
     INT unum;
#else
     int i;
     int unum;
#endif

     setmbk(gcmb);
     cuptr=&chnusr[usrnum];
     for (i=0 ; i < NCHANS ; i++) {
          for (unum=0 ; unum < nterms ; unum++) {
               if (chnusr[unum].freq[i] == cuptr->freq[chan] && cuptr->freq[chan] > 0L
                && usrnum != unum && unum != notunum) {
                    prfmsg(GLBHDR,chnchr(i),spr("%ld",chnusr[unum].freq[i]));
                    prfmsg(msgnum,insert1,insert2,insert3);
                    prf("\r");
                    if (!(chnusr[unum].flags&GCOFF)) {
                         sendkeep(unum);
                    }
                    clrprf();
               }
          }
     }
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send the output buffer to the same users as torest().  Never called.
 * Original address: 0x00404A53.
 */
VOID
begrest(
INT notunum)
#else
/*
 * Send the output buffer to the same users as torest().  Never called.
 * Original address: 0002:3CA8.
 */
void
begrest(
int notunum)
#endif
{
#ifdef GCWINNT
     INT i;
     INT unum;
#else
     int i;
     int unum;
#endif

     setmbk(gcmb);
     for (i=0 ; i < NCHANS ; i++) {
          for (unum=0 ; unum < nterms ; unum++) {
               if (chnusr[unum].freq[i] == cuptr->freq[chan] && cuptr->freq[chan] > 0L
                && usrnum != unum && notunum != unum && !(chnusr[unum].flags&GCOFF)) {
                    sendkeep(unum);
               }
          }
     }
     clrprf();
     rstmbk();
}

#ifdef GCWINNT
/*
 * Handle an action word, a directed message or "ga".
 * Returns 1 if the input was one of them, 0 if it is an ordinary message.
 * Original address: 0x00404AE7.
 */
INT
doaction(VOID)
#else
/*
 * Handle an action word, a directed message or "ga".
 * Returns 1 if the input was one of them, 0 if it is an ordinary message.
 * Original address: 0002:3D7F.
 */
int
doaction(void)
#endif
{
#ifdef GCWINNT
     CHAR *cp;
     INT rc;
#else
     char *cp;
     int rc;
#endif

     if (sameto(dircmd,margv[wordno]) == 1) {
          if (margc > 2) {
               dirmsg();
          }
          return(1);
     }
     if (isalpha(margv[wordno][0]) && strlen(margv[wordno]) < WORDSZ-1) {
          strcpy(actword,margv[wordno]);
          for (cp=actword ; *cp != '\0' ; cp++) {
               *cp=tolower(*cp);
          }
          if (sameas(margv[wordno],"ga")) {
               if (margc > 2) {
                    goahead();
               }
               return(1);
          }
          if ((actptr=findact(actword)) != NULL && mayuse()) {
               actmsg=actptr->msgno;
               switch (actptr->type) {
               case 'S':
                    rc=simple();
                    break;
               case 'D':
                    rc=directed();
                    break;
               case 'B':
                    rc=either();
                    break;
               case 'Y':
                    typed();
                    rc=1;
                    break;
               }
               return(rc);
          }
     }
     return(0);
}

#ifdef GCWINNT
/*
 * Do an action that is not directed at anybody.
 * Original address: 0x00404C53.
 */
INT
simple(VOID)
#else
/*
 * Do an action that is not directed at anybody.
 * Original address: 0002:3F3C.
 */
int
simple(void)
#endif
{
     if (margc > wordno+1) {
          return(0);
     }
     prfmsg(SACBEG);
     begall();
     if (actptr->type == 'S') {
          toothers(actmsg+3,usaptr->userid,hisher(usrnum),NULL);
          toone(usrnum,actmsg+2,NULL,NULL,NULL);
     }
     else {
          toothers(actmsg+4,usaptr->userid,hisher(usrnum),NULL);
          toone(usrnum,actmsg+2,NULL,NULL,NULL);
     }
     clrprf();
     return(1);
}

#ifdef GCWINNT
/*
 * Do an action that is directed at a user, or at everybody.
 * Original address: 0x00404D23.
 */
INT
directed(VOID)
#else
/*
 * Do an action that is directed at a user, or at everybody.
 * Original address: 0002:4002.
 */
int
directed(void)
#endif
{
#ifdef GCWINNT
     INT secret;
     INT found;
#else
     int secret;
     int found;
#endif

     secret=0;
     if (margc == wordno+1) {
          prfmsg(ACTWHO);
          return(1);
     }
     rstrin();
     if (sameas(margv[margc-1],"secretly") || sameas(margv[margc-1],"s")) {
          secret=1;
          *margn[margc-2]='\0';
     }
     found=findusr(margv[wordno+1],1);
     if (sameas(margv[wordno+1],"all")) {
          if (secret) {
               prfmsg(NAASEC,actword);
          }
          else {
               prfmsg(SACBEG);
               begall();
               toothers(actmsg+3,usaptr->userid,"everyone",hisher(usrnum));
               toone(usrnum,actmsg+2,NULL,NULL,NULL);
               clrprf();
               return(1);
          }
     }
     else if (found == 0) {
          return(0);
     }
     else if (found != 1) {
          prfmsg(AMBIG,margv[wordno+1],actword);
     }
#ifdef GCWINNT
     else if ((!(usroff(othusn)->flags&INVISB) || hasmkey(INVKEY)) && gen_haskey(chatky,othusn,othusp)) {
#else
     else if ((!(user[othusn].flags&INVISB) || hasmkey(INVKEY)) && gen_haskey(chatky,othusn,othusp)) {
#endif
          if (secret) {
               prfmsg(SACBEG);
               begone(othusn);
               tosecret(0,othusn,actmsg+3,usaptr->userid,"you",hisher(usrnum));
               tosecret(1,usrnum,actmsg+2,NULL,NULL,NULL);
               clrprf();
               return(1);
          }
          prfmsg(SACBEG);
          begall();
          toone(othusn,actmsg+3,usaptr->userid,"you",hisher(usrnum));
          torest(othusn,actmsg+3,usaptr->userid,uacoff(othusn)->userid,hisher(usrnum));
          toone(usrnum,actmsg+2,NULL,NULL,NULL);
          clrprf();
          return(1);
     }
     else {
          return(0);
     }
     return(1);
}

#ifdef GCWINNT
/*
 * Do an action that may be directed at somebody or not.
 * Original address: 0x00405020.
 */
INT
either(VOID)
#else
/*
 * Do an action that may be directed at somebody or not.
 * Original address: 0002:433B.
 */
int
either(void)
#endif
{
#ifdef GCWINNT
     INT rc;
#else
     int rc;
#endif

     if (margc == wordno+1) {
          rc=simple();
     }
     else {
          rc=directed();
     }
     return(rc);
}

#ifdef GCWINNT
/*
 * Do an action that comes with words of the user's own.
 * Original address: 0x00405041.
 */
VOID
typed(VOID)
#else
/*
 * Do an action that comes with words of the user's own.
 * Original address: 0002:4367.
 */
void
typed(void)
#endif
{
#ifdef GCWINNT
     CHAR text[TXTSIZ];
#else
     char text[TXTSIZ];
#endif

     if (margc == wordno+1) {
          prfmsg(SACBEG);
          prfmsg(actmsg+3,usaptr->userid,hisher(usrnum));
          prf("\r");
          strncpy(text,prfbuf,TXTSIZ-1);
          clrprf();
          texttoall(text);
     }
     else {
          prfmsg(ACTFRM,usaptr->userid);
          prfmsg(actmsg+4);
          rstrin();
          prfmsg(ACTFR2,margv[wordno+1]);
          strncpy(text,prfbuf,TXTSIZ-1);
          clrprf();
          texttoall(text);
     }
}

#ifdef GCWINNT
/*
 * Get "her" or "his" for a user.
 * Original address: 0x0040513B.
 */
CHAR *
hisher(
INT unum)
#else
/*
 * Get "her" or "his" for a user.
 * Original address: 0002:4450.
 */
char *
hisher(
int unum)
#endif
{
     return(uacoff(unum)->sex == 'F' ? "her" : "his");
}

#ifdef GCWINNT
/*
 * Handle "ga".
 * Original address: 0x0040515E.
 */
VOID
goahead(VOID)
#else
/*
 * Handle "ga".
 * Original address: 0002:4481.
 */
void
goahead(void)
#endif
{
     rstrin();
     toothers(GACMSG,usaptr->userid,margv[wordno+1],NULL);
     toone(usrnum,GACMSG,usaptr->userid,margv[wordno+1],NULL);
     clrprf();
}

#ifdef GCWINNT
/*
 * Check whether the current user may use the action word found.
 * Original address: 0x004051BA.
 */
INT
mayuse(VOID)
#else
/*
 * Check whether the current user may use the action word found.
 * Original address: 0002:450B.
 */
int
mayuse(void)
#endif
{
#ifdef GCWINNT
     CHAR *owner;
#else
     char *owner;
#endif

     if (*(owner=rawmsg(actptr->msgno+5)) != '\0' && !sameas(usaptr->userid,owner)) {
          return(0);
     }
     return(1);
}

#ifdef GCWINNT
/*
 * Load the action words of the message file.
 * Original address: 0x004051F5.
 */
VOID
loadacts(VOID)
#else
/*
 * Load the action words of the message file.
 * Original address: 0002:4566.
 */
void
loadacts(void)
#endif
{
#ifdef GCWINNT
     CHAR *word;
     INT msgnum;
     INT i;
     INT len;
     INT size;
     CHAR type;
#else
     char *word;
     int msgnum;
     int i;
     int len;
     int size;
     char type;
#endif

     nactions=numopt(NACTNS,1,1000);
     actions=(struct action *)alcmem(size=(nactions+1)*sizeof(struct action));
     memset(actions,0,size);
     actions++;
     for (msgnum=ACTACK,i=0 ; i < nactions ; msgnum+=NMSGACT,i++) {
          if (*(word=rawmsg(msgnum)) == '\0') {
               catastro("TLC: Action #%d null!",msgnum-ACTIONS);
          }
          if ((len=strlen(word)) >= WORDSZ) {
               catastro("TLC: Action #%d too LONG!",msgnum-ACTIONS);
          }
          movmem(word,actions[i].word,len);
          type=chropt(msgnum+1);
          if (type != 'S' && type != 'D' && type != 'B' && type != 'Y') {
               catastro("TLC: Action #%d -- unknown type!",msgnum-ACTIONS);
          }
          actions[i].type=type;
          actions[i].msgno=msgnum;
     }
}

#ifdef GCWINNT
/*
 * Find an action word by binary search.
 * Original address: 0x0040530B.
 */
#else
/*
 * Find an action word by binary search.
 * Original address: 0002:46AF.
 */
#endif
struct action *
#ifdef GCWINNT
findact(
CHAR *word)
#else
findact(
char *word)
#endif
{
#ifdef GCWINNT
     INT cmp;
#else
     int cmp;
#endif
     struct action *low;
     struct action *mid;
     struct action *high;

     low=actions;
#ifdef GCWINNT
     high=actions+nactions-1;
#else
     high=&actions[nactions-1];
#endif
     while (low <= high) {
#ifdef GCWINNT
          mid=low+(INT)(high-low)/2;
#else
          mid=low+(int)(high-low)/2;
#endif
          if ((cmp=strcmp(word,mid->word)) < 0) {
               if (mid == low) {
                    break;
               }
               high=mid-1;
          }
          else if (cmp > 0) {
               if (mid == high) {
                    break;
               }
               low=mid+1;
          }
          else {
               return(mid);
          }
     }
     return(NULL);
}

#ifdef GCWINNT
/*
 * Find the users on the frequency whose user-id starts with a name.
 * Returns how many; if one, that is the "other" user afterwards.
 * Original address: 0x00405389.
 */
INT
findusr(
CHAR *name,
INT exact)                         /* 1=the full user-id is enough         */
#else
/*
 * Find the users on the frequency whose user-id starts with a name.
 * Returns how many; if one, that is the "other" user afterwards.
 * Original address: 0002:478B.
 */
int
findusr(
char *name,
int exact)                         /* 1=the full user-id is enough         */
#endif
{
#ifdef GCWINNT
     INT nfound;
     INT last;
     INT i;
     INT tuned;
#else
     int nfound;
     int last;
     int i;
     int tuned;
#endif

     nfound=0;
     tuned=0;
     for (othusn=0 ; othusn < nterms ; othusn++) {
          othuap=uacoff(othusn);
#ifdef GCWINNT
          othusp=usroff(othusn);
#else
          othusp=&user[othusn];
#endif
          for (i=0 ; i < NCHANS ; i++) {
               if (chnusr[othusn].freq[i] == cuptr->freq[chan]) {
                    if (sameto(name,othuap->userid)) {
                         last=othusn;
                         nfound++;
                    }
                    tuned=1;
               }
          }
          if (exact) {
               if (sameas(name,othuap->userid) && tuned == 1) {
                    return(1);
               }
          }
          tuned=0;
     }
     if (nfound == 1) {
          othusn=last;
#ifdef GCWINNT
          othusp=usroff(othusn);
#else
          othusp=&user[othusn];
#endif
          othuap=uacoff(othusn);
     }
     return(nfound);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_COMMAND: the module's command.
 * Original address: 0x00405496.
 */
CHAR *
tvcmd(VOID)
#else
/*
 * Text variable GCHAT_COMMAND: the module's command.
 * Original address: 0002:4930.
 */
char *
tvcmd(void)
#endif
{
     return(invstr);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_INCHAT: the command for BBS commands in inchat mode.
 * Original address: 0x0040549C.
 */
CHAR *
tvinch(VOID)
#else
/*
 * Text variable GCHAT_INCHAT: the command for BBS commands in inchat mode.
 * Original address: 0002:4941.
 */
char *
tvinch(void)
#endif
{
     return(inccmd);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_SUPERCMD: the command for the current channel.
 * Original address: 0x004054A2.
 */
CHAR *
tvsuper(VOID)
#else
/*
 * Text variable GCHAT_SUPERCMD: the command for the current channel.
 * Original address: 0002:4952.
 */
char *
tvsuper(void)
#endif
{
     return(sprcmd);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_POWCMD0: the command for channel 0.
 * Original address: 0x004054A8.
 */
CHAR *
tvpow0(VOID)
#else
/*
 * Text variable GCHAT_POWCMD0: the command for channel 0.
 * Original address: 0002:4963.
 */
char *
tvpow0(void)
#endif
{
     return(pwcmd0);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_POWCMD1: the command for channel 1.
 * Original address: 0x004054AE.
 */
CHAR *
tvpow1(VOID)
#else
/*
 * Text variable GCHAT_POWCMD1: the command for channel 1.
 * Original address: 0002:4974.
 */
char *
tvpow1(void)
#endif
{
     return(pwcmd1);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_POWCMD2: the command for channel 2.
 * Original address: 0x004054B4.
 */
CHAR *
tvpow2(VOID)
#else
/*
 * Text variable GCHAT_POWCMD2: the command for channel 2.
 * Original address: 0002:4985.
 */
char *
tvpow2(void)
#endif
{
     return(pwcmd2);
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_MAXPUBF: the highest public frequency.
 * Original address: 0x004054BA.
 */
CHAR *
tvmaxpub(VOID)
#else
/*
 * Text variable GCHAT_MAXPUBF: the highest public frequency.
 * Original address: 0002:4996.
 */
char *
tvmaxpub(void)
#endif
{
     return(l2as(maxpub));
}

#ifdef GCWINNT
/*
 * Text variable GCHAT_DIRECT: the start of a directed message.
 * Original address: 0x004054C7.
 */
CHAR *
tvdirect(VOID)
#else
/*
 * Text variable GCHAT_DIRECT: the start of a directed message.
 * Original address: 0002:49B2.
 */
char *
tvdirect(void)
#endif
{
     return(dircmd);
}

#ifdef GCWINNT
/*
 * Load the options of the message file; also called when it was changed.
 * Original address: 0x004054CD.
 */
VOID EXPORT
reload__rifchat(VOID)
#else
/*
 * Load the options of the message file; also called when it was changed.
 * Original address: 0002:49C3.
 */
void EXPORT
reload__rifchat(void)
#endif
{
     setmbk(gcmb);
     stzcpy(invstr,rawmsg(INVSTR),5);
     stzcpy(inccmd,rawmsg(INCCMD),11);
     stzcpy(chatky,rawmsg(CHATKY),KEYSIZ);
     newoff=ynopt(NUMODE);
     newnoan=ynopt(NUANNC);
     invlen=strlen(invstr);
     annent=(strlen(rawmsg(CHTENT)) > 0);
     annext=(strlen(rawmsg(CHTEXT)) > 0);
     annbsy=(strlen(rawmsg(CHTBSY)) > 0);
     stzcpy(sprcmd,rawmsg(SPRCMD),3);
     stzcpy(pwcmd0,rawmsg(PWCMD0),3);
     stzcpy(pwcmd1,rawmsg(PWCMD1),3);
     stzcpy(pwcmd2,rawmsg(PWCMD2),3);
     stzcpy(dircmd,rawmsg(DIRECM),3);
     sprlen=strlen(sprcmd);
     pwlen0=strlen(pwcmd0);
     pwlen1=strlen(pwcmd1);
     pwlen2=strlen(pwcmd2);
     deffrq0=lngopt(DEFAULT0,0L,MAXFRQ);
     if (deffrq0 == 0L) {
          deffrq0=NOFREQ;
     }
     deffrq1=lngopt(DEFAULT1,0L,MAXFRQ);
     if (deffrq1 == 0L) {
          deffrq1=NOFREQ;
     }
     deffrq2=lngopt(DEFAULT2,0L,MAXFRQ);
     if (deffrq2 == 0L) {
          deffrq2=NOFREQ;
     }
     maxpub=lngopt(MAXPUBF,1L,MAXFRQ);
     rstmbk();
}

#ifdef GCWINNT
/*
 * Send a directed message, visible to everybody on the frequency.
 * The user-id may have spaces: take words until one user is left.
 * Original address: 0x004056F7.
 */
VOID
dirmsg(VOID)
#else
/*
 * Send a directed message, visible to everybody on the frequency.
 * The user-id may have spaces: take words until one user is left.
 * Original address: 0002:4C10.
 */
void
dirmsg(void)
#endif
{
#ifdef GCWINNT
     INT nfound;
     INT nwords;
     INT first;
     INT complete;
     CHAR text[TXTSIZ];
     CHAR userid[NAMSIZ];
     CHAR longer[NAMSIZ];
#else
     int nfound;
     int nwords;
     int first;
     int complete;
     char text[TXTSIZ];
     char userid[NAMSIZ];
     char longer[NAMSIZ];
#endif

     complete=0;
     memset(userid,0,NAMSIZ-1);
     sscanf(margv[wordno]+strlen(dircmd),"%s",userid);
     nfound=findusr(userid,1);
     nwords=1;
     first=nfound;
     while (nfound > 1) {
          strcpy(longer,userid);
          strncat(longer,spr(" %s",margv[wordno+nwords]),NAMSIZ-1);
          nfound=findusr(longer,1);
          if (nfound == 1) {
               strcpy(userid,longer);
          }
          nwords++;
     }
     if (nfound == 0 && first > 1) {
          nfound=first;
     }
     if (nfound == 1) {
          while (complete == 0) {
               strncat(userid,spr(" %s",margv[wordno+nwords]),NAMSIZ-1);
               if (sameto(userid,othuap->userid) == 1) {
                    nwords++;
               }
               else {
                    complete=1;
               }
          }
          rstrin();
          prfmsg(DIRTO,usaptr->userid,othuap->userid,margv[wordno+nwords]);
          first=nwords;           /* (sic) stored, never used              */
          strncpy(text,prfbuf,TXTSIZ-1);
          clrprf();
          texttoall(text);
     }
     if (nfound == 0) {
          prfmsg(ACTNHR2);
          outprf(usrnum);
          clrmlt();
     }
     if (nfound > 1) {
          prfmsg(AMBIG2);
          outprf(usrnum);
          clrmlt();
     }
}

/* GWWSW.C: Space Wumpus 1.1 for The Major BBS 6.x (DOS), by GraphicWares.
 *
 * Up to 26 ships, of users and of robots, move on a grid of 16 by 16 squares that wraps at its edges. Who
 * steps on another ship destroys it. Users wait in a lounge, where they can chat and start or join a game.
 *
 * Rebuilt from GWWSW.DLL. The names and comments are ours. Remarks that start with "Original:" mark
 * behaviour that looks like a mistake and is kept as it is. */
#include "gcomm.h"
#include "majorbbs.h"
#include "gwwsw.h"
#include "wumpus.h"
#include "license.h"

void EXPORT init__phot(void);
void check_registration(void);
int pass_screen_message(void);
void move_cursor(int column, int row);
int made_top_ten(void);
void add_to_top_ten(void);
void save_top_ten(void);
void save_top_ten_timer(void);
void show_top_ten(void);
void save_player(void);
void list_users(void);
void tell_lounge(void);
void load_player(void);
void leave_queue(void);
void leave_lounge(void);
void take_ship(int game, int slot, int kind);
void join_game(int game, int slot);
void start_game(int game);
void count_down(void);
void announce_game(void);
void check_lounge(void);
int lounge_input(void);
void tell_ship(int game, int slot, char *color);
void tell_game(int game, char *color);
void move_ship(int game, int slot, char key);
void move_robots(void);
void draw_screen(void);
void game_status(void);
void wumpus_hangup(void);
void wumpus_shutdown(void);

struct module wumpus_module = { /* BBS lifecycle, input and output callbacks. */
     "",                           /* the name comes from GWWSW.MDF            */
     NULL,
     lounge_input,
     game_status,
     pass_screen_message,
     NULL,
     wumpus_hangup,
     NULL,
     NULL,
     wumpus_shutdown
};

char blank_row[] = "                                 "; /* Space padding for the ANSI display. */

char *robot_names[PLAYERS] = { /* Ship names assigned to robot pilots in order. */
     "Nostromo", "Observer", "Starlost", "Spaceship Warlock", "Dark Star", "Enterprise", "Entrepid",
     "Forrestal", "Jupiter 7", "Friendship", "Voyager", "Mariner", "Suzy Q", "Millenium Falcon",
     "Sitting Duck", "Cosmic Rage", "Astral Venus", "Eagle", "Argus", "Cosmic Avenger",
     "Cometary Cluster", "Warped Warlord", "Space Rogue", "Astral Plane", "Discovery", "Akira"
};

char clear_screen[] = "\33[40;37;0m\33[2J";           /* not used */
char red[] = "\33[31;1m"; /* Bright red ANSI foreground sequence. */
char green[] = "\33[32;1m"; /* Bright green ANSI foreground sequence. */
char yellow[] = "\33[33;1m"; /* Bright yellow ANSI foreground sequence. */
char dark_green[] = "\33[32;0m";      /* not used */
char white[] = "\33[37;1m"; /* Bright white ANSI foreground sequence. */
char blue[] = "\33[34;1m"; /* Bright blue ANSI foreground sequence. */

FILE *messages; /* Space Wumpus message catalog. */
BTVFILE *top_ten_file; /* Btrieve file holding the top-ten ranking. */
BTVFILE *player_file; /* Btrieve file holding pilot records by user ID. */
int module_number; /* BBS state number assigned to Space Wumpus. */
int lounge[MAX_CHANNELS]; /* Channel number occupying each lounge slot. */
int empty_output;                  /* btuoba() of a channel with nothing to send */
struct game games[GAMES]; /* Shared game slots and their grids. */
struct session *session; /* Volatile game data for the selected caller. */
struct session *other; /* Volatile game data for a second caller. */
struct session *starter; /* Session of the human pilot being added to a starting game. */
struct usracc *account; /* BBS account whose player record is being accessed. */
int save_delay; /* Seconds between top-ten saves. */
int next_robot_name; /* Next entry to use from the robot name list. */
unsigned chosen_game; /* Game slot selected for a pending join or start. */
int view_slot; /* Ship slot for the caller's status display. */
int view_game;                     /* game and ship of the user in game_status */
struct player_record top_ten[TOP_TEN+1];     /* the last one is work space     */
struct player_record *record; /* Player record selected for the current database operation. */
char top_ten_changed; /* Whether the ranking needs to be written to disk. */
char counting_down; /* Whether the match-start timer is active. */
char text[200]; /* Work buffer for game or lounge messages. */
char keys[5]; /* Buffer for a human pilot's pending keystroke. */
char view_line[200]; /* Work buffer for a line of the ANSI display. */
char moving_robots; /* Whether the robot movement timer is active. */
char checking_lounge;              /* 'y' while the timer routine is running   */
char lounge_userids[MAX_CHANNELS][UIDSIZ]; /* Account names indexed by lounge slot. */
char release[5]; /* Module version string. */
int registration_level; /* Current registration state. */
int licensed_channels;             /* set, but never read                     */
char activation_code[58];           /* the last one here is the first in the DLL */

/* Load the lounge configuration and score data and register the game callbacks. */
void EXPORT init__phot(void)
{
     unsigned i, j;

     stzcpy(wumpus_module.descrp, gmdnam("GWWSW.MDF"), MNMSIZ);
     module_number = register_module(&wumpus_module);
     messages = opnmsg("GWWSW.MCV");
     setmbk(messages);
     dclvda(sizeof(struct session));
     player_file = opnbtv("GWWSWPLY.DAT", sizeof(struct player_record));
     top_ten_file = opnbtv("GWWSWHI.DAT", sizeof(struct player_record));
     setbtv(top_ten_file);
     if (!slobtv(&top_ten[0])) {
          strcpy(top_ten[0].userid, "Nobody Yet!");
          strcpy(top_ten[0].score, "0");
          strcpy(top_ten[0].games, "0");
          for (i = 0; i < TOP_TEN; i++) {
               insbtv(&top_ten[0]);
          }
          slobtv(&top_ten[0]);
          strcpy(top_ten[0].userid, "Alfred");
          strcpy(top_ten[0].score, "105");
          strcpy(top_ten[0].games, "25");
          updbtv(&top_ten[0]);
     }
     for (i = 1; i < TOP_TEN; i++) {
          snxbtv(&top_ten[i]);
     }
     for (i = 0; i < GAMES; i++) {
          games[i].state = GAME_FREE;
          for (j = 0; j < PLAYERS; j++) {
               games[i].ships[j].kind = SHIP_NONE;
          }
     }
     for (i = 0; i < MAX_CHANNELS; i++) {
          lounge[i] = NO_CHANNEL;
     }
     /* Original: nothing starts save_top_ten_timer(), so the top ten is saved only at shutdown. */
     save_delay = SAVE_DELAY;
     top_ten_changed = 'n';
     counting_down = 'n';
     moving_robots = 'n';
     checking_lounge = 'n';
     empty_output = 0;
     strcpy(activation_code, stgopt(SWREG));
     strcpy(release, "1.1");
     check_registration();
     rstmbk();
}

/* Read the configured registration status and set the module's limits. */
void check_registration(void)
{
     char scramble[] = SCRAMBLE_TEXT;
     char full[] = FULL_LICENSE;
     char small[] = SMALL_LICENSE;
     char date[DATSIZ];
     char digits[3];
     char license[9];
     char check[9];
     char packed[9];
     char c, k;
     int month1, month2, year1, year2, now;
     int month, year;
     char i;

     licensed_channels = 1;
     now = today();
     for (i = 0; i < 8; i++) {     /* 16 hexadecimal digits make 8 characters  */
          k = i*2+1;
          c = activation_code[k-1];
          c = c > '9' ? c-LETTER_OFFSET : c-'0';
          packed[i] = c<<4;
          c = activation_code[k];
          c = c > '9' ? c-LETTER_OFFSET : c-'0';
          packed[i] = packed[i]|c;
     }
     for (i = 0; i < 8; i++) {
          license[i] = packed[i]^bturno[i]^scramble[i];
     }
     license[8] = 0;
     for (i = 0; i < 8; i++) {
          check[i] = packed[i]^license[i]^scramble[i];
     }
     check[8] = 0;
     /* Original: this can never fail. check[] is made with license[], and so is always bturno[] again. */
     registration_level = CODE_MATCHES;
     for (i = 0; i < 8; i++) {
          if (bturno[i] != check[i]) {
               registration_level = UNREGISTERED;
          }
     }
     strcpy(date, ncdate(now));
     if (registration_level == CODE_MATCHES) {
          if (sameas(full, license)) {
               registration_level = REGISTERED;
               licensed_channels = 256;
               shocst(spr("Space Wumpus V%sR-256", release),
                      "Space Wumpus V%s-256 User Tech help [706] 737-2235", release);
          }
          else {
               registration_level = UNREGISTERED;
          }
          if (registration_level != REGISTERED) {
               if (sameas(small, license)) {
                    registration_level = REGISTERED;
                    licensed_channels = 4;
                    shocst(spr("Space Wumpus V%sR-4", release),
                           "Space Wumpus V%s-4 User Tech help [706] 737-2235", release);
               }
               else {
                    registration_level = UNREGISTERED;
               }
          }
          if (registration_level != REGISTERED) {
               /* A demo code holds two months with their years, and works in those. */
               digits[0] = date[0];
               digits[1] = date[1];
               digits[2] = 0;
               month = atol(digits);
               digits[0] = date[6];
               digits[1] = date[7];
               digits[2] = 0;
               year = atol(digits);
               digits[0] = license[0];
               digits[1] = license[1];
               digits[2] = 0;
               month1 = atol(digits);
               digits[0] = license[2];
               digits[1] = license[3];
               digits[2] = 0;
               year1 = atol(digits);
               digits[0] = license[4];
               digits[1] = license[5];
               digits[2] = 0;
               month2 = atol(digits);
               digits[0] = license[6];
               digits[1] = license[7];
               digits[2] = 0;
               year2 = atol(digits);
               if ((month == month1 || month == month2) && (year == year1 || year == year2)) {
                    registration_level = REGISTERED;
                    shocst(spr("Space Wumpus V%sD-10", release),
                           "Space Wumpus V%s-Demo Tech help [706] 737-2235", release);
                    licensed_channels = 10;
               }
               else {
                    registration_level = UNREGISTERED;
               }
          }
     }
     else {
          registration_level = UNREGISTERED;
     }
     if (registration_level == UNREGISTERED) {
          shocst(spr("Space Wumpus V%sD- Chn 0 Demo", release),
                 "Space Wumpus V%s Chn 0 Demo Tech help [706] 737-2235", release);
          shocst(" Tech Support: [706] 737-2235", "");
          shocst("   For a KEY call toll free", "");
          shocst("        1 800 688-7049", "");
          shocst("Anywhere in the USA, or CANADA", "");
          licensed_channels = 1;
     }
}

/* Send a marked screen update without appending the usual prompt. */
int pass_screen_message(void)
{
     int done = 0;
     char *mark;

     mark = strchr(prfbuf, SCREEN_MARK);
     if (mark != NULL) {
          *mark = ' ';
          btuxmn(othusn, prfbuf);
          done = 1;
     }
     return(done);
}

/* Position the ANSI cursor at a column and row of the display. */
void move_cursor(int column, int row)
{
     char sequence[16]; /* ANSI cursor-position sequence. */

     strcpy(sequence, spr("\33[%d;%dH", row, column));
     prf(sequence);
}

/* Test whether the current player's score qualifies for the ranking. */
int made_top_ten(void)             /* call only if better than the last one    */
{
     unsigned i;
     int made;
     unsigned long listed; /* Numeric score parsed from a ranking entry. */

     for (i = 0; i < TOP_TEN; i++) {
          if (sameas(top_ten[i].userid, account->userid)) {
               break;
          }
     }
     made = 1;
     if (i < TOP_TEN) {
          listed = atol(top_ten[i].score);
          if (session->score > listed) {
               made = 1;
          }
          else {
               made = 0;
          }
     }
     return(made);
}

/* Insert the current player's score into the ranking and mark it for saving. */
void add_to_top_ten(void)
{
     int i, j;

     stzcpy(top_ten[TOP_TEN].userid, "nobody yet", UIDSIZ);
     stzcpy(top_ten[TOP_TEN].score, "0", NUMBER_SIZE);
     for (i = 0; i < TOP_TEN; i++) {
          if (sameas(top_ten[i].userid, account->userid)) {
               break;
          }
     }
     if (i < TOP_TEN) {
          for ( ; i < TOP_TEN; i++) {
               top_ten[i] = top_ten[i+1];
          }
     }
     for (i = 0; i < TOP_TEN; i++) {
          if (atol(top_ten[i].score) < session->score) {
               break;
          }
     }
     if (i < TOP_TEN) {
          for (j = TOP_TEN; j > i; j--) {
               top_ten[j] = top_ten[j-1];
          }
          stzcpy(top_ten[i].userid, account->userid, UIDSIZ);
          stzcpy(top_ten[i].score, l2as(session->score), NUMBER_SIZE);
          stzcpy(top_ten[i].games, l2as(session->games), NUMBER_SIZE);
     }
     top_ten_changed = 1;          /* Original: the test is for 'y'            */
}

/* Write changed high scores to the top-ten database. */
void save_top_ten(void)
{
     int i;

     if (top_ten_changed == 'y') {
          setbtv(top_ten_file);
          slobtv(&top_ten[TOP_TEN]);
          updbtv(&top_ten[0]);
          for (i = 1; i < TOP_TEN; i++) {
               snxbtv(&top_ten[TOP_TEN]);
               updbtv(&top_ten[i]);
          }
          rstbtv();
          top_ten_changed = 'n';
     }
}

/* Save changed high scores and schedule the next save. */
void save_top_ten_timer(void)
{
     save_top_ten();
     rtkick(save_delay, save_top_ten_timer);
}

/* Print the ranking to the caller in the lounge. */
void show_top_ten(void)
{
     int i;

     setmbk(messages);
     prfmsg(TOPTEN);
     prf("\n");
     for (i = 0; i < TOP_TEN; i++) {
          prfmsg(TTENLINE, top_ten[i].userid, top_ten[i].score, top_ten[i].games);
     }
     outprf(usrnum);
     rstmbk();
}

/* Write the current player's totals to the player database. */
void save_player(void)
{
     char number[10];

     if (session->changed == 'y') {
          setbtv(player_file);
          if (session->is_new == 'n') {
               geqbtv(record, account->userid, 0);
          }
          stzcpy(record->userid, account->userid, UIDSIZ);
          stzcpy(record->score, l2as(session->score), NUMBER_SIZE);
          stzcpy(record->games, itoa(session->games, number, 10), NUMBER_SIZE);
          stzcpy(record->alias, session->alias, ALIAS_SIZE);
          if (session->is_new == 'y') {
               insbtv(record);
               session->is_new = 'n';
          }
          else {
               updbtv(record);
          }
          outprf(usrnum);
          rstbtv();
     }
}

/* List the callers currently in the lounge. */
void list_users(void)
{
     int i;

     for (i = 0; i < MAX_CHANNELS; i++) {
          if (lounge[i] != NO_CHANNEL && lounge[i] != usrnum) {
               other = (struct session *)vdaoff(lounge[i]);
               prf("%s", other->alias);
               if (other->status == IN_LOUNGE || other->status == IN_QUEUE) {
                    prf(" is in the lounge.\n");
               }
               else {
                    prf(" is currently engaged in combat.\n");
               }
          }
     }
     prf("%s is lounging around.\n", session->alias);
}

/* Broadcast buffered output to the other callers in the lounge. */
void tell_lounge(void)             /* send prfbuf to the others in the lounge  */
{
     int i;

     for (i = 0; i < MAX_CHANNELS; i++) {
          if (lounge[i] != NO_CHANNEL && lounge[i] != usrnum) {
               other = (struct session *)vdaoff(lounge[i]);
               if (other->status == IN_LOUNGE || other->status == IN_QUEUE) {
                    outprf(lounge[i]);
               }
          }
     }
     clrprf();
}

/* Load the caller's score and ship name from the player database. */
void load_player(void)
{
     setbtv(player_file);
     session->is_new = 'y';
     session->status = IN_LOUNGE;
     session->changed = 'n';
     session->games = 0;
     session->score = 0;
     stzcpy(session->alias, account->userid, ALIAS_SIZE);
     stzcpy(record->userid, account->userid, UIDSIZ);
     if (acqbtv(record, account->userid, 0) == 1) {
          session->is_new = 'n';
          session->score = atol(record->score);
          session->games = atol(record->games);
          stzcpy(session->alias, record->alias, ALIAS_SIZE);
     }
     rstbtv();
}

/* Remove the caller's ship from a game that is waiting to start. */
void leave_queue(void)
{
     if (session->status == IN_QUEUE) {
          if (games[session->game].ships[session->slot].kind == SHIP_HUMAN
           && games[session->game].ships[session->slot].channel == usrnum) {
               games[session->game].ships[session->slot].kind = SHIP_NONE;
               session->status = IN_LOUNGE;
          }
     }
}

/* Remove the caller from the lounge roster. */
void leave_lounge(void)
{
     int i;

     for (i = 0; i < MAX_CHANNELS; i++) {
          if (lounge[i] == usrnum) {
               lounge[i] = NO_CHANNEL;
          }
     }
}

/* Claim an empty ship slot and initialize it for a human pilot or a robot. */
void take_ship(int game, int slot, int kind)
{
     if (games[game].ships[slot].kind == SHIP_NONE) {
          games[game].ships[slot].alive = 1;
          games[game].ships[slot].kind = kind;
          if (kind == SHIP_ROBOT) {
               stzcpy(games[game].ships[slot].name, robot_names[next_robot_name], ALIAS_SIZE);
               next_robot_name++;
               games[game].ships[slot].channel = NO_CHANNEL;
          }
          else {
               stzcpy(games[game].ships[slot].name, session->alias, ALIAS_SIZE);
               games[game].ships[slot].channel = usrnum;
          }
     }
     else if (kind == SHIP_HUMAN) {
          session->status = IN_LOUNGE;
          prf("Error in Assign Human. Play Terminated\n");
          outprf(usrnum);
     }
}

/* Assign the current caller to a free ship in the waiting game. */
void join_game(int game, int slot)
{
     session->game = game;
     session->slot = slot;
     session->status = IN_QUEUE;
     prf("You'll get slot %d in game %d\n", slot+1, game+1);
     outprf(usrnum);
     take_ship(game, slot, SHIP_HUMAN);
}

/* Prepare the game grid and begin the match. */
void start_game(int game)
{
     unsigned i, j, k;             /* i is also a flag and a grid position     */
     int channel_number;
     int humans = 0; /* Number of human pilots assigned to the new game. */

     next_robot_name = 0;
     for (i = 0; i < PLAYERS; i++) {
          if (games[game].ships[i].kind == SHIP_HUMAN && games[game].ships[i].alive == 1) {
               channel_number = games[game].ships[i].channel;
               humans = 1;
               starter = (struct session *)vdaoff(channel_number);
               starter->status = IN_GAME;
               starter->stage = STAGE_BEGIN;
               starter->slot = i;
               btutrg(channel_number, 1);        /* every key counts           */
               btuinj(channel_number, CYCLE);
               btuxnf(channel_number, 0, 0);
               btupbc(channel_number, 0);
               for (j = 0; j < DISPLAY_ROWS; j++) {
                    strcpy(starter->display[j], blank_row);
               }
          }
          else {
               take_ship(game, i, SHIP_ROBOT);
          }
          games[game].ships[i].score = 0;
          games[game].ships[i].alive = 1;
          games[game].ships[i].moved = 'n';
          games[game].ships[i].redraw = 'y';
     }
     if (!humans) {
          for (i = 0; i < PLAYERS; i++) {
               games[game].ships[i].kind = SHIP_NONE;
          }
          games[game].state = GAME_FREE;
     }
     else {
          games[game].ships_left = PLAYERS;
          for (i = 0; i < GRID_CELLS; i++) {
               games[game].grid[i] = ' ';
          }
          for (j = 0; j < PLAYERS; j++) {
               i = 1;
               while (i) {
                    games[game].ships[j].x = random(GRID_SIDE);
                    games[game].ships[j].y = random(GRID_SIDE);
                    i = 0;
                    for (k = 0; k < j; k++) {
                         if (games[game].ships[k].x == games[game].ships[j].x
                          && games[game].ships[k].y == games[game].ships[j].y) {
                              i = 1;
                              break;
                         }
                    }
               }
               i = games[game].ships[j].y*GRID_SIDE+games[game].ships[j].x;
               games[game].grid[i] = j+'A';
          }
          games[game].state = GAME_RUNNING;
          if (moving_robots == 'n') {
               rtkick(ROBOT_DELAY, move_robots);
               moving_robots = 'y';
          }
     }
}

/* Count down the waiting games and start those whose join period has ended. */
void count_down(void)
{
     unsigned i;
     int waiting = 0;

     for (i = 0; i < GAMES; i++) {
          if (games[i].state == GAME_WAITING) {
               games[i].seconds -= SECONDS_TO_START;
               waiting = 1;
               if (games[i].seconds == 0) {
                    start_game(i);
               }
          }
     }
     if (waiting == 1) {
          rtkick(SECONDS_TO_START, count_down);
     }
     else {
          counting_down = 'n';
     }
}

/* Notify lounge callers that a game is accepting players. */
void announce_game(void)
{
     if (games[chosen_game].state == GAME_FREE) {
          games[chosen_game].state = GAME_WAITING;
          games[chosen_game].seconds = SECONDS_TO_START;
          if (counting_down == 'n') {
               counting_down = 'y';
               rtkick(SECONDS_TO_START, count_down);
          }
          prf("Game %d will start in %d seconds. Type play %d to join\n\n:",
              chosen_game+1, games[chosen_game].seconds, chosen_game+1);
          tell_lounge();
     }
}

/* Remove any callers who have left the lounge and reschedule the check. */
void check_lounge(void)            /* drop users who are no longer here        */
{
     int i;
     int busy = 0;

     for (i = 0; i < MAX_CHANNELS; i++) {
          if (lounge[i] != NO_CHANNEL) {
               if (!instat(lounge_userids[i], module_number)) {
                    lounge[i] = NO_CHANNEL;
               }
               else {
                    busy = 1;
               }
          }
     }
     if (busy == 1) {
          rtkick(1, check_lounge);
     }
     else {
          checking_lounge = 'n';
     }
}

/* Handle ship naming, lounge chat and game requests from the caller. */
int lounge_input(void)
{
     int i, count, busy;
     int again;
     unsigned soonest; /* Shortest outstanding delay before a waiting game starts. */

     if (registration_level != UNREGISTERED || channel[usrnum] == 0) {
          again = 1;
          setmbk(messages);
          session = (struct session *)vdaptr;
          record = &session->record;
          account = uacoff(usrnum);
          if (empty_output == 0) {
               empty_output = btuoba(usrnum);
          }
          switch (usrptr->substt) {
          case SUB_ENTER:
               prfmsg(TITLO);
               lounge[usrnum] = usrnum;
               stzcpy(lounge_userids[usrnum], account->userid, UIDSIZ);
               load_player();
               prfmsg(GMORN);
               prf("%s\n", account->userid);
               prfmsg(ESHIP);
               prf("%s\n", session->alias);
               usrptr->substt = SUB_ALIAS;
               if (checking_lounge == 'n') {
                    checking_lounge = 'y';
                    rtkick(1, check_lounge);
               }
               break;
          case SUB_ALIAS:
               if (margc != 0) {
                    rstrin();
                    stzcpy(session->alias, input, ALIAS_SIZE);
                    stzcpy(record->alias, input, ALIAS_SIZE);
               }
               prf("<%s> has arrived.\n", session->alias);
               tell_lounge();
               if (session->is_new == 'n') {
                    prfmsg(WELCBK);
               }
               else {
                    prfmsg(WELCOM);
               }
               prf("\n:");
               usrptr->substt = SUB_LOUNGE;
               break;
          case SUB_LOUNGE:
               if (margc == 1 || margc == 2) {
                    if (sameas(margv[0], "x")) {
                         again = 0;
                         save_player();
                         if (session->changed == 'y') {
                              prfmsg(RSOON);
                         }
                         else {
                              prfmsg(TGABKS);
                         }
                         leave_lounge();
                         break;
                    }
                    if (sameas(margv[0], "?")) {
                         count = 0;
                         for (i = 0; i < GAMES; i++) {
                              if (games[i].state != GAME_FREE) {
                                   count++;
                              }
                         }
                         busy = 0;
                         for (i = 0; i < MAX_CHANNELS; i++) {
                              if (lounge[i] != NO_CHANNEL) {
                                   busy++;
                              }
                         }
                         prfmsg(HELP, top_ten[0].score, busy, count);
                         break;
                    }
                    if (sameas(margv[0], "help")) {
                         prfmsg(INST);
                         break;
                    }
                    if (sameas(margv[0], "hi") && margc == 1) {
                         show_top_ten();
                         prf("\n:");
                         break;
                    }
                    if (sameas(margv[0], "users")) {
                         list_users();
                         prf("\n:");
                         break;
                    }
                    if (sameas(margv[0], "abort")) {
                         if (session->status == IN_QUEUE) {
                              leave_queue();
                              prf("Removed you from game %d\n", session->game+1);
                         }
                         else {
                              prf("Not queued, command ignored.\n");
                         }
                         prf("\n:");
                         break;
                    }
                    if (sameas(margv[0], "score")) {
                         prf("Your score after %d games is %s\n", session->games, l2as(session->score));
                         prf("\n:");
                         break;
                    }
                    if (sameas(margv[0], "play")) {
                         if (margc > 1) {
                              chosen_game = atol(margv[1]);
                         }
                         else {
                              chosen_game = 0;
                         }
                         if (chosen_game > GAMES) {
                              prfmsg(BADNUM);
                              break;
                         }
                         if (chosen_game == 0) {
                              /* Original: soonest is never lowered, so this takes the last game that waits. */
                              soonest = 70;
                              count = GAMES;
                              for (i = 0; i < GAMES; i++) {
                                   if (games[i].state == GAME_WAITING && games[i].seconds < soonest) {
                                        count = i;
                                   }
                              }
                              if (count == GAMES) {
                                   for (i = 0; i < GAMES; i++) {
                                        if (games[i].state == GAME_FREE) {
                                             chosen_game = i;
                                             break;
                                        }
                                   }
                                   if (i == GAMES) {
                                        prfmsg(ALLACT);
                                        break;
                                   }
                              }
                              else {
                                   chosen_game = count;
                              }
                         }
                         else {
                              chosen_game--;
                              if (games[chosen_game].state != GAME_WAITING
                               && games[chosen_game].state != GAME_FREE) {
                                   prfmsg(GBUSY);
                                   break;
                              }
                         }
                         if (session->status == IN_QUEUE) {
                              leave_queue();
                         }
                         for (i = 0; i < PLAYERS; i++) {
                              if (games[chosen_game].ships[i].kind == SHIP_NONE) {
                                   break;
                              }
                         }
                         if (i == PLAYERS) {
                              prfmsg(GMFULL);
                              break;
                         }
                         announce_game();
                         join_game(chosen_game, i);
                         prfmsg(UMARK);
                         break;
                    }
               }
               rstrin();
               clrprf();
               prf("<%s> %s \n:", session->alias, input);
               tell_lounge();
               prf("--Message Sent--\n:");
               break;
          default:
               prf("unknown state %d\n", usrptr->substt);
          }
          rstmbk();
          outprf(usrnum);
     }
     else {
          prf("Sorry, Space Wumpus Demo has expired.  Tell the SYSOP you miss it!");
          outprf(usrnum);
          return(0);
     }
     return(again);
}

/* Shows text[] in the message window of a ship's player. SCREEN_MARK makes the BBS call pass_screen_message(). */
void tell_ship(int game, int slot, char *color)
{
     int sent;
     char line[200];

     if (session->starting == 1) {
          strcpy(line, "\33[14;1H\33[0m\33[1;47m█\33[0m██\33[1;30m█\33[0m");
     }
     else {
          strcpy(line, "\33[0m\n\33[1;47m█\33[0m██\33[1;30m█\33[0m");
     }
     strcat(text, "Ω");
     while (strlen(text) < TEXT_WIDTH) {
          strcat(text, " ");
     }
     strcat(line, color);
     strcat(line, text);
     strcat(line, "\33[0m\33[1;47m█\33[0m██\33[1;30m█\33[0m");
     setmbk(messages);
     if (games[game].ships[slot].kind == SHIP_HUMAN
      && (games[game].ships[slot].alive == 1
       || (games[game].ships[slot].alive == 0 && games[game].ships[slot].channel == usrnum))) {
          clrprf();
          prf(line);
          othusn = games[game].ships[slot].channel;
          sent = injoth();
          if (sent != 1) {
               prf("newsjoth failed\n");
               outprf(usrnum);
          }
     }
     rstmbk();
}

/* Broadcast buffered output to the human pilots in a game. */
void tell_game(int game, char *color)
{
     int i;

     for (i = 0; i < PLAYERS; i++) {
          tell_ship(game, i, color);
     }
}

/* Move one ship on the wrapping grid and resolve any collision. */
void move_ship(int game, int slot, char key)
{
     int target, i;
     int humans;                   /* also counts through the ships at the end */

     games[game].grid[games[game].ships[slot].y*GRID_SIDE+games[game].ships[slot].x] = ' ';
     if (key > 6) {                /* the keys are those of the number pad     */
          games[game].ships[slot].y--;
     }
     else if (key < 4) {           /* Original: any key that is not a digit moves up */
          games[game].ships[slot].y++;
     }
     if (key == 1 || key == 4 || key == 7) {
          games[game].ships[slot].x--;
     }
     else if (key == 9 || key == 6 || key == 3) {
          games[game].ships[slot].x++;
     }
     if (games[game].ships[slot].x < 0) {
          games[game].ships[slot].x = GRID_LAST;
     }
     else if (games[game].ships[slot].x > GRID_LAST) {
          games[game].ships[slot].x = 0;
     }
     if (games[game].ships[slot].y < 0) {
          games[game].ships[slot].y = GRID_LAST;
     }
     else if (games[game].ships[slot].y > GRID_LAST) {
          games[game].ships[slot].y = 0;
     }
     if ((target = games[game].grid[games[game].ships[slot].y*GRID_SIDE+games[game].ships[slot].x]) != ' ') {
          target -= 'A';
          sprintf(text, "The %s has destroyed the %s!",
                  games[game].ships[slot].name, games[game].ships[target].name);
          tell_ship(game, slot, green);
          games[game].ships[target].alive = 0;
          sprintf(text, "The %s has destroyed the %s! You have died well.",
                  games[game].ships[slot].name, games[game].ships[target].name);
          tell_ship(game, target, red);
          sprintf(text, "Press Return for lounge");
          tell_ship(game, target, red);
          sprintf(text, "The %s has destroyed the %s!",
                  games[game].ships[slot].name, games[game].ships[target].name);
          for (i = 0; i < PLAYERS; i++) {
               if (i != target && i != slot) {
                    tell_ship(game, i, green);
               }
          }
          games[game].ships[slot].score++;
          if (games[game].ships[slot].score > games[game].best_score) {
               games[game].best_score = games[game].ships[slot].score;
          }
          games[game].grid[games[game].ships[target].y*GRID_SIDE+games[game].ships[target].x] = ' ';
          games[game].ships_left = 0;
          humans = 0;
          for (target = 0; target < PLAYERS; target++) {
               if (games[game].ships[target].alive == 1) {
                    games[game].ships_left++;
               }
               if (games[game].ships[target].alive == 1 && games[game].ships[target].kind == SHIP_HUMAN) {
                    humans++;
               }
          }
          for (i = 0; i < PLAYERS; i++) {
               games[game].ships[i].redraw = 'y';
          }
          if (games[game].ships_left == 1 || humans == 0) {
               sprintf(text, "All Right! The %s has won the battle!", games[game].ships[slot].name);
               tell_ship(game, slot, blue);
               sprintf(text, "Press Return for lounge");
               tell_ship(game, slot, blue);
               if (games[game].ships[slot].kind == SHIP_HUMAN) {
                    prf("\33[s\33[1;24r");
                    outprf(usrnum);
                    move_cursor(4, 3);
                    prfmsg(CUP);
                    outprf(usrnum);
                    prf("\33[14;22r\33[u");
                    outprf(usrnum);
                    session->stage = STAGE_OVER;
               }
               games[game].state = GAME_FREE;
               for (humans = 0; humans < PLAYERS; humans++) {
                    games[game].ships[humans].kind = SHIP_NONE;
               }
          }
     }
     games[game].grid[games[game].ships[slot].y*GRID_SIDE+games[game].ships[slot].x] = slot+'A';
}

/* Advance robot ships and schedule their next move. */
void move_robots(void)
{
     unsigned i, j;
     int robots = 0; /* Number of robot ships found in the active games. */

     for (i = 0; i < GAMES; i++) {
          if (games[i].state == GAME_RUNNING) {
               for (j = 0; j < PLAYERS; j++) {
                    if (games[i].ships[j].kind == SHIP_ROBOT && games[i].ships[j].alive == 1) {
                         move_ship(i, j, random(10));
                         if (games[i].ships[j].kind == SHIP_ROBOT && games[i].ships[j].alive == 1) {
                              robots = 1;
                         }
                    }
               }
          }
     }
     if (robots == 1) {
          rtkick(ROBOT_DELAY, move_robots);
     }
     else {
          moving_robots = 'n';
     }
}

/* Paint the current player's view of the grid and status area. */
void draw_screen(void)             /* the scores, and the squares around the ship */
{
     int dx, dy, y, cell;
     int row = 3; /* Screen row where the visible grid begins. */
     int x;
     char square[80]; /* Formatted text for a visible grid square. */

     prf("\33[s\33[1;24r\33[1;1m");
     move_cursor(72, 11);
     prf("%s%3d", red, games[view_game].best_score);
     move_cursor(73, 3);
     prf("%s%2d", red, games[view_game].ships[view_slot].score);
     move_cursor(73, 7);
     prf("%s%2d", red, games[view_game].ships_left-1);
     for (dy = -VIEW; dy < VIEW+1; dy++) {
          y = games[view_game].ships[view_slot].y+dy;
          if (y < 0) {
               y += GRID_SIDE;
          }
          else if (y > GRID_LAST) {
               y -= GRID_SIDE;
          }
          view_line[0] = 0;
          for (dx = -VIEW; dx < VIEW+1; dx++) {
               x = games[view_game].ships[view_slot].x+dx;
               if (x < 0) {
                    x += GRID_SIDE;
               }
               else if (x > GRID_LAST) {
                    x -= GRID_SIDE;
               }
               cell = games[view_game].grid[y*GRID_SIDE+x];
               if (cell > ' ') {
                    if (dy == -VIEW || dy == VIEW || dx == -VIEW || dx == VIEW) {
                         strcat(view_line, yellow);
                    }
                    else if (dy == 0 && dx == 0) {
                         strcat(view_line, white);
                    }
                    else {
                         strcat(view_line, red);
                    }
               }
               sprintf(square, "%c %s│ ", cell, green);
               strcat(view_line, square);
          }
          view_line[strlen(view_line)-3-strlen(green)] = 0;      /* no bar after the last square */
          move_cursor(6, row);
          prf("%s", view_line);
          row += 2;
     }
     prf("\33[14;22r\33[u");
     outprf(usrnum);
}

/* Advance the current caller's display or handle the end of the match. */
void game_status(void)
{
     char key;

     setmbk(messages);
     session = (struct session *)vdaptr;
     view_game = session->game;
     view_slot = session->slot;
     if (status == CYCLE && session->status == IN_GAME) {
          switch (session->stage) {
          case STAGE_BEGIN:
               prfmsg(PLSCR);
               outprf(usrnum);
               session->starting = 1;
               prf("\33[14;21H\33[14;22r");
               outprf(usrnum);
               sprintf(text, "The %s is in position.", session->alias);
               tell_ship(view_game, view_slot, green);
               draw_screen();
               session->stage = STAGE_PLAY;
               btuinj(usrnum, CYCLE);
               session->starting = 0;
               break;
          case STAGE_PLAY:
               if (games[view_game].ships[view_slot].alive == 0) {
                    btucli(usrnum);
                    session->stage = STAGE_OVER;
                    prf("\33[s\33[1;24r");
                    outprf(usrnum);
                    move_cursor(4, 3);
                    prfmsg(RIP);
                    outprf(usrnum);
                    prf("\33[14;22r\33[u");
                    outprf(usrnum);
               }
               else if (btuica(usrnum, keys, 1) > 0) {
                    key = keys[0];
                    if (keys[0] == ' ') {
                         games[view_game].ships[view_slot].alive = 0;
                         sprintf(text, "The %s runs from battle like a frightened little girl!", session->alias);
                         tell_game(view_game, yellow);
                         session->stage = STAGE_OVER;
                    }
                    else {
                         key -= '0';
                         move_ship(view_game, view_slot, key);
                    }
                    btucli(usrnum);
               }
               if (session->stage == STAGE_OVER) {
                    sprintf(text, "Press Return for lounge");
                    tell_ship(view_game, view_slot, red);
               }
               if (btuoba(usrnum) > empty_output-1 && session->stage != STAGE_OVER) {
                    draw_screen();
               }
               btuinj(usrnum, CYCLE);
               break;
          case STAGE_OVER:
               if (btuica(usrnum, keys, 3) > 0) {
                    if (keys[0] == LINEFEED_KEY || keys[0] == ENTER_KEY) {
                         btucli(usrnum);
                         sprintf(text, "Heading for the lounge");
                         tell_ship(session->game, session->slot, red);
                         prf("\33[1;24r");
                         outprf(usrnum);
                         usrptr->substt = SUB_LOUNGE;
                         session->status = IN_LOUNGE;
                         session->changed = 'y';
                         games[view_game].ships[view_slot].alive = 0;
                         games[view_game].ships[view_slot].kind = SHIP_NONE;
                         session->score += games[view_game].ships[view_slot].score;
                         session->games++;
                         move_cursor(1, 22);
                         prf("%s\n\n\n", white);
                         outprf(usrnum);
                         if (atol(top_ten[TOP_TEN-1].score) < session->score && made_top_ten()) {
                              add_to_top_ten();
                              prfmsg(INTOP);
                              outprf(usrnum);
                         }
                         prf("\n:");
                         outprf(usrnum);
                         btucli(usrnum);
                         prf("<%s> has returned.\n", session->alias);
                         tell_lounge();
                         btutrg(usrnum, 0);
                         btuxnf(usrnum, 0, 22);
                         btupbc(usrnum, 20);
                         dfsthn();
                         return;             /* Original: without rstmbk()     */
                    }
                    btucli(usrnum);
               }
               btuinj(usrnum, CYCLE);
               break;
          }
     }
     else {
          dfsthn();
     }
     rstmbk();
}

/* Remove the disconnected caller from the lounge or game. */
void wumpus_hangup(void)
{
     setmbk(messages);
     if (usrptr->state == module_number) {
          prf("\33[1;24r");
          outprf(usrnum);
          leave_lounge();
          save_player();
     }
     rstmbk();
}

/* Flush score changes and close the game's databases at shutdown. */
void wumpus_shutdown(void)
{
     top_ten_changed = 'y';
     save_top_ten();
     clsbtv(player_file);
     clsbtv(top_ten_file);
     clsmsg(messages);
     shocst("Space Wumpus! Ended", "Termination Complete for Space Wumpus.");
}

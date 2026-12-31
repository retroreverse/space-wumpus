/* WUMPUS.H: records and constants of Space Wumpus. Names and comments are ours. */

#define MAX_CHANNELS     256       /* channels the lounge keeps track of       */
#define NO_CHANNEL       500       /* marks a free lounge entry, or a robot    */
#define GAMES            10        /* games that can run at the same time      */
#define PLAYERS          26        /* ships in a game, letters A to Z          */
#define GRID_SIDE        16        /* the playing field is square, and wraps   */
#define GRID_CELLS       (GRID_SIDE*GRID_SIDE)
#define GRID_LAST        (GRID_SIDE-1)
#define TOP_TEN          10
#define ALIAS_SIZE       60
#define NUMBER_SIZE      8         /* a number stored as text                  */
#define TEXT_WIDTH       71        /* message lines are padded to this width   */
#define DISPLAY_ROWS     8
#define DISPLAY_WIDTH    70
#define VIEW             2         /* squares seen on each side of the ship    */

#define SECONDS_TO_START 5         /* time for others to join a new game       */
#define ROBOT_DELAY      2         /* seconds between moves of the robots      */
#define SAVE_DELAY       7200      /* seconds between saves of the top ten     */

#define ENTER_KEY        13
#define LINEFEED_KEY     10
#define SCREEN_MARK      'Ω'       /* in a message: send it without a prompt   */

/* usrptr->substt */
#define SUB_ENTER        0         /* just came in from the menu               */
#define SUB_ALIAS        4         /* answers with a ship name                 */
#define SUB_LOUNGE       5         /* in the lounge                            */

/* session.status */
#define IN_LOUNGE        0
#define IN_QUEUE         1         /* joined a game that has not started       */
#define IN_GAME          2

/* session.stage: what the status routine does next during a game */
#define STAGE_BEGIN      0
#define STAGE_PLAY       1
#define STAGE_OVER       4         /* waits for Return                         */

/* game.state */
#define GAME_FREE        0
#define GAME_WAITING     1
#define GAME_RUNNING     2

/* ship.kind */
#define SHIP_NONE        0
#define SHIP_ROBOT       1
#define SHIP_HUMAN       2

/* registration_level */
#define UNREGISTERED     0
#define REGISTERED       3
#define CODE_MATCHES     4

struct player_record {             /* GWWSWPLY.DAT, GWWSWHI.DAT (106 bytes)    */
     char userid[UIDSIZ]; /* +0x00 BBS user ID used as the record key. */
     char score[NUMBER_SIZE]; /* +0x1E Lifetime kills stored as decimal text. */
     char games[NUMBER_SIZE]; /* +0x26 Games played stored as decimal text. */
     char alias[ALIAS_SIZE]; /* +0x2E Ship name saved with the player's totals. */
};

struct session {                   /* volatile data of a user in the module    */
     char changed;                 /*   'y': score to be saved                 */
     char is_new;                  /*   'y': no record in the player file yet  */
     char alias[ALIAS_SIZE]; /* Ship name used in the current session. */
     unsigned games;               /*   games played                           */
     int game;                     /*   game and ship of a user in a game      */
     int status; /* Lounge, queued or playing state of the caller. */
     int slot; /* Index of the caller's ship within the game. */
     int starting;                 /*   1: first message after the screen      */
     unsigned long score; /* Lifetime score kept in numeric form while connected. */
     int stage; /* Next action for the caller's in-game status callback. */
     char display[DISPLAY_ROWS][DISPLAY_WIDTH]; /* Rows of cached screen text. */
     struct player_record record; /* Backing database record for the caller. */
};

struct ship {
     char name[ALIAS_SIZE]; /* Name presented to the other pilots. */
     int x; /* Column on the wrapping game grid. */
     int y; /* Row on the wrapping game grid. */
     int alive; /* Whether the ship is still in play. */
     unsigned score;               /*   ships destroyed in this game           */
     int channel;                  /*   user number, NO_CHANNEL for a robot    */
     int kind; /* Empty, robot or human ship slot. */
     char moved;                   /*   set, but never read                    */
     char redraw;                  /*   set, but never read                    */
};

struct game {
     int state; /* Free, waiting or running state of the game. */
     unsigned seconds;             /*   until the start                        */
     unsigned best_score; /* Highest kill total reached in this game. */
     int ships_left; /* Number of ships still alive. */
     int grid[GRID_CELLS];         /*   ' ' or the letter of a ship            */
     struct ship ships[PLAYERS]; /* Ship slots corresponding to map markers A through Z. */
};

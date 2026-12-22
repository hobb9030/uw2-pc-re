/* uw2_tavern.h — tavern gambling: Black Jack and poker dice.
 *
 * Behavioural specification: `daikoukai2-starter-godot001/src/tavern_game.gd`
 * (pure logic) and `game-details/buildings.md` §Gamble (original rules).
 * This is a headless core without SDL/text: the caller draws the interface,
 * and money is read and written directly in the save slot (`+0x060A`, 32 bits).
 *
 * All stakes and payouts are in gold coins; stake range 10..min(500,
 * gold). The game does not change Luck/Fame/time/loyalty. */
#ifndef UW2_TAVERN_H_INCLUDED
#define UW2_TAVERN_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#define UW2_TG_MINIMUM        10u
#define UW2_TG_MAXIMUM        500u
#define UW2_TG_SUIT_SIZE      13u
#define UW2_TG_DECK_SIZE      52u
#define UW2_TG_CARD_LIMIT     7u
#define UW2_TG_DEALER_LIMIT   6u
#define UW2_TG_TARGET         21u
#define UW2_TG_DICE           5u
#define UW2_TG_SIDES          6u
#define UW2_TG_ROLLS          3u
#define UW2_TG_PLAYER         2u
#define UW2_TG_SEATS          3u
#define UW2_TG_OFS_GOLD       0x060Au
#define UW2_TG_GOLD_MAX       600000000u

/* Game selected in the Gamble menu. */
#define UW2_TG_BLACKJACK      0u
#define UW2_TG_DICE_GAME      1u

/* Phases exactly as in starter-tavern_game.gd; the game selection menu belongs to the interface. */
#define UW2_TG_INVITATION     0u
#define UW2_TG_BET            1u
#define UW2_TG_RAISE          2u
#define UW2_TG_CARDS          3u
#define UW2_TG_ROLL           4u
#define UW2_TG_RESULT         5u

/* MESSAGE.DAT message numbers (>=1000 — MESSAGE2.DAT minus 1000). */
#define UW2_TG_MSG_GOLD_PIECES   959u
#define UW2_TG_MSG_GOLD_INGOTS   960u
#define UW2_TG_MSG_BET           962u
#define UW2_TG_MSG_BET_LOW       963u
#define UW2_TG_MSG_BET_HIGH      964u
#define UW2_TG_MSG_BET_OK        965u
#define UW2_TG_MSG_BJ_SPADES     966u
#define UW2_TG_MSG_BJ_FACE       967u
#define UW2_TG_MSG_BJ_WIN        968u
#define UW2_TG_MSG_BJ_SEVENS     969u
#define UW2_TG_MSG_BJ_SEQUENCE   970u
#define UW2_TG_MSG_BJ_FIVE       971u
#define UW2_TG_MSG_BJ_LOSE_SPADES 972u
#define UW2_TG_MSG_BJ_LOSE_FACE  973u
#define UW2_TG_MSG_BJ_LOSE       974u
#define UW2_TG_MSG_BJ_LOSE_SEVENS 975u
#define UW2_TG_MSG_BJ_LOSE_SEQ   976u
#define UW2_TG_MSG_BJ_LOSE_FIVE  977u
#define UW2_TG_MSG_TOTAL         978u
#define UW2_TG_MSG_BJ_OPEN       979u
#define UW2_TG_MSG_BJ_LOST       980u
#define UW2_TG_MSG_BJ_AGAIN      981u
#define UW2_TG_MSG_BJ_LEAVE_WIN  982u
#define UW2_TG_MSG_BJ_LEAVE_LOSE 983u
#define UW2_TG_MSG_DICE_FINAL    984u
#define UW2_TG_MSG_RAISE         985u
#define UW2_TG_MSG_RAISE_OK      986u
#define UW2_TG_MSG_RAISE_NEW     988u
#define UW2_TG_MSG_RAISE_MID     989u
#define UW2_TG_MSG_RAISE_NO      991u
#define UW2_TG_MSG_DICE_BET      993u
#define UW2_TG_MSG_STAKES        995u
#define UW2_TG_MSG_STAKES_N      996u
#define UW2_TG_MSG_DICE_WIN      997u
#define UW2_TG_MSG_DICE_LOSE     998u
#define UW2_TG_MSG_DICE_TIE      999u
#define UW2_TG_MSG_DICE_SPLIT    1000u
#define UW2_TG_MSG_DICE_OPEN     1001u
#define UW2_TG_MSG_DICE_OPEN2    1002u
#define UW2_TG_MSG_DICE_LOST     1004u
#define UW2_TG_MSG_DICE_AGAIN    1005u
#define UW2_TG_MSG_DICE_LEAVE_WIN 1006u
#define UW2_TG_MSG_DICE_LEAVE_WIN2 1007u
#define UW2_TG_MSG_DICE_LEAVE_LOSE 1008u
#define UW2_TG_MSG_DICE_LEAVE_LOSE2 1009u
#define UW2_TG_MSG_NO_GOLD       1010u

typedef struct {
    uint8_t *slot;             /* save slot; NULL — test only, without money */
    uint32_t *rng;             /* caller's PRNG (the same as the tavern's) */
    unsigned game;             /* UW2_TG_BLACKJACK / UW2_TG_DICE_GAME */
    unsigned phase;            /* UW2_TG_* */
    uint32_t starting_cash;    /* gold on entering the game (for goodbye) */
    uint32_t before;           /* gold before the current deal */
    unsigned stake;
    unsigned proposal;
    unsigned speech;           /* number of the current message */
    uint8_t deck[UW2_TG_DECK_SIZE];
    uint8_t player[UW2_TG_CARD_LIMIT];
    unsigned player_n;
    uint8_t dealer[UW2_TG_DEALER_LIMIT];
    unsigned dealer_n;
    uint8_t hands[UW2_TG_SEATS][UW2_TG_DICE];
    unsigned held_mask;        /* bit i — current (sorted) die i is held */
    unsigned rolls;
    unsigned first;            /* who opens the dice round: 0, 1 or 2 */
    unsigned speaker;          /* speaker selection in dice (UI only) */
} uw2_tg_state;

/* Start a game session (INVITATION phase). slot/rng must outlive tg. */
void uw2_tg_init(uw2_tg_state *tg, uint8_t *slot, uint32_t *rng,
                 unsigned game);

/* Money in the slot and maximum stake 10..500. */
uint32_t uw2_tg_gold(const uw2_tg_state *tg);
unsigned uw2_tg_maximum(const uw2_tg_state *tg);

/* INVITATION/RESULT -> BET. Returns 1 on success. */
int uw2_tg_start(uw2_tg_state *tg);
/* BET: stake amount. In Black Jack the stake is deducted immediately. */
int uw2_tg_bet(uw2_tg_state *tg, unsigned amount);
/* RAISE: accept/reject the opponent's offer. */
int uw2_tg_answer(uw2_tg_state *tg, int accept);
/* CARDS: take a card / stand. */
int uw2_tg_hit(uw2_tg_state *tg);
int uw2_tg_stand(uw2_tg_state *tg);
/* ROLL: hold the dice from keep_mask and roll the rest; 0x1F — settle at once. */
int uw2_tg_roll(uw2_tg_state *tg, unsigned keep_mask);
/* ROLL: finish the turn early and settle the stakes. */
int uw2_tg_settle(uw2_tg_state *tg);
/* INVITATION/RESULT -> new deal (same as uw2_tg_start). */
int uw2_tg_again(uw2_tg_state *tg);

/* Pure rules (available to the interface and tests). */
unsigned uw2_tg_total(const uint8_t *hand, unsigned n);
/* Returns the net win multiplier (1..5) and the player's message number. */
unsigned uw2_tg_award(const uint8_t *hand, unsigned n, unsigned points,
                      unsigned *message);
/* Score five dice: [pairs, three of a kind/highest pair, second pair]. */
void uw2_tg_score(const uint8_t *dice, unsigned n, unsigned out[3]);
/* Find the winners; returns the number of indices in out (0..2). */
unsigned uw2_tg_winners(const uint8_t hands[UW2_TG_SEATS][UW2_TG_DICE],
                        unsigned out[UW2_TG_SEATS]);

/* Exit messages: 0 — empty, 1 — msg1, 2 — msg1+msg2. */
unsigned uw2_tg_goodbye(const uw2_tg_state *tg, unsigned *msg1, unsigned *msg2);

#endif /* UW2_TAVERN_H_INCLUDED */

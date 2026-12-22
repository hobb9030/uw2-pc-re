/* uw2_nbwithdraw.h - sailors withdrawing by Loyalty in naval battle
 * (`naval-battle.md` §Mates who withdraw, `sailors.md` §Mate loyalty).
 *
 * [D] doc-first: battle start (`0x14C3E`) and loss after escape/surrender (codes 3/9,
 * `0x15D3A`) with the sailor's dismissal (`0x13EE5`). The other release/addresses were not
 * verified byte-for-byte against our MAIN.EXE — behavior follows the documentation.
 */
#ifndef UW2_NBWITHDRAW_H_INCLUDED
#define UW2_NBWITHDRAW_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_nbattle.h"

#define UW2_NBW_MSG_WITHDRAW0  787u  /* 787..790: captain's lines       */
#define UW2_NBW_MSG_LOST       791u  /* «I don't see %s's ship…»          */
#define UW2_NBW_LOYALTY_LIMIT  40u   /* strictly below — leaves             */
#define UW2_NBW_STRENGTH_GAP   20u   /* enemy stronger by at least 20        */
#define UW2_NBW_SAILOR_LOYALTY  0x23u
#define UW2_NBW_SAILOR_FLEET    0x24u
#define UW2_NBW_SAILOR_PORT     0x25u
#define UW2_NBW_SAILOR_DUTY     0x26u
#define UW2_NBW_SAILOR_PERS     0x27u
#define UW2_NBW_ROSTER_OFS      0x1D85u
#define UW2_NBW_ROSTER_N        30u
#define UW2_NBW_PORT_BASE       3u
#define UW2_NBW_PORT_ROLL       54u

typedef struct {
    unsigned ship_index;       /* index into b->ships[]                   */
    unsigned captain;          /* sailor number                         */
    unsigned message;          /* 787..790 or 791                      */
} uw2_nbw_event;

/* Withdrawal at battle start: only if the enemy's total strength >= player's strength + 20
 * (including the auxiliary fleets of sides 2/3). The captains of all player ships
 * (side 0) except the flagship leave when Loyalty < 40; the sailor is dismissed,
 * the ship is freed and removed from battle. Returns the number of events. */
unsigned uw2_nbw_withdraw_mates(uw2_nbattle *b, uint8_t *slot, unsigned hero,
                                uint32_t *rng, uw2_nbw_event *out,
                                unsigned cap);

/* After escape/surrender (codes 3/9): the same ships with Loyalty < 40 are lost with
 * their captains (message 791). Returns the number of events. */
unsigned uw2_nbw_retreat_losses(uw2_nbattle *b, uint8_t *slot, unsigned hero,
                                uint32_t *rng, uw2_nbw_event *out,
                                unsigned cap);

/* Sailor's full name ("First Last") and surname for messages 787..791. */
int uw2_nbw_captain_name(const uint8_t *slot, unsigned id, char *out,
                         size_t cap);
int uw2_nbw_captain_last(const uint8_t *slot, unsigned id, char *out,
                         size_t cap);

#endif /* UW2_NBWITHDRAW_H_INCLUDED */

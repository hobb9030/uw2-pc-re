/* uw2_nbenc.h — naval battle: pre-battle dialog (Fight/Flee/Surrender).
 *
 * Behavior: `naval-battle.md` §Before the battle: Fight, Flee, or Surrender and
 * `fame/piracy-fame.md` §Pre-combat merchant surrender. Pure module without SDL:
 * fleet rating (0x1D40F), merchant trade offer, flee roll
 * (0x14EF6), mate assessment (0x14EA0), line selection (810–822, 824–829) and
 * the outcome code. Texts come from MESSAGE.DAT with %s substitution.
 */
#ifndef UW2_NBENC_H_INCLUDED
#define UW2_NBENC_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "uw2_text.h"

/* Player's choice in the pre-battle dialog. */
#define UW2_NBENC_FIGHT      0u
#define UW2_NBENC_OFFER      1u   /* trade offer accepted → code 2           */
#define UW2_NBENC_FLEE       2u   /* flee before battle → code 3             */
#define UW2_NBENC_SURRENDER  3u   /* surrender before battle → code 9        */

/* Messages (MESSAGE.DAT numbers). */
#define UW2_NBENC_MSG_PIRATE_ROUTE  810u
#define UW2_NBENC_MSG_PIRATE        811u
#define UW2_NBENC_MSG_STOP          812u
#define UW2_NBENC_MSG_PIRATE_REPLY  813u
#define UW2_NBENC_MSG_CHALLENGE     814u
#define UW2_NBENC_MSG_OFFER         815u
#define UW2_NBENC_MSG_REFUSE        816u
#define UW2_NBENC_MSG_ENEMY_PIRATE  817u
#define UW2_NBENC_MSG_ARREST        818u
#define UW2_NBENC_MSG_ENEMY_OTHER   819u
#define UW2_NBENC_MSG_MATE_BAD      820u
#define UW2_NBENC_MSG_MATE_GOOD     821u
#define UW2_NBENC_MSG_ESCAPED       822u
#define UW2_NBENC_MSG_NO_RUN        824u
#define UW2_NBENC_MSG_SURR_NATION   825u
#define UW2_NBENC_MSG_SURR_PIRATE   826u
#define UW2_NBENC_MSG_SURR_LOW      827u
#define UW2_NBENC_MSG_SURR_MID      828u
#define UW2_NBENC_MSG_SURR_HIGH     829u

int      uw2_nbenc_is_pirate(unsigned fleet);
int      uw2_nbenc_is_merchant(unsigned fleet);

/* Fleet rating (0x1D40F): floor((sum of active fleet ships' current durability
 * + 4) / 5), truncated to a byte. */
unsigned uw2_nbenc_rating(const uint8_t *slot, unsigned fleet);

/* Trade offer: national merchant fleet (not pirate, id % 10 = 1..4)
 * and player_strength > floor(3 * merchant_strength / 2). */
int      uw2_nbenc_merchant_offer(unsigned enemy_fleet,
                                  unsigned player_strength,
                                  unsigned merchant_strength);

/* Flee before battle (0x14EF6): luck + navigation_level > random(150). */
int      uw2_nbenc_flee(unsigned luck, unsigned navigation_level,
                        uint32_t *rng);

/* Mate assessment (0x14EA0): 821 if floor(3*player/2) >= enemy, else 820. */
unsigned uw2_nbenc_mate_line(unsigned player_strength,
                             unsigned enemy_strength);

/* Player's first line when attacking (0x14D12): pirate — 810 if a
 * story route 0xA1 is present, else 811; others — 812. */
unsigned uw2_nbenc_attack_line(unsigned enemy_fleet, int has_route);

/* Enemy's first line when attacked (0x14DFB): pirate — 817, objective 3 —
 * 818, else 819. */
unsigned uw2_nbenc_defend_line(unsigned enemy_fleet, unsigned objective);

/* Enemy reply: pirate — 813; refusal of the merchant's offer — 816; else 814. */
unsigned uw2_nbenc_reply_line(unsigned enemy_fleet, int refused_offer);

/* Surrender line: national — 825; pirate — by gold 827 / 828 / 829
 * (all goods are taken separately, 826). */
unsigned uw2_nbenc_surrender_line(unsigned enemy_fleet, uint32_t gold);

/* Battle outcome code by dialog choice. */
unsigned uw2_nbenc_outcome(unsigned choice);

/* MESSAGE.DAT message text with %s substitution (at most two arguments).
 * Without a bank/entry returns an empty string. */
void     uw2_nbenc_text(const uw2_text_bank *msg, unsigned number,
                        const char *a1, const char *a2, char *out, size_t cap);

#endif /* UW2_NBENC_H_INCLUDED */

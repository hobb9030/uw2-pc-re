/* uw2_storyduel.c — story duel (see uw2_storyduel.h). */
#include "uw2_storyduel.h"

#include <string.h>

#include "uw2_bdata.h"
#include "uw2_duel.h"
#include "uw2_save.h"

int uw2_story_duel_run(uint8_t *slot, unsigned hero, unsigned opponent,
                       uint32_t *rng, uw2_story_duel_result *out)
{
    uw2_duel_fighter player;
    uw2_duel_fighter enemy;
    uw2_duel_fighter enemy_raw;
    uw2_duel_state duel;
    unsigned steps = 0u;
    int won;

    if (out != NULL) {
        memset(out, 0, sizeof *out);
    }
    if (slot == NULL || rng == NULL || out == NULL ||
        hero >= UW2_SAVE_SAILORS || opponent >= UW2_SAVE_SAILORS ||
        hero == opponent) {
        return 0;
    }
    if (!uw2_bdata_player(slot, hero, &player) ||
        !uw2_bdata_npc(slot, opponent, &enemy) ||
        !uw2_bdata_read_sailor(slot, opponent, &enemy_raw)) {
        return 0;
    }
    /* Story duel: the protagonist is the caller, balance 100. */
    uw2_duel_init(&duel, &player, &enemy, rng, 0, 100u);
    while (!uw2_duel_finished(&duel) && steps < 64u) {
        const unsigned attacker = uw2_duel_attacking_side(&duel);
        const unsigned a_move = uw2_duel_cpu_move(&duel, attacker);
        const unsigned d_move = uw2_duel_cpu_move(&duel, attacker ^ 1u);

        if (!uw2_duel_play(&duel, a_move, d_move)) {
            break;
        }
        steps++;
    }
    won = (duel.balance == UW2_DUEL_MAX_BALANCE) ? 1 : 0;
    out->balance = duel.balance;
    out->exchanges = duel.turn;
    out->won = won;
    out->experience = uw2_duel_award_naval_experience(
        &player, enemy_raw.battle_level, enemy_raw.swordplay, won, rng);
    (void)uw2_bdata_write_sailor_combat(slot, hero, &player);
    return 1;
}

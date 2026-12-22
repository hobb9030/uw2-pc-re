/* uw2_tavern.c — pure logic of the pub's gambling games (Black Jack and dice).
 * Ported from `daikoukai2-starter-godot001/src/tavern_game.gd`; money operations
 * go through the save slot, the RNG through a caller-supplied uint32_t. */
#include "uw2_tavern.h"

#include <string.h>

static uint32_t tg_gold_read(const uint8_t *slot)
{
    if (slot == NULL) {
        return 0u;
    }
    return (uint32_t)slot[UW2_TG_OFS_GOLD] |
           ((uint32_t)slot[UW2_TG_OFS_GOLD + 1u] << 8) |
           ((uint32_t)slot[UW2_TG_OFS_GOLD + 2u] << 16) |
           ((uint32_t)slot[UW2_TG_OFS_GOLD + 3u] << 24);
}

static void tg_gold_store(uint8_t *slot, uint64_t gold)
{
    if (slot == NULL) {
        return;
    }
    if (gold > (uint64_t)UW2_TG_GOLD_MAX) {
        gold = (uint64_t)UW2_TG_GOLD_MAX;
    }
    slot[UW2_TG_OFS_GOLD] = (uint8_t)(gold & 0xFFu);
    slot[UW2_TG_OFS_GOLD + 1u] = (uint8_t)((gold >> 8) & 0xFFu);
    slot[UW2_TG_OFS_GOLD + 2u] = (uint8_t)((gold >> 16) & 0xFFu);
    slot[UW2_TG_OFS_GOLD + 3u] = (uint8_t)((gold >> 24) & 0xFFu);
}

/* Same LCG as the pub/buildings: (seed*0x41C64E6D + 0x3039), bits 16..30. */
static unsigned tg_random(uw2_tg_state *tg, unsigned bound)
{
    uint32_t seed;

    if (tg == NULL || tg->rng == NULL || bound == 0u) {
        return 0u;
    }
    seed = *tg->rng * 0x41C64E6Du + 0x3039u;
    *tg->rng = seed;
    return (unsigned)(((seed >> 16) & 0x7FFFu) % bound);
}

static unsigned tg_min(unsigned a, unsigned b)
{
    return (a < b) ? a : b;
}

/* Forward declarations: the dice calculation uses these functions below. */
static void tg_throw(uw2_tg_state *tg, uint8_t dice[UW2_TG_DICE],
                     unsigned *held_mask);
static void tg_opponent(uw2_tg_state *tg, unsigned seat);
static int tg_start_dice(uw2_tg_state *tg);

void uw2_tg_init(uw2_tg_state *tg, uint8_t *slot, uint32_t *rng,
                 unsigned game)
{
    if (tg == NULL) {
        return;
    }
    memset(tg, 0, sizeof *tg);
    tg->slot = slot;
    tg->rng = rng;
    tg->game = (game == UW2_TG_DICE_GAME) ? UW2_TG_DICE_GAME
                                          : UW2_TG_BLACKJACK;
    tg->phase = UW2_TG_INVITATION;
    tg->starting_cash = tg_gold_read(slot);
    tg->before = tg->starting_cash;
    tg->speech = (tg->game == UW2_TG_BLACKJACK)
                     ? UW2_TG_MSG_BJ_OPEN : UW2_TG_MSG_DICE_OPEN;
}

uint32_t uw2_tg_gold(const uw2_tg_state *tg)
{
    return (tg != NULL) ? tg_gold_read(tg->slot) : 0u;
}

unsigned uw2_tg_maximum(const uw2_tg_state *tg)
{
    uint32_t gold;

    if (tg == NULL) {
        return 0u;
    }
    gold = tg_gold_read(tg->slot);
    return (unsigned)((gold < UW2_TG_MAXIMUM) ? gold : UW2_TG_MAXIMUM);
}

static int tg_begin_round(uw2_tg_state *tg)
{
    unsigned i;

    if (tg == NULL) {
        return 0;
    }
    if (tg->phase != UW2_TG_INVITATION && tg->phase != UW2_TG_RESULT) {
        return 0;
    }
    if (uw2_tg_maximum(tg) < UW2_TG_MINIMUM) {
        return 0;
    }
    tg->before = tg_gold_read(tg->slot);
    tg->stake = 0u;
    tg->proposal = 0u;
    tg->speech = UW2_TG_MSG_BET;
    tg->phase = UW2_TG_BET;

    if (tg->game == UW2_TG_BLACKJACK) {
        for (i = 0u; i < UW2_TG_DECK_SIZE; i++) {
            tg->deck[i] = (uint8_t)i;
        }
        /* Four full shuffle passes — like `0x34348`. */
        for (i = 0u; i < UW2_TG_DECK_SIZE * 4u; i++) {
            const unsigned index = i % UW2_TG_DECK_SIZE;
            const unsigned other = tg_random(tg, UW2_TG_DECK_SIZE);
            const uint8_t card = tg->deck[index];

            tg->deck[index] = tg->deck[other];
            tg->deck[other] = card;
        }
        tg->player_n = 1u;
        tg->dealer_n = 1u;
        tg->player[0] = tg->deck[0];
        tg->dealer[0] = tg->deck[1];
    } else {
        memset(tg->hands, 0, sizeof tg->hands);
        tg->held_mask = 0u;
        tg->rolls = 0u;
        tg->speaker = tg_random(tg, UW2_TG_PLAYER);
        /* `first` is deliberately kept between dice rounds. */
    }
    return 1;
}

int uw2_tg_start(uw2_tg_state *tg)
{
    return tg_begin_round(tg);
}

int uw2_tg_again(uw2_tg_state *tg)
{
    return tg_begin_round(tg);
}

int uw2_tg_bet(uw2_tg_state *tg, unsigned amount)
{
    uint32_t gold;

    if (tg == NULL || tg->phase != UW2_TG_BET) {
        return 0;
    }
    if (amount < UW2_TG_MINIMUM || amount > uw2_tg_maximum(tg)) {
        return 0;
    }
    tg->stake = amount;
    if (tg->game == UW2_TG_BLACKJACK) {
        gold = tg_gold_read(tg->slot);
        if (gold < amount) {
            return 0;
        }
        tg_gold_store(tg->slot, (uint64_t)gold - amount);
        tg->speech = (amount < 20u) ? UW2_TG_MSG_BET_LOW
                    : ((amount > 200u) ? UW2_TG_MSG_BET_HIGH
                                       : UW2_TG_MSG_BET_OK);
        tg->phase = UW2_TG_CARDS;
        return uw2_tg_hit(tg);
    }
    if (tg->stake < 200u && tg_random(tg, 4u) != 0u) {
        tg->proposal = tg->stake +
                       tg->stake * (1u + tg_random(
                           tg, (tg->stake < 100u) ? 10u : 5u)) / 10u;
        tg->speech = UW2_TG_MSG_RAISE;
        tg->phase = UW2_TG_RAISE;
        return 1;
    }
    tg->speech = UW2_TG_MSG_DICE_BET;
    return tg_start_dice(tg);
}

int uw2_tg_answer(uw2_tg_state *tg, int accept)
{
    if (tg == NULL || tg->phase != UW2_TG_RAISE) {
        return 0;
    }
    if (accept) {
        tg->stake = tg->proposal;
        tg->speech = UW2_TG_MSG_RAISE_OK;
    } else if (tg_random(tg, 3u) == 0u) {
        tg->speech = UW2_TG_MSG_RAISE_NO;
    } else if (tg_random(tg, 2u) != 0u) {
        tg->stake = tg->proposal;
        tg->speech = UW2_TG_MSG_RAISE_NEW;
    } else {
        tg->stake = (tg->stake + tg->proposal) / 2u;
        tg->speech = UW2_TG_MSG_RAISE_MID;
    }
    tg->stake = tg_min(tg->stake, UW2_TG_MAXIMUM);
    if (tg->stake > uw2_tg_maximum(tg)) {
        tg->stake = uw2_tg_maximum(tg);
    }
    return tg_start_dice(tg);
}

unsigned uw2_tg_total(const uint8_t *hand, unsigned n)
{
    unsigned count = 0u;
    int ace = 0;

    if (hand == NULL) {
        return 0u;
    }
    for (unsigned i = 0u; i < n; i++) {
        const unsigned rank = (unsigned)hand[i] % UW2_TG_SUIT_SIZE + 1u;

        count += (rank > 10u) ? 10u : rank;
        if (rank == 1u) {
            ace = 1;
        }
    }
    if (ace && count <= 11u) {
        count += 10u;
    }
    return count;
}

unsigned uw2_tg_award(const uint8_t *hand, unsigned n, unsigned points,
                      unsigned *message)
{
    unsigned sorted[3];
    unsigned tmp;

    if (message != NULL) {
        *message = UW2_TG_MSG_BJ_WIN;
    }
    if (hand == NULL) {
        return 1u;
    }
    if (points == UW2_TG_TARGET && n == 2u) {
        if ((hand[0] == 0u && hand[1] == 10u) ||
            (hand[0] == 10u && hand[1] == 0u)) {
            if (message != NULL) {
                *message = UW2_TG_MSG_BJ_SPADES;
            }
            return 5u;
        }
        if (hand[0] % UW2_TG_SUIT_SIZE > 9u ||
            hand[1] % UW2_TG_SUIT_SIZE > 9u) {
            if (message != NULL) {
                *message = UW2_TG_MSG_BJ_FACE;
            }
            return 2u;
        }
    }
    if (points == UW2_TG_TARGET && n == 3u) {
        sorted[0] = hand[0];
        sorted[1] = hand[1];
        sorted[2] = hand[2];
        if (sorted[0] > sorted[1]) {
            tmp = sorted[0]; sorted[0] = sorted[1]; sorted[1] = tmp;
        }
        if (sorted[1] > sorted[2]) {
            tmp = sorted[1]; sorted[1] = sorted[2]; sorted[2] = tmp;
        }
        if (sorted[0] > sorted[1]) {
            tmp = sorted[0]; sorted[0] = sorted[1]; sorted[1] = tmp;
        }
        if (sorted[0] % UW2_TG_SUIT_SIZE == sorted[1] % UW2_TG_SUIT_SIZE &&
            sorted[1] % UW2_TG_SUIT_SIZE == sorted[2] % UW2_TG_SUIT_SIZE) {
            if (message != NULL) {
                *message = UW2_TG_MSG_BJ_SEVENS;
            }
            return 3u;
        }
        if (sorted[0] + 1u == sorted[1] && sorted[1] + 1u == sorted[2]) {
            if (message != NULL) {
                *message = UW2_TG_MSG_BJ_SEQUENCE;
            }
            return 3u;
        }
    }
    if (points > 0u && n >= 5u) {
        if (message != NULL) {
            *message = UW2_TG_MSG_BJ_FIVE;
        }
        return 3u;
    }
    return 1u;
}

int uw2_tg_hit(uw2_tg_state *tg)
{
    if (tg == NULL || tg->phase != UW2_TG_CARDS) {
        return 0;
    }
    if (tg->player_n >= UW2_TG_CARD_LIMIT) {
        return uw2_tg_stand(tg);
    }
    tg->player[tg->player_n] = tg->deck[tg->player_n + 1u];
    tg->player_n++;
    if (uw2_tg_total(tg->player, tg->player_n) > UW2_TG_TARGET ||
        tg->player_n == UW2_TG_CARD_LIMIT) {
        return uw2_tg_stand(tg);
    }
    return 1;
}

int uw2_tg_stand(uw2_tg_state *tg)
{
    unsigned mine;
    unsigned theirs;
    unsigned message = UW2_TG_MSG_BJ_WIN;
    unsigned multiplier;
    uint64_t gold;
    int won;

    if (tg == NULL || tg->phase != UW2_TG_CARDS) {
        return 0;
    }
    while (uw2_tg_total(tg->dealer, tg->dealer_n) < 17u &&
           tg->dealer_n < UW2_TG_DEALER_LIMIT) {
        tg->dealer[tg->dealer_n] =
            tg->deck[tg->player_n + tg->dealer_n];
        tg->dealer_n++;
    }
    mine = uw2_tg_total(tg->player, tg->player_n);
    theirs = uw2_tg_total(tg->dealer, tg->dealer_n);
    if (mine > UW2_TG_TARGET) {
        mine = 0u;
    }
    if (theirs > UW2_TG_TARGET) {
        theirs = 0u;
    }
    won = (mine > theirs) ? 1 : 0;
    if (won) {
        multiplier = uw2_tg_award(tg->player, tg->player_n, mine, &message);
        gold = (uint64_t)tg->before + (uint64_t)tg->stake * multiplier;
    } else {
        multiplier = uw2_tg_award(tg->dealer, tg->dealer_n, theirs, &message);
        if ((uint64_t)tg->before >
            (uint64_t)tg->stake * multiplier) {
            gold = (uint64_t)tg->before -
                   (uint64_t)tg->stake * multiplier;
        } else {
            gold = 0u;
        }
        message += 6u;
    }
    tg_gold_store(tg->slot, gold);
    tg->speech = message;
    tg->phase = UW2_TG_RESULT;
    return 1;
}

void uw2_tg_score(const uint8_t *dice, unsigned n, unsigned out[3])
{
    unsigned pairs = 0u;
    unsigned first_pair = 0u;
    unsigned second_pair = 0u;
    unsigned triplet = 0u;

    if (out == NULL) {
        return;
    }
    out[0] = 0u;
    out[1] = 0u;
    out[2] = 0u;
    if (dice == NULL) {
        return;
    }
    for (unsigned value = 0u; value < UW2_TG_SIDES; value++) {
        unsigned count = 0u;

        for (unsigned i = 0u; i < n; i++) {
            if ((unsigned)dice[i] == value) {
                count++;
            }
        }
        pairs += count * (count - 1u) / 2u;
        if (count < 2u) {
            continue;
        }
        {
            /* Zero is stored as one but counts as a six in the evaluation. */
            const unsigned rank = (value != 0u) ? value : UW2_TG_SIDES;

            if (count >= 3u) {
                triplet = rank;
            }
            if (first_pair == 0u) {
                first_pair = rank;
            } else {
                second_pair = rank;
            }
        }
    }
    if (triplet != 0u) {
        out[0] = pairs;
        out[1] = triplet;
        out[2] = (triplet == first_pair) ? second_pair : first_pair;
    } else {
        out[0] = pairs;
        out[1] = first_pair;
        out[2] = second_pair;
    }
}

static int tg_score_cmp(const unsigned a[3], const unsigned b[3])
{
    for (unsigned i = 0u; i < 3u; i++) {
        if (a[i] < b[i]) {
            return -1;
        }
        if (a[i] > b[i]) {
            return 1;
        }
    }
    return 0;
}

static int tg_result_has(const unsigned *result, unsigned n, unsigned seat)
{
    for (unsigned i = 0u; i < n; i++) {
        if (result[i] == seat) {
            return 1;
        }
    }
    return 0;
}

unsigned uw2_tg_winners(const uint8_t hands[UW2_TG_SEATS][UW2_TG_DICE],
                        unsigned out[UW2_TG_SEATS])
{
    unsigned scores[UW2_TG_SEATS][3];
    unsigned best[3] = {0u, 0u, 0u};
    unsigned result[UW2_TG_SEATS] = {0u, 0u, 0u};
    unsigned n = 0u;

    if (hands == NULL || out == NULL) {
        return 0u;
    }
    for (unsigned seat = 0u; seat < UW2_TG_SEATS; seat++) {
        uw2_tg_score(hands[seat], UW2_TG_DICE, scores[seat]);
    }
    for (unsigned seat = 0u; seat < UW2_TG_SEATS; seat++) {
        if (n == 0u) {
            result[0] = seat;
            n = 1u;
            memcpy(best, scores[seat], sizeof best);
        } else if (tg_score_cmp(scores[seat], best) > 0) {
            result[0] = seat;
            n = 1u;
            memcpy(best, scores[seat], sizeof best);
        } else if (tg_score_cmp(scores[seat], best) == 0) {
            result[n++] = seat;
        }
    }
    /* Exact three-way tie on one pair — victory for the second opponent. */
    if (n == UW2_TG_SEATS && best[0] == 1u) {
        out[0] = 1u;
        return 1u;
    }
    /* Both pairs for all three: two odd branches `0x33824..0x338F4`. */
    if (scores[0][0] == 2u && scores[1][0] == 2u &&
        scores[2][0] == 2u) {
        if (scores[0][1] == scores[1][1] &&
            scores[2][1] < scores[0][1]) {
            out[0] = 0u;
            out[1] = 1u;
            return 2u;
        }
        if (scores[0][1] < scores[2][1] &&
            scores[2][1] == scores[1][1] &&
            scores[2][2] < scores[1][2]) {
            out[0] = 0u;
            return 1u;
        }
    }
    for (unsigned i = 0u; i < n; i++) {
        out[i] = result[i];
    }
    return n;
}

static void tg_throw(uw2_tg_state *tg, uint8_t dice[UW2_TG_DICE],
                     unsigned *held_mask)
{
    unsigned old;
    unsigned vals[UW2_TG_DICE];
    unsigned idx[UW2_TG_DICE];
    unsigned new_held = 0u;

    if (tg == NULL || dice == NULL || held_mask == NULL) {
        return;
    }
    old = *held_mask;
    for (unsigned i = 0u; i < UW2_TG_DICE; i++) {
        vals[i] = ((old & (1u << i)) != 0u) ? (unsigned)dice[i]
                                            : tg_random(tg, UW2_TG_SIDES);
        idx[i] = i;
    }
    /* Stable sort by (value, original index). */
    for (unsigned i = 1u; i < UW2_TG_DICE; i++) {
        const unsigned value = vals[i];
        const unsigned origin = idx[i];
        unsigned j = i;

        while (j > 0u &&
               (vals[j - 1u] > value ||
                (vals[j - 1u] == value && idx[j - 1u] > origin))) {
            vals[j] = vals[j - 1u];
            idx[j] = idx[j - 1u];
            j--;
        }
        vals[j] = value;
        idx[j] = origin;
    }
    for (unsigned i = 0u; i < UW2_TG_DICE; i++) {
        dice[i] = (uint8_t)vals[i];
        if ((old & (1u << idx[i])) != 0u) {
            new_held |= (1u << i);
        }
    }
    *held_mask = new_held;
}

static void tg_opponent(uw2_tg_state *tg, unsigned seat)
{
    uint8_t dice[UW2_TG_DICE] = {0u, 0u, 0u, 0u, 0u};
    unsigned held = 0u;

    if (tg == NULL || seat >= UW2_TG_SEATS) {
        return;
    }
    for (unsigned turn = 0u; turn < UW2_TG_ROLLS; turn++) {
        tg_throw(tg, dice, &held);
        for (unsigned i = 0u; i < UW2_TG_DICE; i++) {
            unsigned count = 0u;

            if ((held & (1u << i)) != 0u) {
                continue;
            }
            for (unsigned j = 0u; j < UW2_TG_DICE; j++) {
                if (dice[j] == dice[i]) {
                    count++;
                }
            }
            if (count > 1u) {
                held |= (1u << i);
            }
        }
    }
    memcpy(tg->hands[seat], dice, UW2_TG_DICE);
}

static int tg_start_dice(uw2_tg_state *tg)
{
    uint32_t gold;

    if (tg == NULL) {
        return 0;
    }
    gold = tg_gold_read(tg->slot);
    if (gold < tg->stake) {
        tg->stake = (unsigned)gold;
    }
    tg_gold_store(tg->slot, (uint64_t)gold - tg->stake);
    tg->phase = UW2_TG_ROLL;
    for (unsigned seat = tg->first; seat < UW2_TG_PLAYER; seat++) {
        tg_opponent(tg, seat);
    }
    return uw2_tg_roll(tg, 0u);
}

int uw2_tg_roll(uw2_tg_state *tg, unsigned keep_mask)
{
    unsigned locked;
    unsigned count = 0u;

    if (tg == NULL || tg->phase != UW2_TG_ROLL) {
        return 0;
    }
    locked = tg->held_mask | (keep_mask & 0x1Fu);
    for (unsigned i = 0u; i < UW2_TG_DICE; i++) {
        if ((locked & (1u << i)) != 0u) {
            count++;
        }
    }
    if (count == UW2_TG_DICE) {
        return uw2_tg_settle(tg);
    }
    tg->held_mask = locked;
    tg_throw(tg, tg->hands[UW2_TG_PLAYER], &tg->held_mask);
    tg->rolls++;
    if (tg->rolls >= UW2_TG_ROLLS) {
        return uw2_tg_settle(tg);
    }
    return 1;
}

int uw2_tg_settle(uw2_tg_state *tg)
{
    unsigned result[UW2_TG_SEATS] = {0u, 0u, 0u};
    unsigned n;
    int player_won = 0;

    if (tg == NULL || tg->phase != UW2_TG_ROLL) {
        return 0;
    }
    /* Opponents who moved after the player roll now. */
    for (unsigned seat = 0u; seat < tg->first; seat++) {
        tg_opponent(tg, seat);
    }
    n = uw2_tg_winners(tg->hands, result);
    for (unsigned i = 0u; i < n; i++) {
        if (result[i] == UW2_TG_PLAYER) {
            player_won = 1;
        }
    }
    if (!player_won) {
        tg->speech = UW2_TG_MSG_DICE_LOSE;
        if (n == 1u) {
            tg->first = result[0];
        } else if (tg->first == UW2_TG_PLAYER) {
            tg->first = 0u;
        }
    } else {
        const uint64_t gain =
            (uint64_t)tg->stake * UW2_TG_SEATS / n;

        tg_gold_store(tg->slot,
                      (uint64_t)tg_gold_read(tg->slot) + gain);
        if (n == 1u) {
            tg->speech = UW2_TG_MSG_DICE_WIN;
            tg->first = UW2_TG_PLAYER;
        } else if (n == UW2_TG_SEATS) {
            tg->speech = UW2_TG_MSG_DICE_TIE;
        } else {
            tg->speech = UW2_TG_MSG_DICE_SPLIT;
            if (!tg_result_has(result, n, tg->first)) {
                tg->first = (tg->first == 1u) ? UW2_TG_PLAYER : 1u;
            }
        }
    }
    (void)tg_random(tg, UW2_TG_PLAYER);
    tg->phase = UW2_TG_RESULT;
    return 1;
}

unsigned uw2_tg_goodbye(const uw2_tg_state *tg, unsigned *msg1,
                        unsigned *msg2)
{
    uint32_t gold;
    int64_t gain;

    if (msg1 != NULL) {
        *msg1 = 0u;
    }
    if (msg2 != NULL) {
        *msg2 = 0u;
    }
    if (tg == NULL) {
        return 0u;
    }
    gold = tg_gold_read(tg->slot);
    gain = (int64_t)gold - (int64_t)tg->starting_cash;
    if (gold == 0u || (gain >= -500 && gain <= 500)) {
        return 0u;
    }
    if (tg->game == UW2_TG_BLACKJACK) {
        if (msg1 != NULL) {
            *msg1 = (gain > 0) ? UW2_TG_MSG_BJ_LEAVE_WIN
                               : UW2_TG_MSG_BJ_LEAVE_LOSE;
        }
        return 1u;
    }
    if (gain > 0) {
        if (msg1 != NULL) {
            *msg1 = UW2_TG_MSG_DICE_LEAVE_WIN;
        }
        if (msg2 != NULL) {
            *msg2 = UW2_TG_MSG_DICE_LEAVE_WIN2;
        }
    } else {
        if (msg1 != NULL) {
            *msg1 = UW2_TG_MSG_DICE_LEAVE_LOSE;
        }
        if (msg2 != NULL) {
            *msg2 = UW2_TG_MSG_DICE_LEAVE_LOSE2;
        }
    }
    return 2u;
}

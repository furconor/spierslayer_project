#ifndef STATE_H
#define STATE_H

#include <stdbool.h>

#define MAX_POTIONS 3
#define INITIAL_HP 80
#define INITIAL_MAX_HP 80

typedef enum {
    ROOM_NONE,
    ROOM_MONSTER,
    ROOM_ELITE,
    ROOM_REST,
    ROOM_SHOP,
    ROOM_TREASURE,
    ROOM_EVENT,
    ROOM_BOSS
} RoomType;

typedef struct CardNode {
    char *name;
    int base_count;
    int upgraded_count;
    struct CardNode *next;
} CardNode;

typedef struct RelicNode {
    char *name;
    struct RelicNode *next;
} RelicNode;

typedef struct Potion {
    char *name;
} Potion;

typedef struct CounterNode {
    char type[10]; // "card", "relic", "potion"
    char *name;
    struct CounterNode *next;
} CounterNode;

typedef struct EnemyEntry {
    char *name;
    int defeated_count;
    CounterNode *counters;
    struct EnemyEntry *next;
} EnemyEntry;

typedef struct ExhaustNode {
    char *name;
    struct ExhaustNode *next;
} ExhaustNode;

typedef struct {
    int gold;
    int hp;
    int max_hp;
    int floor;
    RoomType current_room;
    CardNode *deck;
    RelicNode *relics;
    Potion potions[MAX_POTIONS];
    int potion_count;
    EnemyEntry *codex;
    ExhaustNode *exhaust_tags;
} WorldState;

// Global state
extern WorldState world;

void init_world();
const char* room_type_to_str(RoomType type);
RoomType str_to_room_type(const char *str);

// State Modifiers
void gain_gold(int amount);
void gain_card(const char *name);
bool gain_relic(const char *name);
bool gain_potion(const char *name);
bool buy_item(const char *type, const char *name, int price);
bool remove_card(const char *name, bool upgraded);
bool upgrade_card(const char *name);
void enter_room(RoomType type);
void mark_exhaust(const char *name);
bool is_exhaust(const char *name);

// Combat
int record_effectiveness(const char *enemy, const char *type, const char *name);
void fight(const char *enemy, int bounty);

// Queries
int get_total_card_count(const char *name);
int get_upgraded_card_count(const char *name);
void query_gold();
void query_floor();
void query_where();
void query_health();
void query_deck_size();
void query_deck();
void query_relics();
void query_potions();
void query_exhausts();
void query_effective(const char *enemy);
void query_defeated(const char *enemy);

// Ledger invariant guard (Requirement)
void inventory_contract_guard();

#endif

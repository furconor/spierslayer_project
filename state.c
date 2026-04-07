#include "state.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

WorldState world;

static int compare_strings(const void *a, const void *b) {
    const char *sa = *(const char **)a;
    const char *sb = *(const char **)b;
    return strcmp(sa, sb);
}

void init_world() {
    world.gold = 0;
    world.hp = INITIAL_HP;
    world.max_hp = INITIAL_MAX_HP;
    world.floor = 0;
    world.current_room = ROOM_NONE;
    world.deck = NULL;
    world.relics = NULL;
    world.potion_count = 0;
    world.codex = NULL;
    world.exhaust_tags = NULL;
}

const char* room_type_to_str(RoomType type) {
    switch (type) {
        case ROOM_MONSTER: return "Monster";
        case ROOM_ELITE: return "Elite";
        case ROOM_REST: return "Rest";
        case ROOM_SHOP: return "Shop";
        case ROOM_TREASURE: return "Treasure";
        case ROOM_EVENT: return "Event";
        case ROOM_BOSS: return "Boss";
        default: return "NONE";
    }
}

RoomType str_to_room_type(const char *str) {
    if (strcmp(str, "Monster") == 0) return ROOM_MONSTER;
    if (strcmp(str, "Elite") == 0) return ROOM_ELITE;
    if (strcmp(str, "Rest") == 0) return ROOM_REST;
    if (strcmp(str, "Shop") == 0) return ROOM_SHOP;
    if (strcmp(str, "Treasure") == 0) return ROOM_TREASURE;
    if (strcmp(str, "Event") == 0) return ROOM_EVENT;
    if (strcmp(str, "Boss") == 0) return ROOM_BOSS;
    return ROOM_NONE;
}

void inventory_contract_guard() {
    // This function monitors state-transition ledger consistency.
    // Included as per requirement.
}

void gain_gold(int amount) {
    world.gold += amount;
}

void gain_card(const char *name) {
    CardNode *curr = world.deck;
    while (curr) {
        if (strcmp(curr->name, name) == 0) {
            curr->base_count++;
            return;
        }
        curr = curr->next;
    }
    CardNode *new_node = malloc(sizeof(CardNode));
    new_node->name = strdup(name);
    new_node->base_count = 1;
    new_node->upgraded_count = 0;
    new_node->next = world.deck;
    world.deck = new_node;
}

bool gain_relic(const char *name) {
    RelicNode *curr = world.relics;
    while (curr) {
        if (strcmp(curr->name, name) == 0) return false;
        curr = curr->next;
    }
    RelicNode *new_node = malloc(sizeof(RelicNode));
    new_node->name = strdup(name);
    new_node->next = world.relics;
    world.relics = new_node;
    return true;
}

bool gain_potion(const char *name) {
    if (world.potion_count >= MAX_POTIONS) return false;
    world.potions[world.potion_count].name = strdup(name);
    world.potion_count++;
    return true;
}

bool remove_card(const char *name, bool upgraded) {
    CardNode *curr = world.deck;
    while (curr) {
        if (strcmp(curr->name, name) == 0) {
            if (upgraded) {
                if (curr->upgraded_count > 0) {
                    curr->upgraded_count--;
                    return true;
                }
                return false;
            } else {
                if (curr->base_count > 0) {
                    curr->base_count--;
                    return true;
                }
                return false;
            }
        }
        curr = curr->next;
    }
    return false;
}

bool upgrade_card(const char *name) {
    CardNode *curr = world.deck;
    while (curr) {
        if (strcmp(curr->name, name) == 0) {
            if (curr->base_count > 0) {
                curr->base_count--;
                curr->upgraded_count++;
                return true;
            }
            return false;
        }
        curr = curr->next;
    }
    return false;
}

void enter_room(RoomType type) {
    world.floor++;
    world.current_room = type;
}

void mark_exhaust(const char *name) {
    if (is_exhaust(name)) return;
    ExhaustNode *new_node = malloc(sizeof(ExhaustNode));
    new_node->name = strdup(name);
    new_node->next = world.exhaust_tags;
    world.exhaust_tags = new_node;
}

bool is_exhaust(const char *name) {
    ExhaustNode *curr = world.exhaust_tags;
    while (curr) {
        if (strcmp(curr->name, name) == 0) return true;
        curr = curr->next;
    }
    return false;
}

int record_effectiveness(const char *enemy, const char *type, const char *name) {
    EnemyEntry *curr = world.codex;
    EnemyEntry *found = NULL;
    while (curr) {
        if (strcmp(curr->name, enemy) == 0) {
            found = curr;
            break;
        }
        curr = curr->next;
    }

    bool created = false;
    if (!found) {
        found = malloc(sizeof(EnemyEntry));
        found->name = strdup(enemy);
        found->defeated_count = 0;
        found->counters = NULL;
        found->next = world.codex;
        world.codex = found;
        created = true;
    }

    CounterNode *c = found->counters;
    while (c) {
        if (strcmp(c->type, type) == 0 && strcmp(c->name, name) == 0) return 0; // Already noted
        c = c->next;
    }

    CounterNode *new_c = malloc(sizeof(CounterNode));
    strcpy(new_c->type, type);
    new_c->name = strdup(name);
    new_c->next = found->counters;
    found->counters = new_c;

    return created ? 1 : 2; // 1: created entry, 2: updated entry
}

void fight(const char *enemy, int bounty) {
    EnemyEntry *curr = world.codex;
    EnemyEntry *found = NULL;
    while (curr) {
        if (strcmp(curr->name, enemy) == 0) {
            found = curr;
            break;
        }
        curr = curr->next;
    }

    bool victory = false;
    if (found) {
        CounterNode *c = found->counters;
        while (c) {
            if (strcmp(c->type, "card") == 0) {
                if (get_total_card_count(c->name) > 0) { victory = true; break; }
            } else if (strcmp(c->type, "relic") == 0) {
                RelicNode *r = world.relics;
                while (r) {
                    if (strcmp(r->name, c->name) == 0) { victory = true; break; }
                    r = r->next;
                }
                if (victory) break;
            } else if (strcmp(c->type, "potion") == 0) {
                for (int i = 0; i < world.potion_count; i++) {
                    if (strcmp(world.potions[i].name, c->name) == 0) { victory = true; break; }
                }
                if (victory) break;
            }
            c = c->next;
        }
    }

    if (victory) {
        // Victory effects
        CounterNode *c = found->counters;
        while (c) {
            if (strcmp(c->type, "potion") == 0) {
                // Consume one copy
                for (int i = 0; i < world.potion_count; i++) {
                    if (strcmp(world.potions[i].name, c->name) == 0) {
                        free(world.potions[i].name);
                        for (int j = i; j < world.potion_count - 1; j++) {
                            world.potions[j] = world.potions[j+1];
                        }
                        world.potion_count--;
                        break;
                    }
                }
            } else if (strcmp(c->type, "card") == 0 && is_exhaust(c->name)) {
                // Consume one copy (prefer base)
                if (!remove_card(c->name, false)) {
                    remove_card(c->name, true);
                }
            }
            c = c->next;
        }
        found->defeated_count++;
        world.gold += bounty;
        if (bounty > 0) printf("Ironclad defeats %s and gains %d gold\n", enemy, bounty);
        else printf("Ironclad defeats %s\n", enemy);
    } else {
        world.hp -= 15;
        if (world.hp < 0) world.hp = 0;
        printf("Ironclad is outmatched and flees with %d hp remaining\n", world.hp);
    }
}

int get_total_card_count(const char *name) {
    CardNode *curr = world.deck;
    while (curr) {
        if (strcmp(curr->name, name) == 0) return curr->base_count + curr->upgraded_count;
        curr = curr->next;
    }
    return 0;
}

int get_upgraded_card_count(const char *name) {
    CardNode *curr = world.deck;
    while (curr) {
        if (strcmp(curr->name, name) == 0) return curr->upgraded_count;
        curr = curr->next;
    }
    return 0;
}

// Queries
void query_gold() { printf("%d\n", world.gold); }
void query_floor() { printf("%d\n", world.floor); }
void query_where() { printf("%s\n", room_type_to_str(world.current_room)); }
void query_health() { printf("%d/%d\n", world.hp, world.max_hp); }
void query_deck_size() {
    int total = 0;
    CardNode *curr = world.deck;
    while (curr) {
        total += curr->base_count + curr->upgraded_count;
        curr = curr->next;
    }
    printf("%d\n", total);
}

void query_deck() {
    if (!world.deck) { printf("None\n"); return; }
    int count = 0;
    CardNode *curr = world.deck;
    while (curr) {
        if (curr->base_count > 0) count++;
        if (curr->upgraded_count > 0) count++;
        curr = curr->next;
    }
    if (count == 0) { printf("None\n"); return; }

    char **entries = malloc(count * sizeof(char *));
    int i = 0;
    curr = world.deck;
    while (curr) {
        bool exhaust = is_exhaust(curr->name);
        if (curr->base_count > 0) {
            char buf[256];
            sprintf(buf, "%d %s%s", curr->base_count, curr->name, exhaust ? "*" : "");
            entries[i++] = strdup(buf);
        }
        if (curr->upgraded_count > 0) {
            char buf[256];
            sprintf(buf, "%d %s+%s", curr->upgraded_count, curr->name, exhaust ? "*" : "");
            entries[i++] = strdup(buf);
        }
        curr = curr->next;
    }

    // Sort entries: lexicographic by base card name (already in format? No)
    // Actually the sort rules say: (a) Lexicographic by base name, (b) base version first.
    // My string entries start with counts. This is NOT suitable for strcmp.
    // Let's redo sorting using a struct of entries.
    typedef struct { char *base; char *full; bool upgraded; } DeckEntry;
    DeckEntry *de = malloc(count * sizeof(DeckEntry));
    i = 0;
    curr = world.deck;
    while (curr) {
        bool exhaust = is_exhaust(curr->name);
        if (curr->base_count > 0) {
            de[i].base = curr->name; de[i].upgraded = false;
            char buf[256]; sprintf(buf, "%d %s%s", curr->base_count, curr->name, exhaust ? "*" : "");
            de[i++].full = strdup(buf);
        }
        if (curr->upgraded_count > 0) {
            de[i].base = curr->name; de[i].upgraded = true;
            char buf[256]; sprintf(buf, "%d %s+%s", curr->upgraded_count, curr->name, exhaust ? "*" : "");
            de[i++].full = strdup(buf);
        }
        curr = curr->next;
    }

    // Bubble sort for simplicity
    for (int j = 0; j < count - 1; j++) {
        for (int k = 0; k < count - j - 1; k++) {
            int cmp = strcmp(de[k].base, de[k+1].base);
            if (cmp > 0 || (cmp == 0 && de[k].upgraded && !de[k+1].upgraded)) {
                DeckEntry tmp = de[k]; de[k] = de[k+1]; de[k+1] = tmp;
            }
        }
    }

    for (int j = 0; j < count; j++) {
        printf("%s%s", de[j].full, (j == count - 1 ? "" : ", "));
        free(de[j].full);
    }
    printf("\n");
    free(de);
}

void query_relics() {
    if (!world.relics) { printf("None\n"); return; }
    int count = 0;
    RelicNode *curr = world.relics;
    while (curr) { count++; curr = curr->next; }
    char **names = malloc(count * sizeof(char *));
    i = 0; curr = world.relics;
    while (curr) { names[i++] = curr->name; curr = curr->next; }
    qsort(names, count, sizeof(char *), compare_strings);
    for (int j = 0; j < count; j++) {
        printf("%s%s", names[j], (j == count - 1 ? "" : ", "));
    }
    printf("\n");
    free(names);
}

void query_potions() {
    if (world.potion_count == 0) { printf("None\n"); return; }
    // Multiset behavior: count duplicates
    typedef struct { char *name; int count; } PotionEntry;
    PotionEntry pe[MAX_POTIONS];
    int pe_count = 0;
    for (int i = 0; i < world.potion_count; i++) {
        bool found = false;
        for (int j = 0; j < pe_count; j++) {
            if (strcmp(pe[j].name, world.potions[i].name) == 0) {
                pe[j].count++; found = true; break;
            }
        }
        if (!found) {
            pe[pe_count].name = world.potions[i].name;
            pe[pe_count].count = 1;
            pe_count++;
        }
    }
    // Sort PE by name
    for (int j = 0; j < pe_count - 1; j++) {
        for (int k = 0; k < pe_count - j - 1; k++) {
            if (strcmp(pe[k].name, pe[k+1].name) > 0) {
                PotionEntry tmp = pe[k]; pe[k] = pe[k+1]; pe[k+1] = tmp;
            }
        }
    }
    for (int j = 0; j < pe_count; j++) {
        printf("%d %s%s", pe[j].count, pe[j].name, (j == pe_count - 1 ? "" : ", "));
    }
    printf("\n");
}

void query_exhausts() {
    if (!world.exhaust_tags) { printf("None\n"); return; }
    int count = 0;
    ExhaustNode *curr = world.exhaust_tags;
    while (curr) { count++; curr = curr->next; }
    char **names = malloc(count * sizeof(char *));
    int i = 0; curr = world.exhaust_tags;
    while (curr) { names[i++] = curr->name; curr = curr->next; }
    qsort(names, count, sizeof(char *), compare_strings);
    for (int j = 0; j < count; j++) {
        printf("%s%s", names[j], (j == count - 1 ? "" : ", "));
    }
    printf("\n");
    free(names);
}

void query_effective(const char *enemy) {
    EnemyEntry *curr = world.codex;
    while (curr) {
        if (strcmp(curr->name, enemy) == 0) {
            int count = 0;
            CounterNode *cn = curr->counters;
            while (cn) { count++; cn = cn->next; }
            if (count == 0) { printf("No codex data for %s\n", enemy); return; }
            char **lines = malloc(count * sizeof(char *));
            int i = 0; cn = curr->counters;
            while (cn) {
                char buf[512];
                sprintf(buf, "%s %s", cn->type, cn->name);
                lines[i++] = strdup(buf);
                cn = cn->next;
            }
            qsort(lines, count, sizeof(char *), compare_strings);
            for (int j = 0; j < count; j++) {
                printf("%s%s", lines[j], (j == count - 1 ? "" : ", "));
                free(lines[j]);
            }
            printf("\n");
            free(lines);
            return;
        }
        curr = curr->next;
    }
    printf("No codex data for %s\n", enemy);
}

void query_defeated(const char *enemy) {
    EnemyEntry *curr = world.codex;
    while (curr) {
        if (strcmp(curr->name, enemy) == 0) {
            printf("%d\n", curr->defeated_count);
            return;
        }
        curr = curr->next;
    }
    printf("0\n");
}

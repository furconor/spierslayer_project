#include "parser.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Helper to check if a word is valid (letters only, no reserved keywords)
static bool is_valid_word(const char *word) {
    if (!word || strlen(word) == 0) return false;
    for (int i = 0; word[i]; i++) {
        if (!((word[i] >= 'A' && word[i] <= 'Z') || (word[i] >= 'a' && word[i] <= 'z'))) return false;
    }
    const char *reserved[] = {
        "Ironclad", "gains", "gold", "max", "hp", "card", "relic", "potion", "buys", "for", "removes",
        "upgraded", "upgrades", "enters", "room", "learns", "is", "effective", "against", "fights",
        "heals", "takes", "damage", "discards", "sells", "marks", "as", "exhaust", "Total", "Floor",
        "Where", "Deck", "size", "Relics", "Potions", "What", "Defeated", "Health", "Exhausts", "Exit"
    };
    for (int i = 0; i < 40; i++) {
        if (strcmp(word, reserved[i]) == 0) return false;
    }
    return true;
}

bool is_valid_name(const char *name) {
    if (!name || strlen(name) == 0) return false;
    char *copy = strdup(name);
    char *token = strtok(copy, " ");
    int count = 0;
    while (token) {
        if (!is_valid_word(token)) {
            free(copy);
            return false;
        }
        token = strtok(NULL, " ");
        count++;
    }
    free(copy);
    return count >= 1;
}

bool is_positive_integer(const char *str) {
    if (!str || strlen(str) == 0) return false;
    if (str[0] == '0') return false;
    for (int i = 0; str[i]; i++) {
        if (!(str[i] >= '0' && str[i] <= '9')) return false;
    }
    return true;
}

static char** tokenize(const char *line, int *count) {
    char **tokens = malloc(512 * sizeof(char*));
    *count = 0;
    char *copy = strdup(line);
    char *token = strtok(copy, " ");
    while (token) {
        tokens[*count] = strdup(token);
        (*count)++;
        token = strtok(NULL, " ");
    }
    free(copy);
    return tokens;
}

static void free_tokens(char **tokens, int count) {
    for (int i = 0; i < count; i++) free(tokens[i]);
    free(tokens);
}

static char* join_tokens(char **tokens, int start, int end) {
    if (start > end) return NULL;
    int len = 0;
    for (int i = start; i <= end; i++) len += strlen(tokens[i]) + 1;
    char *res = malloc(len + 1);
    res[0] = '\0';
    for (int i = start; i <= end; i++) {
        strcat(res, tokens[i]);
        if (i < end) strcat(res, " ");
    }
    return res;
}

// Helper to check for double spaces in raw names (Rule 2.4 Exception)
static bool name_has_double_spaces(const char *line, char **tokens, int start, int end) {
    const char *p = line;
    // Find start of token[start]
    for (int i = 0; i <= start; i++) {
        while (*p == ' ') p++;
        if (i < start) p += strlen(tokens[i]);
    }
    // Check segments between words
    for (int i = start; i < end; i++) {
        p += strlen(tokens[i]);
        if (*p == ' ' && *(p+1) == ' ') return true; // Found double space "inside the name"
        while (*p == ' ') p++;
    }
    return false;
}

void process_line(char *line) {
    int count;
    char **tokens = tokenize(line, &count);
    if (count == 0) { free_tokens(tokens, count); return; }

    bool valid = false;

    // SENTENCE COMMANDS
    if (strcmp(tokens[0], "Ironclad") == 0 && count >= 3) {
        if (strcmp(tokens[1], "gains") == 0) {
            if (count == 4 && strcmp(tokens[3], "gold") == 0) {
                if (is_positive_integer(tokens[2])) { gain_gold(atoi(tokens[2])); printf("Gold obtained\n"); valid = true; }
            }
            else if (count >= 4 && strcmp(tokens[2], "card") == 0) {
                if (!name_has_double_spaces(line, tokens, 3, count - 1)) {
                    char *name = join_tokens(tokens, 3, count - 1);
                    if (is_valid_name(name)) { gain_card(name); printf("Card added: %s\n", name); valid = true; }
                    free(name);
                }
            }
            else if (count >= 4 && strcmp(tokens[2], "relic") == 0) {
                if (!name_has_double_spaces(line, tokens, 3, count - 1)) {
                    char *name = join_tokens(tokens, 3, count - 1);
                    if (is_valid_name(name)) {
                        if (gain_relic(name)) printf("Relic obtained: %s\n", name);
                        else printf("Already has relic: %s\n", name);
                        valid = true;
                    }
                    free(name);
                }
            }
            else if (count >= 4 && strcmp(tokens[2], "potion") == 0) {
                if (!name_has_double_spaces(line, tokens, 3, count - 1)) {
                    char *name = join_tokens(tokens, 3, count - 1);
                    if (is_valid_name(name)) {
                        if (gain_potion(name)) printf("Potion obtained: %s\n", name);
                        else printf("Potion belt is full\n");
                        valid = true;
                    }
                    free(name);
                }
            }
            else if (count == 5 && strcmp(tokens[3], "max") == 0 && strcmp(tokens[4], "hp") == 0) {
                if (is_positive_integer(tokens[2])) { world.max_hp += atoi(tokens[2]); printf("Max health increased to %d\n", world.max_hp); valid = true; }
            }
        }
        else if (strcmp(tokens[1], "buys") == 0 && count >= 6 && strcmp(tokens[count-1], "gold") == 0 && strcmp(tokens[count-2], "for") == 0) {
            int price_idx = count - 3;
            if (is_positive_integer(tokens[price_idx])) {
                int price = atoi(tokens[price_idx]);
                if (strcmp(tokens[2], "card") == 0) {
                    if (!name_has_double_spaces(line, tokens, 3, price_idx - 1)) {
                        char *name = join_tokens(tokens, 3, price_idx - 1);
                        if (is_valid_name(name)) {
                            if (world.gold < price) printf("Not enough gold\n");
                            else { world.gold -= price; gain_card(name); printf("Card added: %s\n", name); }
                            valid = true;
                        }
                        free(name);
                    }
                } else if (strcmp(tokens[2], "relic") == 0) {
                    if (!name_has_double_spaces(line, tokens, 3, price_idx - 1)) {
                        char *name = join_tokens(tokens, 3, price_idx - 1);
                        if (is_valid_name(name)) {
                            if (world.gold < price) printf("Not enough gold\n");
                            else {
                                bool already = false; RelicNode *r = world.relics; while(r){if(strcmp(r->name, name)==0){already=true;break;}r=r->next;}
                                if (already) printf("Already has relic: %s\n", name);
                                else { world.gold -= price; gain_relic(name); printf("Relic obtained: %s\n", name); }
                            }
                            valid = true;
                        }
                        free(name);
                    }
                } else if (strcmp(tokens[2], "potion") == 0) {
                    if (!name_has_double_spaces(line, tokens, 3, price_idx - 1)) {
                        char *name = join_tokens(tokens, 3, price_idx - 1);
                        if (is_valid_name(name)) {
                            if (world.gold < price) printf("Not enough gold\n");
                            else {
                                if (world.potion_count >= MAX_POTIONS) printf("Potion belt is full\n");
                                else { world.gold -= price; gain_potion(name); printf("Potion obtained: %s\n", name); }
                            }
                            valid = true;
                        }
                        free(name);
                    }
                }
            }
        }
        else if (strcmp(tokens[1], "removes") == 0 && count >= 4) {
            if (strcmp(tokens[2], "card") == 0) {
                if (!name_has_double_spaces(line, tokens, 3, count - 1)) {
                    char *name = join_tokens(tokens, 3, count - 1);
                    if (is_valid_name(name)) {
                        if (remove_card(name, false)) printf("Card removed: %s\n", name);
                        else printf("Card not found: %s\n", name);
                        valid = true;
                    }
                    free(name);
                }
            } else if (count >= 5 && strcmp(tokens[2], "upgraded") == 0 && strcmp(tokens[3], "card") == 0) {
                if (!name_has_double_spaces(line, tokens, 4, count - 1)) {
                    char *name = join_tokens(tokens, 4, count - 1);
                    if (is_valid_name(name)) {
                        if (remove_card(name, true)) printf("Upgraded card removed: %s\n", name);
                        else printf("Upgraded card not found: %s\n", name);
                        valid = true;
                    }
                    free(name);
                }
            }
        }
        else if (count >= 4 && strcmp(tokens[1], "upgrades") == 0 && strcmp(tokens[2], "card") == 0) {
            if (!name_has_double_spaces(line, tokens, 3, count - 1)) {
                char *name = join_tokens(tokens, 3, count - 1);
                if (is_valid_name(name)) {
                    if (upgrade_card(name)) printf("Card upgraded: %s\n", name);
                    else printf("Card not found: %s\n", name);
                    valid = true;
                }
                free(name);
            }
        }
        else if (count == 4 && strcmp(tokens[1], "enters") == 0 && strcmp(tokens[3], "room") == 0) {
            RoomType rt = str_to_room_type(tokens[2]);
            if (rt != ROOM_NONE) { enter_room(rt); printf("Entered %s room\n", tokens[2]); valid = true; }
        }
        else if (strcmp(tokens[1], "learns") == 0 && count >= 7) {
            char *type = tokens[2];
            if (strcmp(type, "card") == 0 || strcmp(type, "relic") == 0 || strcmp(type, "potion") == 0) {
                int idx = -1;
                for (int i = 4; i < count - 4; i++) {
                    if (strcmp(tokens[i], "is") == 0 && strcmp(tokens[i+1], "effective") == 0 && strcmp(tokens[i+2], "against") == 0) { idx = i; break; }
                }
                if (idx != -1) {
                    if (!name_has_double_spaces(line, tokens, 3, idx - 1) && !name_has_double_spaces(line, tokens, idx + 3, count - 1)) {
                        char *name = join_tokens(tokens, 3, idx - 1); char *enemy = join_tokens(tokens, idx + 3, count - 1);
                        if (is_valid_name(name) && is_valid_name(enemy)) {
                            int res = record_effectiveness(enemy, type, name);
                            if (res == 1) printf("Codex entry created: %s\n", enemy);
                            else if (res == 2) printf("Codex entry updated: %s\n", enemy);
                            else printf("Effectiveness already noted\n");
                            valid = true;
                        }
                        free(name); free(enemy);
                    }
                }
            }
        }
        else if (strcmp(tokens[1], "fights") == 0) {
            if (count >= 5 && strcmp(tokens[count-3], "for") == 0 && strcmp(tokens[count-1], "gold") == 0) {
                if (is_positive_integer(tokens[count-2])) {
                    if (!name_has_double_spaces(line, tokens, 2, count - 4)) {
                        char *enemy = join_tokens(tokens, 2, count - 4);
                        if (is_valid_name(enemy)) { fight(enemy, atoi(tokens[count-2])); valid = true; }
                        free(enemy);
                    }
                }
            } else {
                if (!name_has_double_spaces(line, tokens, 2, count - 1)) {
                    char *enemy = join_tokens(tokens, 2, count - 1);
                    if (is_valid_name(enemy)) { fight(enemy, 0); valid = true; }
                    free(enemy);
                }
            }
        }
        else if (count == 4 && strcmp(tokens[3], "hp") == 0 && strcmp(tokens[1], "heals") == 0) {
            if (is_positive_integer(tokens[2])) {
                world.hp += atoi(tokens[2]); if (world.hp > world.max_hp) world.hp = world.max_hp;
                printf("Ironclad heals to %d\n", world.hp); valid = true;
            }
        } else if (count == 4 && strcmp(tokens[3], "damage") == 0 && strcmp(tokens[1], "takes") == 0) {
            if (is_positive_integer(tokens[2])) {
                world.hp -= atoi(tokens[2]); if (world.hp < 0) world.hp = 0;
                printf("Ironclad health drops to %d\n", world.hp); valid = true;
            }
        }
        else if (count >= 4 && strcmp(tokens[1], "discards") == 0 && strcmp(tokens[2], "potion") == 0) {
            if (!name_has_double_spaces(line, tokens, 3, count - 1)) {
                char *name = join_tokens(tokens, 3, count - 1);
                if (is_valid_name(name)) {
                    bool found = false;
                    for (int i = 0; i < world.potion_count; i++) {
                        if (strcmp(world.potions[i].name, name) == 0) {
                            free(world.potions[i].name); for (int j = i; j < world.potion_count - 1; j++) world.potions[j] = world.potions[j+1];
                            world.potion_count--; printf("Potion discarded: %s\n", name); found = true; break;
                        }
                    }
                    if (!found) printf("Potion not found: %s\n", name);
                    valid = true;
                }
                free(name);
            }
        }
        else if (strcmp(tokens[1], "sells") == 0 && count >= 6 && strcmp(tokens[count-1], "gold") == 0 && strcmp(tokens[count-2], "for") == 0) {
            int price_idx = count - 3;
            if (is_positive_integer(tokens[price_idx])) {
                int price = atoi(tokens[price_idx]);
                if (strcmp(tokens[2], "card") == 0) {
                    if (!name_has_double_spaces(line, tokens, 3, price_idx - 1)) {
                        char *name = join_tokens(tokens, 3, price_idx - 1);
                        if (is_valid_name(name)) {
                            if (remove_card(name, false)) { world.gold += price; printf("Card sold: %s\n", name); }
                            else printf("Card not found: %s\n", name);
                            valid = true;
                        }
                        free(name);
                    }
                } else if (count >= 7 && strcmp(tokens[2], "upgraded") == 0 && strcmp(tokens[3], "card") == 0) {
                    if (!name_has_double_spaces(line, tokens, 4, price_idx - 1)) {
                        char *name = join_tokens(tokens, 4, price_idx - 1);
                        if (is_valid_name(name)) {
                            if (remove_card(name, true)) { world.gold += price; printf("Upgraded card sold: %s\n", name); }
                            else printf("Upgraded card not found: %s\n", name);
                            valid = true;
                        }
                        free(name);
                    }
                } else if (strcmp(tokens[2], "potion") == 0) {
                    if (!name_has_double_spaces(line, tokens, 3, price_idx - 1)) {
                        char *name = join_tokens(tokens, 3, price_idx - 1);
                        if (is_valid_name(name)) {
                            bool found = false;
                            for (int i = 0; i < world.potion_count; i++) {
                                if (strcmp(world.potions[i].name, name) == 0) {
                                    free(world.potions[i].name); for (int j = i; j < world.potion_count - 1; j++) world.potions[j] = world.potions[j+1];
                                    world.potion_count--; world.gold += price; printf("Potion sold: %s\n", name); found = true; break;
                                }
                            }
                            if (!found) printf("Potion not found: %s\n", name);
                            valid = true;
                        }
                        free(name);
                    }
                }
            }
        }
        else if (count >= 6 && strcmp(tokens[1], "marks") == 0 && strcmp(tokens[2], "card") == 0 && strcmp(tokens[count-2], "as") == 0 && strcmp(tokens[count-1], "exhaust") == 0) {
            if (!name_has_double_spaces(line, tokens, 3, count - 3)) {
                char *name = join_tokens(tokens, 3, count - 3);
                if (is_valid_name(name)) {
                    if (is_exhaust(name)) printf("Card already exhausts: %s\n", name);
                    else { mark_exhaust(name); printf("Card marked as exhaust: %s\n", name); }
                    valid = true;
                }
                free(name);
            }
        }
    }
    // QUERY COMMANDS
    else if (count >= 2 && strcmp(tokens[count-1], "?") == 0) {
        if (count == 3 && strcmp(tokens[0], "Total") == 0 && strcmp(tokens[1], "gold") == 0) { query_gold(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Floor") == 0) { query_floor(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Where") == 0) { query_where(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Health") == 0) { query_health(); valid = true; }
        else if (count == 3 && strcmp(tokens[0], "Deck") == 0 && strcmp(tokens[1], "size") == 0) { query_deck_size(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Deck") == 0) { query_deck(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Relics") == 0) { query_relics(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Potions") == 0) { query_potions(); valid = true; }
        else if (count == 2 && strcmp(tokens[0], "Exhausts") == 0) { query_exhausts(); valid = true; }
        else if (count >= 4 && strcmp(tokens[0], "Total") == 0 && strcmp(tokens[1], "card") == 0) {
            if (!name_has_double_spaces(line, tokens, 2, count - 2)) {
                char *name = join_tokens(tokens, 2, count - 2); if (is_valid_name(name)) { printf("%d\n", get_total_card_count(name)); valid = true; } free(name);
            }
        } else if (count >= 5 && strcmp(tokens[0], "Total") == 0 && strcmp(tokens[1], "upgraded") == 0 && strcmp(tokens[2], "card") == 0) {
            if (!name_has_double_spaces(line, tokens, 3, count - 2)) {
                char *name = join_tokens(tokens, 3, count - 2); if (is_valid_name(name)) { printf("%d\n", get_upgraded_card_count(name)); valid = true; } free(name);
            }
        } else if (count >= 6 && strcmp(tokens[0], "What") == 0 && strcmp(tokens[1], "is") == 0 && strcmp(tokens[2], "effective") == 0 && strcmp(tokens[3], "against") == 0) {
            if (!name_has_double_spaces(line, tokens, 4, count - 2)) {
                char *enemy = join_tokens(tokens, 4, count - 2); if (is_valid_name(enemy)) { query_effective(enemy); valid = true; } free(enemy);
            }
        } else if (count >= 3 && strcmp(tokens[0], "Defeated") == 0) {
            if (!name_has_double_spaces(line, tokens, 1, count - 2)) {
                char *enemy = join_tokens(tokens, 1, count - 2); if (is_valid_name(enemy)) { query_defeated(enemy); valid = true; } free(enemy);
            }
        }
    }

    if (!valid) printf("INVALID\n");
    free_tokens(tokens, count);
}

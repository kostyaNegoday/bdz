#include "game.h"
#include "save.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *names[] = {"Аня", "Борис"};
    const char *path = "build/test_match.save";
    Game source = {0};
    Game restored = {0};
    assert(game_new(&source, names, 2) == GAME_OK);
    assert(game_draw(&source) == GAME_OK);
    assert(game_validate(&source));
    assert(save_write(path, &source));
    assert(save_load(path, &restored));
    assert(game_validate(&restored));
    assert(restored.player_count == source.player_count);
    assert(restored.phase == source.phase);
    assert(restored.current_player == source.current_player);
    assert(restored.deck.count == source.deck.count);
    const CardNode *x = source.deck.top;
    const CardNode *y = restored.deck.top;
    for (; x != NULL && y != NULL; x = x->next, y = y->next) {
        assert(x->card.id == y->card.id);
    }
    assert(x == NULL && y == NULL);
    for (int i = 0; i < source.player_count; ++i) {
        assert(strcmp(restored.players[i].name, source.players[i].name) == 0);
        assert(restored.players[i].wins == source.players[i].wins);
        assert(restored.players[i].hand.count == source.players[i].hand.count);
        CardNode *a = source.players[i].hand.head;
        CardNode *b = restored.players[i].hand.head;
        while (a != NULL && b != NULL) {
            assert(a->card.id == b->card.id);
            a = a->next;
            b = b->next;
        }
        assert(a == NULL && b == NULL);
    }

    int old_turn = restored.current_player;
    FILE *file = fopen(path, "w");
    assert(file != NULL);
    assert(fputs("GAME21 2\n2\n", file) >= 0); /* truncated file */
    assert(fclose(file) == 0);
    assert(!save_load(path, &restored));
    assert(game_validate(&restored) && restored.current_player == old_turn);

    /* A duplicated card must also be rejected without touching the game. */
    assert(save_write(path, &source));
    const char *corrupt_path = "build/test_match_corrupt.save";
    file = fopen(path, "r");
    FILE *corrupt = fopen(corrupt_path, "w");
    assert(file != NULL && corrupt != NULL);
    char line[128];
    int first_id = -1;
    for (int line_number = 0; fgets(line, sizeof line, file) != NULL; ++line_number) {
        if (line_number == 5) assert(sscanf(line, "%d", &first_id) == 1);
        if (line_number == 6) {
            assert(fprintf(corrupt, "%d\n", first_id) > 0);
        } else {
            assert(fputs(line, corrupt) >= 0);
        }
    }
    assert(first_id >= 0);
    assert(fclose(file) == 0 && fclose(corrupt) == 0);
    assert(!save_load(corrupt_path, &restored));
    assert(game_validate(&restored) && restored.current_player == old_turn);

    game_destroy(&source);
    game_destroy(&restored);
    char save_path[SAVE_PATH_CAPACITY];
    assert(save_make_path("match_1-A", save_path, (int)sizeof save_path));
    assert(strcmp(save_path, "match_1-A.save") == 0);
    assert(!save_make_path("", save_path, (int)sizeof save_path));
    assert(!save_make_path("../secret", save_path, (int)sizeof save_path));
    assert(!save_make_path("a b", save_path, (int)sizeof save_path));
    assert(!save_make_path("матч", save_path, (int)sizeof save_path));
    assert(!save_make_path("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", save_path, (int)sizeof save_path));

    remove(path);
    remove(corrupt_path);
    puts("save: OK");
    return 0;
}

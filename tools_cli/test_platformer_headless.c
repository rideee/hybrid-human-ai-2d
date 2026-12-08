/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platformer.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "platformer test failed at line %d: %s\n", __LINE__, #condition); return 1; \
} } while (0)

static EngineStatus load_map(Arena *arena, const char **json, size_t *size)
{
    FILE *file = fopen("assets/platformer/maps/level01.json", "rb");
    long length;
    void *data;
    if (file == NULL) return ENGINE_STATUS_FAILURE;
    (void)fseek(file, 0, SEEK_END);
    length = ftell(file);
    (void)fseek(file, 0, SEEK_SET);
    if (length <= 0) { fclose(file); return ENGINE_STATUS_FAILURE; }
    data = arena_alloc(arena, (size_t)length, 1u);
    if (data == NULL) { fclose(file); return ENGINE_STATUS_OUT_OF_MEMORY; }
    if (fread(data, 1u, (size_t)length, file) != (size_t)length) {
        fclose(file);
        return ENGINE_STATUS_FAILURE;
    }
    fclose(file);
    *json = (const char *)data;
    *size = (size_t)length;
    return ENGINE_STATUS_OK;
}

static int init_game(PlatformerGame *game, Arena *loading)
{
    const char *json;
    size_t size;
    if (load_map(loading, &json, &size) != ENGINE_STATUS_OK) return 0;
    return platformer_init(game, json, size) == ENGINE_STATUS_OK;
}

int main(void)
{
    Arena loading_a;
    Arena loading_b;
    PlatformerGame a;
    PlatformerGame b;
    InputPhysicalState physical;
    int tick;
    memset(&physical, 0, sizeof(physical));
    CHECK(arena_init(&loading_a, 1024u * 1024u) == ENGINE_STATUS_OK);
    CHECK(arena_init(&loading_b, 1024u * 1024u) == ENGINE_STATUS_OK);
    CHECK(init_game(&a, &loading_a));
    CHECK(init_game(&b, &loading_b));

    physical.keys[68] = 1u;
    for (tick = 0; tick < 90; ++tick) {
        if (tick == 20) physical.keys[32] = 1u;
        if (tick == 28) physical.keys[32] = 0u;
        CHECK(platformer_tick(&a, &physical) == ENGINE_STATUS_OK);
        CHECK(platformer_tick(&b, &physical) == ENGINE_STATUS_OK);
        CHECK(memcmp(&a.player, &b.player, sizeof(Aabb)) == 0);
        CHECK(a.tick == b.tick && a.deaths == b.deaths);
    }
    CHECK(a.player.min.x > 2.0f);
    CHECK(a.tick == 90u);

    platformer_respawn(&b);
    b.tick = 0u;
    memset(&physical, 0, sizeof(physical));
    for (tick = 0; tick < 900 && !b.completed; ++tick) {
        float x = b.player.min.x;
        int jump_zone = (x > 9.8f && x < 14.0f) || (x > 17.0f && x < 23.0f) ||
                        (x > 29.0f && x < 34.0f) || (x > 38.0f && x < 43.0f);
        physical.keys[68] = 1u;
        physical.keys[32] = (uint8_t)jump_zone;
        physical.keys[69] = (uint8_t)(!b.switch_active && b.player.min.x > 28.8f && b.player.min.x < 30.0f);
        CHECK(platformer_tick(&b, &physical) == ENGINE_STATUS_OK);
    }
    if (!b.completed) {
        fprintf(stderr, "bot stopped at x=%.3f y=%.3f deaths=%u switch=%d tick=%llu\n",
                b.player.min.x, b.player.min.y, b.deaths, b.switch_active,
                (unsigned long long)b.tick);
    }
    CHECK(b.completed);
    CHECK(b.switch_active);
    CHECK(b.deaths < 10u);

    platformer_respawn(&a);
    memset(&physical, 0, sizeof(physical));
    physical.keys[32] = 1u;
    CHECK(platformer_tick(&a, &physical) == ENGINE_STATUS_OK);
    CHECK(a.player_velocity.y < 0.0f);
    CHECK((a.events & PLATFORMER_EVENT_JUMP) != 0u);

    memset(&physical, 0, sizeof(physical));
    a.player.min.x = a.enemy.min.x;
    a.player.max.x = a.player.min.x + 0.65f;
    a.player.max.y = a.enemy.min.y + 0.02f;
    a.player.min.y = a.player.max.y - 0.90f;
    a.previous_player = a.player;
    a.previous_player.max.y = a.enemy.min.y - 0.05f;
    a.player_velocity.y = 3.0f;
    CHECK(platformer_tick(&a, &physical) == ENGINE_STATUS_OK);
    CHECK(!a.enemy_active);
    CHECK((a.events & PLATFORMER_EVENT_STOMP) != 0u);

    a.player.min.x = 29.0f;
    a.player.max.x = 29.65f;
    a.player.min.y = 11.1f;
    a.player.max.y = 12.0f;
    physical.keys[69] = 1u;
    CHECK(platformer_tick(&a, &physical) == ENGINE_STATUS_OK);
    CHECK(a.switch_active);
    a.checkpoint = 1;
    CHECK(platformer_save(&a, "platformer_test.sav") == ENGINE_STATUS_OK);
    a.switch_active = 0;
    a.enemy_active = 1;
    a.checkpoint = 0;
    CHECK(platformer_load(&a, "platformer_test.sav") == ENGINE_STATUS_OK);
    CHECK(a.switch_active && !a.enemy_active && a.checkpoint);
    {
        FILE *corrupt = fopen("platformer_test.sav", "wb");
        CHECK(corrupt != NULL);
        CHECK(fwrite("bad", 1u, 3u, corrupt) == 3u);
        fclose(corrupt);
    }
    CHECK(platformer_load(&a, "platformer_test.sav") != ENGINE_STATUS_OK);

    a.player.min.x = 45.0f;
    a.player.max.x = 45.65f;
    memset(&physical, 0, sizeof(physical));
    CHECK(platformer_tick(&a, &physical) == ENGINE_STATUS_OK);
    CHECK(a.completed);
    CHECK((a.events & PLATFORMER_EVENT_COMPLETE) != 0u);

    remove("platformer_test.sav");
    platformer_shutdown(&a);
    platformer_shutdown(&b);
    arena_free(&loading_a);
    arena_free(&loading_b);
    printf("platformer_headless: deterministic replay, jump, stomp, objective, save/load, and completion passed\n");
    return 0;
}

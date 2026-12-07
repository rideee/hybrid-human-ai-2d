/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/ecs.h"
#include "engine/json.h"
#include "engine/reflection.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n",                   \
                    #condition, __FILE__, __LINE__);                           \
            return 1;                                                          \
        }                                                                      \
    } while (0)

typedef struct Transform {
    float x;
    float y;
} Transform;

typedef struct CharacterStats {
    bool active;
    int32_t health;
    int32_t max_health;
    float move_speed;
    Vector2 spawn;
    int32_t state;
    char tag[16];
    Color tint;
} CharacterStats;

static const FieldDescriptor CHARACTER_FIELDS[] = {
    {"health", FIELD_TYPE_INT, offsetof(CharacterStats, health), sizeof(int32_t), 0.0, 1000.0, NULL, 0u},
    {"active", FIELD_TYPE_BOOL, offsetof(CharacterStats, active), sizeof(bool), 0.0, 1.0, NULL, 0u},
    {"spawn", FIELD_TYPE_VEC2, offsetof(CharacterStats, spawn), sizeof(Vector2), -10000.0, 10000.0, NULL, 0u},
    {"tag", FIELD_TYPE_STRING, offsetof(CharacterStats, tag), sizeof(((CharacterStats *)0)->tag), 0.0, 0.0, NULL, 0u},
    {"max_health", FIELD_TYPE_INT, offsetof(CharacterStats, max_health), sizeof(int32_t), 1.0, 1000.0, NULL, 0u},
    {"tint", FIELD_TYPE_COLOR, offsetof(CharacterStats, tint), sizeof(Color), 0.0, 255.0, NULL, 0u},
    {"move_speed", FIELD_TYPE_FLOAT, offsetof(CharacterStats, move_speed), sizeof(float), 0.0, 500.0, NULL, 0u},
    {"state", FIELD_TYPE_ENUM, offsetof(CharacterStats, state), sizeof(int32_t), 0.0, 3.0, NULL, 0u}
};

static const StructDescriptor CHARACTER_DESCRIPTOR = {
    "CharacterStats", sizeof(CharacterStats), ENGINE_ARRAY_COUNT(CHARACTER_FIELDS), CHARACTER_FIELDS
};

static int test_ecs(void)
{
    Arena arena = {0};
    Ecs ecs;
    Entity first;
    Entity second;
    Entity recycled;
    Transform first_transform = {10.0f, 11.0f};
    Transform second_transform = {20.0f, 21.0f};
    Transform *read;

    CHECK(arena_init(&arena, 1024u * 1024u) == ENGINE_STATUS_OK);
    CHECK(ecs_init(&ecs, &arena, 128u, 4u) == ENGINE_STATUS_OK);
    CHECK(ecs_register_component(&ecs, 1u, sizeof(Transform), _Alignof(Transform)) == ENGINE_STATUS_OK);
    CHECK(ecs_register_component(&ecs, 1u, sizeof(Transform), _Alignof(Transform)) == ENGINE_STATUS_INVALID_ARGUMENT);

    first = ecs_create_entity(&ecs);
    second = ecs_create_entity(&ecs);
    CHECK(first != ECS_INVALID_ENTITY);
    CHECK(second != ECS_INVALID_ENTITY);
    CHECK(ecs_entity_index(first) == 0u);
    CHECK(ecs_entity_generation(first) == 1u);
    CHECK(ecs_entity_alive(&ecs, first));

    CHECK(ecs_add_component(&ecs, first, 1u, &first_transform) == ENGINE_STATUS_OK);
    CHECK(ecs_add_component(&ecs, second, 1u, &second_transform) == ENGINE_STATUS_OK);
    CHECK(ecs_component_count(&ecs, 1u) == 2u);
    CHECK(ecs_add_component(&ecs, first, 1u, &first_transform) == ENGINE_STATUS_INVALID_STATE);

    CHECK(ecs_remove_component(&ecs, first, 1u) == ENGINE_STATUS_OK);
    CHECK(ecs_component_count(&ecs, 1u) == 1u);
    read = (Transform *)ecs_get_component(&ecs, second, 1u);
    CHECK(read != NULL);
    CHECK(read->x == 20.0f);
    CHECK(!ecs_has_component(&ecs, first, 1u));

    CHECK(ecs_destroy_entity(&ecs, second) == ENGINE_STATUS_OK);
    CHECK(!ecs_entity_alive(&ecs, second));
    CHECK(ecs_get_component(&ecs, second, 1u) == NULL);
    recycled = ecs_create_entity(&ecs);
    CHECK(ecs_entity_index(recycled) == ecs_entity_index(second));
    CHECK(ecs_entity_generation(recycled) == 2u);
    CHECK(ecs_entity_alive(&ecs, recycled));
    CHECK(!ecs_entity_alive(&ecs, second));

    CHECK(ecs_add_component(&ecs, recycled, 1u, &second_transform) == ENGINE_STATUS_OK);
    CHECK(ecs_destroy_entity(&ecs, recycled) == ENGINE_STATUS_OK);
    CHECK(ecs_component_count(&ecs, 1u) == 0u);
    CHECK(ecs_destroy_entity(&ecs, recycled) == ENGINE_STATUS_INVALID_ARGUMENT);
    arena_free(&arena);
    return 0;
}

static CharacterStats sample_character(void)
{
    CharacterStats value;

    memset(&value, 0, sizeof(value));
    value.active = true;
    value.health = 80;
    value.max_health = 100;
    value.move_speed = 142.5f;
    value.spawn.x = 32.0f;
    value.spawn.y = -64.0f;
    value.state = 2;
    memcpy(value.tag, "PLAYER", sizeof("PLAYER"));
    value.tint.r = 10u;
    value.tint.g = 20u;
    value.tint.b = 30u;
    value.tint.a = 255u;
    return value;
}

static int test_json_round_trip(void)
{
    CharacterStats source = sample_character();
    CharacterStats restored;
    char first[2048];
    char second[2048];
    const char *active;
    const char *health;
    const char *max_health;
    const char *move_speed;

    memset(&restored, 0, sizeof(restored));
    CHECK(json_write_struct(&CHARACTER_DESCRIPTOR, &source, first, sizeof(first)) == ENGINE_STATUS_OK);
    CHECK(json_write_struct(&CHARACTER_DESCRIPTOR, &source, second, sizeof(second)) == ENGINE_STATUS_OK);
    CHECK(strcmp(first, second) == 0);

    active = strstr(first, "\"active\"");
    health = strstr(first, "\"health\"");
    max_health = strstr(first, "\"max_health\"");
    move_speed = strstr(first, "\"move_speed\"");
    CHECK(active != NULL && health != NULL && max_health != NULL && move_speed != NULL);
    CHECK(active < health);
    CHECK(health < max_health);
    CHECK(max_health < move_speed);
    CHECK(strstr(first, "\"a\":255,\"b\":30,\"g\":20,\"r\":10") != NULL);

    CHECK(json_read_struct(&CHARACTER_DESCRIPTOR, first, strlen(first), &restored) == ENGINE_STATUS_OK);
    CHECK(memcmp(&source, &restored, sizeof(source)) == 0);
    CHECK(json_write_struct(&CHARACTER_DESCRIPTOR, &source, second, 8u) == ENGINE_STATUS_BUFFER_TOO_SMALL);
    return 0;
}

static int test_json_validation(void)
{
    static const char invalid_health[] =
        "{\"active\":true,\"health\":1001,\"max_health\":100,\"move_speed\":10,\"spawn\":{\"x\":0,\"y\":0},\"state\":1,\"tag\":\"P\",\"tint\":{\"r\":1,\"g\":2,\"b\":3,\"a\":4}}";
    static const char unknown_field[] =
        "{\"active\":true,\"health\":10,\"max_health\":100,\"move_speed\":10,\"spawn\":{\"x\":0,\"y\":0},\"state\":1,\"tag\":\"P\",\"tint\":{\"r\":1,\"g\":2,\"b\":3,\"a\":4},\"unknown\":1}";
    static const char invalid_color[] =
        "{\"active\":true,\"health\":10,\"max_health\":100,\"move_speed\":10,\"spawn\":{\"x\":0,\"y\":0},\"state\":1,\"tag\":\"P\",\"tint\":{\"r\":1,\"g\":2,\"b\":3,\"a\":300}}";
    CharacterStats value = sample_character();

    CHECK(json_read_struct(&CHARACTER_DESCRIPTOR, "{", 1u, &value) == ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(json_read_struct(&CHARACTER_DESCRIPTOR, "{}", 2u, &value) == ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(json_read_struct(&CHARACTER_DESCRIPTOR, invalid_health,
                           strlen(invalid_health), &value) == ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(json_read_struct(&CHARACTER_DESCRIPTOR, unknown_field,
                           strlen(unknown_field), &value) == ENGINE_STATUS_VALIDATION_ERROR);
    CHECK(json_read_struct(&CHARACTER_DESCRIPTOR, invalid_color,
                           strlen(invalid_color), &value) == ENGINE_STATUS_VALIDATION_ERROR);
    return 0;
}

int main(void)
{
    CHECK(test_ecs() == 0);
    CHECK(test_json_round_trip() == 0);
    CHECK(test_json_validation() == 0);

    puts("ECS/JSON TESTS PASSED: sparse sets, generations, swap-remove, deterministic round-trip, strict validation");
    return 0;
}

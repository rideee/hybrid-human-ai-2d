/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "platformer.h"
#include "engine/asset_pack.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    Arena loading;
    PlatformerGame game;
    AssetPack pack;
    AssetPackEntry map;
    InputPhysicalState input;
    int result = 1;
    if (argc != 2) return 2;
    memset(&loading, 0, sizeof(loading));
    memset(&game, 0, sizeof(game));
    memset(&input, 0, sizeof(input));
    if (arena_init(&loading, 4u * 1024u * 1024u) != ENGINE_STATUS_OK) return 1;
    if (asset_pack_load(argv[1], &loading, &pack) != ENGINE_STATUS_OK ||
        asset_pack_find(&pack, ASSET_TYPE_JSON, "maps/level01.json", &map) == NULL) goto cleanup;
    if (platformer_init(&game, (const char *)map.data, map.size) != ENGINE_STATUS_OK) goto cleanup;
    input.keys[68] = 1u;
    if (platformer_tick(&game, &input) != ENGINE_STATUS_OK || game.player.min.x <= 2.0f) goto cleanup;
    printf("platformer_pack_validate: packed map and shared simulation passed\n");
    result = 0;
cleanup:
    platformer_shutdown(&game);
    arena_free(&loading);
    return result;
}

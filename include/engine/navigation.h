/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_NAVIGATION_H
#define ENGINE_NAVIGATION_H

#include "engine/tilemap.h"

#include <stddef.h>
#include <stdint.h>

/* Four-way A*: up, left, right, down; equal scores use the lower tile index. */
EngineStatus ENGINE_CALL navigation_find_path(const Tilemap *map,
                                             Arena *scratch,
                                             TilePoint start,
                                             TilePoint goal,
                                             TilePoint **path,
                                             size_t *path_count);
EngineStatus ENGINE_CALL navigation_validate_checkpoints(const Tilemap *map,
                                                        Arena *scratch,
                                                        const TilePoint *checkpoints,
                                                        size_t checkpoint_count);

#endif /* ENGINE_NAVIGATION_H */

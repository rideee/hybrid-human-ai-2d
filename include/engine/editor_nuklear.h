/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_NUKLEAR_H
#define ENGINE_NUKLEAR_H

#include "engine/types.h"

#include <stddef.h>

struct nk_context;
typedef struct EditorNuklear EditorNuklear;

size_t ENGINE_CALL editor_nuklear_size(void);
EngineStatus ENGINE_CALL editor_nuklear_init(EditorNuklear *backend);
void ENGINE_CALL editor_nuklear_shutdown(EditorNuklear *backend);
struct nk_context *ENGINE_CALL editor_nuklear_context(EditorNuklear *backend);
void ENGINE_CALL editor_nuklear_input(EditorNuklear *backend);
void ENGINE_CALL editor_nuklear_render(EditorNuklear *backend);

#endif /* ENGINE_NUKLEAR_H */

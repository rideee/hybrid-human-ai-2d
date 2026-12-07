/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef ENGINE_EVENTS_H
#define ENGINE_EVENTS_H

#include "engine/arena.h"
#include "engine/ecs.h"
#include "engine/types.h"

#include <stddef.h>
#include <stdint.h>

typedef enum EngineEventType {
    ENGINE_EVENT_TRIGGER = 1,
    ENGINE_EVENT_DEATH = 2,
    ENGINE_EVENT_INTERACTION = 3,
    ENGINE_EVENT_SWITCH = 4,
    ENGINE_EVENT_ON_ANIM_FRAME = 5,
    ENGINE_EVENT_USER = 256
} EngineEventType;

typedef struct EngineEvent {
    uint32_t type;
    uint32_t sequence;
    uint64_t tick;
    Entity source;
    Entity target;
    int32_t value;
    uint32_t frame;
} EngineEvent;

typedef struct EventQueue {
    EngineEvent *events;
    uint32_t capacity;
    uint32_t count;
    uint32_t cursor;
    uint32_t next_sequence;
} EventQueue;

typedef struct WorldFlags {
    uint64_t bits[4];
} WorldFlags;

/* Storage must come from the current Frame/Scratch arena and be recreated per tick. */
EngineStatus ENGINE_CALL event_queue_init(EventQueue *queue,
                                         Arena *frame_arena,
                                         uint32_t capacity);
void ENGINE_CALL event_queue_clear(EventQueue *queue);
EngineStatus ENGINE_CALL event_publish(EventQueue *queue,
                                      uint32_t type,
                                      uint64_t tick,
                                      Entity source,
                                      Entity target,
                                      int32_t value,
                                      uint32_t frame);
/* Consumption is stable and FIFO. A consumed event is never returned again. */
const EngineEvent *ENGINE_CALL event_consume(EventQueue *queue);
const EngineEvent *ENGINE_CALL event_peek(const EventQueue *queue);
uint32_t ENGINE_CALL event_pending_count(const EventQueue *queue);

void ENGINE_CALL world_flags_clear(WorldFlags *flags);
EngineStatus ENGINE_CALL world_flags_set(WorldFlags *flags, uint32_t index, int value);
EngineStatus ENGINE_CALL world_flags_toggle(WorldFlags *flags, uint32_t index);
int ENGINE_CALL world_flags_get(const WorldFlags *flags, uint32_t index);

#endif /* ENGINE_EVENTS_H */

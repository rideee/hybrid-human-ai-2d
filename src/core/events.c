/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/events.h"

#include <string.h>

EngineStatus ENGINE_CALL event_queue_init(EventQueue *queue,
                                         Arena *frame_arena,
                                         uint32_t capacity)
{
    if (queue == NULL || frame_arena == NULL || capacity == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    memset(queue, 0, sizeof(*queue));
    queue->events = (EngineEvent *)arena_alloc(frame_arena,
                                               sizeof(EngineEvent) * capacity,
                                               _Alignof(EngineEvent));
    if (queue->events == NULL) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    queue->capacity = capacity;
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL event_queue_clear(EventQueue *queue)
{
    if (queue != NULL) {
        queue->count = 0u;
        queue->cursor = 0u;
        queue->next_sequence = 0u;
    }
}

EngineStatus ENGINE_CALL event_publish(EventQueue *queue,
                                      uint32_t type,
                                      uint64_t tick,
                                      Entity source,
                                      Entity target,
                                      int32_t value,
                                      uint32_t frame)
{
    EngineEvent *event;
    if (queue == NULL || type == 0u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    if (queue->count >= queue->capacity) {
        return ENGINE_STATUS_OUT_OF_MEMORY;
    }
    event = &queue->events[queue->count];
    event->type = type;
    event->sequence = queue->next_sequence;
    event->tick = tick;
    event->source = source;
    event->target = target;
    event->value = value;
    event->frame = frame;
    queue->count += 1u;
    queue->next_sequence += 1u;
    return ENGINE_STATUS_OK;
}

const EngineEvent *ENGINE_CALL event_consume(EventQueue *queue)
{
    if (queue == NULL || queue->cursor >= queue->count) {
        return NULL;
    }
    return &queue->events[queue->cursor++];
}

const EngineEvent *ENGINE_CALL event_peek(const EventQueue *queue)
{
    if (queue == NULL || queue->cursor >= queue->count) {
        return NULL;
    }
    return &queue->events[queue->cursor];
}

uint32_t ENGINE_CALL event_pending_count(const EventQueue *queue)
{
    return queue == NULL ? 0u : queue->count - queue->cursor;
}

void ENGINE_CALL world_flags_clear(WorldFlags *flags)
{
    if (flags != NULL) {
        memset(flags, 0, sizeof(*flags));
    }
}

EngineStatus ENGINE_CALL world_flags_set(WorldFlags *flags, uint32_t index, int value)
{
    uint64_t mask;
    if (flags == NULL || index >= 256u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    mask = UINT64_C(1) << (index % 64u);
    if (value != 0) {
        flags->bits[index / 64u] |= mask;
    } else {
        flags->bits[index / 64u] &= ~mask;
    }
    return ENGINE_STATUS_OK;
}

EngineStatus ENGINE_CALL world_flags_toggle(WorldFlags *flags, uint32_t index)
{
    if (flags == NULL || index >= 256u) {
        return ENGINE_STATUS_INVALID_ARGUMENT;
    }
    flags->bits[index / 64u] ^= UINT64_C(1) << (index % 64u);
    return ENGINE_STATUS_OK;
}

int ENGINE_CALL world_flags_get(const WorldFlags *flags, uint32_t index)
{
    if (flags == NULL || index >= 256u) {
        return 0;
    }
    return (flags->bits[index / 64u] & (UINT64_C(1) << (index % 64u))) != 0u;
}

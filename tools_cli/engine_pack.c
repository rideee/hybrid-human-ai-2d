/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/asset_pack.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MANIFEST_CAPACITY (1024u * 1024u)
#define INPUT_ARENA_CAPACITY (256u * 1024u * 1024u)

static int load_source(Arena *arena, const char *path, AssetPackInput *input)
{
    FILE *file = fopen(path, "rb");
    long length;
    void *data;
    if (file == NULL) return 0;
    if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) < 0L || fseek(file, 0L, SEEK_SET) != 0) {
        fclose(file); return 0;
    }
    data = arena_alloc(arena, (size_t)length + 1u, _Alignof(long double));
    if (data == NULL || (length > 0L && fread(data, 1u, (size_t)length, file) != (size_t)length) || fclose(file) != 0) return 0;
    input->data = data; input->size = (size_t)length;
    return 1;
}

int main(int argc, char **argv)
{
    Arena arena;
    char *manifest, *line, *next;
    AssetPackInput *inputs;
    uint32_t count = 0u;
    FILE *file;
    long length;
    EngineStatus status;
    if (argc != 3) {
        fprintf(stderr, "Usage: engine_pack <manifest> <output.hha>\n");
        return 2;
    }
    file = fopen(argv[1], "rb");
    if (file == NULL || fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) < 0L ||
        length > (long)MANIFEST_CAPACITY || fseek(file, 0L, SEEK_SET) != 0) {
        fprintf(stderr, "Cannot read manifest.\n");
        if (file != NULL) fclose(file);
        return 1;
    }
    if (arena_init(&arena, INPUT_ARENA_CAPACITY) != ENGINE_STATUS_OK) { fclose(file); return 1; }
    manifest = (char *)arena_alloc(&arena, (size_t)length + 1u, 1u);
    inputs = (AssetPackInput *)arena_alloc(&arena, ASSET_PACK_MAX_ENTRIES * sizeof(*inputs), _Alignof(AssetPackInput));
    if (manifest == NULL || inputs == NULL || fread(manifest, 1u, (size_t)length, file) != (size_t)length || fclose(file) != 0) {
        arena_free(&arena); return 1;
    }
    manifest[length] = '\0';
    line = manifest;
    while (line != NULL && *line != '\0') {
        char *first, *second;
        long type;
        next = strchr(line, '\n');
        if (next != NULL) { *next = '\0'; ++next; }
        length = (long)strlen(line);
        if (length > 0L && line[length - 1] == '\r') line[length - 1] = '\0';
        if (line[0] == '\0' || line[0] == '#') { line = next; continue; }
        if (count == ASSET_PACK_MAX_ENTRIES) { fprintf(stderr, "Too many entries.\n"); arena_free(&arena); return 1; }
        first = strchr(line, '|');
        second = first == NULL ? NULL : strchr(first + 1, '|');
        if (first == NULL || second == NULL || strchr(second + 1, '|') != NULL) {
            fprintf(stderr, "Invalid manifest line %u.\n", count + 1u); arena_free(&arena); return 1;
        }
        *first = '\0'; *second = '\0';
        type = strtol(line, NULL, 10);
        if (type < ASSET_TYPE_TEXTURE || type > ASSET_TYPE_JSON || first[1] == '\0' || second[1] == '\0') {
            fprintf(stderr, "Invalid asset entry.\n"); arena_free(&arena); return 1;
        }
        inputs[count].type = (AssetType)type;
        inputs[count].logical_path = first + 1;
        if (!load_source(&arena, second + 1, &inputs[count])) {
            fprintf(stderr, "Cannot read source: %s\n", second + 1); arena_free(&arena); return 1;
        }
        ++count;
        line = next;
    }
    status = asset_pack_write_file(argv[2], inputs, count);
    if (status != ENGINE_STATUS_OK) { fprintf(stderr, "Packing failed: %d.\n", (int)status); arena_free(&arena); return 1; }
    printf("Packed %u assets into %s\n", count, argv[2]);
    arena_free(&arena);
    return 0;
}

/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "engine/editor_nuklear.h"

#include "raylib.h"
#include "rlgl.h"

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define STBRP_STATIC
#define STBTT_STATIC
#define NK_IMPLEMENTATION
#include "nuklear.h"

#include <string.h>

#define EDITOR_NK_COMMAND_BYTES (256u * 1024u)
#define EDITOR_NK_VERTEX_BYTES (1024u * 1024u)
#define EDITOR_NK_ELEMENT_BYTES (512u * 1024u)

typedef struct EditorNkVertex {
    float position[2];
    float uv[2];
    nk_byte color[4];
} EditorNkVertex;

struct EditorNuklear {
    struct nk_context context;
    struct nk_font_atlas atlas;
    struct nk_draw_null_texture null_texture;
    struct nk_buffer commands;
    struct nk_buffer vertices;
    struct nk_buffer elements;
    Texture2D font_texture;
    unsigned char command_memory[EDITOR_NK_COMMAND_BYTES];
    unsigned char vertex_memory[EDITOR_NK_VERTEX_BYTES];
    unsigned char element_memory[EDITOR_NK_ELEMENT_BYTES];
};

size_t ENGINE_CALL editor_nuklear_size(void)
{
    return sizeof(EditorNuklear);
}

EngineStatus ENGINE_CALL editor_nuklear_init(EditorNuklear *backend)
{
    const void *pixels;
    int width = 0;
    int height = 0;
    Image image;
    if (backend == NULL) return ENGINE_STATUS_INVALID_ARGUMENT;
    memset(backend, 0, sizeof(*backend));
    nk_font_atlas_init_default(&backend->atlas);
    nk_font_atlas_begin(&backend->atlas);
    pixels = nk_font_atlas_bake(&backend->atlas, &width, &height, NK_FONT_ATLAS_RGBA32);
    if (pixels == NULL || width <= 0 || height <= 0) {
        nk_font_atlas_clear(&backend->atlas);
        return ENGINE_STATUS_FAILURE;
    }
    image.data = (void *)pixels;
    image.width = width;
    image.height = height;
    image.mipmaps = 1;
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    backend->font_texture = LoadTextureFromImage(image);
    if (!IsTextureValid(backend->font_texture)) {
        nk_font_atlas_clear(&backend->atlas);
        return ENGINE_STATUS_FAILURE;
    }
    nk_font_atlas_end(&backend->atlas, nk_handle_id((int)backend->font_texture.id),
                      &backend->null_texture);
    if (backend->atlas.default_font == NULL ||
        !nk_init_default(&backend->context, &backend->atlas.default_font->handle)) {
        UnloadTexture(backend->font_texture);
        nk_font_atlas_clear(&backend->atlas);
        return ENGINE_STATUS_FAILURE;
    }
    nk_buffer_init_fixed(&backend->commands, backend->command_memory,
                         sizeof(backend->command_memory));
    nk_buffer_init_fixed(&backend->vertices, backend->vertex_memory,
                         sizeof(backend->vertex_memory));
    nk_buffer_init_fixed(&backend->elements, backend->element_memory,
                         sizeof(backend->element_memory));
    nk_font_atlas_cleanup(&backend->atlas);
    return ENGINE_STATUS_OK;
}

void ENGINE_CALL editor_nuklear_shutdown(EditorNuklear *backend)
{
    if (backend == NULL) return;
    nk_free(&backend->context);
    nk_font_atlas_clear(&backend->atlas);
    if (IsTextureValid(backend->font_texture)) UnloadTexture(backend->font_texture);
    memset(backend, 0, sizeof(*backend));
}

struct nk_context *ENGINE_CALL editor_nuklear_context(EditorNuklear *backend)
{
    return backend != NULL ? &backend->context : NULL;
}

static int editor_nuklear_key_down(int key)
{
    return IsKeyDown(key) ? nk_true : nk_false;
}

void ENGINE_CALL editor_nuklear_input(EditorNuklear *backend)
{
    struct nk_context *ctx;
    int codepoint;
    if (backend == NULL) return;
    ctx = &backend->context;
    nk_input_begin(ctx);
    nk_input_motion(ctx, GetMouseX(), GetMouseY());
    nk_input_button(ctx, NK_BUTTON_LEFT, GetMouseX(), GetMouseY(),
                    editor_nuklear_key_down(MOUSE_BUTTON_LEFT));
    nk_input_button(ctx, NK_BUTTON_MIDDLE, GetMouseX(), GetMouseY(),
                    editor_nuklear_key_down(MOUSE_BUTTON_MIDDLE));
    nk_input_button(ctx, NK_BUTTON_RIGHT, GetMouseX(), GetMouseY(),
                    editor_nuklear_key_down(MOUSE_BUTTON_RIGHT));
    nk_input_scroll(ctx, nk_vec2(0.0f, GetMouseWheelMove()));
    nk_input_key(ctx, NK_KEY_CTRL,
                 editor_nuklear_key_down(KEY_LEFT_CONTROL) ||
                 editor_nuklear_key_down(KEY_RIGHT_CONTROL));
    nk_input_key(ctx, NK_KEY_SHIFT,
                 editor_nuklear_key_down(KEY_LEFT_SHIFT) ||
                 editor_nuklear_key_down(KEY_RIGHT_SHIFT));
    nk_input_key(ctx, NK_KEY_DEL, editor_nuklear_key_down(KEY_DELETE));
    nk_input_key(ctx, NK_KEY_ENTER, editor_nuklear_key_down(KEY_ENTER));
    nk_input_key(ctx, NK_KEY_TAB, editor_nuklear_key_down(KEY_TAB));
    nk_input_key(ctx, NK_KEY_BACKSPACE, editor_nuklear_key_down(KEY_BACKSPACE));
    nk_input_key(ctx, NK_KEY_UP, editor_nuklear_key_down(KEY_UP));
    nk_input_key(ctx, NK_KEY_DOWN, editor_nuklear_key_down(KEY_DOWN));
    nk_input_key(ctx, NK_KEY_LEFT, editor_nuklear_key_down(KEY_LEFT));
    nk_input_key(ctx, NK_KEY_RIGHT, editor_nuklear_key_down(KEY_RIGHT));
    nk_input_key(ctx, NK_KEY_COPY,
                 editor_nuklear_key_down(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_C));
    nk_input_key(ctx, NK_KEY_PASTE,
                 editor_nuklear_key_down(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V));
    nk_input_key(ctx, NK_KEY_CUT,
                 editor_nuklear_key_down(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_X));
    nk_input_key(ctx, NK_KEY_TEXT_UNDO,
                 editor_nuklear_key_down(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_Z));
    nk_input_key(ctx, NK_KEY_TEXT_REDO,
                 editor_nuklear_key_down(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_Y));
    codepoint = GetCharPressed();
    while (codepoint > 0) {
        nk_input_unicode(ctx, (nk_rune)codepoint);
        codepoint = GetCharPressed();
    }
    nk_input_end(ctx);
}

void ENGINE_CALL editor_nuklear_render(EditorNuklear *backend)
{
    static const struct nk_draw_vertex_layout_element layout[] = {
        {NK_VERTEX_POSITION, NK_FORMAT_FLOAT, NK_OFFSETOF(EditorNkVertex, position)},
        {NK_VERTEX_TEXCOORD, NK_FORMAT_FLOAT, NK_OFFSETOF(EditorNkVertex, uv)},
        {NK_VERTEX_COLOR, NK_FORMAT_R8G8B8A8, NK_OFFSETOF(EditorNkVertex, color)},
        {NK_VERTEX_LAYOUT_END}
    };
    struct nk_convert_config config;
    const struct nk_draw_command *command;
    const nk_draw_index *indices;
    nk_flags convert_result;
    if (backend == NULL) return;
    memset(&config, 0, sizeof(config));
    config.vertex_layout = layout;
    config.vertex_size = sizeof(EditorNkVertex);
    config.vertex_alignment = NK_ALIGNOF(EditorNkVertex);
    config.tex_null = backend->null_texture;
    config.circle_segment_count = 22u;
    config.curve_segment_count = 22u;
    config.arc_segment_count = 22u;
    config.global_alpha = 1.0f;
    config.shape_AA = NK_ANTI_ALIASING_ON;
    config.line_AA = NK_ANTI_ALIASING_ON;
    nk_buffer_clear(&backend->commands);
    nk_buffer_clear(&backend->vertices);
    nk_buffer_clear(&backend->elements);
    convert_result = nk_convert(&backend->context, &backend->commands, &backend->vertices,
                                &backend->elements, &config);
    if (convert_result != 0u) {
        nk_clear(&backend->context);
        return;
    }
    indices = (const nk_draw_index *)nk_buffer_memory_const(&backend->elements);
    nk_draw_foreach(command, &backend->context, &backend->commands) {
        nk_uint element;
        const EditorNkVertex *vertices =
            (const EditorNkVertex *)nk_buffer_memory_const(&backend->vertices);
        if (command->elem_count == 0u) continue;
        rlDrawRenderBatchActive();
        BeginScissorMode((int)command->clip_rect.x, (int)command->clip_rect.y,
                         (int)command->clip_rect.w, (int)command->clip_rect.h);
        rlSetTexture((unsigned int)command->texture.id);
        rlBegin(RL_TRIANGLES);
        for (element = 0u; element < command->elem_count; ++element) {
            const EditorNkVertex *vertex = &vertices[indices[element]];
            rlColor4ub(vertex->color[0], vertex->color[1], vertex->color[2], vertex->color[3]);
            rlNormal3f(0.0f, 0.0f, 1.0f);
            rlTexCoord2f(vertex->uv[0], vertex->uv[1]);
            rlVertex2f(vertex->position[0], vertex->position[1]);
        }
        rlEnd();
        rlDrawRenderBatchActive();
        rlSetTexture(0u);
        EndScissorMode();
        indices += command->elem_count;
    }
    {
        const struct nk_command *raw;
        Rectangle clip = {-8192.0f, -8192.0f, 16384.0f, 16384.0f};
        nk_foreach(raw, &backend->context) {
            if (raw->type == NK_COMMAND_SCISSOR) {
                const struct nk_command_scissor *scissor = (const struct nk_command_scissor *)raw;
                clip.x = (float)scissor->x;
                clip.y = (float)scissor->y;
                clip.width = (float)scissor->w;
                clip.height = (float)scissor->h;
            } else if (raw->type == NK_COMMAND_TEXT) {
                const struct nk_command_text *text = (const struct nk_command_text *)raw;
                char buffer[512];
                int length = text->length;
                Color color = {text->foreground.r, text->foreground.g,
                               text->foreground.b, text->foreground.a};
                if (length < 0) continue;
                if (length > (int)sizeof(buffer) - 1) length = (int)sizeof(buffer) - 1;
                memcpy(buffer, text->string, (size_t)length);
                buffer[length] = '\0';
                BeginScissorMode((int)clip.x, (int)clip.y, (int)clip.width, (int)clip.height);
                DrawTextEx(GetFontDefault(), buffer, (Vector2){(float)text->x, (float)text->y},
                           text->height, 1.0f, color);
                EndScissorMode();
            }
        }
    }
    nk_clear(&backend->context);
}

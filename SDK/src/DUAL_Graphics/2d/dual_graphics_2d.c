#include <stddef.h>
#include <glad/glad.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Inclusion de nos modules */
#include "../../../include/DUAL_Graphics/2d/dual_graphics_2d.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#include "DUAL_Graphics/2d/dual_texture.h"
#include "DUAL_Resources/dual_resources.h"
#include "geo/Circle.h"

static void DUAL_Renderer2D_EnsureShader(DUAL_Renderer2D* renderer, DUAL_Shader* target_shader) {
    if (!renderer || !target_shader) return;
    if (renderer->current_shader != target_shader) {
        DUAL_Renderer2D_FlushBatch(renderer);
        renderer->current_shader = target_shader;
    }
}

DUAL_Result DUAL_Renderer2D_Create(DUAL_App* app, DUAL_Renderer2D** out_renderer) {
    if (!app || !out_renderer) return DUAL_ERROR_INVALID_ARG;

    DUAL_Renderer2D* renderer = (DUAL_Renderer2D*)calloc(1, sizeof(DUAL_Renderer2D));
    if (!renderer) return DUAL_ERROR_OUT_OF_MEMORY;

    renderer->app = app;

    bool compilation_result = DUAL_Shader_load_VS_FS(
        &renderer->shaders.base_shader,
        INTERNAL_RESOURCES_SHADERS_PATH "/i_shader_2d_base.vs",
        INTERNAL_RESOURCES_SHADERS_PATH "/i_shader_2d_base.fs",
        DUAL_SHADER_LIT
    );
    if (!compilation_result) {
        free(renderer);
        return DUAL_ERROR_INIT_FAILED; // adapte selon ton enum DUAL_Result
    }

    renderer->current_shader = &renderer->shaders.base_shader;

    renderer->max_vertices = 2000 * 6; // multiple de 6 pour des quads en triangles
    renderer->vertex_count = 0;
    renderer->vertex_buffer = (Vertex2D*)malloc(sizeof(Vertex2D) * renderer->max_vertices);
    if (!renderer->vertex_buffer) {
        free(renderer);
        return DUAL_ERROR_OUT_OF_MEMORY;
    }

    renderer->texture_courante = NULL;

    glGenVertexArrays(1, &renderer->vao);
    glGenBuffers(1, &renderer->vbo);
    glBindVertexArray(renderer->vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vertex2D) * renderer->max_vertices, NULL, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, tex_coords));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex2D), (void*)offsetof(Vertex2D, couleur));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    renderer->camera.position = (Vector2){0.0f, 0.0f};
    renderer->camera.zoom = 1.0f;
    renderer->camera.rotation = 0.0f;

    *out_renderer = renderer;
    return DUAL_OK;
}

void DUAL_Renderer2D_Destroy(DUAL_Renderer2D* renderer) {
    if (!renderer) return;

    if (renderer->vao != 0) glDeleteVertexArrays(1, &renderer->vao);
    if (renderer->vbo != 0) glDeleteBuffers(1, &renderer->vbo);

    // Si ton module shader expose une fonction de destruction (ex: glDeleteProgram), appelle-la ici.
    free(renderer->vertex_buffer);
    free(renderer);
}

void DUAL_Renderer2D_FlushBatch(DUAL_Renderer2D* renderer) {
    if (!renderer || !renderer->app || !renderer->current_shader) return;
    if (renderer->vertex_count == 0) return;

    DUAL_Shader_use(renderer->current_shader);

    int32_t w = 0, h = 0;
    DUAL_GetScreenDimensions(renderer->app, &w, &h);
    Matrix4 projection = Matrix4_Ortho(0.0f, (float)w, (float)h, 0.0f, -1.0f, 1.0f);
    Matrix4 view = DUAL_Camera2D_GetViewMatrix(&renderer->camera);

    DUAL_Shader_setMat4(renderer->current_shader, "uProjection", projection);
    DUAL_Shader_setMat4(renderer->current_shader, "uView", view);

    if (renderer->texture_courante && renderer->texture_courante->id_opengl != 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, renderer->texture_courante->id_opengl);
        DUAL_Shader_setInt(renderer->current_shader, "uTexture", 0);
        DUAL_Shader_setBool(renderer->current_shader, "uUseTexture", true);
    } else {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        DUAL_Shader_setBool(renderer->current_shader, "uUseTexture", false);
    }

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindVertexArray(renderer->vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer->vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(Vertex2D) * renderer->vertex_count, renderer->vertex_buffer);

    glDrawArrays(GL_TRIANGLES, 0, renderer->vertex_count);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    renderer->vertex_count = 0;
}

DUAL_Camera2D* DUAL_Renderer2D_GetCamera(DUAL_Renderer2D* renderer) {
    if (!renderer) return NULL;
    return &renderer->camera;
}

void DUAL_Renderer2D_Begin(DUAL_Renderer2D* renderer) {
    if (!renderer) return;
    if (renderer->vertex_count > 0) {
        DUAL_Renderer2D_FlushBatch(renderer);
    }
    renderer->texture_courante = NULL;
    glDisable(GL_CULL_FACE);
}

void DUAL_Renderer2D_End(DUAL_Renderer2D* renderer) {
    if (!renderer) return;
    DUAL_Renderer2D_FlushBatch(renderer);
}


void DUAL_Renderer2D_UseShader(DUAL_Renderer2D* renderer, DUAL_Renderer2d_Shaders shader) {
    if (!renderer) return;
    switch (shader) {
        case DUAL_SHADER2D_DEFAULT:
            DUAL_Renderer2D_EnsureShader(renderer, &renderer->shaders.base_shader);
            break;
        default:
            break;
    }
}

void DUAL_Renderer2D_UseCustomShader(DUAL_Renderer2D* renderer, DUAL_Shader* shader) {
    if (!renderer || !shader) return;
    DUAL_Renderer2D_EnsureShader(renderer, shader);
}

#define DUAL_INTERNAL_LINE_THICKNESS 2.0f

static void DUAL_Renderer2D_PrepareShapeBatch(DUAL_Renderer2D* renderer, uint32_t vertices_needed) {
    if (!renderer || vertices_needed == 0) return;

    if (renderer->current_shader != &renderer->shaders.base_shader) {
        DUAL_Renderer2D_FlushBatch(renderer);
        renderer->current_shader = &renderer->shaders.base_shader;
    }

    if (renderer->texture_courante != NULL) {
        DUAL_Renderer2D_FlushBatch(renderer);
        renderer->texture_courante = NULL;
    }

    if (vertices_needed > renderer->max_vertices) {
        DUAL_Renderer2D_FlushBatch(renderer);
        return;
    }

    if (renderer->vertex_count + vertices_needed > renderer->max_vertices) {
        DUAL_Renderer2D_FlushBatch(renderer);
    }
}

static void DUAL_PushQuadVertices(
    DUAL_Renderer2D* renderer,
    Vector2 p0, Vector2 p1, Vector2 p2, Vector2 p3,
    Vector2 uv0, Vector2 uv1, Vector2 uv2, Vector2 uv3,
    DUAL_Color couleur
) {
    uint32_t idx = renderer->vertex_count;
    renderer->vertex_buffer[idx++] = (Vertex2D){ p0, uv0, couleur };
    renderer->vertex_buffer[idx++] = (Vertex2D){ p1, uv1, couleur };
    renderer->vertex_buffer[idx++] = (Vertex2D){ p2, uv2, couleur };

    renderer->vertex_buffer[idx++] = (Vertex2D){ p0, uv0, couleur };
    renderer->vertex_buffer[idx++] = (Vertex2D){ p2, uv2, couleur };
    renderer->vertex_buffer[idx++] = (Vertex2D){ p3, uv3, couleur };
    renderer->vertex_count = idx;
}

static void DUAL_PushThickSegment(
    DUAL_Renderer2D* renderer,
    Vector2 a, Vector2 b,
    float thickness,
    DUAL_Color couleur
) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len <= 1e-6f) return;

    float half_t = thickness * 0.5f;
    float nx = (-dy / len) * half_t;
    float ny = (dx / len) * half_t;

    Vector2 p0 = { a.x + nx, a.y + ny };
    Vector2 p1 = { b.x + nx, b.y + ny };
    Vector2 p2 = { b.x - nx, b.y - ny };
    Vector2 p3 = { a.x - nx, a.y - ny };

    Vector2 uv_flat = { -2.0f, -2.0f };
    DUAL_PushQuadVertices(renderer, p0, p1, p2, p3, uv_flat, uv_flat, uv_flat, uv_flat, couleur);
}

void DUAL_DrawRect(DUAL_Renderer2D* renderer, Box2D rect, DUAL_Color couleur) {
    if (!renderer) return;
    DUAL_Renderer2D_PrepareShapeBatch(renderer, 6);

    float x = rect.min.x;
    float y = rect.min.y;
    float w = rect.max.x;
    float h = rect.max.y;

    Vector2 p0 = { x,     y };
    Vector2 p1 = { x + w, y };
    Vector2 p2 = { x + w, y + h };
    Vector2 p3 = { x,     y + h };

    Vector2 uv_flat = { -2.0f, -2.0f };
    DUAL_PushQuadVertices(renderer, p0, p1, p2, p3, uv_flat, uv_flat, uv_flat, uv_flat, couleur);
}

void DUAL_DrawRectOutline(DUAL_Renderer2D* renderer, Box2D rect, DUAL_Color couleur) {
    if (!renderer) return;
    DUAL_Renderer2D_PrepareShapeBatch(renderer, 24); // 4 bords * 6 sommets

    float x = rect.min.x;
    float y = rect.min.y;
    float w = rect.max.x;
    float h = rect.max.y;

    Vector2 p0 = { x,     y };
    Vector2 p1 = { x + w, y };
    Vector2 p2 = { x + w, y + h };
    Vector2 p3 = { x,     y + h };

    DUAL_PushThickSegment(renderer, p0, p1, DUAL_INTERNAL_LINE_THICKNESS, couleur);
    DUAL_PushThickSegment(renderer, p1, p2, DUAL_INTERNAL_LINE_THICKNESS, couleur);
    DUAL_PushThickSegment(renderer, p2, p3, DUAL_INTERNAL_LINE_THICKNESS, couleur);
    DUAL_PushThickSegment(renderer, p3, p0, DUAL_INTERNAL_LINE_THICKNESS, couleur);
}

void DUAL_DrawCircleOutline(DUAL_Renderer2D* renderer, Circle cercle, DUAL_Color couleur, int32_t segments) {
    if (!renderer || cercle.radius <= 0.0f) return;

    int32_t segs = (segments < 3) ? 32 : segments;
    uint32_t vertices_needed = (uint32_t)segs * 6; // 1 quad (6 sommets) par segment
    DUAL_Renderer2D_PrepareShapeBatch(renderer, vertices_needed);

    const float two_pi = 6.28318530718f;
    float prev_angle = 0.0f;
    Vector2 prev_pt = {
        cercle.center.x + cosf(prev_angle) * cercle.radius,
        cercle.center.y + sinf(prev_angle) * cercle.radius
    };

    for (int32_t i = 1; i <= segs; i++) {
        float angle = (two_pi * (float)i) / (float)segs;
        Vector2 curr_pt = {
            cercle.center.x + cosf(angle) * cercle.radius,
            cercle.center.y + sinf(angle) * cercle.radius
        };

        // Si le batch est plein en cours de route (cas où segs > max_vertices / 6)
        if (renderer->vertex_count + 6 > renderer->max_vertices) {
            DUAL_Renderer2D_FlushBatch(renderer);
        }

        DUAL_PushThickSegment(renderer, prev_pt, curr_pt, DUAL_INTERNAL_LINE_THICKNESS, couleur);
        prev_pt = curr_pt;
    }
}

void DUAL_DrawCircle(DUAL_Renderer2D* renderer, Circle cercle, DUAL_Color couleur, int32_t segments) {
    if (!renderer || cercle.radius <= 0.0f) return;

    int32_t segs = (segments < 3) ? 32 : segments;
    uint32_t vertices_needed = (uint32_t)segs * 3;
    DUAL_Renderer2D_PrepareShapeBatch(renderer, vertices_needed);

    const float two_pi = 6.28318530718f;
    Vector2 uv_flat = { -2.0f, -2.0f };
    uint32_t idx = renderer->vertex_count;

    for (int32_t i = 0; i < segs; i++) {
        float a0 = (two_pi * (float)i) / (float)segs;
        float a1 = (two_pi * (float)(i + 1)) / (float)segs;

        Vector2 p_a = {
            cercle.center.x + cosf(a0) * cercle.radius,
            cercle.center.y + sinf(a0) * cercle.radius
        };
        Vector2 p_b = {
            cercle.center.x + cosf(a1) * cercle.radius,
            cercle.center.y + sinf(a1) * cercle.radius
        };

        // Si le batch est plein en cours de route (cas où segs > max_vertices/3)
        if (idx + 3 > renderer->max_vertices) {
            renderer->vertex_count = idx;
            DUAL_Renderer2D_FlushBatch(renderer);
            idx = 0;
        }

        renderer->vertex_buffer[idx++] = (Vertex2D){ cercle.center, uv_flat, couleur };
        renderer->vertex_buffer[idx++] = (Vertex2D){ p_a,           uv_flat, couleur };
        renderer->vertex_buffer[idx++] = (Vertex2D){ p_b,           uv_flat, couleur };
    }

    renderer->vertex_count = idx;
}

void DUAL_DrawTriangle(DUAL_Renderer2D* renderer, Box2D rect, DUAL_Color couleur) {
    if (!renderer) return;
    DUAL_Renderer2D_PrepareShapeBatch(renderer, 3);

    float x = rect.min.x;
    float y = rect.min.y;
    float w = rect.max.x;
    float h = rect.max.y;

    // Triangle isocèle pointant vers le haut dans la boîte
    Vector2 p0 = { x + w * 0.5f, y };
    Vector2 p1 = { x + w,        y + h };
    Vector2 p2 = { x,            y + h };

    Vector2 uv_flat = { -2.0f, -2.0f };
    uint32_t idx = renderer->vertex_count;

    renderer->vertex_buffer[idx++] = (Vertex2D){ p0, uv_flat, couleur };
    renderer->vertex_buffer[idx++] = (Vertex2D){ p1, uv_flat, couleur };
    renderer->vertex_buffer[idx++] = (Vertex2D){ p2, uv_flat, couleur };

    renderer->vertex_count = idx;
}

void DUAL_DrawTriangleOutine(DUAL_Renderer2D* renderer, Box2D rect, DUAL_Color couleur) {
    if (!renderer) return;
    DUAL_Renderer2D_PrepareShapeBatch(renderer, 18); // 3 côtés * 6 sommets

    float x = rect.min.x;
    float y = rect.min.y;
    float w = rect.max.x;
    float h = rect.max.y;

    Vector2 p0 = { x + w * 0.5f, y };
    Vector2 p1 = { x + w,        y + h };
    Vector2 p2 = { x,            y + h };

    DUAL_PushThickSegment(renderer, p0, p1, DUAL_INTERNAL_LINE_THICKNESS, couleur);
    DUAL_PushThickSegment(renderer, p1, p2, DUAL_INTERNAL_LINE_THICKNESS, couleur);
    DUAL_PushThickSegment(renderer, p2, p0, DUAL_INTERNAL_LINE_THICKNESS, couleur);
}
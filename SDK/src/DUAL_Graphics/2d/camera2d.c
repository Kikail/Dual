#include "../../../include/DUAL_Graphics/2d/camera2d.h"

void DUAL_Camera2D_Init(DUAL_Camera2D* camera, Vector2 offset) {
    if (!camera) return;
    camera->position = (Vector2){0.0f, 0.0f};
    camera->zoom = 1.0f;
    camera->rotation = 0.0f;
    camera->offset = offset;
}

Matrix4 DUAL_Camera2D_GetViewMatrix(DUAL_Camera2D* camera) {
    if (!camera) return Matrix4_Identity();

    Matrix4 view = Matrix4_Identity();
    view = Matrix4_Mul(view, Matrix4_Translate((Vector3){camera->offset.x, camera->offset.y, 0.0f}));
    view = Matrix4_Mul(view, Matrix4_ScaleVec((Vector3){camera->zoom, camera->zoom, 1.0f}));
    view = Matrix4_Mul(view, Matrix4_Rotate((Vector3){0.0, 0.0, 1.0}, camera->rotation));
    view = Matrix4_Mul(view, Matrix4_Translate((Vector3){-camera->position.x, -camera->position.y, 0.0f}));

    return view;
}
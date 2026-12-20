#ifndef DUAL_CAMERA_2D_H
#define DUAL_CAMERA_2D_H

#include "../../DUAL_Math/dual_math.h"
#include "core/Matrix4.h"
#include "core/Vector2.h"

typedef struct DUAL_Camera2D{
    Vector2 position;
    float     zoom;
    float     rotation;
    Vector2 offset;
} DUAL_Camera2D;

#ifdef __cplusplus
extern "C" {
#endif

void DUAL_Camera2D_Init(DUAL_Camera2D* camera, Vector2 offset);
Matrix4 DUAL_Camera2D_GetViewMatrix(DUAL_Camera2D* camera);

#ifdef __cplusplus
}
#endif

#endif // DUAL_CAMERA_2D_H
//
// Created by killian on 3/14/26.
//

#ifndef DUAL_CAMERA3D_H
#define DUAL_CAMERA3D_H

#include "../../DUAL_Core/dual_enums.h"
#include "core/Matrix4.h"
#include "core/Vector3.h"

#define DUAL_CAMERA_YAW (90.0)
#define DUAL_CAMERA_PITCH (0.0f)
#define DUAL_CAMERA_SPEED (10.0)
#define DUAL_CAMERA_SENSIVITY (0.1f)
#define DUAL_CAMERA_ZOOM (45.0)

typedef struct DUAL_Camera3D {
    Vector3 position;
    Vector3 front;
    Vector3 up;
    Vector3 right;
    Vector3 worldUp;
    float yaw;
    float pitch;
    float movementSpeed;
    float mouseSensitivity;
    float zoom;
}DUAL_Camera3D;

DUAL_Camera3D DUAL_Camera3D_Create(Vector3 pos, Vector3 up, Vector3 front, float yaw, float pitch, float movementSpeed, float mouseSensitivity, float zoom);
Matrix4 DUAL_Camera3D_GetViewMatrix(DUAL_Camera3D* cam);
void DUAL_Camera3D_ProcessKeyboard(DUAL_Camera3D* cam ,CameraMovement direction ,float deltaTime);
void DUAL_Camera3D_ProcessMouseMovement(DUAL_Camera3D* cam, float xoffset, float yoffset);
void DUAL_Camera3D_ProcessMouseScroll(DUAL_Camera3D* cam, float yoffset);
void DUAL_Camera3D_UpdateCameraVectors(DUAL_Camera3D* cam);
void DUAL_Camera3D_LookAt(DUAL_Camera3D* cam, Vector3 target);

#endif //DUAL_CAMERA3D_H
//
// Created by killian on 3/14/26.
//
#include "../../../include/DUAL_Graphics/3d/camera3d.h"

#include <math.h>

#include "core/MathUtils.h"

DUAL_Camera3D DUAL_Camera3D_Create(Vector3 pos, Vector3 up, Vector3 front, float yaw, float pitch, float movementSpeed, float mouseSensitivity, float zoom) {
    DUAL_Camera3D newCamera;
    newCamera.position = pos;
    newCamera.up = up;
    newCamera.front = front;
    newCamera.yaw = yaw;
    newCamera.pitch = pitch;
    newCamera.movementSpeed = movementSpeed;
    newCamera.mouseSensitivity = mouseSensitivity;
    newCamera.zoom = zoom;
    newCamera.worldUp = up;
    DUAL_Camera3D_UpdateCameraVectors(&newCamera);
    return newCamera;
}
Matrix4 DUAL_Camera3D_GetViewMatrix(DUAL_Camera3D* cam){
    return Matrix4_LookAt(cam->position, Vector3_Add(cam->position, cam->front), cam->up);
}
void DUAL_Camera3D_ProcessKeyboard(DUAL_Camera3D* cam, CameraMovement direction, float deltaTime){
    float velocity = cam->movementSpeed * deltaTime;
    if (direction == CAMERA_MOVEMENT_FORWARD)
        cam->position = Vector3_Add(cam->position, Vector3_Scale(cam->front, velocity));
    if (direction == CAMERA_MOVEMENT_BACKWARD)
        cam->position = Vector3_Sub(cam->position, Vector3_Scale(cam->front, velocity));
    if (direction == CAMERA_MOVEMENT_LEFT)
        cam->position =  Vector3_Sub(cam->position, Vector3_Scale(cam->right, velocity));
    if (direction == CAMERA_MOVEMENT_RIGHT)
        cam->position = Vector3_Add(cam->position, Vector3_Scale(cam->right, velocity));
}
void DUAL_Camera3D_ProcessMouseMovement(DUAL_Camera3D* cam, float xoffset, float yoffset){
    xoffset *= cam->mouseSensitivity;
    yoffset *= cam->mouseSensitivity;

    cam->yaw   += xoffset;
    cam->pitch += -yoffset;

    DUAL_Camera3D_UpdateCameraVectors(cam);
}
void DUAL_Camera3D_ProcessMouseScroll(DUAL_Camera3D* cam, float yoffset){
    cam->zoom -= (float)yoffset;
    if (cam->zoom < 1.0f)
        cam->zoom = 1.0f;
    if (cam->zoom > 45.0f)
        cam->zoom = 45.0f;
}
void DUAL_Camera3D_LookAt(DUAL_Camera3D* cam, Vector3 target) {
    Vector3 direction = Vector3_Normalize(Vector3_Sub(target, cam->position));
    cam->pitch = asinf(direction.y) * (180.0f / M_PI);
    cam->yaw = atan2f(direction.z, direction.x) * (180.0f / M_PI);
    DUAL_Camera3D_UpdateCameraVectors(cam);
}
void DUAL_Camera3D_UpdateCameraVectors(DUAL_Camera3D* cam) {
    Vector3 front;
    float yawRad = CMATHS_DEG2RAD * cam->yaw;
    float pitchRad = CMATHS_DEG2RAD * cam->pitch;

    front.x = cos(yawRad) * cosf(pitchRad);
    front.y = sinf(pitchRad);
    front.z = sinf(yawRad) * cosf(pitchRad);

    cam->front = Vector3_Normalize(front);
    cam->right = Vector3_Normalize(Vector3_Cross(cam->front, cam->worldUp));
    cam->up    = Vector3_Normalize(Vector3_Cross(cam->right, cam->front));
}
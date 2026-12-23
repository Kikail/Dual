//
// Created by killian on 9/25/26.
//
#include "../../include/DUAL_Physics/dual_physics.h"
#include <stdlib.h>
#include <math.h>

#include "core/MathUtils.h"
#include "DUAL_Core/dual_core.h"

DUAL_PhysicsWorld* DUAL_PhysicsWorld_Create(Vector3 gravite) {
    DUAL_PhysicsWorld* world = malloc(sizeof(DUAL_PhysicsWorld));
    world->count_bodies = 0;
    world->gravite = gravite;
    world->terrain = NULL;
    return world;
}

void DUAL_PhysicsWorld_Destroy(DUAL_PhysicsWorld* world) {
    free(world);
}

void DUAL_internal_PhysicsBody_Step(DUAL_RigidBody* body, Vector3 gravity, float dt) {
    if (body->est_statique || !body->actif) return;

    Vector3 acceleration = Vector3_Scale(body->forces, body->masse_inverse);
    acceleration = Vector3_Add(acceleration, gravity);

    body->vitesse.x += acceleration.x * dt;
    body->vitesse.y += acceleration.y * dt;
    body->vitesse.z += acceleration.z * dt;

    body->position.x += body->vitesse.x * dt;
    body->position.y += body->vitesse.y * dt;
    body->position.z += body->vitesse.z * dt;

    body->forces = (Vector3){0.0f, 0.0f, 0.0f};
}

AABB DUAL_GetGlobalAABB(DUAL_RigidBody* body) {
    AABB new_AABB = body->collider.shape.aabb;
    new_AABB.min = Vector3_Add(new_AABB.min, body->position);
    new_AABB.max = Vector3_Add(new_AABB.max, body->position);
    return new_AABB;
}

Sphere DUAL_GetGlobalSphere(DUAL_RigidBody* body) {
    Sphere sphere = body->collider.shape.sphere;
    sphere.center = Vector3_Add(sphere.center, body->position);
    return sphere;
}

void DUAL_PhysicsWorld_Step(DUAL_PhysicsWorld* world, float dt) {
    // 1. Intégration du mouvement
    for (int i = 0; i < world->count_bodies; i++) {
        DUAL_RigidBody* body = &world->bodies[i];
        DUAL_internal_PhysicsBody_Step(body, world->gravite, dt);
    }

    // 2. Détection et résolution des collisions
    for (int i = 0; i < world->count_bodies; i++) {
        for (int j = i + 1; j < world->count_bodies; j++) {
            DUAL_RigidBody* body1 = &world->bodies[i];
            DUAL_RigidBody* body2 = &world->bodies[j];

            if (!body1->actif || !body2->actif) continue;
            if (body1->est_statique && body2->est_statique) continue;

            DUAL_CollisionInfo info = {0};

            // AABB vs AABB
            if (body1->collider.type == DUAL_COLLIDER_AABB && body2->collider.type == DUAL_COLLIDER_AABB) {
                AABB box1 = DUAL_GetGlobalAABB(body1);
                AABB box2 = DUAL_GetGlobalAABB(body2);
                info = DUAL_Collide_AABBVSAABB(&box1, &box2);
            }
            // AABB1 vs SPHERE2
            else if (body1->collider.type == DUAL_COLLIDER_AABB && body2->collider.type == DUAL_COLLIDER_SPHERE) {
                AABB box1 = DUAL_GetGlobalAABB(body1);
                Sphere sphere2 = DUAL_GetGlobalSphere(body2);
                info = DUAL_Collide_SphereVSAABB(&sphere2, &box1);
            }
            // SPHERE1 vs AABB2
            else if (body1->collider.type == DUAL_COLLIDER_SPHERE && body2->collider.type == DUAL_COLLIDER_AABB) {
                Sphere sphere1 = DUAL_GetGlobalSphere(body1);
                AABB box2 = DUAL_GetGlobalAABB(body2);
                info = DUAL_Collide_SphereVSAABB(&sphere1, &box2);
                info.normal = Vector3_Scale(info.normal, -1.0f); // Inversion pour garder le bon sens body1 -> body2
            }
            // SPHERE vs SPHERE
            else if (body1->collider.type == DUAL_COLLIDER_SPHERE && body2->collider.type == DUAL_COLLIDER_SPHERE) {
                Sphere sphere1 = DUAL_GetGlobalSphere(body1);
                Sphere sphere2 = DUAL_GetGlobalSphere(body2);
                info = DUAL_Collide_SphereVSSphere(&sphere1, &sphere2);
            }

            if (info.collision && info.penetration > 0.0001f) {
                float inv_mass_a = body1->est_statique ? 0.0f : body1->masse_inverse;
                float inv_mass_b = body2->est_statique ? 0.0f : body2->masse_inverse;
                float total_inv_mass = inv_mass_a + inv_mass_b;

                if (total_inv_mass == 0.0f) continue;

                Vector3 separation = Vector3_Scale(info.normal, info.penetration);
                if (!body1->est_statique) {
                    body1->position = Vector3_Sub(body1->position, Vector3_Scale(separation, inv_mass_a / total_inv_mass));
                }
                if (!body2->est_statique) {
                    body2->position = Vector3_Add(body2->position, Vector3_Scale(separation, inv_mass_b / total_inv_mass));
                }

                Vector3 relative_velocity = Vector3_Sub(body2->vitesse, body1->vitesse);
                float vel_along_normal = Vector3_Dot(relative_velocity, info.normal);

                // Ne pas résoudre si les objets s'éloignent déjà
                if (vel_along_normal > 0.0f) continue;

                float e = 0.0f; // Coefficient de restitution
                float j = -(1.0f + e) * vel_along_normal;
                j /= total_inv_mass;

                Vector3 impulse = Vector3_Scale(info.normal, j);

                if (!body1->est_statique) {
                    body1->vitesse = Vector3_Sub(body1->vitesse, Vector3_Scale(impulse, inv_mass_a));
                }
                if (!body2->est_statique) {
                    body2->vitesse = Vector3_Add(body2->vitesse, Vector3_Scale(impulse, inv_mass_b));
                }
            }
        }
    }
}

int32_t DUAL_PhysicsWorld_AddBody(DUAL_PhysicsWorld* world, DUAL_RigidBody body) {
    if (body.est_statique) {
        body.masse_inverse = 0.0f;
    } else {
        body.masse_inverse = (body.masse > 0.0f) ? (1.0f / body.masse) : 0.0f;
    }
    body.forces = (Vector3){0.0f, 0.0f, 0.0f};
    body.actif = true;

    if (world->count_bodies < DUAL_PHYSICS_MAX_BODIES) {
        world->bodies[world->count_bodies] = body;
        return world->count_bodies++;
    } else {
        for (int i = 0; i < DUAL_PHYSICS_MAX_BODIES; i++) {
            if (!world->bodies[i].actif) {
                world->bodies[i] = body;
                return i;
            }
        }
    }
    return -1;
}

void DUAL_PhysicsWorld_RemoveBody(DUAL_PhysicsWorld* world, int32_t body_id) {
    if (body_id >= 0 && body_id < DUAL_PHYSICS_MAX_BODIES) {
        world->bodies[body_id].actif = false;
    }
}

void DUAL_PhysicsWorld_SetHeightmap(DUAL_PhysicsWorld* world, DUAL_Heightmap* terrain) {
    world->terrain = terrain;
}

DUAL_CollisionInfo DUAL_Collide_SphereVSSphere(const Sphere* a, const Sphere* b) {
    DUAL_CollisionInfo info = {0};
    Vector3 ab = Vector3_Sub(b->center, a->center);
    float dist_sq = Vector3_Dot(ab, ab);
    float radius_sum = a->radius + b->radius;

    if (dist_sq < radius_sum * radius_sum) {
        float distance = sqrtf(dist_sq);
        info.collision = true;
        if (distance > 0.0001f) {
            info.normal = Vector3_Scale(ab, 1.0f / distance);
        } else {
            info.normal = (Vector3){0.0f, 1.0f, 0.0f};
        }
        info.penetration = radius_sum - distance;
    }
    return info;
}

DUAL_CollisionInfo DUAL_Collide_SphereVSAABB(const Sphere* sphere, const AABB* aabb) {
    DUAL_CollisionInfo info = {0};

    Vector3 p = Vector3_Clamp(sphere->center, aabb->max, aabb->min);

    Vector3 diff = Vector3_Sub(sphere->center, p);
    float dist_sq = Vector3_Dot(diff, diff);

    if (dist_sq <= sphere->radius * sphere->radius) {
        float distance = sqrtf(dist_sq);
        info.collision = true;
        info.penetration = sphere->radius - distance;
        if (distance > 0.0001f) {
            info.normal = Vector3_Scale(diff, 1.0f / distance);
        } else {
            info.normal = (Vector3){0.0f, 1.0f, 0.0f};
        }
    }
    return info;
}

DUAL_CollisionInfo DUAL_Collide_AABBVSAABB(const AABB* a, const AABB* b) {
    DUAL_CollisionInfo info = {0};

    float overlap_x = Math_Min(a->max.x, b->max.x) - Math_Max(a->min.x, b->min.x);
    if (overlap_x <= 0.0f) return info;

    float overlap_y = Math_Min(a->max.y, b->max.y) - Math_Max(a->min.y, b->min.y);
    if (overlap_y <= 0.0f) return info;

    float overlap_z = Math_Min(a->max.z, b->max.z) - Math_Max(a->min.z, b->min.z);
    if (overlap_z <= 0.0f) return info;

    info.collision = true;

    // Trouver l'axe de plus petite pénétration (axe de séparation minimal)
    Vector3 center_a = Vector3_Scale(Vector3_Add(a->min, a->max), 0.5f);
    Vector3 center_b = Vector3_Scale(Vector3_Add(b->min, b->max), 0.5f);
    Vector3 dir = Vector3_Sub(center_b, center_a);

    if (overlap_x < overlap_y && overlap_x < overlap_z) {
        info.penetration = overlap_x;
        info.normal = (dir.x < 0.0f) ? (Vector3){-1.0f, 0.0f, 0.0f} : (Vector3){1.0f, 0.0f, 0.0f};
    } else if (overlap_y < overlap_z) {
        info.penetration = overlap_y;
        info.normal = (dir.y < 0.0f) ? (Vector3){0.0f, -1.0f, 0.0f} : (Vector3){0.0f, 1.0f, 0.0f};
    } else {
        info.penetration = overlap_z;
        info.normal = (dir.z < 0.0f) ? (Vector3){0.0f, 0.0f, -1.0f} : (Vector3){0.0f, 0.0f, 1.0f};
    }

    return info;
}

void DUAL_Debug_PrintAABB(AABB aabb) {
    DUAL_Log(DUAL_LOG_DEBUG, "min:(%f %f %f), max:(%f %f %f)", aabb.min.x, aabb.min.y, aabb.min.z, aabb.max.x, aabb.max.y, aabb.max.z);
}

void DUAL_Debug_PrintBody(DUAL_RigidBody* body) {
    DUAL_Log(DUAL_LOG_DEBUG, "position:(%f %f %f), vitesse(%f %f %f), forces(%f %f %f)", body->position.x, body->position.y, body->position.z, body->vitesse.x, body->vitesse.y, body->vitesse.z, body->forces.x, body->forces.y, body->forces.z);
}
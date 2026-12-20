//
// Created by killian on 8/24/26.
//

#ifndef DUAL_PARTICLE_SYSTEM_H
#define DUAL_PARTICLE_SYSTEM_H

#include "core/Vector3.h"
#include "DUAL_Core/dual_core.h"

typedef struct Particle {
    Vector3 position;
    Vector3 velocity;
    DUAL_Color color;
    Vector3 size;
    float lifespan;
    float lifetime;
}Particle;
Particle Particle_Create(Vector3 position, Vector3 velocity, DUAL_Color color, Vector3 size, float life);

// Obligatoire sinon refus de compilation pour les pointeurs de fontion type Vector3(...) a cause des macros dans Vector3.h
#pragma push_macro("Vector3")
#undef Vector3

// Structure qui s'occupe de gerer la modification des particules
typedef struct ParticleEmitter {
    float lifeTime;
    float lifespan;
    Vector3 (*init_position)(void);
    Vector3 (*init_scale)(void);
    DUAL_Color (*init_color)(void);
    Vector3 (*init_velocity)(void);
    float (*init_lifetime)(void);
    void (*particle_over_time)(struct ParticleEmitter* emitter, Particle* particles, unsigned int nbParticles, float deltaTime);
}ParticleEmitter;
ParticleEmitter* ParticleEmitter_Init(
    Vector3 (*init_position_function)(void),
    Vector3 (*init_scale)(void),
    DUAL_Color (*init_color)(void),
    Vector3 (*init_velocity)(void),
    float (*init_lifetime)(void),
    void (*particle_over_time)(struct ParticleEmitter* emitter, Particle* particles, unsigned int nbParticles, float deltaTime),
    Particle* particles,
    unsigned int nb_particles
);
void ParticleEmitter_Update(ParticleEmitter* emitter, Particle* particles, unsigned int nbParticles, float deltaTime);

#pragma pop_macro("Vector3")

typedef struct ParticleSystem {
    Particle* particles;
    ParticleEmitter* emitter;
    unsigned int nb_particles;
}ParticleSystem;
void ParticleSystem_Create(unsigned int nb_particles, Particle* particles, ParticleEmitter* emitter, ParticleSystem* particleSystem);
void ParticleSystem_Update(ParticleSystem* particles, float dt);
void ParticleSystem_Clean(ParticleSystem* particles);

#endif //DUAL_PARTICLE_SYSTEM_H

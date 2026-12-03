//
// Created by killian on 7/9/26.
//
#include <stdio.h>
#include <stdlib.h>

#include "../../SDK/include/DUAL_Core/dual_core.h"
#include "../../SDK/include/DUAL_Resources/dual_resources.h"
#include "dual_utils.h"
#include "DUAL_Graphics/3d/dual_model.h"

#define Transform(x) (DUAL_Transform3D){(DUAL_Vec3){x,-1.0,3.0},(DUAL_Vec3){0.0,0.0,0.0},(DUAL_Vec3){1.0,1.0,1.0}}

void close_app(char* message, DUAL_App* app) {
    DUAL_Log(DUAL_LOG_ERROR, "%s", message);
    DUAL_Shutdown(app);
    exit(-1);
}

int main() {
    DUAL_Log(DUAL_LOG_INFO, "Test Resources started !");

    // On initialise l'application
    DUAL_App* app = NULL;
    DUAL_AppConfig config = {
        .largeur_ecran = 800,
        .hauteur_ecran = 800,
        .plein_ecran = false,
        .fps_cible = 60,
        .titre_fenetre = "DUAL Core Testing",
        .vsync_actif = false,
        .screenLayout = DUAL_LAYOUT_NO_SPLIT
    };
    DUAL_Result result = DUAL_Init(&config, &app);
    DUAL_SetScreenClearColor(app, DUAL_SCREEN_MAIN, DUAL_COLOR_CYAN);
    DEBUG_DUAL_RESULT(result);

    // On creer le resource manager
    DUAL_ResourceManager* resourceManager = NULL;
    DUAL_ResourceManager_Create(app, &resourceManager);
    DUAL_ResourceManager_Log(resourceManager);

    // Chargement des ressources
    DUAL_Model* model_0 = NULL;
    DUAL_Model* model_1 = NULL;
    DUAL_Model* model_2 = NULL;
    unsigned int matCount = 0;
    DUAL_Material** mats = NULL;

    DUAL_Model_Load(resourceManager, "/home/killian/Desktop/DUAL_FPS_Game/Assets/Models/other-formats/OBJ/Large Props/cardboard_box_1.obj", &model_0, &matCount, &mats);
    DUAL_Model_Load(resourceManager, "/home/killian/Desktop/DUAL_FPS_Game/Assets/Models/other-formats/OBJ/Large Props/cardboard_box_2.obj", &model_1, &matCount, &mats);
    DUAL_Model_Load(resourceManager, "/home/killian/Desktop/DUAL_FPS_Game/Assets/Models/other-formats/OBJ/Large Props/cardboard_box_2_1.obj", &model_2, &matCount, &mats);

    if (!model_0 || !model_1 || !model_2) {
        close_app("Failed to load a model", app);
    }

    DUAL_Renderer3D* renderer3D = NULL;
    DUAL_Renderer3D_Create(app, &renderer3D);
    DUAL_Renderer3D_SetAmbientLight(renderer3D, (DUAL_Vec3){0.3,0.3,0.45});
    DUAL_Light sun = {
        .type = DUAL_LIGHT_DIRECTIONAL,
        .position = {3.0,0.0,-2.5},
        .couleur = {0.9,0.9,0.9},
        .direction = {0.0,-1.0,-0.3},
        .intensite = 0.6
    };
    DUAL_Renderer3D_SetLight(renderer3D, 1, sun);
    DUAL_Renderer3D_SetCullMode(renderer3D, DUAL_CULL_BACK);

    while (DUAL_ShouldRun(app)) {
        DUAL_BeginFrame(app);

        DUAL_Renderer3D_Begin(renderer3D);

        // Dessin de nos modeles
        DUAL_DrawModel(renderer3D, model_0, model_0->materials, Transform(-1));
        DUAL_DrawModel(renderer3D, model_1, model_1->materials, Transform(0));
        DUAL_DrawModel(renderer3D, model_2, model_2->materials, Transform(1));

        DUAL_Renderer3D_End(renderer3D);

        DUAL_EndFrame(app);
    }

    // On ferme proprement l'application
    DUAL_Shutdown(app);

    return EXIT_SUCCESS;
}

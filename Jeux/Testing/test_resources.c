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

#define MODELPATH_0 "/home/killian/Desktop/DUAL_FPS_Game/Assets/Models/other-formats/FBX/Large Props/cardboard_box_1.fbx"
#define MODELPATH_1 "/home/killian/Desktop/DUAL_FPS_Game/Assets/Models/other-formats/FBX/Large Props/cardboard_box_2.fbx"
#define MODELPATH_2 "/home/killian/Desktop/DUAL_FPS_Game/Assets/Models/other-formats/FBX/Large Props/cardboard_box_2_1.fbx"
#define TEXTUREPATH_0 "/home/killian/Desktop/DUAL_FPS_Game/Assets/Textures/cardboard_box_1.png"
#define TEXTUREPATH_1 "/home/killian/Desktop/DUAL_FPS_Game/Assets/Textures/cardboard_box_2.png"
#define SAVE_PATH "/home/killian/Desktop/TestingCode/archive.pak"


void close_app(char* message, DUAL_App* app) {
    DUAL_Log(DUAL_LOG_ERROR, "%s", message);
    DUAL_Shutdown(app);
    exit(-1);
}

void charger_ressources(DUAL_ResourceManager* resource, DUAL_VFS_Archive* archive) {
    for (int i = 0; i < archive->file_count; i++) {
        printf("%s %u\n", archive->files[i].name, archive->files[i].type);
    }
    if (!archive) {
        close_app("Failed to load archive", resource->app);
    }
    // Pour l'instant possible de charger les textures uniquement depuis la memoire
    for (int i = 0; i < archive->file_count; i++) {
        if (archive->files[i].type == DUAL_FILE_TEXTURE) {
            DUAL_Texture* texture = NULL;
            DUAL_Texture_LoadFromVFS(resource, &archive->files[i], DUAL_FILTER_NEAREST, &texture);
            if (!texture)continue;
            DUAL_ResourceManager_AddTexture(resource, texture);
        }
    }
    // Les modeles a charger en dernier car ils dependent des textures
    for (int i = 0; i < archive->file_count; i++) {
        if (archive->files[i].type == DUAL_FILE_MODEL) {
            DUAL_Model* model = NULL;
            DUAL_Material** mats; unsigned int matCount = 0;
            DUAL_Model_Load_FromVFS(resource, &archive->files[i], &model, &matCount, &mats);
            if (!model) continue;
            DUAL_ResourceManager_AddModel(resource, model);
        }
    }
}

int main_app() {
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

    DUAL_VFS_Archive* archive = DUAL_VFS_Init(SAVE_PATH);
    charger_ressources(resourceManager, archive);

    // Chargement des ressources
    DUAL_Model* model_0 = DUAL_ResourceManager_GetModel(resourceManager, "cardboard_box_1.fbx");
    DUAL_Model* model_1 = DUAL_ResourceManager_GetModel(resourceManager, "cardboard_box_2.fbx");
    DUAL_Model* model_2 = DUAL_ResourceManager_GetModel(resourceManager, "cardboard_box_2_1.fbx");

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
}

void resource_packer() {
    DUAL_File* files[5];
    files[0] = DUAL_File_Load(TEXTUREPATH_0, DUAL_FILE_TEXTURE);
    files[1] = DUAL_File_Load(TEXTUREPATH_1, DUAL_FILE_TEXTURE);
    files[2] = DUAL_File_Load(MODELPATH_0, DUAL_FILE_MODEL);
    files[3] = DUAL_File_Load(MODELPATH_1, DUAL_FILE_MODEL);
    files[4] = DUAL_File_Load(MODELPATH_2, DUAL_FILE_MODEL);

    if (!files[0] || !files[1] || !files[2] || !files[3] || !files[4]) {
        DUAL_Log(DUAL_LOG_ERROR, "Failed to load a file");
        exit(-1);
    }

    DUAL_File_Pack(SAVE_PATH, files, 5);
}

int main() {
    main_app();
    //resource_packer();

    return EXIT_SUCCESS;
}

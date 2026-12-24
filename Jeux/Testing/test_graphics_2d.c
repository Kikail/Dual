//
// Created by killian on 7/9/26.
//
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../../SDK/include/DUAL_Core/dual_core.h"
#include "../../SDK/include/DUAL_Graphics/2d/dual_graphics_2d.h"
#include "../../SDK/include/DUAL_Resources/dual_resources.h"
#include "../../SDK/include/dual_utils.h"
#include "../../SDK/include/DUAL_Graphics/2d/camera2d.h"
#include "DUAL_Graphics/2d/dual_font.h"
#include "DUAL_Graphics/2d/dual_texture.h"
#include "geo/Circle.h"

// Macro pour simuler notre image de chat de 128x128 en RGBA8
#define IMAGE_WIDTH  128
#define IMAGE_HEIGHT 128
#define IMAGE_CHANNELS 4
#define IMAGE_SIZE (IMAGE_WIDTH * IMAGE_HEIGHT * IMAGE_CHANNELS)

uint8_t* get_pixel_image(DUAL_ResourceManager* resourceManager) {
    uint8_t* cat_pixels = (uint8_t*)malloc(IMAGE_SIZE);
    if (!cat_pixels) {
        DUAL_Log(DUAL_LOG_ERROR, "Échec de l'allocation mémoire pour les pixels");
        return NULL;
    }

    // 2. Remplissage du buffer avec un motif (ici, un dégradé orange/rose "couleur chat")
    // Dans un vrai projet, ces données proviendraient d'un fichier .h généré ou d'un décodeur
    for (int y = 0; y < IMAGE_HEIGHT; y++) {
        for (int x = 0; x < IMAGE_WIDTH; x++) {
            int index = (y * IMAGE_WIDTH + x) * IMAGE_CHANNELS;

            // On génère un motif de chat conceptuel (par exemple, un dégradé orange)
            cat_pixels[index + 0] = (uint8_t)(230);             // R (Orange de base)
            cat_pixels[index + 1] = (uint8_t)(120 + (y / 2));   // G
            cat_pixels[index + 2] = (uint8_t)(30 + (x / 2));    // B
            cat_pixels[index + 3] = 255;                        // A (Opaque)
        }
    }

    return cat_pixels;
}

int main() {
    DUAL_Log(DUAL_LOG_INFO, "Test Graphics 2D started !");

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
    DUAL_SetActiveScreen(app, DUAL_SCREEN_MAIN);
    DEBUG_DUAL_RESULT(result);

    // On creer le resource manager
    DUAL_ResourceManager* resourceManager = NULL;
    DUAL_ResourceManager_Create(app, &resourceManager);

    // On creer notre 2d renderer
    DUAL_Renderer2D* renderer2D = NULL;
    result = DUAL_Renderer2D_Create(app, &renderer2D);
    DEBUG_DUAL_RESULT(result);

    // Formes
    Box2D rect_1 = (Box2D){(Vector2){0.0,0.0},(Vector2){200.0,200.0}};
    Box2D rect_2 = (Box2D){(Vector2){210.0,0.0},(Vector2){200.0,200.0}};
    Box2D rect_3 = (Box2D){(Vector2){0.0,200.0},(Vector2){200.0,200.0}};
    Box2D rect_4 = (Box2D){(Vector2){210.0,200.0},(Vector2){200.0,200.0}};
    Circle circle_1 = (Circle){(Vector2){100.0,500.0},100.0};
    Circle circle_2 = (Circle){(Vector2){310.0,500.0},100.0};

    // Boucle du jeu principal
    while (DUAL_ShouldRun(app)) {
        DUAL_BeginFrame(app);

        // On deplace la camera
        DUAL_Camera2D* camera = DUAL_Renderer2D_GetCamera(renderer2D);

        // On selectionne l'ecran du haut
        DUAL_SetActiveScreen(app, DUAL_SCREEN_TOP);

        // On dessine nos images
        DUAL_Renderer2D_Begin(renderer2D);

        DUAL_DrawRect(renderer2D,rect_1,(DUAL_Color){1.0,0.0,0.0,1.0});
        DUAL_DrawRectOutline(renderer2D,rect_2,(DUAL_Color){0.0,0.0,1.0,1.0});
        DUAL_DrawTriangle(renderer2D,rect_3,(DUAL_Color){1.0,0.0,0.0,1.0});
        DUAL_DrawTriangleOutine(renderer2D,rect_4,(DUAL_Color){0.0,0.0,1.0,1.0});
        DUAL_DrawCircle(renderer2D,circle_1,(DUAL_Color){1.0,0.0,0.0,1.0},16);
        DUAL_DrawCircleOutline(renderer2D,circle_2,(DUAL_Color){0.0,0.0,1.0,1.0},16);

        DUAL_Renderer2D_End(renderer2D);

        DUAL_EndFrame(app);
    }

    // On ferme proprement l'application
    DUAL_ResourceManager_Destroy(resourceManager);
    DUAL_Renderer2D_Destroy(renderer2D);
    DUAL_Shutdown(app);

    return EXIT_SUCCESS;
}

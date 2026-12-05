/*
 * camera.h - Módulo da câmera do jogo
 *
 * Envolve a Camera2D da raylib e adiciona:
 *   - Movimento pelo teclado (WASD / setas).
 *   - Arrastar com o botão direito ou do meio do mouse.
 *   - Zoom com a roda do mouse (centrado no cursor) e com + / -.
 *   - Limite para a câmera não sair do mapa.
 *   - Viewport: área da tela onde o mapa é desenhado (fora do menu lateral).
 *
 * O tipo se chama GameCamera para não colidir com o tipo Camera da raylib.
 */
#ifndef CAMERA_H
#define CAMERA_H

#include <stdbool.h>
#include "raylib.h"

#define CAMERA_MIN_ZOOM     0.25f
#define CAMERA_MAX_ZOOM     3.0f
#define CAMERA_DEFAULT_ZOOM 1.0f
#define CAMERA_MOVE_SPEED   600.0f  /* pixels de tela por segundo */
#define CAMERA_WHEEL_FACTOR 1.12f   /* multiplicador por "clique" da roda */
#define CAMERA_KEY_ZOOM_SPEED 1.5f  /* fator de zoom por segundo com + / - */

typedef struct GameCamera {
    Camera2D  view;       /* câmera 2D da raylib */
    Rectangle viewport;   /* área da tela usada pelo mapa */
    Vector2   worldSize;  /* tamanho do mundo, para limitar o movimento */
    bool      dragging;   /* arrastando com o mouse? */
} GameCamera;

void cam_init(GameCamera *cam, Rectangle viewport, Vector2 worldSize);
void cam_set_viewport(GameCamera *cam, Rectangle viewport);
void cam_update(GameCamera *cam, float dt, bool mouseInViewport);
void cam_reset(GameCamera *cam);
void cam_center_on(GameCamera *cam, Vector2 world);

/* Início/fim do desenho em coordenadas de mundo */
void cam_begin(const GameCamera *cam);
void cam_end(void);

Vector2   cam_screen_to_world(const GameCamera *cam, Vector2 screen);
Rectangle cam_visible_world(const GameCamera *cam);
float     cam_get_zoom(const GameCamera *cam);

#endif /* CAMERA_H */

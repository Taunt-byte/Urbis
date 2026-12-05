/*
 * camera.c - Implementação do módulo da câmera
 */
#include "camera.h"
#include "common.h"

#include <math.h>

/* Mantém o centro da câmera dentro dos limites do mapa */
static void cam_clamp_target(GameCamera *cam)
{
    cam->view.target.x = clampf(cam->view.target.x, 0.0f, cam->worldSize.x);
    cam->view.target.y = clampf(cam->view.target.y, 0.0f, cam->worldSize.y);
}

/* Aplica zoom mantendo fixo o ponto do mundo que está sob "screenPoint" */
static void cam_zoom_at(GameCamera *cam, Vector2 screenPoint, float factor)
{
    Vector2 before = GetScreenToWorld2D(screenPoint, cam->view);
    cam->view.zoom = clampf(cam->view.zoom * factor, CAMERA_MIN_ZOOM, CAMERA_MAX_ZOOM);
    Vector2 after = GetScreenToWorld2D(screenPoint, cam->view);

    cam->view.target.x += before.x - after.x;
    cam->view.target.y += before.y - after.y;
}

static Vector2 viewport_center(Rectangle viewport)
{
    return (Vector2){ viewport.x + viewport.width * 0.5f, viewport.y + viewport.height * 0.5f };
}

void cam_init(GameCamera *cam, Rectangle viewport, Vector2 worldSize)
{
    cam->worldSize     = worldSize;
    cam->dragging      = false;
    cam->view.rotation = 0.0f;
    cam_set_viewport(cam, viewport);
    cam_reset(cam);
}

void cam_set_viewport(GameCamera *cam, Rectangle viewport)
{
    cam->viewport    = viewport;
    cam->view.offset = viewport_center(viewport);
}

void cam_reset(GameCamera *cam)
{
    cam->view.zoom   = CAMERA_DEFAULT_ZOOM;
    cam->view.target = (Vector2){ cam->worldSize.x * 0.5f, cam->worldSize.y * 0.5f };
}

void cam_center_on(GameCamera *cam, Vector2 world)
{
    cam->view.target = world;
    cam_clamp_target(cam);
}

void cam_update(GameCamera *cam, float dt, bool mouseInViewport)
{
    /* --- Movimento pelo teclado --- */
    Vector2 dir = { 0.0f, 0.0f };
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    dir.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  dir.y += 1.0f;
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  dir.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) dir.x += 1.0f;

    if (dir.x != 0.0f || dir.y != 0.0f) {
        float len   = sqrtf(dir.x * dir.x + dir.y * dir.y);
        float speed = CAMERA_MOVE_SPEED * (IsKeyDown(KEY_LEFT_SHIFT) ? 2.0f : 1.0f);
        /* Divide pelo zoom para a velocidade na tela ser constante */
        cam->view.target.x += (dir.x / len) * speed * dt / cam->view.zoom;
        cam->view.target.y += (dir.y / len) * speed * dt / cam->view.zoom;
    }

    /* --- Arrastar com botão direito ou do meio --- */
    bool dragButtonDown = IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonDown(MOUSE_BUTTON_MIDDLE);
    bool dragButtonPressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE);

    if (dragButtonPressed && mouseInViewport) cam->dragging = true;
    if (!dragButtonDown)                      cam->dragging = false;

    if (cam->dragging) {
        Vector2 delta = GetMouseDelta();
        cam->view.target.x -= delta.x / cam->view.zoom;
        cam->view.target.y -= delta.y / cam->view.zoom;
    }

    /* --- Zoom com a roda do mouse (centrado no cursor) --- */
    if (mouseInViewport) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            cam_zoom_at(cam, GetMousePosition(), powf(CAMERA_WHEEL_FACTOR, wheel));
        }
    }

    /* --- Zoom pelo teclado (centrado na tela) --- */
    if (IsKeyDown(KEY_EQUAL) || IsKeyDown(KEY_KP_ADD)) {
        cam_zoom_at(cam, cam->view.offset, 1.0f + CAMERA_KEY_ZOOM_SPEED * dt);
    }
    if (IsKeyDown(KEY_MINUS) || IsKeyDown(KEY_KP_SUBTRACT)) {
        cam_zoom_at(cam, cam->view.offset, 1.0f / (1.0f + CAMERA_KEY_ZOOM_SPEED * dt));
    }

    /* --- Recentralizar --- */
    if (IsKeyPressed(KEY_HOME)) cam_reset(cam);

    cam_clamp_target(cam);
}

void cam_begin(const GameCamera *cam)
{
    /* Recorta o desenho para não invadir o menu lateral */
    BeginScissorMode((int)cam->viewport.x, (int)cam->viewport.y,
                     (int)cam->viewport.width, (int)cam->viewport.height);
    BeginMode2D(cam->view);
}

void cam_end(void)
{
    EndMode2D();
    EndScissorMode();
}

Vector2 cam_screen_to_world(const GameCamera *cam, Vector2 screen)
{
    return GetScreenToWorld2D(screen, cam->view);
}

Rectangle cam_visible_world(const GameCamera *cam)
{
    Vector2 topLeft = GetScreenToWorld2D((Vector2){ cam->viewport.x, cam->viewport.y }, cam->view);
    Vector2 bottomRight = GetScreenToWorld2D(
        (Vector2){ cam->viewport.x + cam->viewport.width, cam->viewport.y + cam->viewport.height },
        cam->view);

    return (Rectangle){ topLeft.x, topLeft.y, bottomRight.x - topLeft.x, bottomRight.y - topLeft.y };
}

float cam_get_zoom(const GameCamera *cam)
{
    return cam->view.zoom;
}

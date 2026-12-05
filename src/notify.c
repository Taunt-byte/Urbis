/*
 * notify.c - Implementação das mensagens rápidas
 */
#include "notify.h"
#include "common.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const Color KIND_COLORS[] = {
    { 80, 140, 220, 255 },  /* info    */
    { 80, 190, 110, 255 },  /* sucesso */
    { 230, 170, 50, 255 },  /* aviso   */
    { 220, 70, 60, 255 },   /* erro    */
};

void notify_init(Notifier *notifier)
{
    memset(notifier, 0, sizeof(*notifier));
}

void notify_push(Notifier *notifier, NotifyKind kind, const char *format, ...)
{
    /* Evita repetir a mesma mensagem que já está na tela */
    char text[NOTIFY_TEXT_SIZE];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);

    for (int i = 0; i < notifier->count; i++) {
        if (strcmp(notifier->items[i].text, text) == 0) {
            notifier->items[i].timeLeft = NOTIFY_DURATION;
            return;
        }
    }

    if (notifier->count == NOTIFY_MAX) {
        memmove(&notifier->items[0], &notifier->items[1], sizeof(Notification) * (NOTIFY_MAX - 1));
        notifier->count--;
    }

    Notification *n = &notifier->items[notifier->count++];
    memcpy(n->text, text, sizeof(text));
    n->kind = kind;
    n->timeLeft = NOTIFY_DURATION;
}

void notify_update(Notifier *notifier, float dt)
{
    int write = 0;
    for (int i = 0; i < notifier->count; i++) {
        notifier->items[i].timeLeft -= dt;
        if (notifier->items[i].timeLeft > 0.0f) notifier->items[write++] = notifier->items[i];
    }
    notifier->count = write;
}

void notify_draw(const Notifier *notifier, Rectangle area)
{
    const int fontSize = 16, padding = 10, height = 34, spacing = 6;
    float y = area.y + 10.0f;

    for (int i = notifier->count - 1; i >= 0; i--) {
        const Notification *n = &notifier->items[i];
        float alpha = clampf(n->timeLeft / 0.4f, 0.0f, 1.0f);
        int textWidth = MeasureText(n->text, fontSize);
        float width = (float)(textWidth + padding * 2 + 6);
        Rectangle r = { area.x + area.width - width - 12.0f, y, width, (float)height };

        DrawRectangleRec(r, Fade((Color){ 24, 28, 36, 255 }, 0.92f * alpha));
        DrawRectangle((int)r.x, (int)r.y, 5, height, Fade(KIND_COLORS[n->kind], alpha));
        DrawText(n->text, (int)r.x + padding + 6, (int)r.y + (height - fontSize) / 2, fontSize, Fade(RAYWHITE, alpha));
        y += (float)(height + spacing);
    }
}

/*
 * notify.h - Mensagens rápidas na tela ("toasts")
 */
#ifndef NOTIFY_H
#define NOTIFY_H

#include "raylib.h"

#define NOTIFY_MAX        5
#define NOTIFY_TEXT_SIZE  96
#define NOTIFY_DURATION   3.5f

typedef enum NotifyKind {
    NOTIFY_INFO = 0,
    NOTIFY_SUCCESS,
    NOTIFY_WARNING,
    NOTIFY_ERROR
} NotifyKind;

typedef struct Notification {
    char       text[NOTIFY_TEXT_SIZE];
    NotifyKind kind;
    float      timeLeft;
} Notification;

typedef struct Notifier {
    Notification items[NOTIFY_MAX];
    int          count;
} Notifier;

void notify_init(Notifier *notifier);
void notify_push(Notifier *notifier, NotifyKind kind, const char *format, ...);
void notify_update(Notifier *notifier, float dt);
void notify_draw(const Notifier *notifier, Rectangle area);  /* desenha no canto superior direito de area */

#endif /* NOTIFY_H */

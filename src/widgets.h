/*
 * widgets.h - Componentes de interface reutilizáveis
 *
 * Interface em "modo imediato": cada função desenha o componente e
 * devolve se ele foi clicado neste quadro. Deve ser chamada entre
 * BeginDrawing() e EndDrawing(). Usado pelo menu lateral e pelos menus.
 */
#ifndef WIDGETS_H
#define WIDGETS_H

#include <stdbool.h>
#include "raylib.h"

/* Tema */
#define THEME_PANEL_BG      (Color){ 30, 34, 42, 255 }
#define THEME_PANEL_DARK    (Color){ 22, 25, 32, 255 }
#define THEME_BORDER        (Color){ 14, 16, 20, 255 }
#define THEME_TEXT          (Color){ 232, 236, 241, 255 }
#define THEME_TEXT_MUTED    (Color){ 140, 148, 160, 255 }
#define THEME_ACCENT        (Color){ 255, 196, 72, 255 }
#define THEME_LINE          (Color){ 60, 66, 78, 255 }
#define THEME_BUTTON        (Color){ 46, 52, 64, 255 }
#define THEME_BUTTON_HOVER  (Color){ 62, 70, 86, 255 }
#define THEME_BUTTON_ACTIVE (Color){ 64, 120, 196, 255 }
#define THEME_GOOD          (Color){ 96, 200, 110, 255 }
#define THEME_BAD           (Color){ 230, 90, 80, 255 }

bool widget_button(Rectangle bounds, const char *label, bool active, bool enabled);
/* Botão com uma faixa de cor à esquerda (usado nas ferramentas) */
bool widget_button_swatch(Rectangle bounds, const char *label, Color swatch, bool active);

/* Maior tamanho de fonte (até preferredSize, mínimo 10) em que o texto cabe em maxWidth */
int  widget_fit_font(const char *text, int maxWidth, int preferredSize);
void widget_text_centered(const char *text, Rectangle bounds, int fontSize, Color color);
int  widget_section(const char *title, int x, int y, int width);   /* devolve o próximo y */
int  widget_label_value(const char *label, const char *value, int x, int y, int valueOffset, Color valueColor);

/* Barra de demanda vertical (-1 a 1), com rótulo embaixo */
void widget_demand_bar(Rectangle bounds, float value, Color color, const char *label);

/* Formata dinheiro com separador de milhar: 12.345 (buffer próprio por chamada) */
const char *widget_format_money(long long value, char *buffer, int size);

#endif /* WIDGETS_H */

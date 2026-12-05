/*
 * widgets.c - Implementação dos componentes de interface
 */
#include "widgets.h"
#include "common.h"

#include <stdio.h>

static bool hovered(Rectangle bounds)
{
    return CheckCollisionPointRec(GetMousePosition(), bounds);
}

int widget_fit_font(const char *text, int maxWidth, int preferredSize)
{
    int size = preferredSize;
    while (size > 10 && MeasureText(text, size) > maxWidth) size--;
    return size;
}

bool widget_button(Rectangle bounds, const char *label, bool active, bool enabled)
{
    bool over = enabled && hovered(bounds);
    Color bg = active ? THEME_BUTTON_ACTIVE : (over ? THEME_BUTTON_HOVER : THEME_BUTTON);
    if (!enabled) bg = THEME_PANEL_DARK;

    DrawRectangleRec(bounds, bg);
    DrawRectangleLinesEx(bounds, 1.0f, THEME_BORDER);
    widget_text_centered(label, bounds, widget_fit_font(label, (int)bounds.width - 8, 16), enabled ? THEME_TEXT : THEME_TEXT_MUTED);

    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool widget_button_swatch(Rectangle bounds, const char *label, Color swatch, bool active)
{
    bool over = hovered(bounds);
    Color bg = active ? THEME_BUTTON_ACTIVE : (over ? THEME_BUTTON_HOVER : THEME_BUTTON);

    DrawRectangleRec(bounds, bg);
    DrawRectangle((int)bounds.x, (int)bounds.y, 5, (int)bounds.height, swatch);
    DrawRectangleLinesEx(bounds, 1.0f, THEME_BORDER);
    int size = widget_fit_font(label, (int)bounds.width - 16, 14);
    DrawText(label, (int)bounds.x + 11, (int)(bounds.y + (bounds.height - (float)size) * 0.5f), size, THEME_TEXT);

    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void widget_text_centered(const char *text, Rectangle bounds, int fontSize, Color color)
{
    int width = MeasureText(text, fontSize);
    DrawText(text, (int)(bounds.x + (bounds.width - (float)width) * 0.5f),
             (int)(bounds.y + (bounds.height - (float)fontSize) * 0.5f), fontSize, color);
}

int widget_section(const char *title, int x, int y, int width)
{
    DrawText(title, x, y, 14, THEME_ACCENT);
    DrawLine(x, y + 19, x + width, y + 19, THEME_LINE);
    return y + 27;
}

int widget_label_value(const char *label, const char *value, int x, int y, int valueOffset, Color valueColor)
{
    DrawText(label, x, y, 14, THEME_TEXT_MUTED);
    DrawText(value, x + valueOffset, y, 14, valueColor);
    return y + 19;
}

void widget_demand_bar(Rectangle bounds, float value, Color color, const char *label)
{
    value = clampf(value, -1.0f, 1.0f);
    Rectangle bar = { bounds.x, bounds.y, bounds.width, bounds.height - 16.0f };
    float mid = bar.y + bar.height * 0.5f;

    DrawRectangleRec(bar, THEME_PANEL_DARK);
    float h = bar.height * 0.5f * (value < 0 ? -value : value);
    if (value >= 0) DrawRectangleRec((Rectangle){ bar.x + 2, mid - h, bar.width - 4, h }, color);
    else            DrawRectangleRec((Rectangle){ bar.x + 2, mid, bar.width - 4, h }, color_shade(color, -70));
    DrawLine((int)bar.x, (int)mid, (int)(bar.x + bar.width), (int)mid, THEME_LINE);
    DrawRectangleLinesEx(bar, 1.0f, THEME_BORDER);

    widget_text_centered(label, (Rectangle){ bounds.x, bar.y + bar.height + 2, bounds.width, 14 }, 14, THEME_TEXT);
}

const char *widget_format_money(long long value, char *buffer, int size)
{
    char digits[32];
    bool negative = value < 0;
    unsigned long long v = negative ? (unsigned long long)(-value) : (unsigned long long)value;
    snprintf(digits, sizeof(digits), "%llu", v);

    int len = 0;
    while (digits[len] != '\0') len++;

    int out = 0;
    if (negative && out < size - 1) buffer[out++] = '-';
    for (int i = 0; i < len && out < size - 1; i++) {
        buffer[out++] = digits[i];
        int remaining = len - i - 1;
        if (remaining > 0 && remaining % 3 == 0 && out < size - 1) buffer[out++] = '.';
    }
    buffer[out] = '\0';
    return buffer;
}

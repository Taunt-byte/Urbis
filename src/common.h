/*
 * common.h - Funções utilitárias compartilhadas por todos os módulos
 *
 * Tudo aqui é "static inline" para poder ficar no cabeçalho sem
 * gerar símbolos duplicados. Use estas funções em vez de recriar
 * clamp/lerp em cada módulo.
 */
#ifndef COMMON_H
#define COMMON_H

#include "raylib.h"

#define ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static inline int clampi(int value, int min, int max)
{
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static inline float clampf(float value, float min, float max)
{
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

static inline float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline unsigned char clamp_u8(int value)
{
    return (unsigned char)clampi(value, 0, 255);
}

/* Clareia (amount > 0) ou escurece (amount < 0) uma cor */
static inline Color color_shade(Color c, int amount)
{
    return (Color){ clamp_u8(c.r + amount), clamp_u8(c.g + amount), clamp_u8(c.b + amount), c.a };
}

/* Interpola duas cores (t de 0 a 1) */
static inline Color color_mix(Color a, Color b, float t)
{
    t = clampf(t, 0.0f, 1.0f);
    return (Color){
        (unsigned char)lerpf((float)a.r, (float)b.r, t),
        (unsigned char)lerpf((float)a.g, (float)b.g, t),
        (unsigned char)lerpf((float)a.b, (float)b.b, t),
        (unsigned char)lerpf((float)a.a, (float)b.a, t)
    };
}

static inline Color color_alpha(Color c, unsigned char alpha)
{
    return (Color){ c.r, c.g, c.b, alpha };
}

/* Gerador pseudoaleatório xorshift32 (determinístico e salvável) */
static inline unsigned int rng_next(unsigned int *state)
{
    unsigned int x = *state;
    if (x == 0) x = 0x9E3779B9U;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* Número entre 0 e 1 */
static inline float rng_float(unsigned int *state)
{
    return (float)(rng_next(state) & 0xFFFFFFU) / (float)0x1000000U;
}

#endif /* COMMON_H */

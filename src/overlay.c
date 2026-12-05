/*
 * overlay.c - Implementação dos mapas de informação
 */
#include "overlay.h"
#include "common.h"

static const char *OVERLAY_NAMES[OVERLAY_COUNT] = {
    "Nenhum", "Energia", "Poluição", "Valor do terreno", "Segurança", "Educação", "Acesso a estrada"
};

typedef struct OverlayStyle {
    Color low, high;
    const char *lowLabel, *highLabel;
} OverlayStyle;

static const OverlayStyle STYLES[OVERLAY_COUNT] = {
    [OVERLAY_NONE]        = { {0, 0, 0, 0},         {0, 0, 0, 0},          "",            ""           },
    [OVERLAY_POWER]       = { {220, 60, 50, 170},   {255, 220, 60, 170},   "Sem energia", "Com energia" },
    [OVERLAY_POLLUTION]   = { {80, 200, 90, 90},    {150, 60, 40, 200},    "Limpo",       "Poluído"     },
    [OVERLAY_LAND_VALUE]  = { {170, 60, 60, 160},   {60, 140, 255, 170},   "Baixo",       "Alto"        },
    [OVERLAY_POLICE]      = { {40, 40, 60, 120},    {70, 120, 255, 180},   "Sem",         "Coberto"     },
    [OVERLAY_EDUCATION]   = { {40, 40, 60, 120},    {255, 150, 70, 180},   "Sem",         "Coberto"     },
    [OVERLAY_ROAD_ACCESS] = { {220, 60, 50, 150},   {80, 210, 110, 150},   "Sem acesso",  "Com acesso"  },
};

const char *overlay_name(OverlayType type)
{
    if (type < 0 || type >= OVERLAY_COUNT) return "?";
    return OVERLAY_NAMES[type];
}

void overlay_legend(OverlayType type, Color *low, Color *high, const char **lowLabel, const char **highLabel)
{
    if (type < 0 || type >= OVERLAY_COUNT) type = OVERLAY_NONE;
    *low = STYLES[type].low;
    *high = STYLES[type].high;
    *lowLabel = STYLES[type].lowLabel;
    *highLabel = STYLES[type].highLabel;
}

bool overlay_tile_color(OverlayType type, const Tile *tile, Color *out)
{
    if (type <= OVERLAY_NONE || type >= OVERLAY_COUNT) return false;
    const OverlayStyle *s = &STYLES[type];

    switch (type) {
        case OVERLAY_POWER:
            /* Só faz sentido em quem conduz ou consome energia */
            if (!map_tile_conducts_power(tile)) return false;
            *out = (tile->flags & TILE_FLAG_POWERED) ? s->high : s->low;
            return true;

        case OVERLAY_POLLUTION:
            if (!map_tile_is_land(tile) && tile->pollution == 0) return false;
            *out = color_mix(s->low, s->high, (float)tile->pollution / 160.0f);
            return true;

        case OVERLAY_LAND_VALUE:
            if (!map_tile_is_land(tile)) return false;
            *out = color_mix(s->low, s->high, (float)tile->landValue / 200.0f);
            return true;

        case OVERLAY_POLICE:
            if (!map_tile_is_land(tile)) return false;
            *out = color_mix(s->low, s->high, (float)tile->police / 200.0f);
            return true;

        case OVERLAY_EDUCATION:
            if (!map_tile_is_land(tile)) return false;
            *out = color_mix(s->low, s->high, (float)tile->education / 200.0f);
            return true;

        case OVERLAY_ROAD_ACCESS:
            if (tile->zone == ZONE_NONE) return false;
            *out = (tile->flags & TILE_FLAG_ROAD_ACCESS) ? s->high : s->low;
            return true;

        case OVERLAY_NONE:
        case OVERLAY_COUNT:
            break;
    }
    return false;
}

/*
 * buildings.c - Tabelas de construções e zonas
 */
#include "buildings.h"

#include <stddef.h>

static const BuildingDef BUILDING_DEFS[BUILDING_COUNT] = {
    /*                  nome              w  h  custo  manut  prod  cons  conduz  polui raio  serviço            raio forca  cor */
    [BUILDING_NONE]        = { "Nenhuma",          1, 1,    0,   0,    0,  0, false,   0, 0, SERVICE_NONE,       0,   0, {   0,   0,   0, 0 } },
    [BUILDING_ROAD]        = { "Estrada",          1, 1,   10,   0,    0,  0, false,   4, 1, SERVICE_NONE,       0,   0, {  86,  90,  98, 255 } },
    [BUILDING_COAL_PLANT]  = { "Usina a carvão",   3, 3, 3000, 100,  500,  0, true,  170, 7, SERVICE_NONE,       0,   0, { 120,  98,  86, 255 } },
    [BUILDING_SOLAR_PLANT] = { "Usina solar",      3, 3, 6000,  60,  250,  0, true,    0, 0, SERVICE_NONE,       0,   0, {  52,  74, 128, 255 } },
    [BUILDING_PARK]        = { "Parque",           1, 1,  100,   5,    0,  0, false,   0, 0, SERVICE_PARK,       4,  90, {  70, 170,  80, 255 } },
    [BUILDING_POLICE]      = { "Delegacia",        2, 2,  500,  50,    0,  6, true,    0, 0, SERVICE_POLICE,    11, 255, {  64,  98, 176, 255 } },
    [BUILDING_SCHOOL]      = { "Escola",           2, 2,  800,  60,    0,  6, true,    0, 0, SERVICE_EDUCATION, 13, 255, { 196, 112,  72, 255 } },
};

static const ZoneDef ZONE_DEFS[ZONE_COUNT] = {
    /*                      nome           letra custo  capacidade        polui energia  cor */
    [ZONE_NONE]        = { "Nenhuma",     "-",   0, { 0,  0,  0,  0 },  0, 0, {   0,   0,   0,   0 } },
    [ZONE_RESIDENTIAL] = { "Residencial", "R",  10, { 0, 10, 30, 60 },  0, 2, {  92, 196,  96, 255 } },
    [ZONE_COMMERCIAL]  = { "Comercial",   "C",  10, { 0,  6, 16, 32 },  4, 2, {  80, 140, 230, 255 } },
    [ZONE_INDUSTRIAL]  = { "Industrial",  "I",  10, { 0,  8, 20, 36 }, 28, 3, { 230, 190,  60, 255 } },
};

const BuildingDef *building_def(BuildingType type)
{
    if (type < 0 || type >= BUILDING_COUNT) return &BUILDING_DEFS[BUILDING_NONE];
    return &BUILDING_DEFS[type];
}

const ZoneDef *zone_def(ZoneType type)
{
    if (type < 0 || type >= ZONE_COUNT) return &ZONE_DEFS[ZONE_NONE];
    return &ZONE_DEFS[type];
}

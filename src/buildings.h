/*
 * buildings.h - Catálogo de construções e zonas
 *
 * Toda a informação "de design" (nome, tamanho, custo, manutenção,
 * energia, poluição, serviço, cor) fica em tabelas em buildings.c.
 * Para adicionar uma construção nova basta:
 *   1. Acrescentar um valor no enum BuildingType.
 *   2. Acrescentar a linha correspondente na tabela de buildings.c.
 *   3. (Opcional) Criar uma ferramenta em tools.c e um desenho em render.c.
 */
#ifndef BUILDINGS_H
#define BUILDINGS_H

#include <stdbool.h>
#include "raylib.h"

/* ------------------------------------------------------------------ */
/* Construções                                                        */
/* ------------------------------------------------------------------ */
typedef enum BuildingType {
    BUILDING_NONE = 0,
    BUILDING_ROAD,
    BUILDING_COAL_PLANT,
    BUILDING_SOLAR_PLANT,
    BUILDING_PARK,
    BUILDING_POLICE,
    BUILDING_SCHOOL,
    BUILDING_COUNT
} BuildingType;

typedef enum ServiceType {
    SERVICE_NONE = 0,
    SERVICE_POLICE,
    SERVICE_EDUCATION,
    SERVICE_PARK
} ServiceType;

typedef struct BuildingDef {
    const char *name;
    int         width;              /* em tiles */
    int         height;             /* em tiles */
    int         cost;               /* preço de construção */
    int         upkeep;             /* manutenção mensal */
    int         powerProduction;    /* unidades de energia geradas */
    int         powerConsumption;   /* unidades de energia consumidas */
    bool        conductsPower;      /* a energia atravessa este prédio? */
    int         pollution;          /* intensidade da poluição emitida */
    int         pollutionRadius;
    ServiceType service;
    int         serviceRadius;
    int         serviceStrength;    /* 0-255 no centro */
    Color       color;              /* cor principal (desenho e minimapa) */
} BuildingDef;

const BuildingDef *building_def(BuildingType type);

/* ------------------------------------------------------------------ */
/* Zonas                                                              */
/* ------------------------------------------------------------------ */
typedef enum ZoneType {
    ZONE_NONE = 0,
    ZONE_RESIDENTIAL,
    ZONE_COMMERCIAL,
    ZONE_INDUSTRIAL,
    ZONE_COUNT
} ZoneType;

#define ZONE_MAX_DENSITY 3

typedef struct ZoneDef {
    const char *name;
    const char *letter;                         /* "R", "C" ou "I" */
    int         cost;                           /* custo por tile zoneado */
    int         capacity[ZONE_MAX_DENSITY + 1]; /* moradores (R) ou empregos (C/I) por densidade */
    int         pollutionPerDensity;
    int         powerPerDensity;
    Color       color;
} ZoneDef;

const ZoneDef *zone_def(ZoneType type);

/* Custos gerais */
#define COST_FOREST_CLEAR   5   /* adicional ao construir sobre floresta */
#define COST_DEMOLISH       5   /* por item demolido */
#define COST_POWER_LINE     5
#define UPKEEP_ROAD         1   /* por tile de estrada, por mês */
#define UPKEEP_POWER_LINE_PER_2 1 /* 1 a cada 2 tiles de linha, por mês */

#endif /* BUILDINGS_H */

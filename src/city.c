/*
 * city.c - Implementação da cidade e do relógio da simulação
 */
#include "city.h"
#include "influence.h"
#include "common.h"

#include <string.h>

/* Segundos reais por dia de jogo em cada velocidade */
static const float SECONDS_PER_DAY[SPEED_COUNT] = { 0.0f, 0.40f, 0.18f, 0.05f };

static const char *SPEED_NAMES[SPEED_COUNT] = { "Pausado", "Normal", "Rápido", "Ultra" };

static const char *MONTH_NAMES[12] = {
    "Jan", "Fev", "Mar", "Abr", "Mai", "Jun", "Jul", "Ago", "Set", "Out", "Nov", "Dez"
};

static const int MILESTONES[] = { 100, 500, 1000, 2500, 5000, 10000, 25000, 50000, 100000, 0 };

bool city_init(City *city, int width, int height, unsigned int seed)
{
    memset(city, 0, sizeof(*city));
    if (!map_init(&city->map, width, height, seed)) return false;

    economy_init(&city->economy);
    city->date  = (GameDate){ 1, 0, CITY_START_YEAR };
    city->speed = SPEED_NORMAL;
    city->rng   = seed ^ 0xA5A5A5A5U;
    city_refresh(city);
    return true;
}

void city_free(City *city)
{
    map_free(&city->map);
}

void city_mark_dirty(City *city)
{
    city->dirty = true;
}

void city_refresh(City *city)
{
    influence_update_road_access(&city->map);
    power_update(&city->map, &city->power);
    influence_update(&city->map);
    sim_compute_stats(&city->map, &city->stats);
    sim_compute_demand(&city->stats, city->economy.taxRate, &city->demand);
    city->dirty = false;
}

int city_milestone_value(int index)
{
    if (index < 0 || index >= ARRAY_COUNT(MILESTONES)) return 0;
    return MILESTONES[index];
}

unsigned int city_advance_day(City *city)
{
    unsigned int events = 0;
    Map *map = &city->map;

    if (city->dirty) city_refresh(city);

    /* Cada dia processa uma fatia de linhas: o mapa inteiro em um mês */
    int rowsPerDay = (map->height + CITY_DAYS_PER_MONTH - 1) / CITY_DAYS_PER_MONTH;
    int rowStart   = (city->date.day - 1) * rowsPerDay;
    sim_grow_rows(map, &city->demand, rowStart, rowStart + rowsPerDay, &city->rng);

    /* Energia e estatísticas mudam com o crescimento: recalcula todo dia (é barato) */
    power_update(map, &city->power);
    sim_compute_stats(map, &city->stats);
    sim_compute_demand(&city->stats, city->economy.taxRate, &city->demand);

    int milestone = city_milestone_value(city->milestoneIndex);
    if (milestone > 0 && city->stats.population >= milestone) {
        city->milestoneIndex++;
        events |= CITY_EVENT_MILESTONE;
    }

    city->date.day++;
    if (city->date.day > CITY_DAYS_PER_MONTH) {
        city->date.day = 1;
        city->date.month++;
        events |= CITY_EVENT_NEW_MONTH;

        influence_update(map);
        economy_close_month(&city->economy, map, &city->stats);

        if (city->power.unpoweredBuildings > 0) events |= CITY_EVENT_NO_POWER;
        if (city->economy.money < 0)           events |= CITY_EVENT_DEBT;

        if (city->date.month >= 12) {
            city->date.month = 0;
            city->date.year++;
            events |= CITY_EVENT_NEW_YEAR;
        }
    }
    return events;
}

unsigned int city_update(City *city, float dt)
{
    unsigned int events = 0;

    if (city->dirty) city_refresh(city);
    if (city->speed == SPEED_PAUSED) return 0;

    city->dayTimer += dt;
    float secondsPerDay = SECONDS_PER_DAY[city->speed];

    /* Limite de dias por quadro para não travar se o jogo ficar lento */
    int guard = 8;
    while (city->dayTimer >= secondsPerDay && guard-- > 0) {
        city->dayTimer -= secondsPerDay;
        events |= city_advance_day(city);
    }
    if (guard <= 0) city->dayTimer = 0.0f;

    return events;
}

const char *city_month_name(int month)
{
    return MONTH_NAMES[clampi(month, 0, 11)];
}

const char *city_speed_name(SimSpeed speed)
{
    return SPEED_NAMES[clampi((int)speed, 0, SPEED_COUNT - 1)];
}

/*
 * economy.h - Dinheiro, impostos e orçamento mensal
 */
#ifndef ECONOMY_H
#define ECONOMY_H

#include <stdbool.h>
#include "map.h"
#include "sim.h"

#define ECONOMY_START_MONEY   20000
#define ECONOMY_DEFAULT_TAX   7
#define ECONOMY_MIN_TAX       0
#define ECONOMY_MAX_TAX       20
#define ECONOMY_HISTORY       12   /* meses guardados no histórico */

typedef struct MonthlyReport {
    int taxIncome[ZONE_COUNT];
    int roadUpkeep;
    int powerUpkeep;     /* usinas + linhas */
    int serviceUpkeep;   /* parques, polícia, escolas */
    int income;
    int expenses;
    int balance;         /* income - expenses */
} MonthlyReport;

typedef struct Economy {
    long long     money;
    int           taxRate[ZONE_COUNT];   /* índice pelo ZoneType (ZONE_NONE não é usado) */
    MonthlyReport lastReport;
    int           history[ECONOMY_HISTORY];  /* saldo dos últimos meses, mais recente no fim */
    int           historyCount;
} Economy;

void economy_init(Economy *economy);
bool economy_can_afford(const Economy *economy, int cost);
bool economy_spend(Economy *economy, int cost);
void economy_change_tax(Economy *economy, ZoneType zone, int delta);

/* Calcula o relatório do mês sem aplicar (usado também para a previsão na interface) */
void economy_estimate(const Economy *economy, const Map *map, const CityStats *stats, MonthlyReport *out);
/* Fecha o mês: calcula, aplica no caixa e guarda no histórico */
void economy_close_month(Economy *economy, const Map *map, const CityStats *stats);

#endif /* ECONOMY_H */

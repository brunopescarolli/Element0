#ifndef PLAYER_H
#define PLAYER_H

#include "defs.h"

void atualizar_jogador(Jogador *faxineiro, Input *input, Item *arma_mop, Item *arma_soprador, Item *arma_ima,
                       Soprador *soprador, Coletavel *refis_agua, int total_refis,
                       Coletavel *baterias, int total_baterias, Coletavel *kit_medico,
                       Coletavel *item_scanner, Coletavel *pilula_antirad,
                       Inimigo *anomalia, Plataforma *plataformas, int total_plat, Escada *escadas, int total_escadas,
                       Porta *portas, int total_portas, Projetil *projeteis, int max_proj,
                       Particula *particulas, int max_particulas,
                       TextoFlutuante *textos, int max_textos,
                       int *sala_atual, int *estado_fade, int *proxima_sala, float *proximo_x, float *proximo_chao_y,
                       bool puzzle_eletrica_resolvido, bool *terminal_sala9_aberto, bool *mapa_estacao_aberto,
                       bool *tablet_deposito_aberto, bool *terminal_central_aberto, bool protocolo_cancelado,
                       bool porta_sala19_bloqueada);

#endif

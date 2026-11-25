#ifndef ELEMENTOS_H
#define ELEMENTOS_H

#include "defs.h"

extern int aparicoes_elementos[MAX_ELEMENTOS + 1];

void carregar_controles_padrao(Controles *c);
void salvar_jogo(const char *nome, int sala, const Jogador *faxineiro,
                 const Item *arma_mop, const Item *arma_soprador, const Item *arma_ima,
                 const Coletavel *refis_agua, const Coletavel *baterias, const Coletavel *kit_medico,
                 const Inimigo *anomalia, const Inimigo *inimigo_eletrica, const Inimigo *inimigo_escadaria5,
                 bool puzzle_eletrica_resolvido);
bool carregar_jogo(char *nome, int *sala, Jogador *faxineiro,
                   Item *arma_mop, Item *arma_soprador, Item *arma_ima,
                   Coletavel *refis_agua, Coletavel *baterias, Coletavel *kit_medico,
                   Inimigo *anomalia, Inimigo *inimigo_eletrica, Inimigo *inimigo_escadaria5,
                   bool *puzzle_eletrica_resolvido);
void resetar_aparicoes_tabela(void);
void salvar_progresso_tabela(const bool *descoberto_global,
                             const char descobridor_global[MAX_ELEMENTOS + 1][32],
                             const bool *novo_na_tabela);
bool carregar_progresso_tabela(bool *descoberto_global,
                               char descobridor_global[MAX_ELEMENTOS + 1][32],
                               bool *novo_na_tabela);
char* proximo_campo_csv(char **cursor);
void carregar_tabela_periodica(const char *caminho_arquivo);
int sortear_elemento_por_grupo(const char *grupo_gameplay);

#endif

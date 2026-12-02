#ifndef ELEMENTOS_H
#define ELEMENTOS_H

#include "defs.h"

extern int aparicoes_elementos[MAX_ELEMENTOS + 1];

/* Caminho absoluto do save.dat (ancorado na raiz do projeto), para que os
   testes de existencia/remocao usem exatamente o mesmo arquivo da gravacao. */
const char *caminho_arquivo_save(void);
const char *caminho_arquivo_progresso(void);

void carregar_controles_padrao(Controles *c);
void salvar_jogo(const char *nome, int sala, const Jogador *faxineiro,
                 const Item *arma_mop, const Item *arma_soprador, const Item *arma_ima,
                 const Coletavel *refis_agua, const Coletavel *baterias, const Coletavel *kit_medico,
                 const Inimigo *anomalia, const Inimigo *inimigo_eletrica, const Inimigo *inimigo_escadaria5,
                 const Inimigo *capsula_deposito, const Inimigo *inimigo_lab_liquido,
                 const Inimigo *inimigo_lab_gasoso,                  const Inimigo *inimigo_lab_solidos,
                 const Inimigo *inimigo_ala_medica, const Inimigo *inimigo_banheiro,
                 bool puzzle_eletrica_resolvido,
                 const bool *descoberto_global,
                 const char descobridor_global[MAX_ELEMENTOS + 1][32],
                 const bool *novo_na_tabela,
                 const bool *descoberto_run);
bool carregar_jogo(char *nome, int *sala, Jogador *faxineiro,
                   Item *arma_mop, Item *arma_soprador, Item *arma_ima,
                   Coletavel *refis_agua, Coletavel *baterias, Coletavel *kit_medico,
                   Inimigo *anomalia, Inimigo *inimigo_eletrica, Inimigo *inimigo_escadaria5,
                   Inimigo *capsula_deposito, Inimigo *inimigo_lab_liquido,
                   Inimigo *inimigo_lab_gasoso, Inimigo *inimigo_lab_solidos,
                   Inimigo *inimigo_ala_medica, Inimigo *inimigo_banheiro,
                   bool *puzzle_eletrica_resolvido,
                   bool *descoberto_global,
                   char descobridor_global[MAX_ELEMENTOS + 1][32],
                   bool *novo_na_tabela,
                   bool *descoberto_run);
bool carregar_historico_scan(bool *descoberto_global,
                             char descobridor_global[MAX_ELEMENTOS + 1][32],
                             bool *novo_na_tabela);
void atualizar_scan_no_save(const bool *descoberto_global,
                            const char descobridor_global[MAX_ELEMENTOS + 1][32],
                            const bool *novo_na_tabela,
                            const bool *descoberto_run);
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

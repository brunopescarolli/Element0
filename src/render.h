#ifndef RENDER_H
#define RENDER_H

#include "defs.h"

typedef struct {
    ALLEGRO_BITMAP *backgrounds[MAX_SALAS];
    ALLEGRO_BITMAP *bg_escadaria;
    ALLEGRO_BITMAP *bg_hub;
    ALLEGRO_BITMAP *sprite_porta_fechada;
    ALLEGRO_BITMAP *sprite_porta_meio;
    ALLEGRO_BITMAP *sprite_porta_aberta;
    ALLEGRO_BITMAP *sprite_porta_exit_fechada;
    ALLEGRO_BITMAP *sprite_porta_exit_meio;
    ALLEGRO_BITMAP *sprite_porta_exit_aberta;
    ALLEGRO_BITMAP *sprite_chao;
    ALLEGRO_BITMAP *sprite_escada;
    ALLEGRO_BITMAP *sprite_escada_vertical;
    ALLEGRO_BITMAP *sprite_prop1;
    ALLEGRO_BITMAP *sprite_prop2;
    ALLEGRO_BITMAP *sprite_prop3;
    ALLEGRO_BITMAP *sprite_choque;
    ALLEGRO_BITMAP *sprite_choque2;
    ALLEGRO_BITMAP *sprite_bateria;
    ALLEGRO_BITMAP *sprite_refil;
    ALLEGRO_BITMAP *sprite_soprador;
    ALLEGRO_BITMAP *sprite_ima;
    ALLEGRO_BITMAP *sprite_medkit;
    ALLEGRO_BITMAP *sprite_hud_vida;
    ALLEGRO_BITMAP *sprite_hud_agua;
    ALLEGRO_BITMAP *sprite_hud_bateria;
    ALLEGRO_BITMAP *sprite_hud_caveira;
    ALLEGRO_BITMAP *sprite_scanner;
    ALLEGRO_BITMAP *sprite_anti_radiacao;
    ALLEGRO_BITMAP *sprite_aura_antirad;
    ALLEGRO_BITMAP *sprite_aura_medkit;
    ALLEGRO_BITMAP *sprite_aura_bateria;
    ALLEGRO_BITMAP *sprite_aura_refil;
    ALLEGRO_BITMAP *sprite_aura_equipavel;
    ALLEGRO_BITMAP *sprite_mini_mapa;
    ALLEGRO_BITMAP *sprite_mapa;
    ALLEGRO_BITMAP *sprite_capsula_nuclear;
    ALLEGRO_BITMAP *sprite_tablet;
    ALLEGRO_BITMAP *sprite_gasoso_normal;
    ALLEGRO_BITMAP *sprite_gasoso_bre;
    ALLEGRO_BITMAP *sprite_golem_termossensivel_5;
    ALLEGRO_BITMAP *sprite_golem_termossensivel_5_bre;
    ALLEGRO_BITMAP *sprite_radioativo_fissil;
    ALLEGRO_BITMAP *sprite_radioativo_fissil_bre;
    ALLEGRO_BITMAP *sprite_estrutural_condutor;
    ALLEGRO_BITMAP *sprite_estrutural_condutor_bre;
    ALLEGRO_BITMAP *sprite_magnetico;
    ALLEGRO_BITMAP *sprite_magnetico_bre;
    ALLEGRO_BITMAP *sprite_metal_baixa_fusao;
    ALLEGRO_BITMAP *sprite_metal_baixa_fusao_bre;
    ALLEGRO_BITMAP *sprite_reativo_agua;
    ALLEGRO_BITMAP *sprite_reativo_agua_bre;
    ALLEGRO_BITMAP *sprite_refratario_blindado;
    ALLEGRO_BITMAP *sprite_refratario_blindado_bre;
    ALLEGRO_BITMAP *sprite_maquina;
    ALLEGRO_BITMAP *sprite_boss;
    ALLEGRO_BITMAP *sprite_boss_bre;
    ALLEGRO_BITMAP *sprite_metal;
    ALLEGRO_BITMAP *bg_estacao;
    ALLEGRO_BITMAP *bg_estacao2;
    ALLEGRO_BITMAP *bg_menu;
    ALLEGRO_BITMAP *sprite_nave;
} GameSprites;

void render_definir_sprite_capsula_nuclear(ALLEGRO_BITMAP *sprite);

bool scanner_id_valido(int id);
bool scanner_posicao_dentro_painel(float mouse_x, float mouse_y);
bool scanner_clique_botao_voltar(float mouse_x, float mouse_y);
bool scanner_clique_botao_fechar(float mouse_x, float mouse_y);
int scanner_obter_item_clicado_menu(float mouse_x, float mouse_y, const bool *elemento_descoberto);
bool scanner_processar_clique_mouse(int *modo_scanner, bool *scanner_ativo, int *elemento_foco_id,
                                    const bool *elemento_descoberto, float mouse_x, float mouse_y);
void desenhar_visor_scanner(int modo_scanner, float tempo_scan, int elemento_foco_id,
                            const bool *elemento_descoberto, const Inimigo *anomalia,
                            ALLEGRO_FONT *fonte, const GameSprites *sprites);

ALLEGRO_COLOR obter_cor_temperatura(float temp);
void obter_cores_temperatura(float temp, ALLEGRO_COLOR *cor_borda, ALLEGRO_COLOR *cor_centro);
void desenhar_sprite_quente(ALLEGRO_BITMAP *sprite, float centro_x, float centro_y, float larg_fallback, float alt_fallback, int flags, float temp, int frame_atual, ALLEGRO_COLOR cor_elemento, unsigned char alpha);
void desenhar_olhos_inimigo(const Inimigo *anomalia, ALLEGRO_COLOR cor_elemento, unsigned char alpha);
void desenhar_marcas_fuligem(const MarcaFuligem *marcas, int max_marcas, int sala_atual);
void desenhar_particulas(Particula *particulas, int max_particulas);
void desenhar_segmento_bateria(float x, float y, ALLEGRO_COLOR cor);
void desenhar_segmento_bateria_topo(float x, float y, ALLEGRO_COLOR cor);
void desenhar_icone_refil_agua(float x, float y, ALLEGRO_COLOR cor);
void desenhar_icone_bateria_guardada(float x, float y, ALLEGRO_COLOR cor);
void desenhar_hud_jogador(Jogador *faxineiro, GameSprites *sprites);

void desenhar_mundo(int sala_atual, Jogador *faxineiro, Inimigo *anomalia,
                    Item *arma_mop, Item *arma_soprador, Item *arma_ima,
                    Soprador *soprador, Coletavel *refis_agua, int total_refis,
                    Coletavel *baterias, int total_baterias, Coletavel *kit_medico,
                    Coletavel *item_scanner, Coletavel *pilula_antirad,
                    Projetil *projeteis, int max_proj, Particula *particulas, int max_particulas,
                    MarcaFuligem *marcas_fuligem, int max_marcas,
                    Plataforma *plataformas, int total_plat,
                    Escada *escadas, int total_escadas, Porta *portas, int total_portas,
                    Elevador *elevadores, int total_elevadores, TextoFlutuante *textos, int max_textos,
                    GameSprites *sprites, bool prop_na_frente, int estado_fade, int alpha_fade,
                    float alpha_game_over, int opcao_game_over,
                    int modo_scanner, float tempo_scan, int elemento_foco_id, const bool *elemento_descoberto,
                    bool puzzle_eletrica_resolvido, bool terminal_sala9_aberto, bool mapa_estacao_aberto,
                    bool tablet_deposito_aberto, bool terminal_central_aberto, bool protocolo_cancelado,
                    int tentativas_cancelar_negado, float terminal_central_negado_timer,
                    const char *terminal_central_input,
                    const char terminal_central_historico[][128], const unsigned char *terminal_central_historico_tipo,
                    int terminal_central_historico_total, int terminal_central_scroll,
                    bool maquina_refri_ativa, bool maquina_refri_lancada, bool maquina_refri_resolvida,
                    float alavanca_angulo, float maquina_refri_x, float maquina_refri_y, float maquina_refri_angulo,
                    int modo_contexto, int alvo_zoom_contexto, float progresso_zoom_contexto, const char *texto_fala_faxineiro,
                    bool mostrar_hitbox, bool ocultar_jogador, ALLEGRO_FONT *fonte, float largura_camera, float altura_camera);

void desenhar_ui(int estado_jogo, int opcao_menu, int opcao_confirma, int opcao_pause,
                 int opcao_config, int slot_sendo_remapeado, Controles *controles,
                 const char *nome_jogador, ALLEGRO_FONT *fonte);

void desenhar_cutscene_abertura(int etapa_cutscene, float timer_etapa, float timer_skip,
                                ALLEGRO_BITMAP *bg_estacao, ALLEGRO_BITMAP *bg_estacao2,
                                ALLEGRO_FONT *fonte);

void desenhar_nave_sala18(const GameSprites *sprites, float x, float y,
                          bool jogador_dentro, bool jogador_perto,
                          float negado_timer, ALLEGRO_FONT *fonte);
void desenhar_cutscene_fuga(int etapa_fuga, float timer_etapa, float anim_tempo,
                            float nave_x, float nave_y,
                            ALLEGRO_BITMAP *bg_sala18,
                            ALLEGRO_BITMAP *bg_estacao, ALLEGRO_BITMAP *bg_estacao2,
                            ALLEGRO_BITMAP *sprite_nave, ALLEGRO_FONT *fonte);
void desenhar_tela_vitoria(int opcao, float alpha, ALLEGRO_FONT *fonte);
void desenhar_recordes_lista(const RecordeRun *recordes, int total, bool mostrar_reset, ALLEGRO_FONT *fonte);

void obter_coordenadas_tabela(int z, int *gx, int *gy);
int tabela_periodica_primeiro_descoberto(const bool *elemento_descoberto);
int tabela_periodica_obter_elemento_clicado(float mouse_x, float mouse_y);
bool tabela_periodica_clique_voltar(float mouse_x, float mouse_y);
bool tabela_periodica_clique_reset(float mouse_x, float mouse_y, bool mostrar_botao_reset);
int tabela_periodica_navegar(int z_atual, int dx, int dy);
void desenhar_menu_tabela_periodica(int elemento_selecionado, int frame_anim,
                                    const bool *descoberto_global,
                                    const char descobridor_global[MAX_ELEMENTOS + 1][32],
                                    const bool *novo_na_tabela,
                                    bool mostrar_botao_reset,
                                    const Inimigo *anomalia,
                                    ALLEGRO_FONT *fonte,
                                    const GameSprites *sprites);

#endif

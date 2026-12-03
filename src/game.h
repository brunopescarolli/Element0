#ifndef GAME_H
#define GAME_H

#include "defs.h"
#include "render.h"

#define TOTAL_PLATAFORMAS 37
#define TOTAL_PORTAS 50
#define TOTAL_ESCADAS 15
#define TOTAL_ELEVADORES 5
#define MAX_TEXTOS_FLUTUANTES 8

typedef struct {
    ALLEGRO_DISPLAY *tela;
    ALLEGRO_EVENT_QUEUE *fila_eventos;
    ALLEGRO_TIMER *timer;
    ALLEGRO_FONT *fonte;

    bool rodando;
    bool redesenhar;
    bool mostrar_hitbox;

    int estado_jogo;
    int opcao_menu;
    int opcao_confirma;
    int opcao_pause;
    int opcao_config;
    int opcao_game_over;
    int slot_sendo_remapeado;
    float alpha_game_over;

    char nome_jogador[30];
    Controles controles;

    int sala_atual;
    int estado_fade;
    int alpha_fade;
    int timer_fade;
    int proxima_sala;
    float proximo_x;
    float proximo_chao_y;
    bool prop_na_frente;

    Input input;
    Jogador faxineiro;
    Item arma_mop;
    Item arma_soprador;
    Item arma_ima;
    Soprador soprador;
    Coletavel refis_agua[TOTAL_REFIS_MAPA];
    Coletavel baterias[TOTAL_BATERIAS_MAPA];
    Coletavel kit_medico[TOTAL_KITS_MEDICOS_MAPA];
    Coletavel item_scanner;
    Coletavel pilula_antirad;
    Inimigo anomalia;
    Inimigo inimigo_eletrica;
    Inimigo inimigo_escadaria5;
    Inimigo capsula_deposito;
    Inimigo inimigo_lab_liquido;
    Inimigo inimigo_lab_gasoso;
    Inimigo inimigo_lab_solidos;
    Inimigo inimigo_ala_medica;
    Inimigo inimigo_banheiro;
    Inimigo inimigo_estufa;
    Inimigo inimigo_refratario_central;
    bool alavanca_ativada_jogador;
    bool alavanca_ativada_inimigo;
    bool maquina_refri_ativa;
    bool maquina_refri_lancada;
    bool maquina_refri_resolvida;
    float alavanca_angulo;
    float alavanca_angulo_alvo;
    float alavanca_anim_t;
    float alavanca_anim_dur;
    float maquina_refri_x;
    float maquina_refri_y;
    float maquina_refri_vx;
    float maquina_refri_vy;
    float maquina_refri_angulo;
    bool puzzle_eletrica_resolvido;
    bool terminal_sala9_aberto;
    bool mapa_estacao_aberto;
    bool tablet_deposito_aberto;
    bool terminal_central_aberto;
    bool protocolo_cancelado;
    int tentativas_cancelar_negado;
    float terminal_central_negado_timer;
    char terminal_central_input[64];
    char terminal_central_historico[64][128];
    unsigned char terminal_central_historico_tipo[64]; /* 0=NEURON, 1=CENTRAL, 2=SecurityAI */
    int terminal_central_historico_total;
    int terminal_central_scroll;
    bool terminal_central_scroll_drag;
    float terminal_central_scroll_drag_dy;
    bool terminal_central_resposta_pendente;
    float terminal_central_resposta_timer;
    bool terminal_central_resposta_enviada;
    Projetil projeteis[MAX_PROJETEIS];
    Particula particulas[MAX_PARTICULAS];
    MarcaFuligem marcas_fuligem[MAX_MARCAS_FULIGEM];

    int modo_scanner;
    bool descoberto_run[MAX_ELEMENTOS + 1];
    bool descoberto_global[MAX_ELEMENTOS + 1];
    char descobridor_global[MAX_ELEMENTOS + 1][32];
    bool novo_na_tabela[MAX_ELEMENTOS + 1];
    float tempo_scan;
    float timer_inatividade_scanner;
    int elemento_foco_id;

    int elemento_tabela_selecionado;
    int timer_anim_tabela;
    int frame_anim_tabela;
    bool mostrar_botao_reset_tabela;

    int etapa_cutscene;
    float cutscene_timer_etapa;
    float cutscene_timer_skip;
    bool esc_bloqueado_pos_cutscene;

    NaveSala18 nave;
    bool jogador_na_nave;
    int etapa_fuga;
    float fuga_timer;
    float fuga_anim_tempo;
    float nave_fuga_x;
    float nave_fuga_y;
    int opcao_vitoria;
    float alpha_vitoria;
    float tempo_run_segundos;
    bool run_timer_ativo;

    int modo_contexto;
    int alvo_zoom_contexto;
    float timer_bloqueio_contexto;
    float progresso_zoom_contexto;
    char texto_fala_faxineiro[96];
    int intro_fala_etapa;
    float intro_fala_timer;
    bool sala1_tutorial_feito;
    bool tutorial_ima_feito;
    int colisoes_preso_escadaria5;

    Plataforma mundo_plataformas[TOTAL_PLATAFORMAS];
    Porta mundo_portas[TOTAL_PORTAS];
    Escada mundo_escadas[TOTAL_ESCADAS];
    Elevador mundo_elevadores[TOTAL_ELEVADORES];
    TextoFlutuante textos_flutuantes[MAX_TEXTOS_FLUTUANTES];

    GameSprites sprites;
} Game;

bool game_init(Game *game);
void game_run(Game *game);
void game_cleanup(Game *game);

#endif

#include <stdio.h>
#include "game.h"
#include "player.h"
#include "enemy.h"
#include "elementos.h"
#include "weapon.h"

static int scan_dbg_conta(const bool *arr) {
    int c = 0;
    if (arr) {
        for (int i = 0; i <= MAX_ELEMENTOS; i++) {
            if (arr[i]) c++;
        }
    }
    return c;
}

static ALLEGRO_BITMAP *carregar_sprite_seguro(const char *caminho) {
    ALLEGRO_BITMAP *sprite = al_load_bitmap(caminho);
    if (sprite == NULL) {
        printf("Aviso: Nao foi possivel carregar a sprite '%s'. Usando placeholder.\n", caminho);
    }
    return sprite;
}

static ALLEGRO_BITMAP *carregar_bitmap_fallback2(const char *caminho1, const char *caminho2) {
    ALLEGRO_BITMAP *bmp = al_load_bitmap(caminho1);
    if (!bmp && caminho2) bmp = al_load_bitmap(caminho2);
    if (!bmp) printf("Aviso: Nao foi possivel carregar background ('%s'). Usando placeholder.\n", caminho1);
    return bmp;
}

static ALLEGRO_BITMAP *carregar_bitmap_fallback4(const char *c1, const char *c2, const char *c3, const char *c4) {
    ALLEGRO_BITMAP *bmp = al_load_bitmap(c1);
    if (!bmp && c2) bmp = al_load_bitmap(c2);
    if (!bmp && c3) bmp = al_load_bitmap(c3);
    if (!bmp && c4) bmp = al_load_bitmap(c4);
    if (!bmp) printf("Aviso: Nao foi possivel carregar background ('%s'). Usando placeholder.\n", c1);
    return bmp;
}

static void garantir_bg_estacao(Game *game) {
    if (!game) return;
    if (!game->sprites.bg_estacao) game->sprites.bg_estacao = carregar_sprite_seguro("assets/sprites/background/estacao.png");
    if (!game->sprites.bg_estacao2) game->sprites.bg_estacao2 = carregar_sprite_seguro("assets/sprites/background/estacao2.png");
}

static void liberar_bg_estacao(Game *game) {
    if (!game) return;
    if (game->sprites.bg_estacao) { al_destroy_bitmap(game->sprites.bg_estacao); game->sprites.bg_estacao = NULL; }
    if (game->sprites.bg_estacao2) { al_destroy_bitmap(game->sprites.bg_estacao2); game->sprites.bg_estacao2 = NULL; }
}

static void garantir_bg_hub(Game *game) {
    if (!game) return;
    if (!game->sprites.bg_hub) game->sprites.bg_hub = carregar_sprite_seguro("assets/sprites/background/hub.png");
}

static void garantir_bg_escadaria(Game *game) {
    if (!game) return;
    if (!game->sprites.bg_escadaria) {
        game->sprites.bg_escadaria = carregar_sprite_seguro("assets/sprites/background/escadaria.jpg");
        if (!game->sprites.bg_escadaria) {
            fprintf(stderr, "ERRO: Imagem 'assets/sprites/background/escadaria.jpg' nao foi encontrada!\n");
        }
    }
}

static void garantir_background_sala(Game *game, int sala) {
    if (!game || sala < 0 || sala >= MAX_SALAS) return;
    if (sala >= 26 && sala <= 30) { garantir_bg_escadaria(game); return; }
    if (sala_eh_hub(sala)) { garantir_bg_hub(game); return; }
    if (game->sprites.backgrounds[sala]) return;

    switch (sala) {
        case 0:
            game->sprites.backgrounds[0] = carregar_bitmap_fallback2(
                "assets/sprites/background/fundo_0.png", "assets/sprites/background/limpeza.png");
            break;
        case 1:
            game->sprites.backgrounds[1] = carregar_bitmap_fallback2(
                "assets/sprites/background/armazem.png", "assets/sprites/background/fundo_1.png");
            break;
        case 4:
            game->sprites.backgrounds[4] = carregar_bitmap_fallback2(
                "assets/sprites/background/deposito.jpg", NULL);
            break;
        case 9:
            game->sprites.backgrounds[9] = carregar_bitmap_fallback2(
                "assets/sprites/background/carga.jpg", NULL);
            break;
        case 10:
            game->sprites.backgrounds[10] = carregar_bitmap_fallback2(
                "assets/sprites/background/estufa.jpg", NULL);
            break;
        case 11:
            game->sprites.backgrounds[11] = carregar_bitmap_fallback4(
                ELETRICA_BG_CAMINHO_1, ELETRICA_BG_CAMINHO_2, ELETRICA_BG_CAMINHO_3, NULL);
            break;
        case 7:
            game->sprites.backgrounds[7] = carregar_sprite_seguro("assets/sprites/background/lab_solido.jpg");
            if (!game->sprites.backgrounds[7]) {
                game->sprites.backgrounds[7] = carregar_sprite_seguro("assets/sprites/background/lab_liquido.jpg");
            }
            break;
        case 13:
            game->sprites.backgrounds[13] = carregar_sprite_seguro("assets/sprites/background/lab_liquido.jpg");
            break;
        case 16:
            game->sprites.backgrounds[16] = carregar_sprite_seguro("assets/sprites/background/lab_gasoso.jpg");
            break;
        case 18:
            game->sprites.backgrounds[18] = carregar_bitmap_fallback2(
                "assets/sprites/background/evacuacao.jpg",
                "assets/sprites/background/escadaria.jpg");
            break;
        case 19:
            game->sprites.backgrounds[19] = carregar_bitmap_fallback2(
                "assets/sprites/background/comum.jpg",
                "assets/sprites/background/central.jpg");
            break;
        case 20:
            game->sprites.backgrounds[20] = carregar_bitmap_fallback2(
                ALA_MEDICA_BG_CAMINHO_1, ALA_MEDICA_BG_CAMINHO_2);
            break;
        case 21:
            game->sprites.backgrounds[21] = carregar_bitmap_fallback2(
                "assets/sprites/background/central.jpg", NULL);
            break;
        case 22:
            game->sprites.backgrounds[22] = carregar_bitmap_fallback4(
                DORMITORIOS_BG_CAMINHO_1, DORMITORIOS_BG_CAMINHO_2,
                DORMITORIOS_BG_CAMINHO_3, DORMITORIOS_BG_CAMINHO_4);
            break;
        case 23:
            game->sprites.backgrounds[23] = carregar_bitmap_fallback4(
                BANHEIROS_BG_CAMINHO_1, BANHEIROS_BG_CAMINHO_2,
                BANHEIROS_BG_CAMINHO_3, BANHEIROS_BG_CAMINHO_4);
            break;
        default:
            break;
    }
}

static void liberar_backgrounds_nao_usados(Game *game, int sala_atual, int sala_preload) {
    if (!game) return;
    for (int i = 0; i < MAX_SALAS; i++) {
        if (i == sala_atual || i == sala_preload) continue;
        if (game->sprites.backgrounds[i]) {
            al_destroy_bitmap(game->sprites.backgrounds[i]);
            game->sprites.backgrounds[i] = NULL;
        }
    }
    bool precisa_hub = sala_eh_hub(sala_atual) || sala_eh_hub(sala_preload);
    bool precisa_esc = (sala_atual >= 26 && sala_atual <= 30) || (sala_preload >= 26 && sala_preload <= 30);
    if (!precisa_hub && game->sprites.bg_hub) { al_destroy_bitmap(game->sprites.bg_hub); game->sprites.bg_hub = NULL; }
    if (!precisa_esc && game->sprites.bg_escadaria) { al_destroy_bitmap(game->sprites.bg_escadaria); game->sprites.bg_escadaria = NULL; }
}

static void garantir_backgrounds_transicao(Game *game) {
    if (!game) return;
    garantir_background_sala(game, game->sala_atual);
    if (game->estado_fade > 0) {
        garantir_background_sala(game, game->proxima_sala);
        liberar_backgrounds_nao_usados(game, game->sala_atual, game->proxima_sala);
    } else {
        liberar_backgrounds_nao_usados(game, game->sala_atual, -1);
    }
}

static void resetar_timer_inatividade_scanner(Game *game) {
    if (!game) return;
    game->timer_inatividade_scanner = 0.0f;
}

static void fechar_scanner_limpo(Game *game) {
    if (!game) return;
    game->faxineiro.scanner_ativo = false;
    game->modo_scanner = SCANNER_FECHADO;
    game->tempo_scan = 0.0f;
    game->timer_inatividade_scanner = 0.0f;
    game->elemento_foco_id = -1;
    if (game->modo_contexto == CONTEXTO_SCAN_ZOOM) {
        game->modo_contexto = CONTEXTO_NENHUM;
        game->timer_bloqueio_contexto = 0.0f;
    }
}

static bool combo_f3_b_pressionado(void) {
    ALLEGRO_KEYBOARD_STATE kbd;
    al_get_keyboard_state(&kbd);
    return al_key_down(&kbd, ALLEGRO_KEY_F3) && al_key_down(&kbd, ALLEGRO_KEY_B);
}

static void configurar_refil_estufa(Game *game) {
    if (!game) return;
    game->refis_agua[0] = (Coletavel){ ESTUFA_REFIL_1_X, ESTUFA_REFIL_Y, 12.0f, 12.0f, ESTUFA_SALA_ID, true, 0.0f };
    if (TOTAL_REFIS_MAPA > 1) {
        game->refis_agua[1] = (Coletavel){ ESTUFA_REFIL_2_X, ESTUFA_REFIL_Y, 12.0f, 12.0f, ESTUFA_SALA_ID, false, 0.0f };
    }
}

static void configurar_consumiveis_ala_medica(Game *game) {
    if (!game) return;
    game->kit_medico[0] = (Coletavel){ ALA_MEDICA_MEDKIT_X, ALA_MEDICA_MEDKIT_Y, ALA_MEDICA_MEDKIT_W, ALA_MEDICA_MEDKIT_H, ALA_MEDICA_SALA_ID, true, 0.0f };
    for (int i = 1; i < TOTAL_KITS_MEDICOS_MAPA; i++) {
        game->kit_medico[i] = (Coletavel){ 0.0f, 0.0f, 12.0f, 12.0f, -1, false, 0.0f };
    }
    game->pilula_antirad = (Coletavel){ ALA_MEDICA_ANTIRAD_X, ALA_MEDICA_ANTIRAD_Y, ALA_MEDICA_ANTIRAD_W, ALA_MEDICA_ANTIRAD_H, ALA_MEDICA_SALA_ID, true, 0.0f };
}

static void normalizar_consumiveis_carregados(Game *game) {
    if (!game) return;
    configurar_refil_estufa(game);
    if (TOTAL_KITS_MEDICOS_MAPA > 0) {
        bool kit_ativo_salvo = game->kit_medico[0].ativo;
        bool kit_renascido = (game->kit_medico[0].sala != ALA_MEDICA_SALA_ID);
        game->kit_medico[0] = (Coletavel){ ALA_MEDICA_MEDKIT_X, ALA_MEDICA_MEDKIT_Y, ALA_MEDICA_MEDKIT_W, ALA_MEDICA_MEDKIT_H, ALA_MEDICA_SALA_ID, kit_ativo_salvo || kit_renascido, 0.0f };
    }
    for (int i = 1; i < TOTAL_KITS_MEDICOS_MAPA; i++) {
        game->kit_medico[i] = (Coletavel){ 0.0f, 0.0f, 12.0f, 12.0f, -1, false, 0.0f };
    }
    game->pilula_antirad = (Coletavel){ ALA_MEDICA_ANTIRAD_X, ALA_MEDICA_ANTIRAD_Y, ALA_MEDICA_ANTIRAD_W, ALA_MEDICA_ANTIRAD_H, ALA_MEDICA_SALA_ID, true, 0.0f };
}

static void configurar_porta_debug_hall2(Game *game, bool ativa) {
    if (!game) return;
    for (int i = 0; i < TOTAL_PORTAS; i++) {
        Porta *p = &game->mundo_portas[i];
        if (p->sala_origem != LIMPEZA_SALA_ID || p->destino_sala != HALL_2_SALA_ID) continue;
        p->tipo = ativa ? PORTA_TIPO_DEBUG_ATIVA : PORTA_TIPO_INVISIVEL_DEBUG;
        p->jogador_perto = false;
        p->timer_animacao = 0;
    }
}

static void sortear_e_configurar_anomalia_fase1(Inimigo *anomalia) {
    int z = sortear_elemento_por_grupo("Metal_Termossensivel_Fase1");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_anomalia_fase1]: Falha ao sortear 'Metal_Termossensivel_Fase1'!\n");
        anomalia->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio Fase 1] Elemento sorteado: %s (%s, Z=%d, Fusao=%.1f C, Reacao_Agua=%s)\n",
           elem.nome, elem.simbolo, z, elem.ponto_fusao, elem.reacao_agua);

    anomalia->x = SALA1_INIMIGO_SPAWN_X;
    anomalia->y = SALA1_INIMIGO_SPAWN_Y;
    anomalia->vel_y = 0.0f;
    anomalia->vel_x_atual = 0.0f;
    anomalia->no_chao = true;
    anomalia->sala_origem = 1;
    anomalia->alvo_x = 0.0f;
    anomalia->numero_atomico = z;
    anomalia->tipo_reacao_agua = elem.tipo_reacao_agua;
    anomalia->explode_na_agua = elem.explode_na_agua;
    anomalia->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    anomalia->temperatura = TEMP_ESTACAO;
    anomalia->agua_atual = 0.0f;
    anomalia->recebendo_calor = false;
    anomalia->recebendo_calor_jogador = false;
    anomalia->recebendo_calor_soprador = false;
    anomalia->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    anomalia->hp = anomalia->hp_max;
    anomalia->morto = false;
    anomalia->ativo = true;
    anomalia->estado_atual = SOLIDO;
    anomalia->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    anomalia->frame_atual = 0;
    anomalia->tempo_animacao = 0;
    anomalia->frame_animacao = 0;
    anomalia->direcao_atual = DIR_ESQUERDA;
    anomalia->timer_resfriamento = 0;
    anomalia->timer_agro = 0;
    anomalia->timer_patrulha = 0;
    anomalia->timer_alerta = 0.0f;
    anomalia->alerta_jogador_ativo = false;
    anomalia->timer_eletrificado = 0.0f;
}

static void sortear_e_configurar_inimigo_eletrica(Inimigo *inimigo) {
    int z = sortear_elemento_por_grupo("Estrutural_Condutor");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_eletrica]: Falha ao sortear 'Estrutural_Condutor'!\n");
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio Sala 11] Elemento sorteado: %s (%s, Z=%d, Fusao=%.1f C, Reacao_Agua=%s)\n",
           elem.nome, elem.simbolo, z, elem.ponto_fusao, elem.reacao_agua);

    inimigo->x = ELETRICA_INIMIGO_SPAWN_X;
    inimigo->y = ELETRICA_INIMIGO_SPAWN_Y;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = ELETRICA_INIMIGO_VELOCIDADE;
    inimigo->raio_visao = ELETRICA_INIMIGO_RAIO_VISAO;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = true;
    inimigo->sala_origem = ELETRICA_SALA_ID;
    inimigo->alvo_x = 0.0f;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_DIREITA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
}

static void sortear_e_configurar_inimigo_escadaria5(Inimigo *inimigo) {
    int z = sortear_elemento_por_grupo("Magnetico");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_escadaria5]: Falha ao sortear 'Magnetico'!\n");
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio Escadaria 04] Elemento sorteado: %s (%s, Z=%d, Fusao=%.1f C, Reacao_Agua=%s)\n",
           elem.nome, elem.simbolo, z, elem.ponto_fusao, elem.reacao_agua);

    inimigo->x = 80.0f;
    inimigo->y = 28.0f;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = 0.5f;
    inimigo->raio_visao = 180.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = false;
    inimigo->preso_topo_escada = true;
    inimigo->ima_normalizado = false;
    inimigo->sala_origem = 29;
    inimigo->alvo_x = 0.0f;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_ESQUERDA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->preso_topo_escada = true;
    inimigo->ima_normalizado = false;
}

static void sortear_e_configurar_capsula_deposito(Inimigo *capsula) {
    int z = sortear_elemento_por_grupo("Instavel_Decaimento_Nuclear");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_capsula_deposito]: Falha ao sortear 'Instavel_Decaimento_Nuclear'!\n");
        capsula->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio Deposito Quimico] Capsula sorteada: %s (%s, Z=%d, Cor=(%d,%d,%d))\n",
           elem.nome, elem.simbolo, z, elem.cor_r, elem.cor_g, elem.cor_b);

    capsula->x = DEPOSITO_CAPSULA_X;
    capsula->y = DEPOSITO_CAPSULA_Y;
    capsula->w = DEPOSITO_CAPSULA_W;
    capsula->h = DEPOSITO_CAPSULA_H;
    capsula->velocidade = 0.0f;
    capsula->raio_visao = 0.0f;
    capsula->vel_y = 0.0f;
    capsula->vel_x_atual = 0.0f;
    capsula->no_chao = true;
    capsula->sala_origem = DEPOSITO_SALA_ID;
    capsula->alvo_x = 0.0f;
    capsula->numero_atomico = z;
    capsula->tipo_reacao_agua = elem.tipo_reacao_agua;
    capsula->explode_na_agua = false;
    capsula->tipo_grupo_gameplay = GRUPO_GP_INSTAVEL_DECAIMENTO;
    capsula->temperatura = TEMP_ESTACAO;
    capsula->agua_atual = 0.0f;
    capsula->recebendo_calor = false;
    capsula->recebendo_calor_jogador = false;
    capsula->recebendo_calor_soprador = false;
    capsula->sendo_atraido_ima = false;
    capsula->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 100.0f;
    capsula->hp = capsula->hp_max;
    capsula->morto = false;
    capsula->ativo = true;
    capsula->estado_atual = SOLIDO;
    capsula->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    capsula->frame_atual = 0;
    capsula->tempo_animacao = 0;
    capsula->frame_animacao = 0;
    capsula->direcao_atual = DIR_ESQUERDA;
    capsula->timer_resfriamento = 0;
    capsula->timer_agro = 0;
    capsula->timer_patrulha = 0;
    capsula->timer_alerta = 0.0f;
    capsula->alerta_jogador_ativo = false;
    capsula->timer_eletrificado = 0.0f;
}

static void sortear_e_configurar_inimigo_laboratorio(Inimigo *inimigo, int sala,
                                                      const char *grupo, float x, float y, bool eh_gas) {
    int z = sortear_elemento_por_grupo(grupo);
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_laboratorio]: Falha ao sortear '%s'!\n", grupo);
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio %s] Elemento sorteado: %s (%s, Z=%d, Grupo=%s)\n",
           eh_gas ? "Lab Gasoso" : "Lab Liquidos", elem.nome, elem.simbolo, z, elem.grupo_gameplay);

    inimigo->x = x;
    inimigo->y = y;
    inimigo->w = 40.0f;
    inimigo->h = LAB_INIMIGO_LAB_ALTURA;
    inimigo->velocidade = eh_gas ? 0.45f : 0.55f;
    inimigo->raio_visao = 170.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = !eh_gas;
    inimigo->sala_origem = sala;
    inimigo->alvo_x = 0.0f;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->sendo_atraido_ima = false;
    inimigo->preso_topo_escada = false;
    inimigo->ima_normalizado = false;
    inimigo->vel_x_arremesso = 0.0f;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = eh_gas ? GASOSO : LIQUIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_ESQUERDA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->timer_cooldown_choque = 0.0f;
}

static void sortear_e_configurar_inimigo_ala_medica(Inimigo *inimigo) {
    int z = sortear_elemento_por_grupo("Radioativo_Fissil");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_ala_medica]: Falha ao sortear 'Radioativo_Fissil'!\n");
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio Ala Medica] Elemento sorteado: %s (%s, Z=%d, Grupo=%s)\n",
           elem.nome, elem.simbolo, z, elem.grupo_gameplay);

    inimigo->x = 200.0f;
    inimigo->y = 254.0f;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = 0.55f;
    inimigo->raio_visao = 170.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = true;
    inimigo->sala_origem = ALA_MEDICA_SALA_ID;
    inimigo->alvo_x = 200.0f;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->sendo_atraido_ima = false;
    inimigo->preso_topo_escada = false;
    inimigo->ima_normalizado = false;
    inimigo->vel_x_arremesso = 0.0f;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_ESQUERDA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->timer_cooldown_choque = 0.0f;
}

static void sortear_e_configurar_inimigo_lab_solidos(Inimigo *inimigo) {
    int z = 0; /* Elemento 0 - Neutronio */
    if (z < 0 || z > MAX_ELEMENTOS) {
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];

    inimigo->x = 240.0f;
    inimigo->y = BOSS_ZERO_Y_BASE;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = 0.55f;
    inimigo->raio_visao = 170.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = false;
    inimigo->sala_origem = LAB_SOLIDOS_SALA_ID;
    inimigo->alvo_x = 240.0f;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->sendo_atraido_ima = false;
    inimigo->preso_topo_escada = false;
    inimigo->ima_normalizado = false;
    inimigo->vel_x_arremesso = 0.0f;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 1000.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_ESQUERDA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->timer_cooldown_choque = 0.0f;
    configurar_boss_elemento_zero(inimigo);
}

static bool neutronio_vivo_no_lab_solidos(const Game *game) {
    const Inimigo *e = &game->inimigo_lab_solidos;
    return e->ativo && !e->morto && e->sala_origem == LAB_SOLIDOS_SALA_ID &&
           (e->numero_atomico == 0 || e->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO);
}

static void sortear_e_configurar_inimigo_banheiro(Inimigo *inimigo) {
    int z = sortear_elemento_por_grupo("Metal_Baixa_Fusao");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_banheiro]: Falha ao sortear 'Metal_Baixa_Fusao'!\n");
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];

    inimigo->x = BANHEIROS_INIMIGO_X;
    inimigo->y = BANHEIROS_INIMIGO_Y;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = 0.5f;
    inimigo->raio_visao = 180.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = true;
    inimigo->sala_origem = BANHEIROS_SALA_ID;
    inimigo->alvo_x = BANHEIROS_INIMIGO_X;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->sendo_atraido_ima = false;
    inimigo->preso_topo_escada = false;
    inimigo->ima_normalizado = false;
    inimigo->vel_x_arremesso = 0.0f;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_ESQUERDA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->timer_cooldown_choque = 0.0f;
    inimigo->bateria_acoplada = -1;
    inimigo->caindo_pos_gasoso = false;
}

static void sortear_e_configurar_inimigo_estufa(Inimigo *inimigo) {
    int z = sortear_elemento_por_grupo("Reativo_Agua");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_estufa]: Falha ao sortear 'Reativo_Agua'!\n");
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];
    printf("[Sorteio Estufa] Elemento sorteado: %s (%s, Z=%d, Fusao=%.1f C, Reacao_Agua=%s)\n",
           elem.nome, elem.simbolo, z, elem.ponto_fusao, elem.reacao_agua);

    inimigo->x = ESTUFA_INIMIGO_SPAWN_X;
    inimigo->y = ESTUFA_INIMIGO_SPAWN_Y;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = 0.5f;
    inimigo->raio_visao = 180.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = true;
    inimigo->sala_origem = ESTUFA_SALA_ID;
    inimigo->alvo_x = ESTUFA_INIMIGO_SPAWN_X;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->timer_poca_estufa = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->sendo_atraido_ima = false;
    inimigo->preso_topo_escada = false;
    inimigo->ima_normalizado = false;
    inimigo->vel_x_arremesso = 0.0f;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_ESQUERDA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->timer_cooldown_choque = 0.0f;
    inimigo->bateria_acoplada = -1;
    inimigo->caindo_pos_gasoso = false;
}

static void obter_ponta_trigger_alavanca_sala19(float angulo, float *px, float *py) {
    float pivo_x = SALA19_ALAVANCA_PIVO_X;
    float pivo_y = SALA19_ALAVANCA_PIVO_Y;
    float meia = SALA19_ALAVANCA_MEIA_COMPRIMENTO;
    float sinal = SALA19_ALAVANCA_PONTA_TRIGGER_SINAL; /* ponta mais alta (oposta à máquina) */
    *px = pivo_x + cosf(angulo) * meia * sinal;
    *py = pivo_y + sinf(angulo) * meia * sinal;
}

static void obter_pos_repouso_maquina_sala19(float angulo, float *mx, float *my) {
    float pivo_x = SALA19_ALAVANCA_PIVO_X;
    float pivo_y = SALA19_ALAVANCA_PIVO_Y;
    float meia = SALA19_ALAVANCA_MEIA_COMPRIMENTO;
    float sinal_maquina = -SALA19_ALAVANCA_PONTA_TRIGGER_SINAL; /* lado oposto ao trigger */
    float base_x = pivo_x + cosf(angulo) * (meia - MAQUINA_REFRI_W * 0.5f) * sinal_maquina;
    float base_y = pivo_y + sinf(angulo) * (meia - MAQUINA_REFRI_W * 0.5f) * sinal_maquina;
    *mx = base_x - (MAQUINA_REFRI_W * 0.5f);
    *my = base_y - MAQUINA_REFRI_H;
}

static void resetar_gangorra_maquina_refri(Game *game) {
    if (!game) return;
    game->alavanca_ativada_jogador = false;
    game->alavanca_ativada_inimigo = false;
    game->maquina_refri_ativa = true;
    game->maquina_refri_lancada = false;
    game->maquina_refri_resolvida = false;
    game->alavanca_angulo = SALA19_ALAVANCA_ANGULO_INICIAL_RAD;
    game->alavanca_angulo_alvo = SALA19_ALAVANCA_ANGULO_INICIAL_RAD;
    game->alavanca_anim_t = 0.0f;
    game->alavanca_anim_dur = SALA19_ALAVANCA_ANIM_DURACAO_SEG;
    obter_pos_repouso_maquina_sala19(game->alavanca_angulo, &game->maquina_refri_x, &game->maquina_refri_y);
    game->maquina_refri_vx = 0.0f;
    game->maquina_refri_vy = 0.0f;
    game->maquina_refri_angulo = 0.0f;
}

/* ------------------------------------------------------------------ */
/* Persistencia do puzzle da Sala 19 (alavanca + maquina de refrigerante).
   Arquivo proprio (estado_sala19.dat), independente do layout binario de
   save/load em elementos.c. */
/* ------------------------------------------------------------------ */
typedef struct {
    unsigned int magic;
    unsigned int versao;
    int alavanca_ativada_inimigo;
    int alavanca_ativada_jogador;
    float alavanca_angulo;
    int maquina_refri_lancada;
    int maquina_refri_resolvida;
    float maquina_refri_x;
    float maquina_refri_y;
    float maquina_refri_angulo;
} EstadoSala19Persistido;

#define ESTADO_SALA19_MAGIC  0x5331394Cu  /* 'S19L' */
#define ESTADO_SALA19_VERSAO 1u

static void obter_caminho_estado_sala19(char *buf, size_t n) {
    const char *save = caminho_arquivo_save();
    const char *barra = NULL;
    for (const char *p = save; p && *p; ++p) {
        if (*p == '\\' || *p == '/') barra = p;
    }
    if (barra) {
        size_t prefixo = (size_t)(barra - save) + 1;
        if (prefixo >= n) prefixo = 0;
        memcpy(buf, save, prefixo);
        buf[prefixo] = '\0';
        snprintf(buf + prefixo, n - prefixo, "estado_sala19.dat");
    } else {
        snprintf(buf, n, "estado_sala19.dat");
    }
}

static void salvar_estado_sala19(const Game *game) {
    if (!game) return;
    char caminho[1200];
    obter_caminho_estado_sala19(caminho, sizeof(caminho));
    EstadoSala19Persistido dados;
    memset(&dados, 0, sizeof(dados));
    dados.magic = ESTADO_SALA19_MAGIC;
    dados.versao = ESTADO_SALA19_VERSAO;
    dados.alavanca_ativada_inimigo = game->alavanca_ativada_inimigo ? 1 : 0;
    dados.alavanca_ativada_jogador = game->alavanca_ativada_jogador ? 1 : 0;
    dados.alavanca_angulo = game->alavanca_angulo;
    dados.maquina_refri_lancada = game->maquina_refri_lancada ? 1 : 0;
    dados.maquina_refri_resolvida = game->maquina_refri_resolvida ? 1 : 0;
    dados.maquina_refri_x = game->maquina_refri_x;
    dados.maquina_refri_y = game->maquina_refri_y;
    dados.maquina_refri_angulo = game->maquina_refri_angulo;
    if (dados.alavanca_ativada_inimigo && !dados.maquina_refri_resolvida) {
        /* Persiste sempre a maquina tombada (90 graus) no chao, mesmo se o
           save/quit ocorrer durante a queda. */
        float c = fabsf(cosf(MAQUINA_REFRI_ANGULO_POUSO_RAD));
        float s = fabsf(sinf(MAQUINA_REFRI_ANGULO_POUSO_RAD));
        float half_h_rot = (MAQUINA_REFRI_W * s + MAQUINA_REFRI_H * c) * 0.5f;
        float cx = dados.maquina_refri_x + MAQUINA_REFRI_W * 0.5f;
        float cy = MAQUINA_REFRI_CHAO_Y - half_h_rot + MAQUINA_REFRI_POUSO_OFFSET_Y;
        dados.maquina_refri_x = cx - MAQUINA_REFRI_W * 0.5f;
        dados.maquina_refri_y = cy - MAQUINA_REFRI_H * 0.5f;
        dados.maquina_refri_angulo = MAQUINA_REFRI_ANGULO_POUSO_RAD;
        dados.maquina_refri_lancada = 1;
        dados.maquina_refri_resolvida = 1;
        dados.alavanca_angulo = SALA19_ALAVANCA_ANGULO_INIMIGO_RAD;
    }
    FILE *f = fopen(caminho, "wb");
    if (!f) return;
    fwrite(&dados, sizeof(dados), 1, f);
    fclose(f);
}

static bool carregar_estado_sala19(EstadoSala19Persistido *out) {
    if (!out) return false;
    char caminho[1200];
    obter_caminho_estado_sala19(caminho, sizeof(caminho));
    FILE *f = fopen(caminho, "rb");
    if (!f) return false;
    EstadoSala19Persistido dados;
    size_t lido = fread(&dados, sizeof(dados), 1, f);
    fclose(f);
    if (lido != 1 || dados.magic != ESTADO_SALA19_MAGIC || dados.versao != ESTADO_SALA19_VERSAO) {
        return false;
    }
    *out = dados;
    return true;
}

static void restaurar_estado_sala19(Game *game) {
    if (!game) return;
    /* Base segura: puzzle zerado (porta 19->21 bloqueada, maquina no repouso). */
    resetar_gangorra_maquina_refri(game);

    EstadoSala19Persistido dados;
    if (!carregar_estado_sala19(&dados) || !dados.alavanca_ativada_inimigo) return;

    game->alavanca_ativada_inimigo = true;
    game->alavanca_ativada_jogador = (dados.alavanca_ativada_jogador != 0);
    /* Gatilho acionado pelo inimigo: alavanca fica no angulo final. */
    game->alavanca_angulo = SALA19_ALAVANCA_ANGULO_INIMIGO_RAD;
    game->alavanca_angulo_alvo = SALA19_ALAVANCA_ANGULO_INIMIGO_RAD;
    game->alavanca_anim_t = game->alavanca_anim_dur;

    if (dados.maquina_refri_resolvida) {
        game->maquina_refri_resolvida = true;
        game->maquina_refri_lancada = true;
        game->maquina_refri_x = dados.maquina_refri_x;
        game->maquina_refri_y = dados.maquina_refri_y;
        game->maquina_refri_angulo = dados.maquina_refri_angulo;
    } else {
        /* Queda interrompida por save/quit: pousa tombada (90 graus) na mesma coluna. */
        float c = fabsf(cosf(MAQUINA_REFRI_ANGULO_POUSO_RAD));
        float s = fabsf(sinf(MAQUINA_REFRI_ANGULO_POUSO_RAD));
        float half_h_rot = (MAQUINA_REFRI_W * s + MAQUINA_REFRI_H * c) * 0.5f;
        float cx = dados.maquina_refri_x + MAQUINA_REFRI_W * 0.5f;
        float cy = MAQUINA_REFRI_CHAO_Y - half_h_rot + MAQUINA_REFRI_POUSO_OFFSET_Y;
        game->maquina_refri_x = cx - MAQUINA_REFRI_W * 0.5f;
        game->maquina_refri_y = cy - MAQUINA_REFRI_H * 0.5f;
        game->maquina_refri_angulo = MAQUINA_REFRI_ANGULO_POUSO_RAD;
        game->maquina_refri_lancada = true;
        game->maquina_refri_resolvida = true;
    }
    game->maquina_refri_vx = 0.0f;
    game->maquina_refri_vy = 0.0f;
    game->maquina_refri_ativa = true;
}

static void apagar_estado_sala19(void) {
    char caminho[1200];
    obter_caminho_estado_sala19(caminho, sizeof(caminho));
    remove(caminho);
}

static void sortear_e_configurar_inimigo_refratario_central(Inimigo *inimigo) {
    int z = sortear_elemento_por_grupo("Refratario_Blindado");
    if (z < 0 || z > MAX_ELEMENTOS) {
        printf("ERRO [sortear_e_configurar_inimigo_refratario_central]: Falha ao sortear 'Refratario_Blindado'!\n");
        inimigo->ativo = false;
        return;
    }
    DadosElemento elem = tabela_periodica[z];

    inimigo->x = REFRATARIO_SPAWN_X;
    inimigo->y = REFRATARIO_SPAWN_Y;
    inimigo->w = 40.0f;
    inimigo->h = 30.0f;
    inimigo->velocidade = 0.5f;
    inimigo->raio_visao = 180.0f;
    inimigo->vel_y = 0.0f;
    inimigo->vel_x_atual = 0.0f;
    inimigo->no_chao = true;
    inimigo->sala_origem = REFRATARIO_SALA_ID;
    inimigo->alvo_x = REFRATARIO_SPAWN_X;
    inimigo->numero_atomico = z;
    inimigo->tipo_reacao_agua = elem.tipo_reacao_agua;
    inimigo->explode_na_agua = elem.explode_na_agua;
    inimigo->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    inimigo->temperatura = TEMP_ESTACAO;
    inimigo->agua_atual = 0.0f;
    inimigo->recebendo_calor = false;
    inimigo->recebendo_calor_jogador = false;
    inimigo->recebendo_calor_soprador = false;
    inimigo->sendo_atraido_ima = false;
    inimigo->preso_topo_escada = false;
    inimigo->ima_normalizado = false;
    inimigo->vel_x_arremesso = 0.0f;
    inimigo->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    inimigo->hp = inimigo->hp_max;
    inimigo->morto = false;
    inimigo->ativo = true;
    inimigo->estado_atual = SOLIDO;
    inimigo->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    inimigo->frame_atual = 0;
    inimigo->tempo_animacao = 0;
    inimigo->frame_animacao = 0;
    inimigo->direcao_atual = DIR_DIREITA;
    inimigo->timer_resfriamento = 0;
    inimigo->timer_agro = 0;
    inimigo->timer_patrulha = 0;
    inimigo->timer_alerta = 0.0f;
    inimigo->alerta_jogador_ativo = false;
    inimigo->timer_eletrificado = 0.0f;
    inimigo->timer_cooldown_choque = 0.0f;
}

static Inimigo *obter_inimigo_da_sala(Game *game, int sala) {
    if (sala == DEPOSITO_SALA_ID) return &game->capsula_deposito;
    if (sala == 11) return &game->inimigo_eletrica;
    if (sala == 29) return &game->inimigo_escadaria5;
    if (sala == LAB_LIQUIDO_SALA_ID) return &game->inimigo_lab_liquido;
    if (sala == LAB_GASOSO_SALA_ID) return &game->inimigo_lab_gasoso;
    if (sala == LAB_SOLIDOS_SALA_ID) return &game->inimigo_lab_solidos;
    if (sala == ALA_MEDICA_SALA_ID) return &game->inimigo_ala_medica;
    if (sala == BANHEIROS_SALA_ID) return &game->inimigo_banheiro;
    if (sala == ESTUFA_SALA_ID) return &game->inimigo_estufa;
    if (sala == REFRATARIO_SALA_ID) return &game->inimigo_refratario_central;
    return &game->anomalia;
}

static void configurar_itens_mapa_padrao(Game *game) {
    // Armas previstas: Mop na Sala 0, Soprador na Sala 1 e "ima" na Sala 11
    game->arma_mop.sala_origem = 0;
    game->arma_mop.no_chao = true;
    game->arma_mop.x = 62.0f;
    game->arma_mop.y = 127.0f;
    game->arma_mop.vel_y = 0.0f;
    game->arma_mop.raio_interacao = 30.0f;

    // Sala 1 (Armazem Geral): Soprador Termico ao lado da bateria na plataforma esquerda
    game->arma_soprador.sala_origem = 1;
    game->arma_soprador.no_chao = true;
    game->arma_soprador.x = 82.0f;
    game->arma_soprador.y = 126.0f;
    game->arma_soprador.vel_y = 0.0f;
    game->arma_soprador.raio_interacao = 30.0f;

    game->arma_ima.sala_origem = ELETRICA_SALA_ID;
    game->arma_ima.no_chao = true;
    game->arma_ima.x = ELETRICA_IMA_X;
    game->arma_ima.y = ELETRICA_IMA_Y;
    game->arma_ima.vel_y = 0.0f;
    game->arma_ima.raio_interacao = ELETRICA_IMA_RAIO_INTERACAO;

    // Etapa 5: Posicionamento fixo de itens de recarga
    // 1. Sala 1 (ArmazǸm Geral): 1 Bateria na plataforma esquerda ({0, 126, 160, 8}), afastada da parede esquerda
    game->baterias[0] = (Coletavel){ 42.0f, 114.0f, 12.0f, 12.0f, 1, true, 0.0f };
    // Sala 11 (ElǸtrica): sem baterias iniciais no mapa
    game->baterias[1] = (Coletavel){ 0.0f, 0.0f, 12.0f, 12.0f, -1, false, 0.0f };
    // Sala 23 (Banheiros): bateria na plataforma esquerda, coletavel, puxavel pelo ima
    // e acoplavel ao elemento quando entrar em contato com o inimigo
    game->baterias[2] = (Coletavel){ BANHEIROS_BATERIA_ESQUERDA_X, BANHEIROS_BATERIA_ESQUERDA_Y, 12.0f, 12.0f, BANHEIROS_SALA_ID, true, 0.0f };

    configurar_refil_estufa(game);

    configurar_consumiveis_ala_medica(game);
    game->item_scanner = (Coletavel){ 0.0f, 0.0f, 0.0f, 0.0f, -1, false, 0.0f };
}

static void iniciar_cutscene_abertura(Game *game) {
    game->etapa_cutscene = CUTSCENE_ETAPA_ZOOM_ESTACAO;
    game->cutscene_timer_etapa = 0.0f;
    game->cutscene_timer_skip = 0.0f;
    game->esc_bloqueado_pos_cutscene = false;
    game->faxineiro.alpha_spawn = 0.0f;
    game->input = (Input){0.0f, false, false, false, false, false, false, false};
    garantir_bg_estacao(game);
    game->estado_jogo = ESTADO_CUTSCENE_ABERTURA;
}

static void finalizar_cutscene_abertura(Game *game) {
    ALLEGRO_KEYBOARD_STATE kbd;
    al_get_keyboard_state(&kbd);

    game->sala_atual = 0;
    game->proxima_sala = 0;
    game->proximo_x = 32.0f;
    game->proximo_chao_y = 127.0f;
    game->estado_fade = 3;
    game->alpha_fade = 255;
    game->timer_fade = 0;
    game->prop_na_frente = false;

    game->faxineiro.x = 32.0f;
    game->faxineiro.y = 127.0f - (game->faxineiro.h / 2.0f);
    game->faxineiro.vel_y = 0.0f;
    game->faxineiro.vel_x_knockback = 0.0f;
    game->faxineiro.no_chao = true;
    game->faxineiro.direcao_atual = DIR_DIREITA;
    game->faxineiro.esta_andando = false;
    game->faxineiro.frame_atual = 0;
    game->faxineiro.tempo_animacao = 0;
    game->faxineiro.escalando = false;
    game->faxineiro.scanner_ativo = false;
    game->faxineiro.timer_atravessar_plat = 0;
    game->faxineiro.alpha_spawn = 0.0f;

    game->modo_scanner = SCANNER_FECHADO;
    game->tempo_scan = 0.0f;
    game->timer_inatividade_scanner = 0.0f;
    game->elemento_foco_id = -1;
    game->terminal_sala9_aberto = false;
    game->mapa_estacao_aberto = false;
    game->tablet_deposito_aberto = false;
    game->terminal_central_aberto = false;
    game->protocolo_cancelado = false;
    game->tentativas_cancelar_negado = 0;
    game->terminal_central_negado_timer = -1.0f;
    game->terminal_central_input[0] = '\0';
    game->terminal_central_historico_total = 0;
    game->terminal_central_scroll = 0;
    game->terminal_central_scroll_drag = false;
    game->terminal_central_scroll_drag_dy = 0.0f;
    game->terminal_central_resposta_pendente = false;
    game->terminal_central_resposta_timer = 0.0f;
    for (int tch = 0; tch < TERMINAL_CENTRAL_MAX_LINHAS; tch++) {
        game->terminal_central_historico[tch][0] = '\0';
        game->terminal_central_historico_tipo[tch] = 0;
    }
    game->input = (Input){0.0f, false, false, false, false, false, false, false};

    game->cutscene_timer_skip = 0.0f;
    game->esc_bloqueado_pos_cutscene = al_key_down(&kbd, ALLEGRO_KEY_ESCAPE);
    liberar_bg_estacao(game);
    garantir_background_sala(game, 0);
    game->estado_jogo = ESTADO_JOGANDO;
}

static void atualizar_cutscene_abertura(Game *game, float dt) {
    ALLEGRO_KEYBOARD_STATE kbd;
    al_get_keyboard_state(&kbd);

    if (al_key_down(&kbd, ALLEGRO_KEY_ESCAPE)) {
        game->cutscene_timer_skip += dt;
        if (game->cutscene_timer_skip >= CUTSCENE_TEMPO_SKIP_ESC) {
            finalizar_cutscene_abertura(game);
            return;
        }
    } else {
        game->cutscene_timer_skip = 0.0f;
    }

    game->cutscene_timer_etapa += dt;

    if (game->etapa_cutscene == CUTSCENE_ETAPA_ZOOM_ESTACAO) {
        if (game->cutscene_timer_etapa >= (CUTSCENE_TEMPO_ESPERA_ZOOM + CUTSCENE_TEMPO_ZOOM)) {
            game->etapa_cutscene = CUTSCENE_ETAPA_FADE_PRETO;
            game->cutscene_timer_etapa = 0.0f;
        }
    }
    else if (game->etapa_cutscene == CUTSCENE_ETAPA_FADE_PRETO) {
        if (game->cutscene_timer_etapa >= CUTSCENE_TEMPO_FADE_PRETO) {
            game->etapa_cutscene = CUTSCENE_ETAPA_TERMINAL_DIGITANDO;
            game->cutscene_timer_etapa = 0.0f;
        }
    }
    else if (game->etapa_cutscene == CUTSCENE_ETAPA_TERMINAL_DIGITANDO) {
        float tempo_linha1 = (float)strlen(CUTSCENE_NOME_ESTACAO) * CUTSCENE_TEMPO_POR_CHAR;
        float tempo_linha2 = (float)strlen(CUTSCENE_DATA_HORA) * CUTSCENE_TEMPO_POR_CHAR;
        float tempo_total_digitacao = tempo_linha1 + CUTSCENE_PAUSA_ENTRE_LINHAS + tempo_linha2;
        if (game->cutscene_timer_etapa >= tempo_total_digitacao) {
            game->etapa_cutscene = CUTSCENE_ETAPA_TERMINAL_ESPERA;
            game->cutscene_timer_etapa = 0.0f;
        }
    }
    else if (game->etapa_cutscene == CUTSCENE_ETAPA_TERMINAL_ESPERA) {
        if (game->cutscene_timer_etapa >= CUTSCENE_TEMPO_POS_DIGITACAO) {
            game->etapa_cutscene = CUTSCENE_ETAPA_TERMINAL_ALERTA;
            game->cutscene_timer_etapa = 0.0f;
        }
    }
    else if (game->etapa_cutscene == CUTSCENE_ETAPA_TERMINAL_ALERTA) {
        if (game->cutscene_timer_etapa >= CUTSCENE_TEMPO_ALERTA) {
            finalizar_cutscene_abertura(game);
        }
    }
}

static void limpar_inputs_contexto(Game *game) {
    if (!game) return;
    game->input.eixo_x = 0.0f;
    game->input.pulo = false;
    game->input.atirando = false;
    game->input.acao_pegar = false;
    game->input.acao_soltar = false;
    game->input.acao_entrar = false;
    game->input.acao_descer = false;
    game->soprador.ativo = false;
    game->faxineiro.ima_ativo = false;
    game->faxineiro.esta_andando = false;
    game->faxineiro.frame_atual = 0;
}

static void ativar_fala_faxineiro(Game *game, const char *texto) {
    if (!game || !texto) return;
    strncpy(game->texto_fala_faxineiro, texto, sizeof(game->texto_fala_faxineiro) - 1);
    game->texto_fala_faxineiro[sizeof(game->texto_fala_faxineiro) - 1] = '\0';
    game->modo_contexto = CONTEXTO_FALA_FAXINEIRO;
    game->timer_bloqueio_contexto = 0.0f;
    limpar_inputs_contexto(game);
}

static bool eh_elemento_cesio(int z) {
    if (z == 55) return true;
    if (z <= 0 || z > MAX_ELEMENTOS) return false;
    const DadosElemento *elem = &tabela_periodica[z];
    if (strcmp(elem->simbolo, "Cs") == 0 || strcmp(elem->simbolo, "cs") == 0) {
        return true;
    }
    if (strcmp(elem->nome, "Césio") == 0 || strcmp(elem->nome, "Cesio") == 0 ||
        strcmp(elem->nome, "césio") == 0 || strcmp(elem->nome, "cesio") == 0 ||
        strstr(elem->nome, "Césio") != NULL || strstr(elem->nome, "Cesio") != NULL) {
        return true;
    }
    return false;
}

static const char *obter_fala_reacao_agua_inimigo(const Inimigo *inimigo) {
    if (!inimigo) return FALA_SCAN_REACAO_PADRAO;
    int z = inimigo->numero_atomico;
    const char *reacao_str = (z > 0 && z <= MAX_ELEMENTOS) ? tabela_periodica[z].reacao_agua : "";
    if (inimigo->explode_na_agua ||
        inimigo->tipo_reacao_agua == REACAO_EXPLOSAO_VIOLENTA ||
        strstr(reacao_str, "Explosao") != NULL ||
        strstr(reacao_str, "explosao") != NULL) {
        return FALA_SCAN_REACAO_EXPLOSAO;
    }
    if (inimigo->tipo_reacao_agua == REACAO_RESFRIAMENTO_4X ||
        strstr(reacao_str, "Resfriamento") != NULL ||
        strstr(reacao_str, "resfriamento") != NULL) {
        return FALA_SCAN_REACAO_RESFRIAMENTO;
    }
    return FALA_SCAN_REACAO_PADRAO;
}

static void salvar_tempo_run(float tempo) {
    FILE *f = fopen("tempo_run.dat", "wb");
    if (f) {
        fwrite(&tempo, sizeof(float), 1, f);
        fclose(f);
    }
}

static float carregar_tempo_run(void) {
    float tempo = 0.0f;
    FILE *f = fopen("tempo_run.dat", "rb");
    if (f) {
        if (fread(&tempo, sizeof(float), 1, f) != 1 || tempo < 0.0f) {
            tempo = 0.0f;
        }
        fclose(f);
    }
    return tempo;
}

static int carregar_recordes(RecordeRun *lista, int max_itens) {
    if (!lista || max_itens <= 0) return 0;
    FILE *f = fopen("recordes.dat", "rb");
    if (!f) return 0;
    int total = 0;
    if (fread(&total, sizeof(int), 1, f) != 1 || total < 0) {
        fclose(f);
        return 0;
    }
    if (total > max_itens) total = max_itens;
    int lidos = (int)fread(lista, sizeof(RecordeRun), (size_t)total, f);
    fclose(f);
    return lidos;
}

static void registrar_recorde(const char *nome, float tempo) {
    RecordeRun lista[MAX_RECORDES + 1];
    int total = carregar_recordes(lista, MAX_RECORDES);
    RecordeRun novo;
    memset(&novo, 0, sizeof(novo));
    if (nome && nome[0] != '\0') {
        snprintf(novo.nome, sizeof(novo.nome), "%s", nome);
    } else {
        snprintf(novo.nome, sizeof(novo.nome), "Anonimo");
    }
    novo.tempo = (tempo >= 0.0f) ? tempo : 0.0f;
    lista[total++] = novo;

    for (int i = 0; i < total - 1; i++) {
        for (int j = i + 1; j < total; j++) {
            if (lista[j].tempo < lista[i].tempo) {
                RecordeRun tmp = lista[i];
                lista[i] = lista[j];
                lista[j] = tmp;
            }
        }
    }
    if (total > MAX_RECORDES) total = MAX_RECORDES;

    FILE *f = fopen("recordes.dat", "wb");
    if (f) {
        fwrite(&total, sizeof(int), 1, f);
        fwrite(lista, sizeof(RecordeRun), (size_t)total, f);
        fclose(f);
    }
}

static void resetar_recordes(void) {
    remove("recordes.dat");
}

static void salvar_estado_atual(Game *game) {
    printf("[SCAN-DBG] salvar_estado_atual: sala=%d desc=%d novo=%d\n",
           game->sala_atual, scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->novo_na_tabela));
    salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                game->refis_agua, game->baterias, game->kit_medico,
                &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
    salvar_estado_sala19(game);
    salvar_tempo_run(game->tempo_run_segundos);
}

static float suavizar_fuga(float p) {
    if (p < 0.0f) p = 0.0f;
    if (p > 1.0f) p = 1.0f;
    return p * p * (3.0f - 2.0f * p);
}

static bool jogador_perto_da_nave(const Game *game) {
    if (!game || game->sala_atual != EVACUACAO_SALA_ID || game->jogador_na_nave) return false;
    return fabsf(game->faxineiro.x - game->nave.x) <= NAVE_RAIO_INTERACAO;
}

static void embarcar_na_nave(Game *game) {
    if (!game) return;
    game->jogador_na_nave = true;
    game->nave.jogador_dentro = true;
    game->nave.jogador_perto = false;
    game->nave.negado_timer = 0.0f;
    game->input = (Input){0.0f, false, false, false, false, false, false, false};
    game->faxineiro.x = game->nave.x;
    game->faxineiro.y = 180.0f - (game->faxineiro.h / 2.0f);
    game->faxineiro.vel_y = 0.0f;
    game->faxineiro.vel_x_knockback = 0.0f;
    game->faxineiro.escalando = false;
    game->faxineiro.esta_andando = false;
    game->faxineiro.frame_atual = 0;
    game->faxineiro.alpha_spawn = 0.0f;
}

static void sair_da_nave(Game *game) {
    if (!game) return;
    game->jogador_na_nave = false;
    game->nave.jogador_dentro = false;
    game->nave.jogador_perto = true;
    game->faxineiro.x = game->nave.x - NAVE_OFFSET_SAIDA_X;
    if (game->faxineiro.x < 12.0f) game->faxineiro.x = 12.0f;
    game->faxineiro.y = 180.0f - (game->faxineiro.h / 2.0f);
    game->faxineiro.vel_y = 0.0f;
    game->faxineiro.no_chao = true;
    game->faxineiro.escalando = false;
    game->faxineiro.alpha_spawn = 1.0f;
    game->input = (Input){0.0f, false, false, false, false, false, false, false};
}

static void iniciar_cutscene_fuga(Game *game) {
    if (!game) return;
    game->etapa_fuga = FUGA_ETAPA_SAIDA_SALA;
    game->fuga_timer = 0.0f;
    game->fuga_anim_tempo = 0.0f;
    game->nave_fuga_x = NAVE_X;
    game->nave_fuga_y = NAVE_Y;
    game->tempo_run_segundos = 0.0f;
    game->run_timer_ativo = true;
    game->jogador_na_nave = true;
    game->nave.jogador_dentro = true;
    game->nave.jogador_perto = false;
    game->input = (Input){0.0f, false, false, false, false, false, false, false};
    game->soprador.ativo = false;
    game->faxineiro.ima_ativo = false;
    game->faxineiro.escalando = false;
    game->faxineiro.esta_andando = false;
    game->estado_jogo = ESTADO_CUTSCENE_FUGA;
    garantir_background_sala(game, EVACUACAO_SALA_ID);
    garantir_bg_estacao(game);
    liberar_backgrounds_nao_usados(game, EVACUACAO_SALA_ID, -1);
}

static void tentar_decolar(Game *game) {
    if (!game) return;
    if (!game->mostrar_hitbox && neutronio_vivo_no_lab_solidos(game)) {
        instanciar_texto_flutuante(game->textos_flutuantes, MAX_TEXTOS_FLUTUANTES,
                                   game->nave.x, game->nave.y - (NAVE_ALTURA * 0.5f) - 14.0f,
                                   FALA_NAVE_ACESSO_NEGADO, al_map_rgb(255, 70, 70));
        game->nave.negado_timer = NAVE_NEGADO_TEMPO;
        return;
    }
    game->run_timer_ativo = false;
    registrar_recorde(game->nome_jogador, game->tempo_run_segundos);
    salvar_estado_atual(game);
    instanciar_texto_flutuante(game->textos_flutuantes, MAX_TEXTOS_FLUTUANTES,
                               game->nave.x, game->nave.y - (NAVE_ALTURA * 0.5f) - 14.0f,
                               FALA_NAVE_DECOLANDO, al_map_rgb(80, 255, 110));
    iniciar_cutscene_fuga(game);
}

static void atualizar_cutscene_fuga(Game *game, float dt) {
    if (!game) return;
    game->fuga_timer += dt;
    game->fuga_anim_tempo += dt;

    if (game->etapa_fuga == FUGA_ETAPA_SAIDA_SALA) {
        float p = game->fuga_timer / FUGA_TEMPO_SAIDA_SALA;
        float fim = LARGURA_MAPA + NAVE_LARGURA;
        game->nave_fuga_x = NAVE_X + (fim - NAVE_X) * suavizar_fuga(p);
        game->nave_fuga_y = NAVE_Y;
        if (game->fuga_timer >= FUGA_TEMPO_SAIDA_SALA) {
            game->etapa_fuga = FUGA_ETAPA_FADE_OUT_SALA;
            game->fuga_timer = 0.0f;
        }
    }
    else if (game->etapa_fuga == FUGA_ETAPA_FADE_OUT_SALA) {
        game->nave_fuga_x = LARGURA_MAPA + NAVE_LARGURA;
        if (game->fuga_timer >= FUGA_TEMPO_FADE_OUT_SALA) {
            game->etapa_fuga = FUGA_ETAPA_ESTACAO_FADE_IN;
            game->fuga_timer = 0.0f;
            game->fuga_anim_tempo = 0.0f;
            game->nave_fuga_x = NAVE_FUGA_INICIO_X;
            game->nave_fuga_y = NAVE_FUGA_INICIO_Y;
        }
    }
    else if (game->etapa_fuga == FUGA_ETAPA_ESTACAO_FADE_IN) {
        float dist = game->nave_fuga_x - NAVE_FUGA_INICIO_X;
        if (dist < 0.0f) dist = 0.0f;
        float vel = FUGA_NAVE_VEL_BASE + (dist * FUGA_NAVE_FATOR_DISTANCIA);
        game->nave_fuga_x += vel * dt;
        game->nave_fuga_y = NAVE_FUGA_INICIO_Y;
        if (game->fuga_timer >= FUGA_TEMPO_ESTACAO_FADE_IN) {
            game->etapa_fuga = FUGA_ETAPA_ESTACAO;
            game->fuga_timer = 0.0f;
        }
    }
    else if (game->etapa_fuga == FUGA_ETAPA_ESTACAO) {
        float dist = game->nave_fuga_x - NAVE_FUGA_INICIO_X;
        if (dist < 0.0f) dist = 0.0f;
        float vel = FUGA_NAVE_VEL_BASE + (dist * FUGA_NAVE_FATOR_DISTANCIA);
        game->nave_fuga_x += vel * dt;
        game->nave_fuga_y = NAVE_FUGA_INICIO_Y;
        if (game->fuga_timer >= FUGA_TEMPO_ESTACAO ||
            game->nave_fuga_x >= LARGURA_MAPA + (NAVE_LARGURA * NAVE_FUGA_ESCALA)) {
            game->etapa_fuga = FUGA_ETAPA_FADE_OUT_FINAL;
            game->fuga_timer = 0.0f;
        }
    }
    else if (game->etapa_fuga == FUGA_ETAPA_FADE_OUT_FINAL) {
        if (game->fuga_timer >= FUGA_TEMPO_FADE_OUT_FINAL) {
            game->etapa_fuga = FUGA_ETAPA_VITORIA;
            game->fuga_timer = 0.0f;
            game->opcao_vitoria = 0;
            game->alpha_vitoria = 0.0f;
            game->estado_jogo = ESTADO_VITORIA;
        }
    }
}

static void reiniciar_campanha(Game *game) {
    game->sala_atual = 0;
    game->estado_fade = 0;
    game->alpha_fade = 0;
    game->timer_fade = 0;
    game->proxima_sala = 0;
    game->proximo_x = 0.0f;
    game->proximo_chao_y = 0.0f;
    game->prop_na_frente = false;
    game->alpha_game_over = 0.0f;
    game->opcao_game_over = 0;
    game->nave = (NaveSala18){ NAVE_X, NAVE_Y, false, false, 0.0f };
    game->jogador_na_nave = false;
    game->etapa_fuga = FUGA_ETAPA_SAIDA_SALA;
    game->fuga_timer = 0.0f;
    game->fuga_anim_tempo = 0.0f;
    game->nave_fuga_x = NAVE_X;
    game->nave_fuga_y = NAVE_Y;
    game->tempo_run_segundos = 0.0f;
    game->run_timer_ativo = true;
    game->opcao_vitoria = 0;
    game->alpha_vitoria = 0.0f;
    game->input = (Input){0.0f, false, false, false, false, false, false, false};
    configurar_porta_debug_hall2(game, false);

    game->faxineiro.x = 32.0f;
    game->faxineiro.y = 127.0f - (game->faxineiro.h / 2.0f);
    game->faxineiro.vel_y = 0.0f;
    game->faxineiro.vel_x_knockback = 0.0f;
    game->faxineiro.no_chao = true;
    game->faxineiro.direcao_atual = DIR_DIREITA;
    game->faxineiro.esta_andando = false;
    game->faxineiro.frame_atual = 0;
    game->faxineiro.tempo_animacao = 0;
    game->faxineiro.cooldown = 0;
    game->faxineiro.possui_arma = false;
    game->faxineiro.possui_mop = false;
    game->faxineiro.possui_soprador = false;
    game->faxineiro.possui_ima = false;
    game->faxineiro.ima_ativo = false;
    game->faxineiro.escalando = false;
    game->faxineiro.arma_equipada = ARMA_NENHUMA;
    game->faxineiro.arma_slot_1 = ARMA_NENHUMA;
    game->faxineiro.arma_slot_2 = ARMA_NENHUMA;
    game->faxineiro.arma_slot_3 = ARMA_NENHUMA;
    game->faxineiro.barra_vida = 100.0f;
    game->faxineiro.barra_radio = 0.0f;
    game->faxineiro.barra_agua = 100.0f;
    game->faxineiro.barra_bateria = 0.0f;
    game->faxineiro.refil_agua_qtd = 0;
    game->faxineiro.bateria_qtd = 0;
    game->faxineiro.possui_scanner = true;
    game->faxineiro.scanner_ativo = false;
    game->faxineiro.timer_dano = 0;
    game->faxineiro.timer_efeito_termico = 0;
    game->faxineiro.timer_atravessar_plat = 0;
    game->faxineiro.morreu = false;
    game->faxineiro.debug_invulneravel = false;
    game->faxineiro.alpha_spawn = 0.0f;
    game->faxineiro.tutorial_sala1_feito = false;
    game->faxineiro.tutorial_ima_feito = false;

    game->modo_contexto = CONTEXTO_NENHUM;
    game->alvo_zoom_contexto = ZOOM_ALVO_NENHUM;
    game->timer_bloqueio_contexto = 0.0f;
    game->progresso_zoom_contexto = 0.0f;
    game->texto_fala_faxineiro[0] = '\0';
    game->intro_fala_etapa = 0;
    game->intro_fala_timer = 0.0f;
    game->sala1_tutorial_feito = false;
    game->tutorial_ima_feito = false;
    game->colisoes_preso_escadaria5 = 0;

    configurar_itens_mapa_padrao(game);
    game->soprador.ativo = false;
    game->puzzle_eletrica_resolvido = false;
    game->terminal_sala9_aberto = false;
    game->mapa_estacao_aberto = false;
    game->tablet_deposito_aberto = false;
    game->terminal_central_aberto = false;
    game->protocolo_cancelado = false;
    game->tentativas_cancelar_negado = 0;
    game->terminal_central_negado_timer = -1.0f;
    game->terminal_central_input[0] = '\0';
    game->terminal_central_historico_total = 0;
    game->terminal_central_scroll = 0;
    game->terminal_central_scroll_drag = false;
    game->terminal_central_scroll_drag_dy = 0.0f;
    game->terminal_central_resposta_pendente = false;
    game->terminal_central_resposta_timer = 0.0f;
    game->terminal_central_resposta_enviada = false;
    for (int tch = 0; tch < TERMINAL_CENTRAL_MAX_LINHAS; tch++) {
        game->terminal_central_historico[tch][0] = '\0';
        game->terminal_central_historico_tipo[tch] = 0;
    }

    game->modo_scanner = SCANNER_FECHADO;
    for (int i = 0; i <= MAX_ELEMENTOS; i++) {
        game->descoberto_run[i] = false;
    }
    game->tempo_scan = 0.0f;
    game->timer_inatividade_scanner = 0.0f;
    game->elemento_foco_id = -1;

    sortear_e_configurar_anomalia_fase1(&game->anomalia);
    sortear_e_configurar_inimigo_eletrica(&game->inimigo_eletrica);
    sortear_e_configurar_inimigo_escadaria5(&game->inimigo_escadaria5);
    sortear_e_configurar_capsula_deposito(&game->capsula_deposito);
    sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_liquido, LAB_LIQUIDO_SALA_ID,
                                             "Liquido", LAB_LIQUIDO_SPAWN_X, LAB_LIQUIDO_SPAWN_Y, false);
    sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_gasoso, LAB_GASOSO_SALA_ID,
                                             "Gas", LAB_GASOSO_SPAWN_X, LAB_GASOSO_SPAWN_Y, true);
    sortear_e_configurar_inimigo_lab_solidos(&game->inimigo_lab_solidos);
    sortear_e_configurar_inimigo_ala_medica(&game->inimigo_ala_medica);
    sortear_e_configurar_inimigo_estufa(&game->inimigo_estufa);
    sortear_e_configurar_inimigo_refratario_central(&game->inimigo_refratario_central);
    resetar_gangorra_maquina_refri(game);
    apagar_estado_sala19();

    for (int i = 0; i < MAX_PROJETEIS; i++) game->projeteis[i].ativo = false;
    for (int p = 0; p < MAX_PARTICULAS; p++) {
        game->particulas[p].vida = 0.0f;
        game->particulas[p].ativa = false;
    }
    for (int m = 0; m < MAX_MARCAS_FULIGEM; m++) game->marcas_fuligem[m].ativo = false;
    for (int t = 0; t < MAX_TEXTOS_FLUTUANTES; t++) game->textos_flutuantes[t].ativo = false;

    salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                game->refis_agua, game->baterias, game->kit_medico,
                &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
    iniciar_cutscene_abertura(game);
    game->intro_fala_etapa = 1;
    game->intro_fala_timer = 0.0f;
    ativar_fala_faxineiro(game, FALA_INTRO_NOVO_JOGO_1);
}

bool game_init(Game *game) {
    if (!al_init()) return false;
    /* Fallback CWD: se executado de dist/ (ou atalho), sobe para raiz com assets/ */
    if (!al_filename_exists("assets/elementos.csv")) {
        if (al_filename_exists("../assets/elementos.csv")) {
            al_change_directory("..");
        } else if (al_filename_exists("../../assets/elementos.csv")) {
            al_change_directory("../..");
        }
    }
    if (!al_install_keyboard()) return false;
    if (!al_install_mouse()) return false;
    if (!al_init_primitives_addon()) return false;
    if (!al_init_image_addon()) return false;
    al_init_font_addon();
    al_install_joystick();

    al_set_new_display_flags(ALLEGRO_FULLSCREEN_WINDOW);
    game->tela = al_create_display(LARGURA_JANELA, ALTURA_JANELA);
    if (!game->tela) return false;

    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);

    game->fonte = al_create_builtin_font();
    if (!game->fonte) {
        fprintf(stderr, "[ERRO CRITICO] al_create_builtin_font falhou.\n");
        return false;
    }
    carregar_tabela_periodica("assets/elementos.csv");

    for (int i = 0; i < MAX_SALAS; i++) {
        game->sprites.backgrounds[i] = NULL;
    }
    game->sprites.bg_hub = NULL;
    game->sprites.bg_estacao = NULL;
    game->sprites.bg_estacao2 = NULL;
    game->sprites.bg_escadaria = NULL;
    game->sprites.sprite_nave = NULL;
    game->sprites.sprite_gasoso_normal = NULL;
    game->sprites.sprite_gasoso_bre = NULL;
    game->sprites.sprite_golem_termossensivel_5 = NULL;
    game->sprites.sprite_golem_termossensivel_5_bre = NULL;
    game->sprites.sprite_radioativo_fissil = NULL;
    game->sprites.sprite_radioativo_fissil_bre = NULL;
    game->sprites.sprite_estrutural_condutor = NULL;
    game->sprites.sprite_estrutural_condutor_bre = NULL;
    game->sprites.sprite_magnetico = NULL;
    game->sprites.sprite_magnetico_bre = NULL;
    game->sprites.sprite_metal_baixa_fusao = NULL;
    game->sprites.sprite_metal_baixa_fusao_bre = NULL;
    game->sprites.sprite_reativo_agua = NULL;
    game->sprites.sprite_reativo_agua_bre = NULL;
    game->sprites.sprite_refratario_blindado = NULL;
    game->sprites.sprite_refratario_blindado_bre = NULL;
    game->sprites.sprite_maquina = NULL;
    game->sprites.sprite_metal = NULL;

    /* Backgrounds pesados: lazy-load sob demanda (sala atual / destino em fade / cutscene). */

    game->sprites.sprite_porta_fechada = al_load_bitmap("assets/sprites/background/door_closed.png");
    game->sprites.sprite_porta_meio = al_load_bitmap("assets/sprites/background/door_open1.png");
    game->sprites.sprite_porta_aberta = al_load_bitmap("assets/sprites/background/door_open2.png");

    game->sprites.sprite_porta_exit_fechada = al_load_bitmap("assets/sprites/background/door_exit_closed.png");
    game->sprites.sprite_porta_exit_meio = al_load_bitmap("assets/sprites/background/door_exit_open1.png");
    game->sprites.sprite_porta_exit_aberta = al_load_bitmap("assets/sprites/background/door_exit_open2.png");

    game->sprites.sprite_chao = al_load_bitmap("assets/sprites/background/chao.png");
    game->sprites.sprite_escada = al_load_bitmap("assets/sprites/escada.png");
    game->sprites.sprite_escada_vertical = al_load_bitmap("assets/sprites/escada_vertical.png");
    game->sprites.sprite_prop1 = al_load_bitmap("assets/sprites/prop1.png");
    game->sprites.sprite_prop3 = NULL;
    game->sprites.sprite_prop2 = al_load_bitmap(ELETRICA_PROP2_CAMINHO_1);
    if (!game->sprites.sprite_prop2) {
        game->sprites.sprite_prop2 = al_load_bitmap(ELETRICA_PROP2_CAMINHO_2);
    }
    game->sprites.sprite_prop3 = al_load_bitmap(BANHEIROS_PROP3_CAMINHO_1);
    if (!game->sprites.sprite_prop3) {
        game->sprites.sprite_prop3 = al_load_bitmap(BANHEIROS_PROP3_CAMINHO_2);
    }
    game->sprites.sprite_choque = al_load_bitmap(ELETRICA_CHOQUE_SPRITE_CAMINHO_1);
    if (!game->sprites.sprite_choque) {
        game->sprites.sprite_choque = al_load_bitmap(ELETRICA_CHOQUE_SPRITE_CAMINHO_2);
    }
    if (!game->sprites.sprite_choque) {
        game->sprites.sprite_choque = al_load_bitmap(ELETRICA_CHOQUE_SPRITE_CAMINHO_3);
    }
    if (!game->sprites.sprite_choque) {
        game->sprites.sprite_choque = al_load_bitmap(ELETRICA_CHOQUE_SPRITE_CAMINHO_4);
    }
    game->sprites.sprite_choque2 = al_load_bitmap(ELETRICA_CHOQUE2_SPRITE_CAMINHO_1);
    if (!game->sprites.sprite_choque2) {
        game->sprites.sprite_choque2 = al_load_bitmap(ELETRICA_CHOQUE2_SPRITE_CAMINHO_2);
    }

    game->faxineiro.x = 32.0;
    game->faxineiro.y = 127.0 - (52.0 / 2.0);
    game->faxineiro.w = 10.0;
    game->faxineiro.h = 4.0;
    game->faxineiro.body_w = 16.0;
    game->faxineiro.body_h = 52.0;
    game->faxineiro.velocidade = 2.5;
    game->faxineiro.vel_y = 0.0;
    game->faxineiro.vel_x_knockback = 0.0f;
    game->faxineiro.no_chao = true;
    game->faxineiro.direcao_atual = DIR_DIREITA;
    game->faxineiro.frame_atual = 0;
    for (int s = 0; s < 4; s++) game->faxineiro.sprites[s] = NULL;
    game->faxineiro.esta_andando = false;
    game->faxineiro.tempo_animacao = 0;
    game->faxineiro.cooldown = 0;
    game->faxineiro.possui_arma = false;
    game->faxineiro.possui_mop = false;
    game->faxineiro.possui_soprador = false;
    game->faxineiro.possui_ima = false;
    game->faxineiro.ima_ativo = false;
    game->faxineiro.escalando = false;
    game->faxineiro.arma_equipada = ARMA_NENHUMA;
    game->faxineiro.arma_slot_1 = ARMA_NENHUMA;
    game->faxineiro.arma_slot_2 = ARMA_NENHUMA;
    game->faxineiro.arma_slot_3 = ARMA_NENHUMA;
    game->faxineiro.barra_vida = 100.0f;
    game->faxineiro.barra_radio = 0.0f;
    game->faxineiro.barra_agua = 100.0f;
    game->faxineiro.barra_bateria = 0.0f;
    game->faxineiro.refil_agua_qtd = 0;
    game->faxineiro.bateria_qtd = 0;
    game->faxineiro.possui_scanner = true;
    game->faxineiro.scanner_ativo = false;
    game->faxineiro.timer_dano = 0;
    game->faxineiro.timer_efeito_termico = 0;
    game->faxineiro.timer_atravessar_plat = 0;
    game->faxineiro.morreu = false;
    game->faxineiro.debug_invulneravel = false;
    game->faxineiro.alpha_spawn = 1.0f;

    game->faxineiro.sprites[FRAME_IDLE]  = al_load_bitmap("assets/sprites/front_idle.png");
    game->faxineiro.sprites[FRAME_BRE]   = al_load_bitmap("assets/sprites/front_bre.png");
    game->faxineiro.sprites[FRAME_WALK1] = al_load_bitmap("assets/sprites/front_walk1.png");
    game->faxineiro.sprites[FRAME_WALK2] = al_load_bitmap("assets/sprites/front_walk2.png");

    Plataforma temp_plat[TOTAL_PLATAFORMAS] = {
        { 0, 127, 240.0, 8, 0, false },
        { 0, 254, LARGURA_MAPA, 16, 1, false },
        { 192, 190, 288, 8, 1, true },
        { 0, 126, 160, 8, 1, true },
        { 160, 158, 32, 8, 1, true },
        { 0, 254, LARGURA_MAPA, 16, 2, false },
        { 0, 254, LARGURA_MAPA, 16, 3, false },
        { 0, 254, LARGURA_MAPA, 16, 4, false },
        { 0, 254, LARGURA_MAPA, 16, 6, false },
        { 0, 254, LARGURA_MAPA, 16, 7, false },
        { 0, 254, LARGURA_MAPA, 16, 9, false },
        { 0, 254, LARGURA_MAPA, 16, 10, false },
        { 0, 254, LARGURA_MAPA, 16, 11, false },
        { ELETRICA_PLAT_X, ELETRICA_PLAT_Y, ELETRICA_PLAT_W, ELETRICA_PLAT_H, ELETRICA_SALA_ID, ELETRICA_PLAT_ATRAVESSAVEL },
        { 0, 254, LARGURA_MAPA, 16, 12, false },
        { 0, 254, LARGURA_MAPA, 16, 13, false },
        { 0, 254, LARGURA_MAPA, 16, 15, false },
        { 0, 254, LARGURA_MAPA, 16, 16, false },
        { 0, 180, LARGURA_MAPA, 16, 18, false },
        { 0, 254, LARGURA_MAPA, 16, 19, false },
        { SALA19_PLAT_FIXA_X, SALA19_PLAT_FIXA_Y, SALA19_PLAT_FIXA_W, SALA19_PLAT_FIXA_H, SALA19_SALA_ID, true },
        { SALA19_PLAT_EXTRA1_X, SALA19_PLAT_EXTRA1_Y, SALA19_PLAT_EXTRA1_W, SALA19_PLAT_EXTRA1_H, SALA19_SALA_ID, true },
        { SALA19_PLAT_EXTRA2_X, SALA19_PLAT_EXTRA2_Y, SALA19_PLAT_EXTRA2_W, SALA19_PLAT_EXTRA2_H, SALA19_SALA_ID, true },
        { 0, 254, LARGURA_MAPA, 16, 20, false },
        { 0, 254, LARGURA_MAPA, 16, 21, false },
        { 0, 254, LARGURA_MAPA, 16, 22, false },
        { LAB_SOLIDOS_PLAT1_X, LAB_SOLIDOS_PLAT1_Y, LAB_SOLIDOS_PLAT1_W, LAB_SOLIDOS_PLAT1_H, LAB_SOLIDOS_SALA_ID, true },
        { LAB_SOLIDOS_PLAT2_X, LAB_SOLIDOS_PLAT2_Y, LAB_SOLIDOS_PLAT2_W, LAB_SOLIDOS_PLAT2_H, LAB_SOLIDOS_SALA_ID, true },
        { LAB_SOLIDOS_PLAT3_X, LAB_SOLIDOS_PLAT3_Y, LAB_SOLIDOS_PLAT3_W, LAB_SOLIDOS_PLAT3_H, LAB_SOLIDOS_SALA_ID, true },
        { DORMITORIOS_PLAT_X, DORMITORIOS_PLAT_Y, DORMITORIOS_PLAT_W, DORMITORIOS_PLAT_H, DORMITORIOS_SALA_ID, DORMITORIOS_PLAT_ATRAVESSAVEL },
        { 0, 254, LARGURA_MAPA, 16, 23, false },
        { BANHEIROS_PLAT_X, BANHEIROS_PLAT_Y, BANHEIROS_PLAT_W, BANHEIROS_PLAT_H, BANHEIROS_SALA_ID, BANHEIROS_PLAT_ATRAVESSAVEL },
        { 0, 180, LARGURA_MAPA, 16, 26, false },
        { 0, 180, LARGURA_MAPA, 16, 27, false },
        { 0, 180, LARGURA_MAPA, 16, 28, false },
        { 0, 180, LARGURA_MAPA, 16, 29, false },
        { 0, 180, LARGURA_MAPA, 16, 30, false }
    };
    for (int i = 0; i < TOTAL_PLATAFORMAS; i++) game->mundo_plataformas[i] = temp_plat[i];

    Porta temp_porta[TOTAL_PORTAS] = {
        // Sala 0: Limpeza (Andar 4)
        { 171, 31, 64, 96, 0, 1, false, 0, 0 },
        { 0, 31, 64, 96, LIMPEZA_SALA_ID, HALL_2_SALA_ID, false, 0, PORTA_TIPO_INVISIVEL_DEBUG },

        // Sala 1: Armazem geral (Andar 4)
        { 0, 158, 64, 96, 1, 0, false, 0, 0 },
        { 416, 94, 64, 96, 1, 3, false, 0, 0 },

        // Sala 2: Hall 5 (Andar 5) - Estufa/reciclagem (10), Escadaria 5 (30) e Eletrica (11)
        { 0, 158, 64, 96, 2, 10, false, 0, 0 },
        { 330, 158, 64, 96, 2, 30, false, 0, 1 },
        { 416, 158, 64, 96, 2, 11, false, 0, 0 },

        // Sala 3: Hall 4 (Andar 4) - Armazem geral (1), Escadaria 4 (29) e Deposito quimico (4)
        { 0, 158, 64, 96, 3, 1, false, 0, 0 },
        { 330, 158, 64, 96, 3, 29, false, 0, 1 },
        { 416, 158, 64, 96, 3, 4, false, 0, 0 },

        // Sala 4: Deposito quimico (Andar 4)
        { 0, 158, 64, 96, 4, 3, false, 0, 0 },
        { 416, 158, 64, 96, 4, 9, false, 0, 0 },

        // Sala 6: Hall 3 (Andar 3) - Lab liquidos (13), Escadaria 3 (28) e Lab gasosos (16)
        { 0, 158, 64, 96, 6, 13, false, 0, 0 },
        { 330, 158, 64, 96, 6, 28, false, 0, 1 },
        { 416, 158, 64, 96, 6, 16, false, 0, 0 },

        // Sala 7: Lab solidos (Andar 2)
        { 416, 158, 64, 96, 7, 12, false, 0, 0 },

        // Sala 9: Entrada/saida carga (Andar 4)
        { 0, 158, 64, 96, 9, 4, false, 0, 0 },

        // Sala 10: Estufa/reciclagem (Andar 5)
        { 416, 158, 64, 96, 10, 2, false, 0, 0 },

        // Sala 11: Eletrica (Andar 5)
        { 0, 158, 64, 96, 11, 2, false, 0, 0 },

        // Sala 12: Hall 2 (Andar 2) - Lab solidos (7), Escadaria 2 (27) e Ala medica (20)
        { 0, 158, 64, 96, 12, 7, false, 0, 0 },
        { 330, 158, 64, 96, 12, 27, false, 0, 1 },
        { 416, 158, 64, 96, 12, 20, false, 0, 0 },
        { 416, 158, 64, 96, 12, 0, false, 0, PORTA_TIPO_INVISIVEL_DEBUG },

        // Sala 13: Lab liquidos (Andar 3)
        { 416, 158, 64, 96, 13, 6, false, 0, 0 },

        // Sala 15: Hall 1 (Andar 1) - Area comum (19), Escadaria 1 (26) e Dormitorios (22)
        { 0, 158, 64, 96, 15, 19, false, 0, 0 },
        { 330, 158, 64, 96, 15, 26, false, 0, 1 },
        { 416, 158, 64, 96, 15, 22, false, 0, 0 },

        // Sala 16: Lab gasosos (Andar 3)
        { 0, 158, 64, 96, 16, 6, false, 0, 0 },

        // Sala 18: Evacuacao (Andar 1) - transicao normal para Escadaria 1 (26)
        // Nao e saida de evacucao da mini nave/Terra: nao bloquear por protocolo para nao prender o jogador.
        { 68, 250, 24, 20, EVACUACAO_SALA_ID, 26, false, 0, 2 },

        // Sala 19: Area comum (Andar 1) - Central (21) e Hall 1 (15)
        { 0, 158, 64, 96, 19, 21, false, 0, 0 },
        { 416, 158, 64, 96, 19, 15, false, 0, 0 },

        // Sala 20: Ala medica (Andar 2)
        { 0, 158, 64, 96, 20, 12, false, 0, 0 },

        // Sala 21: Central (Andar 1)
        { 416, 158, 64, 96, 21, 19, false, 0, 0 },

        // Sala 22: Dormitorios (Andar 1) - Hall 1 (15) e Banheiros (23)
        { 0, 158, 64, 96, 22, 15, false, 0, 0 },
        { 416, 158, 64, 96, 22, 23, false, 0, 0 },

        // Sala 23: Banheiros (Andar 1)
        { 0, 158, 64, 96, 23, 22, false, 0, 0 },

        // Sala 26: Escadaria 1 (Andar 1 - Topo para Evacuacao (18), direita para Hall 1 (15) e base para Escadaria 2 (27))
        { 416, 84, 64, 96, 26, 15, false, 0, 1 },
        { 68, 0, 24, 20, 26, 18, false, 0, 2 },
        { 68, 250, 24, 20, 26, 27, false, 0, 2 },

        // Sala 27: Escadaria 2 (Andar 2 - Voltar ao Hall 2 (12), topo para Escadaria 1 (26) e base para Escadaria 3 (28))
        { 416, 84, 64, 96, 27, 12, false, 0, 1 },
        { 68, 0, 24, 20, 27, 26, false, 0, 2 },
        { 68, 250, 24, 20, 27, 28, false, 0, 2 },

        // Sala 28: Escadaria 3 (Andar 3 - Voltar ao Hall 3 (6), topo para Escadaria 2 (27) e base para Escadaria 4 (29))
        { 416, 84, 64, 96, 28, 6, false, 0, 1 },
        { 68, 0, 24, 20, 28, 27, false, 0, 2 },
        { 68, 250, 24, 20, 28, 29, false, 0, 2 },

        // Sala 29: Escadaria 4 (Andar 4 - Voltar ao Hall 4 (3), topo para Escadaria 3 (28) e base para Escadaria 5 (30))
        { 416, 84, 64, 96, 29, 3, false, 0, 1 },
        { 68, 0, 24, 20, 29, 28, false, 0, 2 },
        { 68, 250, 24, 20, 29, 30, false, 0, 2 },

        // Sala 30: Escadaria 5 (Andar 5 - Voltar ao Hall 5 (2) e topo para Escadaria 4 (29))
        { 416, 84, 64, 96, 30, 2, false, 0, 1 },
        { 68, 0, 24, 20, 30, 29, false, 0, 2 }
    };
    for (int i = 0; i < TOTAL_PORTAS; i++) game->mundo_portas[i] = temp_porta[i];
    configurar_porta_debug_hall2(game, false);

    Escada temp_escada[TOTAL_ESCADAS] = {
        { 192, 158, 32, 32, 1, -1 },
        { 160, 126, 32, 32, 1, -1 },
        { ELETRICA_ESCADA_X, ELETRICA_ESCADA_Y, ELETRICA_ESCADA_W, ELETRICA_ESCADA_H, ELETRICA_SALA_ID, ELETRICA_ESCADA_DIRECAO },
        { DORMITORIOS_ESCADA_X, DORMITORIOS_ESCADA_Y, DORMITORIOS_ESCADA_W, DORMITORIOS_ESCADA_H, DORMITORIOS_SALA_ID, DORMITORIOS_ESCADA_DIRECAO },
        { BANHEIROS_ESCADA_X, BANHEIROS_ESCADA_Y, BANHEIROS_ESCADA_W, BANHEIROS_ESCADA_H, BANHEIROS_SALA_ID, BANHEIROS_ESCADA_DIRECAO },
        { 68, 0, 24, ALTURA_MAPA, 18, 0 },
        { 68, 0, 24, ALTURA_MAPA, 26, 0 },
        { 68, 0, 24, ALTURA_MAPA, 27, 0 },
        { 68, 0, 24, ALTURA_MAPA, 28, 0 },
        { 68, 0, 24, ALTURA_MAPA, 29, 0 },
        { 68, 0, 24, ALTURA_MAPA, 30, 0 },
        { SALA19_ESCADA1_X, SALA19_ESCADA1_Y, SALA19_ESCADA1_W, SALA19_ESCADA1_H, SALA19_SALA_ID, SALA19_ESCADA1_DIR },
        { SALA19_ESCADA1_DUP_X, SALA19_ESCADA1_DUP_Y, SALA19_ESCADA1_DUP_W, SALA19_ESCADA1_DUP_H, SALA19_SALA_ID, SALA19_ESCADA1_DUP_DIR },
        { SALA19_ESCADA2_X, SALA19_ESCADA2_Y, SALA19_ESCADA2_W, SALA19_ESCADA2_H, SALA19_SALA_ID, SALA19_ESCADA2_DIR },
        { SALA19_ESCADA3_X, SALA19_ESCADA3_Y, SALA19_ESCADA3_W, SALA19_ESCADA3_H, SALA19_SALA_ID, SALA19_ESCADA3_DIR }
    };
    for (int i = 0; i < TOTAL_ESCADAS; i++) game->mundo_escadas[i] = temp_escada[i];

    Elevador temp_elevador[TOTAL_ELEVADORES] = {
        // Sala 2: Hall 5 (Andar 5) - Elevador de carga posicionado a direita (X=224) liberando parede esquerda
        { 224, 150, 96, 104, 2, ELEVADOR_INDUSTRIAL },
        // Sala 3: Hall 4 (Andar 4)
        { 224, 150, 96, 104, 3, ELEVADOR_INDUSTRIAL },
        // Sala 6: Hall 3 (Andar 3)
        { 224, 150, 96, 104, 6, ELEVADOR_INDUSTRIAL },
        // Sala 12: Hall 2 (Andar 2)
        { 224, 150, 96, 104, 12, ELEVADOR_INDUSTRIAL },
        // Sala 15: Hall 1 (Andar 1)
        { 276, 150, 44, 104, 15, ELEVADOR_INDUSTRIAL }
    };
    for (int i = 0; i < TOTAL_ELEVADORES; i++) game->mundo_elevadores[i] = temp_elevador[i];
    for (int i = 0; i < MAX_TEXTOS_FLUTUANTES; i++) game->textos_flutuantes[i].ativo = false;

    game->arma_mop = (Item){ 62.0, 127.0, 0.0, 30.0, true, 0, NULL, 0.0f };
    game->arma_mop.sprite = carregar_sprite_seguro("assets/sprites/mop.png");

    game->sprites.sprite_bateria = carregar_sprite_seguro("assets/sprites/bateria.png");
    game->sprites.sprite_refil = carregar_sprite_seguro("assets/sprites/refil.png");
    game->sprites.sprite_soprador = carregar_sprite_seguro("assets/sprites/soprador.png");
    game->sprites.sprite_ima = carregar_sprite_seguro("assets/sprites/ima.png");
    game->sprites.sprite_medkit = carregar_sprite_seguro("assets/sprites/medkit.png");
    game->sprites.sprite_hud_vida = carregar_sprite_seguro("assets/sprites/barra_vida.png");
    game->sprites.sprite_hud_agua = carregar_sprite_seguro("assets/sprites/barra_agua.png");
    game->sprites.sprite_hud_bateria = carregar_sprite_seguro("assets/sprites/barra_bateria.png");
    game->sprites.sprite_hud_caveira = carregar_sprite_seguro("assets/sprites/caveira_radiacao.png");
    game->sprites.sprite_scanner = carregar_sprite_seguro("assets/sprites/scanner.png");
    game->sprites.sprite_anti_radiacao = carregar_sprite_seguro("assets/sprites/anti-radiacao.png");

    game->sprites.sprite_aura_antirad = al_load_bitmap("assets/sprites/aura_anti-radiacao.png");
    if (!game->sprites.sprite_aura_antirad) {
        game->sprites.sprite_aura_antirad = al_load_bitmap("assets/sprites/aura_anti_radiacao.png");
    }
    if (!game->sprites.sprite_aura_antirad) {
        printf("ERRO: Nao foi possivel carregar assets/sprites/aura_anti-radiacao.png\n");
    }

    game->sprites.sprite_aura_medkit = al_load_bitmap("assets/sprites/aura_medkit.png");
    if (!game->sprites.sprite_aura_medkit) {
        printf("ERRO: Nao foi possivel carregar assets/sprites/aura_medkit.png\n");
    }

    game->sprites.sprite_aura_bateria = al_load_bitmap("assets/sprites/aura_bateria.png");
    if (!game->sprites.sprite_aura_bateria) {
        printf("ERRO: Nao foi possivel carregar assets/sprites/aura_bateria.png\n");
    }

    game->sprites.sprite_aura_refil = al_load_bitmap("assets/sprites/aura_refil.png");
    if (!game->sprites.sprite_aura_refil) {
        printf("ERRO: Nao foi possivel carregar assets/sprites/aura_refil.png\n");
    }

    game->sprites.sprite_aura_equipavel = al_load_bitmap("assets/sprites/aura_equipavel.png");
    if (!game->sprites.sprite_aura_equipavel) {
        printf("ERRO: Nao foi possivel carregar assets/sprites/aura_equipavel.png\n");
    }

    game->sprites.sprite_mini_mapa = al_load_bitmap("assets/sprites/mini_mapa.png");
    game->sprites.sprite_mapa = al_load_bitmap("assets/sprites/mapa.png");
    game->sprites.sprite_capsula_nuclear = carregar_sprite_seguro("assets/sprites/Instavel_Decaimento_Nuclear.png");
    render_definir_sprite_capsula_nuclear(game->sprites.sprite_capsula_nuclear);
    game->sprites.sprite_gasoso_normal = carregar_sprite_seguro("assets/sprites/gasoso.png");
    game->sprites.sprite_gasoso_bre = carregar_sprite_seguro("assets/sprites/gasoso_bre.png");
    game->sprites.sprite_golem_termossensivel_5 = carregar_sprite_seguro("assets/sprites/golem_termossensivel_5.png");
    game->sprites.sprite_golem_termossensivel_5_bre = carregar_sprite_seguro("assets/sprites/golem_termossensivel_5_bre.png");
    game->sprites.sprite_radioativo_fissil = carregar_sprite_seguro("assets/sprites/Radioativo_Fissil.png");
    game->sprites.sprite_radioativo_fissil_bre = carregar_sprite_seguro("assets/sprites/Radioativo_Fissil_bre.png");
    game->sprites.sprite_estrutural_condutor = carregar_sprite_seguro("assets/sprites/Estrutural_Condutor.png");
    game->sprites.sprite_estrutural_condutor_bre = carregar_sprite_seguro("assets/sprites/Estrutural_Condutor_bre.png");
    game->sprites.sprite_magnetico = carregar_sprite_seguro("assets/sprites/Magnetico.png");
    game->sprites.sprite_magnetico_bre = carregar_sprite_seguro("assets/sprites/Magnetico_bre.png");
    game->sprites.sprite_metal_baixa_fusao = carregar_sprite_seguro("assets/sprites/Metal_Baixa_Fusao.png");
    game->sprites.sprite_metal_baixa_fusao_bre = carregar_sprite_seguro("assets/sprites/Metal_Baixa_Fusao_bre.png");
    game->sprites.sprite_reativo_agua = carregar_sprite_seguro("assets/sprites/Reativo_Agua.png");
    game->sprites.sprite_reativo_agua_bre = carregar_sprite_seguro("assets/sprites/Reativo_Agua_bre.png");
    game->sprites.sprite_refratario_blindado = carregar_sprite_seguro("assets/sprites/Refratario_Blindado.png");
    if (!game->sprites.sprite_refratario_blindado) {
        game->sprites.sprite_refratario_blindado = game->sprites.sprite_golem_termossensivel_5;
    }
    game->sprites.sprite_refratario_blindado_bre = carregar_sprite_seguro("assets/sprites/Refratario_Blindado_bre.png");
    if (!game->sprites.sprite_refratario_blindado_bre) {
        game->sprites.sprite_refratario_blindado_bre = game->sprites.sprite_golem_termossensivel_5_bre;
    }
    game->sprites.sprite_maquina = carregar_sprite_seguro("assets/sprites/maquina.png");
    game->sprites.sprite_nave = al_load_bitmap(NAVE_SPRITE_CAMINHO);
    game->sprites.bg_menu = carregar_sprite_seguro("assets/sprites/background/menu.jpg");
    game->sprites.sprite_boss = carregar_sprite_seguro(BOSS_ZERO_SPRITE_CAMINHO);
    if (!game->sprites.sprite_boss) {
        game->sprites.sprite_boss = carregar_sprite_seguro(BOSS_ZERO_SPRITE_BRE_CAMINHO);
    }
    game->sprites.sprite_boss_bre = carregar_sprite_seguro(BOSS_ZERO_SPRITE_BRE_CAMINHO);
    if (!game->sprites.sprite_boss_bre) {
        game->sprites.sprite_boss_bre = carregar_sprite_seguro(BOSS_ZERO_SPRITE_CAMINHO);
    }
    game->sprites.sprite_metal = carregar_sprite_seguro("assets/sprites/background/metal.png");
    game->sprites.sprite_tablet = carregar_sprite_seguro("assets/sprites/tablet.png");

    game->arma_soprador = (Item){ -100.0f, -100.0f, 0.0f, 30.0f, false, -1, game->sprites.sprite_soprador, 0.0f };
    game->arma_ima = (Item){ 420.0f, 254.0f, 0.0f, 30.0f, true, 11, game->sprites.sprite_ima, 0.0f };
    game->soprador = (Soprador){ 0.0f, 0.0f, 34.0f, 16.0f, false };
    configurar_itens_mapa_padrao(game);
    game->puzzle_eletrica_resolvido = false;
    game->terminal_sala9_aberto = false;
    game->mapa_estacao_aberto = false;
    game->tablet_deposito_aberto = false;
    game->terminal_central_aberto = false;
    game->protocolo_cancelado = false;
    game->tentativas_cancelar_negado = 0;
    game->terminal_central_negado_timer = -1.0f;
    game->terminal_central_input[0] = '\0';
    game->terminal_central_historico_total = 0;
    game->terminal_central_scroll = 0;
    game->terminal_central_scroll_drag = false;
    game->terminal_central_scroll_drag_dy = 0.0f;
    game->terminal_central_resposta_pendente = false;
    game->terminal_central_resposta_timer = 0.0f;
    game->terminal_central_resposta_enviada = false;
    for (int tch = 0; tch < TERMINAL_CENTRAL_MAX_LINHAS; tch++) {
        game->terminal_central_historico[tch][0] = '\0';
        game->terminal_central_historico_tipo[tch] = 0;
    }

    game->modo_scanner = SCANNER_FECHADO;
    for (int i = 0; i <= MAX_ELEMENTOS; i++) {
        game->descoberto_run[i] = false;
    }
    printf("[SCAN-DBG] game_init: save='%s' progresso='%s' (antes desc=%d novo=%d)\n",
           caminho_arquivo_save(), caminho_arquivo_progresso(),
           scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->novo_na_tabela));
    carregar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
    if (carregar_historico_scan(game->descoberto_global, game->descobridor_global, game->novo_na_tabela)) {
        salvar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
    }
    printf("[SCAN-DBG] game_init: apos load desc=%d novo=%d\n",
           scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->novo_na_tabela));
    game->tempo_scan = 0.0f;
    game->timer_inatividade_scanner = 0.0f;
    game->elemento_foco_id = -1;
    game->elemento_tabela_selecionado = 1;
    game->timer_anim_tabela = 0;
    game->frame_anim_tabela = 0;
    game->mostrar_botao_reset_tabela = false;
    game->etapa_cutscene = CUTSCENE_ETAPA_ZOOM_ESTACAO;
    game->cutscene_timer_etapa = 0.0f;
    game->cutscene_timer_skip = 0.0f;
    game->esc_bloqueado_pos_cutscene = false;

    game->faxineiro.tutorial_sala1_feito = false;
    game->faxineiro.tutorial_ima_feito = false;
    game->modo_contexto = CONTEXTO_NENHUM;
    game->alvo_zoom_contexto = ZOOM_ALVO_NENHUM;
    game->timer_bloqueio_contexto = 0.0f;
    game->progresso_zoom_contexto = 0.0f;
    game->texto_fala_faxineiro[0] = '\0';
    game->sala1_tutorial_feito = false;
    game->tutorial_ima_feito = false;
    game->colisoes_preso_escadaria5 = 0;

    garantir_background_sala(game, game->sala_atual);

    memset(&game->anomalia, 0, sizeof(Inimigo));
    game->anomalia.w = 40.0f;
    game->anomalia.h = 30.0f;
    game->anomalia.velocidade = 0.5f;
    game->anomalia.raio_visao = 180.0f;
    sortear_e_configurar_anomalia_fase1(&game->anomalia);

    memset(&game->inimigo_eletrica, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_eletrica(&game->inimigo_eletrica);

    memset(&game->inimigo_escadaria5, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_escadaria5(&game->inimigo_escadaria5);

    memset(&game->capsula_deposito, 0, sizeof(Inimigo));
    sortear_e_configurar_capsula_deposito(&game->capsula_deposito);

    memset(&game->inimigo_lab_liquido, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_liquido, LAB_LIQUIDO_SALA_ID,
                                             "Liquido", LAB_LIQUIDO_SPAWN_X, LAB_LIQUIDO_SPAWN_Y, false);

    memset(&game->inimigo_lab_gasoso, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_gasoso, LAB_GASOSO_SALA_ID,
                                             "Gas", LAB_GASOSO_SPAWN_X, LAB_GASOSO_SPAWN_Y, true);

    memset(&game->inimigo_lab_solidos, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_lab_solidos(&game->inimigo_lab_solidos);

    memset(&game->inimigo_ala_medica, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_ala_medica(&game->inimigo_ala_medica);

    memset(&game->inimigo_banheiro, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_banheiro(&game->inimigo_banheiro);
    game->inimigo_banheiro.bateria_acoplada = -1;

    memset(&game->inimigo_estufa, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_estufa(&game->inimigo_estufa);

    memset(&game->inimigo_refratario_central, 0, sizeof(Inimigo));
    sortear_e_configurar_inimigo_refratario_central(&game->inimigo_refratario_central);
    resetar_gangorra_maquina_refri(game);

    for (int i = 0; i < 5; i++) {
        char path[96];
        snprintf(path, sizeof(path), "assets/sprites/golem_termossensivel_%d.png", i + 1);
        game->anomalia.sprites_normal[i] = al_load_bitmap(path);
        if (!game->anomalia.sprites_normal[i]) {
            snprintf(path, sizeof(path), "assets/sprites/galio_%d.png", i + 1);
            game->anomalia.sprites_normal[i] = carregar_sprite_seguro(path);
        }

        snprintf(path, sizeof(path), "assets/sprites/golem_termossensivel_%d_bre.png", i + 1);
        game->anomalia.sprites_bre[i] = al_load_bitmap(path);
        if (!game->anomalia.sprites_bre[i]) {
            snprintf(path, sizeof(path), "assets/sprites/galio_%d_bre.png", i + 1);
            game->anomalia.sprites_bre[i] = carregar_sprite_seguro(path);
        }

        game->inimigo_eletrica.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_eletrica.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_escadaria5.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_escadaria5.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_lab_liquido.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_lab_liquido.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_lab_gasoso.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_lab_gasoso.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_lab_solidos.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_lab_solidos.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_ala_medica.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_ala_medica.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_banheiro.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_banheiro.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_estufa.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_estufa.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->inimigo_refratario_central.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->inimigo_refratario_central.sprites_bre[i] = game->anomalia.sprites_bre[i];
        game->capsula_deposito.sprites_normal[i] = game->anomalia.sprites_normal[i];
        game->capsula_deposito.sprites_bre[i] = game->anomalia.sprites_bre[i];
    }
    game->anomalia.sprite_olho = carregar_sprite_seguro("assets/sprites/olho.png");
    game->anomalia.sprite_olho_m = carregar_sprite_seguro("assets/sprites/olho_m.png");
    game->inimigo_eletrica.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_eletrica.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_escadaria5.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_escadaria5.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_lab_liquido.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_lab_liquido.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_lab_gasoso.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_lab_gasoso.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_lab_solidos.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_lab_solidos.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_ala_medica.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_ala_medica.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_banheiro.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_banheiro.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_estufa.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_estufa.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->inimigo_refratario_central.sprite_olho = game->anomalia.sprite_olho;
    game->inimigo_refratario_central.sprite_olho_m = game->anomalia.sprite_olho_m;
    game->capsula_deposito.sprite_olho = game->anomalia.sprite_olho;
    game->capsula_deposito.sprite_olho_m = game->anomalia.sprite_olho_m;

    for (int i = 0; i < MAX_PROJETEIS; i++) game->projeteis[i].ativo = false;
    for (int p = 0; p < MAX_PARTICULAS; p++) {
        game->particulas[p].vida = 0.0f;
        game->particulas[p].ativa = false;
    }
    for (int m = 0; m < MAX_MARCAS_FULIGEM; m++) game->marcas_fuligem[m].ativo = false;

    game->timer = al_create_timer(1.0 / FPS);
    game->fila_eventos = al_create_event_queue();
    al_register_event_source(game->fila_eventos, al_get_display_event_source(game->tela));
    al_register_event_source(game->fila_eventos, al_get_timer_event_source(game->timer));
    al_register_event_source(game->fila_eventos, al_get_keyboard_event_source());
    al_register_event_source(game->fila_eventos, al_get_mouse_event_source());

    game->rodando = true;
    game->redesenhar = true;
    game->mostrar_hitbox = false;
    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
    game->opcao_menu = 0;
    game->opcao_confirma = 0;
    game->opcao_pause = 0;
    game->opcao_config = 0;
    game->opcao_game_over = 0;
    game->alpha_game_over = 0.0f;
    game->nave = (NaveSala18){ NAVE_X, NAVE_Y, false, false, 0.0f };
    game->jogador_na_nave = false;
    game->etapa_fuga = FUGA_ETAPA_SAIDA_SALA;
    game->fuga_timer = 0.0f;
    game->fuga_anim_tempo = 0.0f;
    game->nave_fuga_x = NAVE_X;
    game->nave_fuga_y = NAVE_Y;
    game->tempo_run_segundos = 0.0f;
    game->run_timer_ativo = true;
    game->opcao_vitoria = 0;
    game->alpha_vitoria = 0.0f;
    game->slot_sendo_remapeado = -1;
    strcpy(game->nome_jogador, "");
    carregar_controles_padrao(&game->controles);
    game->sala_atual = 0;
    game->estado_fade = 0;
    game->alpha_fade = 0;
    game->timer_fade = 0;
    game->proxima_sala = 0;
    game->proximo_x = 0;
    game->proximo_chao_y = 0;
    game->prop_na_frente = false;
    game->input = (Input){0.0, false, false, false, false, false, false, false};

    al_start_timer(game->timer);
    return true;
}

static void alternar_arma_por_scroll(Jogador *faxineiro, int direcao) {
    int slots[3] = { faxineiro->arma_slot_1, faxineiro->arma_slot_2, faxineiro->arma_slot_3 };
    int ordenados[3];
    int n = 0;
    for (int i = 0; i < 3; i++) {
        if (slots[i] != ARMA_NENHUMA) ordenados[n++] = slots[i];
    }
    if (n <= 0) {
        faxineiro->arma_equipada = ARMA_NENHUMA;
        return;
    }
    int atual = -1;
    for (int i = 0; i < n; i++) {
        if (ordenados[i] == faxineiro->arma_equipada) {
            atual = i;
            break;
        }
    }
    int passo = (direcao >= 0) ? 1 : -1;
    int prox = (atual < 0) ? ((passo > 0) ? 0 : n - 1) : ((atual + passo + n) % n);
    faxineiro->arma_equipada = ordenados[prox];
}

void game_run(Game *game) {
    while (game->rodando) {
        ALLEGRO_EVENT evento;
        al_wait_for_event(game->fila_eventos, &evento);

        if (evento.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            printf("[SCAN-DBG] DISPLAY_CLOSE: estado=%d desc=%d novo=%d\n",
                   (int)game->estado_jogo, scan_dbg_conta(game->descoberto_global),
                   scan_dbg_conta(game->novo_na_tabela));
            if ((game->estado_jogo == ESTADO_JOGANDO || game->estado_jogo == ESTADO_PAUSADO) && !game->faxineiro.morreu) {
                printf("[SCAN-DBG] DISPLAY_CLOSE: salvar_jogo completo (jogando/pausado)\n");
                salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                            &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                            game->refis_agua, game->baterias, game->kit_medico,
                            &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                            &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                            &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                            game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
            } else {
                printf("[SCAN-DBG] DISPLAY_CLOSE: sem salvar_jogo completo; persistindo apenas historico\n");
            }
            salvar_estado_sala19(game);
            /* Nunca perde o historico do scanner ao fechar o jogo, mesmo fechando
               a partir de menus, game over ou durante a cutscene. */
            salvar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
            atualizar_scan_no_save(game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
            printf("[SCAN-DBG] DISPLAY_CLOSE: gravacao de fechamento concluida (desc=%d)\n",
                   scan_dbg_conta(game->descoberto_global));
            game->rodando = false;
        }
        else if (evento.type == ALLEGRO_EVENT_KEY_CHAR) {
            if (game->estado_jogo == ESTADO_DIGITAR_NOME) {
                int keycode = evento.keyboard.unichar;
                if (keycode == 8) {
                    int len = strlen(game->nome_jogador);
                    if (len > 0) game->nome_jogador[len - 1] = '\0';
                } else if (keycode == 13) {
                    if (strlen(game->nome_jogador) > 0) {
                        reiniciar_campanha(game);
                    }
                } else if (keycode >= 32 && keycode <= 126) {
                    int len = strlen(game->nome_jogador);
                    if (len < 28) {
                        game->nome_jogador[len] = (char)keycode;
                        game->nome_jogador[len + 1] = '\0';
                    }
                }
                game->redesenhar = true;
            } else if (game->estado_jogo == ESTADO_JOGANDO && game->terminal_central_aberto && game->sala_atual == CENTRAL_SALA_ID) {
                int keycode = evento.keyboard.unichar;
                if (keycode == 8) {
                    int len = (int)strlen(game->terminal_central_input);
                    if (len > 0) game->terminal_central_input[len - 1] = '\0';
                } else if (keycode == 13 || keycode == 10) {
                    int len = (int)strlen(game->terminal_central_input);
                    if (len > 0 && game->terminal_central_historico_total < TERMINAL_CENTRAL_MAX_LINHAS - 1) {
                        bool primeira_mensagem = !game->terminal_central_resposta_enviada;
                        char msg_neuron[TERMINAL_CENTRAL_LINHA_MAX];
                        snprintf(msg_neuron, sizeof(msg_neuron), "NEURON: %s", game->terminal_central_input);
                        int idx = game->terminal_central_historico_total++;
                        strncpy(game->terminal_central_historico[idx], msg_neuron, TERMINAL_CENTRAL_LINHA_MAX - 1);
                        game->terminal_central_historico[idx][TERMINAL_CENTRAL_LINHA_MAX - 1] = '\0';
                        game->terminal_central_historico_tipo[idx] = 0;
                        if (primeira_mensagem) {
                            int idx2 = game->terminal_central_historico_total++;
                            strncpy(game->terminal_central_historico[idx2], FALA_TERMINAL_CENTRAL_AGUARDANDO, TERMINAL_CENTRAL_LINHA_MAX - 1);
                            game->terminal_central_historico[idx2][TERMINAL_CENTRAL_LINHA_MAX - 1] = '\0';
                            game->terminal_central_historico_tipo[idx2] = 1;
                            game->terminal_central_resposta_pendente = true;
                            game->terminal_central_resposta_timer = 0.0f;
                            game->terminal_central_resposta_enviada = true;
                        }
                        game->terminal_central_input[0] = '\0';
                        game->terminal_central_scroll = 1000000;
                    }
                } else if (keycode >= 32 && keycode <= 126) {
                    int len = (int)strlen(game->terminal_central_input);
                    if (len < TERMINAL_CENTRAL_INPUT_MAX) {
                        game->terminal_central_input[len] = (char)keycode;
                        game->terminal_central_input[len + 1] = '\0';
                    }
                }
                game->redesenhar = true;
            }
        }
        else if (evento.type == ALLEGRO_EVENT_KEY_DOWN) {
            if (game->slot_sendo_remapeado != -1) {
                int tecla = evento.keyboard.keycode;
                if (game->slot_sendo_remapeado == SLOT_PULAR) game->controles.tecla_pular = tecla;
                else if (game->slot_sendo_remapeado == SLOT_ESQUERDA) game->controles.tecla_esquerda = tecla;
                else if (game->slot_sendo_remapeado == SLOT_DIREITA) game->controles.tecla_direita = tecla;
                else if (game->slot_sendo_remapeado == SLOT_ATIRAR) game->controles.tecla_atirar = tecla;
                else if (game->slot_sendo_remapeado == SLOT_PEGAR) game->controles.tecla_pegar = tecla;
                else if (game->slot_sendo_remapeado == SLOT_SOLTAR) game->controles.tecla_soltar = tecla;
                else if (game->slot_sendo_remapeado == SLOT_ENTRAR) game->controles.tecla_entrar = tecla;
                game->slot_sendo_remapeado = -1;
            }
            else if (game->estado_jogo == ESTADO_MENU_PRINCIPAL) {
                bool save_existe = false;
                FILE *f_nav = fopen(caminho_arquivo_save(), "rb");
                if (f_nav) { save_existe = true; fclose(f_nav); }

                if (evento.keyboard.keycode == ALLEGRO_KEY_DOWN || evento.keyboard.keycode == ALLEGRO_KEY_S) {
                    game->opcao_menu = (game->opcao_menu + 1) % 5;
                    if (game->opcao_menu == 1 && !save_existe) {
                        game->opcao_menu = 2;
                    }
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_UP || evento.keyboard.keycode == ALLEGRO_KEY_W) {
                    game->opcao_menu = (game->opcao_menu - 1 + 5) % 5;
                    if (game->opcao_menu == 1 && !save_existe) {
                        game->opcao_menu = 0;
                    }
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER || evento.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                    if (game->opcao_menu == 0) {
                        FILE *f = fopen(caminho_arquivo_save(), "r");
                        if (f) {
                            fclose(f);
                            game->estado_jogo = ESTADO_CONFIRMAR_NOVO_JOGO;
                            game->opcao_confirma = 1;
                        } else {
                            strcpy(game->nome_jogador, "");
                            game->estado_jogo = ESTADO_DIGITAR_NOME;
                        }
                    } else if (game->opcao_menu == 1) {
                        FILE *f_chk = fopen(caminho_arquivo_save(), "rb");
                        if (f_chk) {
                            fclose(f_chk);
                            configurar_itens_mapa_padrao(game);
                            game->puzzle_eletrica_resolvido = false;
                            game->terminal_sala9_aberto = false;
                            game->mapa_estacao_aberto = false;
                            game->tablet_deposito_aberto = false;
                            game->terminal_central_aberto = false;
                            game->protocolo_cancelado = false;
                            game->tentativas_cancelar_negado = 0;
                            game->terminal_central_negado_timer = -1.0f;
                            sortear_e_configurar_inimigo_eletrica(&game->inimigo_eletrica);
                            sortear_e_configurar_inimigo_escadaria5(&game->inimigo_escadaria5);
                            if (!game->capsula_deposito.ativo || game->capsula_deposito.numero_atomico <= 0) {
                                sortear_e_configurar_capsula_deposito(&game->capsula_deposito);
                            }
                            if (!game->inimigo_lab_liquido.ativo || game->inimigo_lab_liquido.numero_atomico <= 0) {
                                sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_liquido, LAB_LIQUIDO_SALA_ID,
                                                                         "Liquido", LAB_LIQUIDO_SPAWN_X, LAB_LIQUIDO_SPAWN_Y, false);
                            }
                            if (!game->inimigo_lab_gasoso.ativo || game->inimigo_lab_gasoso.numero_atomico <= 0) {
                                sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_gasoso, LAB_GASOSO_SALA_ID,
                                                                         "Gas", LAB_GASOSO_SPAWN_X, LAB_GASOSO_SPAWN_Y, true);
                            }
                            if (!neutronio_vivo_no_lab_solidos(game)) {
                                sortear_e_configurar_inimigo_lab_solidos(&game->inimigo_lab_solidos);
                            }
                                if (!game->inimigo_ala_medica.ativo || game->inimigo_ala_medica.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_ala_medica(&game->inimigo_ala_medica);
                                }
                                if (!game->inimigo_banheiro.ativo || game->inimigo_banheiro.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_banheiro(&game->inimigo_banheiro);
                                    game->inimigo_banheiro.bateria_acoplada = -1;
                                }
                            if (!game->inimigo_estufa.ativo || game->inimigo_estufa.numero_atomico <= 0) {
                                sortear_e_configurar_inimigo_estufa(&game->inimigo_estufa);
                            }
                            if (!game->inimigo_refratario_central.ativo || game->inimigo_refratario_central.numero_atomico <= 0) {
                                sortear_e_configurar_inimigo_refratario_central(&game->inimigo_refratario_central);
                            }
                            resetar_gangorra_maquina_refri(game);
                            printf("[SCAN-DBG] CONTINUAR (teclado) antes: global=%d run=%d novo=%d\n",
                                   scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                                   scan_dbg_conta(game->novo_na_tabela));
                            if (carregar_jogo(game->nome_jogador, &game->sala_atual, &game->faxineiro,
                                              &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                              game->refis_agua, game->baterias, game->kit_medico,
                                              &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                              &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                              &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                              &game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run)) {
                                normalizar_consumiveis_carregados(game);
                                garantir_background_sala(game, game->sala_atual);
                                restaurar_estado_sala19(game);
                                printf("[SCAN-DBG] CONTINUAR (teclado) depois: global=%d run=%d novo=%d\n",
                                       scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                                       scan_dbg_conta(game->novo_na_tabela));
                                game->soprador.ativo = false;
                                game->faxineiro.ima_ativo = false;
                                game->alpha_game_over = 0.0f;
                                game->opcao_game_over = 0;
                                game->estado_fade = 0;
                                game->alpha_fade = 0;
                                game->input = (Input){0.0f, false, false, false, false, false, false, false};
                                game->modo_contexto = CONTEXTO_NENHUM;
                                game->timer_bloqueio_contexto = 0.0f;
                                game->progresso_zoom_contexto = 0.0f;
                                game->texto_fala_faxineiro[0] = '\0';
                                game->intro_fala_etapa = 0;
                                game->intro_fala_timer = 0.0f;
                                game->sala1_tutorial_feito = game->faxineiro.tutorial_sala1_feito;
                                game->tutorial_ima_feito = game->faxineiro.tutorial_ima_feito;
                                game->colisoes_preso_escadaria5 = 0;
                                game->estado_jogo = ESTADO_JOGANDO;
                                /* Normaliza o save para a versao atual (v6) apos continuar,
                                   garantindo que o historico do scanner tenha o bloco final
                                   e que scans futuros persistam imediatamente. */
                                game->tempo_run_segundos = carregar_tempo_run();
                                game->run_timer_ativo = true;
                                salvar_estado_atual(game);
                            }
                        }
                    } else if (game->opcao_menu == 2) {
                        printf("[SCAN-DBG] ABRIR TABELA (teclado): global=%d run=%d novo=%d\n",
                               scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                               scan_dbg_conta(game->novo_na_tabela));
                        game->elemento_tabela_selecionado = tabela_periodica_primeiro_descoberto(game->descoberto_global);
                        game->timer_anim_tabela = 0;
                        game->frame_anim_tabela = 0;
                        game->mostrar_botao_reset_tabela = false;
                        game->estado_jogo = MENU_TABELA_PERIODICA;
                    } else if (game->opcao_menu == 3) {
                        game->estado_jogo = ESTADO_RECORDES;
                    } else if (game->opcao_menu == 4) {
                        game->estado_jogo = ESTADO_CONFIGURACOES;
                        game->opcao_config = 0;
                    }
                }
            }
            else if (game->estado_jogo == MENU_TABELA_PERIODICA) {
                ALLEGRO_KEYBOARD_STATE kbd;
                al_get_keyboard_state(&kbd);
                if (al_key_down(&kbd, ALLEGRO_KEY_F3) && al_key_down(&kbd, ALLEGRO_KEY_B)) {
                    game->mostrar_botao_reset_tabela = true;
                }

                if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE || evento.keyboard.keycode == ALLEGRO_KEY_BACKSPACE) {
                    game->mostrar_botao_reset_tabela = false;
                    memset(game->novo_na_tabela, 0, sizeof(game->novo_na_tabela));
                    salvar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
                    atualizar_scan_no_save(game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                } else if (evento.keyboard.keycode == ALLEGRO_KEY_W || evento.keyboard.keycode == ALLEGRO_KEY_UP) {
                    game->elemento_tabela_selecionado = tabela_periodica_navegar(game->elemento_tabela_selecionado, 0, -1);
                } else if (evento.keyboard.keycode == ALLEGRO_KEY_S || evento.keyboard.keycode == ALLEGRO_KEY_DOWN) {
                    game->elemento_tabela_selecionado = tabela_periodica_navegar(game->elemento_tabela_selecionado, 0, 1);
                } else if (evento.keyboard.keycode == ALLEGRO_KEY_A || evento.keyboard.keycode == ALLEGRO_KEY_LEFT) {
                    game->elemento_tabela_selecionado = tabela_periodica_navegar(game->elemento_tabela_selecionado, -1, 0);
                } else if (evento.keyboard.keycode == ALLEGRO_KEY_D || evento.keyboard.keycode == ALLEGRO_KEY_RIGHT) {
                    game->elemento_tabela_selecionado = tabela_periodica_navegar(game->elemento_tabela_selecionado, 1, 0);
                }
            }
            else if (game->estado_jogo == ESTADO_CONFIRMAR_NOVO_JOGO) {
                if (evento.keyboard.keycode == ALLEGRO_KEY_LEFT || evento.keyboard.keycode == ALLEGRO_KEY_RIGHT ||
                    evento.keyboard.keycode == ALLEGRO_KEY_A || evento.keyboard.keycode == ALLEGRO_KEY_D) {
                    game->opcao_confirma = 1 - game->opcao_confirma;
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER || evento.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                    if (game->opcao_confirma == 0) {
                        strcpy(game->nome_jogador, "");
                        game->estado_jogo = ESTADO_DIGITAR_NOME;
                    } else {
                        game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                    }
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                }
            }
            else if (game->estado_jogo == ESTADO_RECORDES) {
                if (evento.keyboard.keycode == ALLEGRO_KEY_B && combo_f3_b_pressionado()) {
                    game->mostrar_hitbox = !game->mostrar_hitbox;
                } else if (game->mostrar_hitbox && (evento.keyboard.keycode == ALLEGRO_KEY_R || evento.keyboard.keycode == ALLEGRO_KEY_DELETE)) {
                    resetar_recordes();
                } else if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE || evento.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                }
            }
            else if (game->estado_jogo == ESTADO_CONFIGURACOES) {
                if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_DOWN || evento.keyboard.keycode == ALLEGRO_KEY_S) {
                    game->opcao_config = (game->opcao_config + 1) % (TOTAL_SLOTS + 2);
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_UP || evento.keyboard.keycode == ALLEGRO_KEY_W) {
                    game->opcao_config = (game->opcao_config - 1 + (TOTAL_SLOTS + 2)) % (TOTAL_SLOTS + 2);
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER || evento.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                    if (game->opcao_config < TOTAL_SLOTS) {
                        game->slot_sendo_remapeado = game->opcao_config;
                    } else if (game->opcao_config == TOTAL_SLOTS) {
                        carregar_controles_padrao(&game->controles);
                    } else if (game->opcao_config == TOTAL_SLOTS + 1) {
                        game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_VITORIA) {
                if (evento.keyboard.keycode == ALLEGRO_KEY_DOWN || evento.keyboard.keycode == ALLEGRO_KEY_S ||
                    evento.keyboard.keycode == ALLEGRO_KEY_UP || evento.keyboard.keycode == ALLEGRO_KEY_W) {
                    game->opcao_vitoria = 1 - game->opcao_vitoria;
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER || evento.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                    if (game->opcao_vitoria == 0) {
                        reiniciar_campanha(game);
                    } else {
                        remove(caminho_arquivo_save());
                        apagar_estado_sala19();
                        game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                        game->opcao_menu = 0;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_JOGANDO) {
                if (game->faxineiro.morreu) {
                    if (evento.keyboard.keycode == ALLEGRO_KEY_DOWN || evento.keyboard.keycode == ALLEGRO_KEY_S ||
                        evento.keyboard.keycode == ALLEGRO_KEY_UP || evento.keyboard.keycode == ALLEGRO_KEY_W) {
                        game->opcao_game_over = 1 - game->opcao_game_over;
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER || evento.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                        if (game->opcao_game_over == 0) {
                            reiniciar_campanha(game);
                        } else {
                            remove(caminho_arquivo_save());
                            apagar_estado_sala19();
                            game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                            game->opcao_menu = 0;
                        }
                    }
                } else if (game->jogador_na_nave) {
                    if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        sair_da_nave(game);
                    } else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                        tentar_decolar(game);
                    }
                } else {
                    if (evento.keyboard.keycode == ALLEGRO_KEY_E && jogador_perto_da_nave(game)) {
                        embarcar_na_nave(game);
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        if (!game->esc_bloqueado_pos_cutscene) {
                            if (game->terminal_sala9_aberto || game->mapa_estacao_aberto || game->tablet_deposito_aberto || game->terminal_central_aberto) {
                                game->terminal_sala9_aberto = false;
                                game->mapa_estacao_aberto = false;
                                game->tablet_deposito_aberto = false;
                                game->terminal_central_aberto = false;
                            } else {
                                salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                                            &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                            game->refis_agua, game->baterias, game->kit_medico,
                                            &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                            &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                            &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                            game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                                salvar_estado_sala19(game);
                                game->estado_jogo = ESTADO_PAUSADO;
                                game->opcao_pause = 0;
                            }
                        }
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_F3) game->input.f3_pressionado = true;
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_B && combo_f3_b_pressionado()) {
                        if (game->sala_atual == LIMPEZA_SALA_ID) configurar_porta_debug_hall2(game, true);
                        game->mostrar_hitbox = !game->mostrar_hitbox;
                    }
                    else if (game->modo_contexto != CONTEXTO_NENHUM) {
                        if (game->timer_bloqueio_contexto >= CONTEXTO_TEMPO_BLOQUEIO_INPUT) {
                            if (game->modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN) {
                                if (evento.keyboard.keycode == ALLEGRO_KEY_T) {
                                    if (game->modo_scanner != SCANNER_ESCANEANDO) {
                                        game->faxineiro.possui_scanner = true;
                                        game->faxineiro.scanner_ativo = true;
                                        game->modo_scanner = SCANNER_ESCANEANDO;
                                        game->elemento_foco_id = (game->anomalia.numero_atomico > 0) ? game->anomalia.numero_atomico : 1;
                                        game->tempo_scan = 3.0f;
                                        resetar_timer_inatividade_scanner(game);
                                        game->alvo_zoom_contexto = ZOOM_ALVO_INIMIGO;
                                        game->timer_bloqueio_contexto = 0.0f;
                                    }
                                }
                            } else if (game->modo_contexto == CONTEXTO_SCAN_ZOOM) {
                                // Durante o scan com pausa e zoom, aguarda a conclusão do scan de 3.0s
                            } else {
                                int k = evento.keyboard.keycode;
                                bool acao_dispensa =
                                    (k == game->controles.tecla_pular) ||
                                    (k == game->controles.tecla_esquerda) ||
                                    (k == game->controles.tecla_direita) ||
                                    (k == game->controles.tecla_atirar) ||
                                    (k == game->controles.tecla_pegar) ||
                                    (k == game->controles.tecla_soltar) ||
                                    (k == game->controles.tecla_entrar) ||
                                    (k == ALLEGRO_KEY_W) || (k == ALLEGRO_KEY_A) ||
                                    (k == ALLEGRO_KEY_S) || (k == ALLEGRO_KEY_D) ||
                                    (k == ALLEGRO_KEY_LEFT) || (k == ALLEGRO_KEY_RIGHT) ||
                                    (k == ALLEGRO_KEY_UP) || (k == ALLEGRO_KEY_DOWN) ||
                                    (k == ALLEGRO_KEY_SPACE) || (k == ALLEGRO_KEY_1) ||
                                    (k == ALLEGRO_KEY_2) || (k == ALLEGRO_KEY_3);
                                if (acao_dispensa) {
                                    game->modo_contexto = CONTEXTO_NENHUM;
                                    game->timer_bloqueio_contexto = 0.0f;
                                    if (k == game->controles.tecla_pular) game->input.pulo = true;
                                    else if (k == game->controles.tecla_esquerda) game->input.eixo_x = -1.0f;
                                    else if (k == game->controles.tecla_direita) game->input.eixo_x = 1.0f;
                                    else if (k == game->controles.tecla_pegar) game->input.acao_pegar = true;
                                    else if (k == game->controles.tecla_soltar) game->input.acao_soltar = true;
                                    else if (k == game->controles.tecla_entrar || k == ALLEGRO_KEY_W) game->input.acao_entrar = true;
                                    else if (k == ALLEGRO_KEY_S) game->input.acao_descer = true;
                                    else if (k == ALLEGRO_KEY_1) {
                                        if (game->faxineiro.arma_slot_1 != ARMA_NENHUMA) {
                                            game->faxineiro.arma_equipada = game->faxineiro.arma_slot_1;
                                        }
                                    }
                                    else if (k == ALLEGRO_KEY_2) {
                                        if (game->faxineiro.arma_slot_2 != ARMA_NENHUMA) {
                                            game->faxineiro.arma_equipada = game->faxineiro.arma_slot_2;
                                        }
                                    }
                                    else if (k == ALLEGRO_KEY_3) {
                                        if (game->faxineiro.arma_slot_3 != ARMA_NENHUMA) {
                                            game->faxineiro.arma_equipada = game->faxineiro.arma_slot_3;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    else if (evento.keyboard.keycode == game->controles.tecla_pular) game->input.pulo = true;
                    else if (evento.keyboard.keycode == game->controles.tecla_esquerda) game->input.eixo_x = -1.0;
                    else if (evento.keyboard.keycode == game->controles.tecla_direita) game->input.eixo_x =  1.0;
                    else if (evento.keyboard.keycode == game->controles.tecla_pegar && !game->terminal_central_aberto) {
                        if (game->sala_atual == CENTRAL_SALA_ID && !game->faxineiro.morreu &&
                            fabsf(game->faxineiro.x - TERMINAL_CENTRAL_X) <= TERMINAL_CENTRAL_RAIO_ACAO &&
                            !game->terminal_sala9_aberto && !game->tablet_deposito_aberto && !game->mapa_estacao_aberto) {
                            game->terminal_central_aberto = true;
                        } else {
                            game->input.acao_pegar = true;
                        }
                    }
                    else if (evento.keyboard.keycode == game->controles.tecla_soltar) game->input.acao_soltar = true;
                    else if (evento.keyboard.keycode == game->controles.tecla_entrar || evento.keyboard.keycode == ALLEGRO_KEY_W) game->input.acao_entrar = true;
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_S) game->input.acao_descer = true;
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_1) {
                        if (game->faxineiro.arma_slot_1 != ARMA_NENHUMA) {
                            game->faxineiro.arma_equipada = game->faxineiro.arma_slot_1;
                        }
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_2) {
                        if (game->faxineiro.arma_slot_2 != ARMA_NENHUMA) {
                            game->faxineiro.arma_equipada = game->faxineiro.arma_slot_2;
                        }
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_3) {
                        if (game->faxineiro.arma_slot_3 != ARMA_NENHUMA) {
                            game->faxineiro.arma_equipada = game->faxineiro.arma_slot_3;
                        }
                    }
                    else if (evento.keyboard.keycode == ALLEGRO_KEY_T) {
                        game->faxineiro.possui_scanner = true;
                        game->faxineiro.scanner_ativo = !game->faxineiro.scanner_ativo;
                        if (game->faxineiro.scanner_ativo) {
                            resetar_timer_inatividade_scanner(game);
                            bool tem_inimigo_desconhecido = false;
                            int inimigo_id = -1;
                            Inimigo *inimigo_sala = obter_inimigo_da_sala(game, game->sala_atual);
                            if (inimigo_sala->ativo && inimigo_sala->sala_origem == game->sala_atual &&
                                scanner_id_valido(inimigo_sala->numero_atomico)) {
                                inimigo_id = inimigo_sala->numero_atomico;
                                if (!game->descoberto_run[inimigo_id]) {
                                    tem_inimigo_desconhecido = true;
                                }
                            }
                            if (tem_inimigo_desconhecido) {
                                printf("[SCAN-DBG] SCANNER T: auto-scan Z=%d global=%d run=%d novo=%d\n",
                                       inimigo_id, scan_dbg_conta(game->descoberto_global),
                                       scan_dbg_conta(game->descoberto_run), scan_dbg_conta(game->novo_na_tabela));
                                game->modo_scanner = SCANNER_ESCANEANDO;
                                game->elemento_foco_id = inimigo_id;
                                game->tempo_scan = 3.0f;
                                game->modo_contexto = CONTEXTO_SCAN_ZOOM;
                                game->alvo_zoom_contexto = ZOOM_ALVO_INIMIGO;
                                game->timer_bloqueio_contexto = 0.0f;
                                limpar_inputs_contexto(game);
                            } else {
                                printf("[SCAN-DBG] SCANNER T: abrir MENU global=%d run=%d novo=%d\n",
                                       scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                                       scan_dbg_conta(game->novo_na_tabela));
                                game->modo_scanner = SCANNER_MENU;
                                game->tempo_scan = 0.0f;
                            }
                        } else {
                            fechar_scanner_limpo(game);
                        }
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_PAUSADO) {
                if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE || evento.keyboard.keycode == game->controles.tecla_pular) {
                    game->estado_jogo = ESTADO_JOGANDO;
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_DOWN || evento.keyboard.keycode == ALLEGRO_KEY_S) {
                    game->opcao_pause = (game->opcao_pause + 1) % 3;
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_UP || evento.keyboard.keycode == ALLEGRO_KEY_W) {
                    game->opcao_pause = (game->opcao_pause - 1 + 3) % 3;
                }
                else if (evento.keyboard.keycode == ALLEGRO_KEY_ENTER || evento.keyboard.keycode == ALLEGRO_KEY_SPACE) {
                    if (game->opcao_pause == 0) {
                        game->estado_jogo = ESTADO_JOGANDO;
                    } else if (game->opcao_pause == 1) {
                        salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                                    &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                    game->refis_agua, game->baterias, game->kit_medico,
                                    &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                    &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                    &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                    game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                        salvar_estado_sala19(game);
                        game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                    } else if (game->opcao_pause == 2) {
                        salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                                    &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                    game->refis_agua, game->baterias, game->kit_medico,
                                    &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                    &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                    &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                    game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                        salvar_estado_sala19(game);
                        game->rodando = false;
                    }
                }
            }
            game->redesenhar = true;
        }
        else if (evento.type == ALLEGRO_EVENT_KEY_UP) {
            if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                game->esc_bloqueado_pos_cutscene = false;
            }
            if (game->estado_jogo == ESTADO_JOGANDO) {
                if (evento.keyboard.keycode == game->controles.tecla_pular) game->input.pulo = false;
                else if (evento.keyboard.keycode == game->controles.tecla_esquerda && game->input.eixo_x < 0) game->input.eixo_x = 0.0;
                else if (evento.keyboard.keycode == game->controles.tecla_direita && game->input.eixo_x > 0) game->input.eixo_x = 0.0;
                else if (evento.keyboard.keycode == game->controles.tecla_pegar) game->input.acao_pegar = false;
                else if (evento.keyboard.keycode == game->controles.tecla_soltar) game->input.acao_soltar = false;
                else if (evento.keyboard.keycode == game->controles.tecla_entrar || evento.keyboard.keycode == ALLEGRO_KEY_W) game->input.acao_entrar = false;
                else if (evento.keyboard.keycode == ALLEGRO_KEY_F3) game->input.f3_pressionado = false;
                else if (evento.keyboard.keycode == ALLEGRO_KEY_S) game->input.acao_descer = false;
            }
        }
        else if (evento.type == ALLEGRO_EVENT_MOUSE_AXES) {
            if (game->estado_jogo == ESTADO_JOGANDO && game->terminal_central_aberto && game->sala_atual == CENTRAL_SALA_ID && evento.mouse.dz != 0) {
                if (evento.mouse.dz > 0) game->terminal_central_scroll -= 2;
                else if (evento.mouse.dz < 0) game->terminal_central_scroll += 2;
                if (game->terminal_central_scroll < 0) game->terminal_central_scroll = 0;
                game->redesenhar = true;
            } else if (game->estado_jogo == ESTADO_JOGANDO && !game->faxineiro.morreu && evento.mouse.dz != 0) {
                bool pode_trocar_arma = true;
                if (game->modo_contexto != CONTEXTO_NENHUM) {
                    if (game->timer_bloqueio_contexto < CONTEXTO_TEMPO_BLOQUEIO_INPUT ||
                        game->modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN ||
                        game->modo_contexto == CONTEXTO_SCAN_ZOOM) {
                        pode_trocar_arma = false;
                    } else {
                        game->modo_contexto = CONTEXTO_NENHUM;
                        game->timer_bloqueio_contexto = 0.0f;
                    }
                }
                if (pode_trocar_arma) {
                    alternar_arma_por_scroll(&game->faxineiro, (evento.mouse.dz > 0) ? -1 : 1);
                }
            }

            float mapa_mouse_x = evento.mouse.x * ((float)LARGURA_MAPA / LARGURA_JANELA);
            float mapa_mouse_y = evento.mouse.y * ((float)ALTURA_MAPA / ALTURA_JANELA);
            bool sobre_elemento = false;

            if (game->estado_jogo == ESTADO_JOGANDO && game->faxineiro.morreu) {
                for (int i = 0; i < 2; i++) {
                    float btn_y1 = 140.0f + (i * 32.0f);
                    float btn_y2 = btn_y1 + 22.0f;
                    if (mapa_mouse_x >= 160.0f && mapa_mouse_x <= 320.0f &&
                        mapa_mouse_y >= btn_y1 && mapa_mouse_y <= btn_y2) {
                        game->opcao_game_over = i;
                        sobre_elemento = true;
                        break;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_MENU_PRINCIPAL) {
                bool save_existe = false;
                FILE *f_hover = fopen(caminho_arquivo_save(), "rb");
                if (f_hover) { save_existe = true; fclose(f_hover); }
                for (int i = 0; i < 5; i++) {
                    if (i == 1 && !save_existe) continue;
                    float item_y = 90 + (i * 25);
                    if (mapa_mouse_x >= 100 && mapa_mouse_x <= 380 && mapa_mouse_y >= item_y && mapa_mouse_y <= item_y + 20) {
                        game->opcao_menu = i;
                        sobre_elemento = true;
                        break;
                    }
                }
            }
            else if (game->estado_jogo == MENU_TABELA_PERIODICA) {
                if (tabela_periodica_clique_voltar(mapa_mouse_x, mapa_mouse_y) ||
                    tabela_periodica_clique_reset(mapa_mouse_x, mapa_mouse_y, game->mostrar_botao_reset_tabela) ||
                    tabela_periodica_obter_elemento_clicado(mapa_mouse_x, mapa_mouse_y) >= 0) {
                    sobre_elemento = true;
                }
            }
            else if (game->estado_jogo == ESTADO_CONFIRMAR_NOVO_JOGO) {
                if (mapa_mouse_y >= 150 && mapa_mouse_y <= 175) {
                    if (mapa_mouse_x >= 160 && mapa_mouse_x <= 220) { game->opcao_confirma = 0; sobre_elemento = true; }
                    else if (mapa_mouse_x >= 260 && mapa_mouse_x <= 320) { game->opcao_confirma = 1; sobre_elemento = true; }
                }
            }
            else if (game->estado_jogo == ESTADO_CONFIGURACOES) {
                for (int i = 0; i < TOTAL_SLOTS + 2; i++) {
                    float item_y = 50 + (i * 22) + (i >= TOTAL_SLOTS ? 10 : 0);
                    if (i == TOTAL_SLOTS + 1) item_y += 10;
                    if (mapa_mouse_x >= 100 && mapa_mouse_x <= 380 && mapa_mouse_y >= item_y && mapa_mouse_y <= item_y + 20) {
                        game->opcao_config = i;
                        sobre_elemento = true;
                        break;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_PAUSADO) {
                for (int i = 0; i < 3; i++) {
                    float item_y = 110 + (i * 25);
                    if (mapa_mouse_x >= 100 && mapa_mouse_x <= 380 && mapa_mouse_y >= item_y && mapa_mouse_y <= item_y + 20) {
                        game->opcao_pause = i;
                        sobre_elemento = true;
                        break;
                    }
                }
            }

            if (game->estado_jogo == ESTADO_JOGANDO && game->modo_scanner != SCANNER_FECHADO && !game->faxineiro.morreu) {
                if (scanner_clique_botao_fechar(mapa_mouse_x, mapa_mouse_y)) {
                    sobre_elemento = true;
                } else if ((game->modo_scanner == SCANNER_ESCANEANDO || game->modo_scanner == SCANNER_DETALHES) &&
                           scanner_clique_botao_voltar(mapa_mouse_x, mapa_mouse_y)) {
                    sobre_elemento = true;
                } else if (game->modo_scanner == SCANNER_MENU &&
                           scanner_obter_item_clicado_menu(mapa_mouse_x, mapa_mouse_y, game->descoberto_run) > 0) {
                    sobre_elemento = true;
                }
            }

            if (sobre_elemento) {
                al_set_system_mouse_cursor(game->tela, ALLEGRO_SYSTEM_MOUSE_CURSOR_LINK);
            } else {
                al_set_system_mouse_cursor(game->tela, ALLEGRO_SYSTEM_MOUSE_CURSOR_DEFAULT);
            }
            game->redesenhar = true;
        }
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
            float mapa_mouse_x = evento.mouse.x * ((float)LARGURA_MAPA / LARGURA_JANELA);
            float mapa_mouse_y = evento.mouse.y * ((float)ALTURA_MAPA / ALTURA_JANELA);

            if (game->estado_jogo == ESTADO_VITORIA && evento.mouse.button == 1) {
                for (int i = 0; i < 2; i++) {
                    float btn_y1 = 140.0f + (i * 32.0f);
                    float btn_y2 = btn_y1 + 22.0f;
                    if (mapa_mouse_x >= 160.0f && mapa_mouse_x <= 320.0f &&
                        mapa_mouse_y >= btn_y1 && mapa_mouse_y <= btn_y2) {
                        game->opcao_vitoria = i;
                        if (i == 0) {
                            reiniciar_campanha(game);
                        } else {
                            remove(caminho_arquivo_save());
                            apagar_estado_sala19();
                            game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                            game->opcao_menu = 0;
                        }
                        break;
                    }
                }
            }
            if (game->estado_jogo == ESTADO_JOGANDO && evento.mouse.button == 1) {
                if (game->faxineiro.morreu) {
                    for (int i = 0; i < 2; i++) {
                        float btn_y1 = 140.0f + (i * 32.0f);
                        float btn_y2 = btn_y1 + 22.0f;
                        if (mapa_mouse_x >= 160.0f && mapa_mouse_x <= 320.0f &&
                            mapa_mouse_y >= btn_y1 && mapa_mouse_y <= btn_y2) {
                            game->opcao_game_over = i;
                            if (i == 0) {
                                reiniciar_campanha(game);
                            } else {
                                remove(caminho_arquivo_save());
                                game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                                game->opcao_menu = 0;
                            }
                            break;
                        }
                    }
                } else {
                    bool pode_clicar = true;
                    if (game->modo_contexto != CONTEXTO_NENHUM) {
                        if (game->timer_bloqueio_contexto < CONTEXTO_TEMPO_BLOQUEIO_INPUT ||
                            game->modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN ||
                            game->modo_contexto == CONTEXTO_SCAN_ZOOM) {
                            pode_clicar = false;
                        } else {
                            game->modo_contexto = CONTEXTO_NENHUM;
                            game->timer_bloqueio_contexto = 0.0f;
                        }
                    }
                    if (pode_clicar) {
                        bool clique_no_scanner = false;
                        bool clique_no_terminal_central = false;
                        if (game->terminal_central_aberto && game->sala_atual == CENTRAL_SALA_ID) {
                            float sb_x1 = TERMINAL_CENTRAL_SPLIT_X - 6.0f - TERMINAL_CENTRAL_SCROLLBAR_W;
                            float sb_x2 = TERMINAL_CENTRAL_SPLIT_X - 6.0f;
                            float chat_top = TERMINAL_CENTRAL_MODAL_Y1 + 22.0f;
                            float chat_bottom = TERMINAL_CENTRAL_INPUT_Y1 - 6.0f;
                            if (mapa_mouse_x >= TERMINAL_CENTRAL_BTN_X1 && mapa_mouse_x <= TERMINAL_CENTRAL_BTN_X2 &&
                                mapa_mouse_y >= TERMINAL_CENTRAL_BTN_Y1 && mapa_mouse_y <= TERMINAL_CENTRAL_BTN_Y2) {
                                if (game->protocolo_cancelado) {
                                    /* ja cancelado */
                                } else if (neutronio_vivo_no_lab_solidos(game)) {
                                    if (game->tentativas_cancelar_negado < 3) {
                                        game->tentativas_cancelar_negado++;
                                    }
                                    game->terminal_central_negado_timer = 0.0f;
                                } else {
                                    game->protocolo_cancelado = true;
                                    game->tentativas_cancelar_negado = 0;
                                    game->terminal_central_negado_timer = -1.0f;
                                }
                                clique_no_terminal_central = true;
                            } else if (mapa_mouse_x >= sb_x1 && mapa_mouse_x <= sb_x2 &&
                                       mapa_mouse_y >= chat_top && mapa_mouse_y <= chat_bottom) {
                                float ratio = (mapa_mouse_y - chat_top) / (chat_bottom - chat_top);
                                if (ratio < 0.0f) ratio = 0.0f;
                                if (ratio > 1.0f) ratio = 1.0f;
                                game->terminal_central_scroll = (int)(ratio * TERMINAL_CENTRAL_MAX_LINHAS);
                                clique_no_terminal_central = true;
                            } else if (mapa_mouse_x >= TERMINAL_CENTRAL_MODAL_X1 && mapa_mouse_x <= TERMINAL_CENTRAL_MODAL_X2 &&
                                       mapa_mouse_y >= TERMINAL_CENTRAL_MODAL_Y1 && mapa_mouse_y <= TERMINAL_CENTRAL_MODAL_Y2) {
                                clique_no_terminal_central = true; /* consome clique dentro do modal */
                            }
                        }
                        if (!clique_no_terminal_central && game->modo_scanner != SCANNER_FECHADO) {
                            clique_no_scanner = scanner_processar_clique_mouse(
                                &game->modo_scanner, &game->faxineiro.scanner_ativo,
                                &game->elemento_foco_id, game->descoberto_run,
                                mapa_mouse_x, mapa_mouse_y
                            );
                            if (clique_no_scanner) {
                                if (game->modo_scanner == SCANNER_FECHADO) {
                                    fechar_scanner_limpo(game);
                                } else {
                                    resetar_timer_inatividade_scanner(game);
                                }
                            }
                        }
                        if (!clique_no_scanner && !clique_no_terminal_central) {
                            game->input.atirando = true;
                        }
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_MENU_PRINCIPAL && evento.mouse.button == 1) {
                bool save_existe = false;
                FILE *f_click = fopen(caminho_arquivo_save(), "rb");
                if (f_click) { save_existe = true; fclose(f_click); }
                for (int i = 0; i < 5; i++) {
                    if (i == 1 && !save_existe) continue;
                    float item_y = 90 + (i * 25);
                    if (mapa_mouse_x >= 100 && mapa_mouse_x <= 380 && mapa_mouse_y >= item_y && mapa_mouse_y <= item_y + 20) {
                        game->opcao_menu = i;
                        if (game->opcao_menu == 0) {
                            FILE *f = fopen(caminho_arquivo_save(), "r");
                            if (f) {
                                fclose(f);
                                game->estado_jogo = ESTADO_CONFIRMAR_NOVO_JOGO;
                                game->opcao_confirma = 1;
                            } else {
                                strcpy(game->nome_jogador, "");
                                game->estado_jogo = ESTADO_DIGITAR_NOME;
                            }
                        } else if (game->opcao_menu == 1) {
                            FILE *f_chk = fopen(caminho_arquivo_save(), "rb");
                            if (f_chk) {
                                fclose(f_chk);
                                configurar_itens_mapa_padrao(game);
                                game->puzzle_eletrica_resolvido = false;
                                game->terminal_sala9_aberto = false;
                                game->mapa_estacao_aberto = false;
                                game->tablet_deposito_aberto = false;
                                game->terminal_central_aberto = false;
                                game->protocolo_cancelado = false;
                                game->tentativas_cancelar_negado = 0;
                                sortear_e_configurar_inimigo_eletrica(&game->inimigo_eletrica);
                                sortear_e_configurar_inimigo_escadaria5(&game->inimigo_escadaria5);
                                if (!game->capsula_deposito.ativo || game->capsula_deposito.numero_atomico <= 0) {
                                    sortear_e_configurar_capsula_deposito(&game->capsula_deposito);
                                }
                                if (!game->inimigo_lab_liquido.ativo || game->inimigo_lab_liquido.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_liquido, LAB_LIQUIDO_SALA_ID,
                                                                             "Liquido", LAB_LIQUIDO_SPAWN_X, LAB_LIQUIDO_SPAWN_Y, false);
                                }
                                if (!game->inimigo_lab_gasoso.ativo || game->inimigo_lab_gasoso.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_laboratorio(&game->inimigo_lab_gasoso, LAB_GASOSO_SALA_ID,
                                                                             "Gas", LAB_GASOSO_SPAWN_X, LAB_GASOSO_SPAWN_Y, true);
                                }
                                if (!neutronio_vivo_no_lab_solidos(game)) {
                                    sortear_e_configurar_inimigo_lab_solidos(&game->inimigo_lab_solidos);
                                }
                                if (!game->inimigo_ala_medica.ativo || game->inimigo_ala_medica.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_ala_medica(&game->inimigo_ala_medica);
                                }
                                if (!game->inimigo_banheiro.ativo || game->inimigo_banheiro.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_banheiro(&game->inimigo_banheiro);
                                    game->inimigo_banheiro.bateria_acoplada = -1;
                                }
                                if (!game->inimigo_estufa.ativo || game->inimigo_estufa.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_estufa(&game->inimigo_estufa);
                                }
                                if (!game->inimigo_refratario_central.ativo || game->inimigo_refratario_central.numero_atomico <= 0) {
                                    sortear_e_configurar_inimigo_refratario_central(&game->inimigo_refratario_central);
                                }
                                resetar_gangorra_maquina_refri(game);
                                printf("[SCAN-DBG] CONTINUAR (mouse) antes: global=%d run=%d novo=%d\n",
                                       scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                                       scan_dbg_conta(game->novo_na_tabela));
                                if (carregar_jogo(game->nome_jogador, &game->sala_atual, &game->faxineiro,
                                                  &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                                  game->refis_agua, game->baterias, game->kit_medico,
                                                  &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                                  &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                                  &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                                  &game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run)) {
                                    normalizar_consumiveis_carregados(game);
                                    garantir_background_sala(game, game->sala_atual);
                                    restaurar_estado_sala19(game);
                                    printf("[SCAN-DBG] CONTINUAR (mouse) depois: global=%d run=%d novo=%d\n",
                                           scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                                           scan_dbg_conta(game->novo_na_tabela));
                                    game->soprador.ativo = false;
                                    game->faxineiro.ima_ativo = false;
                                    game->alpha_game_over = 0.0f;
                                    game->opcao_game_over = 0;
                                    game->estado_fade = 0;
                                    game->alpha_fade = 0;
                                    game->input = (Input){0.0f, false, false, false, false, false, false, false};
                                    game->modo_contexto = CONTEXTO_NENHUM;
                                    game->alvo_zoom_contexto = ZOOM_ALVO_NENHUM;
                                    game->timer_bloqueio_contexto = 0.0f;
                                    game->progresso_zoom_contexto = 0.0f;
                                    game->texto_fala_faxineiro[0] = '\0';
                                    game->intro_fala_etapa = 0;
                                    game->intro_fala_timer = 0.0f;
                                    game->sala1_tutorial_feito = game->faxineiro.tutorial_sala1_feito;
                                    game->tutorial_ima_feito = game->faxineiro.tutorial_ima_feito;
                                     game->colisoes_preso_escadaria5 = 0;
                                     game->estado_jogo = ESTADO_JOGANDO;
                                     /* Normaliza o save para v6 apos continuar (ver bloco principal). */
                                     game->run_timer_ativo = false;
    registrar_recorde(game->nome_jogador, game->tempo_run_segundos);
    salvar_estado_atual(game);
                                 }
                             }
                        } else if (game->opcao_menu == 2) {
                            printf("[SCAN-DBG] ABRIR TABELA (mouse): global=%d run=%d novo=%d\n",
                                   scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->descoberto_run),
                                   scan_dbg_conta(game->novo_na_tabela));
                            game->elemento_tabela_selecionado = tabela_periodica_primeiro_descoberto(game->descoberto_global);
                            game->timer_anim_tabela = 0;
                            game->frame_anim_tabela = 0;
                            game->mostrar_botao_reset_tabela = false;
                            game->estado_jogo = MENU_TABELA_PERIODICA;
                        } else if (game->opcao_menu == 3) {
                            game->estado_jogo = ESTADO_RECORDES;
                        } else if (game->opcao_menu == 4) {
                            game->estado_jogo = ESTADO_CONFIGURACOES;
                            game->opcao_config = 0;
                        }
                        break;
                    }
                }
            }
            else if (game->estado_jogo == MENU_TABELA_PERIODICA && evento.mouse.button == 1) {
                if (tabela_periodica_clique_voltar(mapa_mouse_x, mapa_mouse_y)) {
                    game->mostrar_botao_reset_tabela = false;
                    memset(game->novo_na_tabela, 0, sizeof(game->novo_na_tabela));
                    salvar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
                    atualizar_scan_no_save(game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                } else if (tabela_periodica_clique_reset(mapa_mouse_x, mapa_mouse_y, game->mostrar_botao_reset_tabela)) {
                    for (int i = 0; i <= MAX_ELEMENTOS; i++) {
                        game->descoberto_global[i] = false;
                        game->novo_na_tabela[i] = false;
                        game->descobridor_global[i][0] = '\0';
                        game->descoberto_run[i] = false;
                    }
                    resetar_aparicoes_tabela();
                    salvar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
                    atualizar_scan_no_save(game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                    game->elemento_tabela_selecionado = 1;
                    printf("[Tabela Periodica] Banco quimico e raridade de aparicoes resetados com sucesso!\n");
                } else {
                    int z_clicado = tabela_periodica_obter_elemento_clicado(mapa_mouse_x, mapa_mouse_y);
                    if (z_clicado >= 0 && z_clicado <= MAX_ELEMENTOS) {
                        game->elemento_tabela_selecionado = z_clicado;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_CONFIRMAR_NOVO_JOGO && evento.mouse.button == 1) {
                if (mapa_mouse_y >= 150 && mapa_mouse_y <= 175) {
                    if (mapa_mouse_x >= 160 && mapa_mouse_x <= 220) {
                        strcpy(game->nome_jogador, "");
                        game->estado_jogo = ESTADO_DIGITAR_NOME;
                    }
                    else if (mapa_mouse_x >= 260 && mapa_mouse_x <= 320) {
                        game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_RECORDES && evento.mouse.button == 1) {
                if (game->mostrar_hitbox &&
                    mapa_mouse_x >= 160.0f && mapa_mouse_x <= 320.0f &&
                    mapa_mouse_y >= 200.0f && mapa_mouse_y <= 222.0f) {
                    resetar_recordes();
                } else {
                    game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                }
            }
            else if (game->estado_jogo == ESTADO_CONFIGURACOES && evento.mouse.button == 1) {
                for (int i = 0; i < TOTAL_SLOTS + 2; i++) {
                    float item_y = 50 + (i * 22) + (i >= TOTAL_SLOTS ? 10 : 0);
                    if (i == TOTAL_SLOTS + 1) item_y += 10;
                    if (mapa_mouse_x >= 100 && mapa_mouse_x <= 380 && mapa_mouse_y >= item_y && mapa_mouse_y <= item_y + 20) {
                        game->opcao_config = i;
                        if (game->opcao_config < TOTAL_SLOTS) {
                            game->slot_sendo_remapeado = game->opcao_config;
                        } else if (game->opcao_config == TOTAL_SLOTS) {
                            carregar_controles_padrao(&game->controles);
                        } else if (game->opcao_config == TOTAL_SLOTS + 1) {
                            game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                        }
                        break;
                    }
                }
            }
            else if (game->estado_jogo == ESTADO_PAUSADO && evento.mouse.button == 1) {
                for (int i = 0; i < 3; i++) {
                    float item_y = 110 + (i * 25);
                    if (mapa_mouse_x >= 100 && mapa_mouse_x <= 380 && mapa_mouse_y >= item_y && mapa_mouse_y <= item_y + 20) {
                        game->opcao_pause = i;
                        if (game->opcao_pause == 0) {
                            game->estado_jogo = ESTADO_JOGANDO;
                        } else if (game->opcao_pause == 1) {
                            salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                                        &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                        game->refis_agua, game->baterias, game->kit_medico,
                                        &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                        &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                        &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                        game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                            salvar_estado_sala19(game);
                            game->estado_jogo = ESTADO_MENU_PRINCIPAL;
                        } else if (game->opcao_pause == 2) {
                            salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                                        &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                        game->refis_agua, game->baterias, game->kit_medico,
                                        &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                        &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                        &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                        game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                            salvar_estado_sala19(game);
                            game->rodando = false;
                        }
                        break;
                    }
                }
            }
            game->redesenhar = true;
        }
        else if (evento.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP) {
            if (game->estado_jogo == ESTADO_JOGANDO && evento.mouse.button == 1) game->input.atirando = false;
        }
        else if (evento.type == ALLEGRO_EVENT_TIMER) {
            game->redesenhar = true;

            if (game->estado_jogo != ESTADO_JOGANDO) {
                (void)rand();
            }

            if (game->estado_jogo == MENU_TABELA_PERIODICA) {
                ALLEGRO_KEYBOARD_STATE kbd;
                al_get_keyboard_state(&kbd);
                if (al_key_down(&kbd, ALLEGRO_KEY_F3) && al_key_down(&kbd, ALLEGRO_KEY_B)) {
                    game->mostrar_botao_reset_tabela = true;
                }

                game->timer_anim_tabela++;
                if (game->timer_anim_tabela >= 20) {
                    game->timer_anim_tabela = 0;
                    game->frame_anim_tabela = (game->frame_anim_tabela == 0) ? 1 : 0;
                }
            }
            else if (game->estado_jogo == ESTADO_CUTSCENE_ABERTURA) {
                atualizar_cutscene_abertura(game, 1.0f / (float)FPS);
            }
            else if (game->estado_jogo == ESTADO_CUTSCENE_FUGA) {
                atualizar_cutscene_fuga(game, 1.0f / (float)FPS);
            }
            else if (game->estado_jogo == ESTADO_VITORIA) {
                if (game->alpha_vitoria < 255.0f) {
                    game->alpha_vitoria += 255.0f / (0.8f * (float)FPS);
                    if (game->alpha_vitoria > 255.0f) game->alpha_vitoria = 255.0f;
                }
            }

            if (game->estado_jogo == ESTADO_JOGANDO) {
                if (game->run_timer_ativo && !game->faxineiro.morreu) {
                    game->tempo_run_segundos += 1.0f / (float)FPS;
                }
                if (game->sala_atual == EVACUACAO_SALA_ID && game->estado_fade == 0) {
                    game->nave.jogador_perto = jogador_perto_da_nave(game);
                    if (game->nave.negado_timer > 0.0f) {
                        game->nave.negado_timer -= 1.0f / (float)FPS;
                        if (game->nave.negado_timer < 0.0f) game->nave.negado_timer = 0.0f;
                    }
                    if (game->jogador_na_nave) {
                        game->input = (Input){0.0f, false, false, false, false, false, false, false};
                        game->faxineiro.alpha_spawn = 0.0f;
                    }
                }
                game->faxineiro.debug_invulneravel = game->mostrar_hitbox;
                if (game->sala_atual == LIMPEZA_SALA_ID && combo_f3_b_pressionado()) {
                    configurar_porta_debug_hall2(game, true);
                }
                if (game->esc_bloqueado_pos_cutscene) {
                    ALLEGRO_KEYBOARD_STATE kbd_esc;
                    al_get_keyboard_state(&kbd_esc);
                    if (!al_key_down(&kbd_esc, ALLEGRO_KEY_ESCAPE)) {
                        game->esc_bloqueado_pos_cutscene = false;
                    }
                }
                if (game->faxineiro.alpha_spawn < 1.0f) {
                    if (game->estado_fade == 0 || game->alpha_fade < 180) {
                        game->faxineiro.alpha_spawn += 1.0f / (CUTSCENE_TEMPO_FADE_IN_JOGADOR * (float)FPS);
                        if (game->faxineiro.alpha_spawn > 1.0f) {
                            game->faxineiro.alpha_spawn = 1.0f;
                        }
                    }
                }
                /* Sequência de falas de introdução (novo jogo): nunca exibe as
                   duas ao mesmo tempo; a segunda só entra após a duração da 1ª. */
                if (game->intro_fala_etapa > 0 && game->estado_fade == 0) {
                    game->intro_fala_timer += 1.0f / (float)FPS;
                    if (game->intro_fala_etapa == 1 &&
                        game->intro_fala_timer >= FALA_INTRO_NOVO_JOGO_DURACAO_SEG) {
                        game->intro_fala_etapa = 2;
                        game->intro_fala_timer = 0.0f;
                        ativar_fala_faxineiro(game, FALA_INTRO_NOVO_JOGO_2);
                    } else if (game->intro_fala_etapa == 2 &&
                               game->intro_fala_timer >= FALA_INTRO_NOVO_JOGO_DURACAO_SEG) {
                        game->intro_fala_etapa = 0;
                        game->intro_fala_timer = 0.0f;
                        if (game->modo_contexto == CONTEXTO_FALA_FAXINEIRO) {
                            game->modo_contexto = CONTEXTO_NENHUM;
                            game->timer_bloqueio_contexto = 0.0f;
                        }
                    }
                }
                if (game->terminal_central_resposta_pendente) {
                    game->terminal_central_resposta_timer += 1.0f / (float)FPS;
                    if (game->terminal_central_resposta_timer >= 2.0f) {
                        game->terminal_central_resposta_pendente = false;
                        game->terminal_central_resposta_timer = 2.0f;
                        for (int i = game->terminal_central_historico_total - 1; i >= 0; i--) {
                            if (game->terminal_central_historico_tipo[i] == 1 &&
                                strcmp(game->terminal_central_historico[i], FALA_TERMINAL_CENTRAL_AGUARDANDO) == 0) {
                                strncpy(game->terminal_central_historico[i], FALA_TERMINAL_CENTRAL_RESPOSTA, TERMINAL_CENTRAL_LINHA_MAX - 1);
                                game->terminal_central_historico[i][TERMINAL_CENTRAL_LINHA_MAX - 1] = '\0';
                                break;
                            }
                        }
                        game->terminal_central_scroll = 1000000;
                    }
                }
                if (game->tentativas_cancelar_negado > 0 && game->terminal_central_negado_timer >= 0.0f) {
                    game->terminal_central_negado_timer += 1.0f / (float)FPS;
                    if (game->terminal_central_negado_timer >= 4.0f) {
                        game->tentativas_cancelar_negado = 0;
                        game->terminal_central_negado_timer = -1.0f;
                    }
                }
                game->anomalia.recebendo_calor = false;
                game->anomalia.recebendo_calor_jogador = false;
                game->anomalia.recebendo_calor_soprador = false;

                game->inimigo_eletrica.recebendo_calor = false;
                game->inimigo_eletrica.recebendo_calor_jogador = false;
                game->inimigo_eletrica.recebendo_calor_soprador = false;

                game->inimigo_escadaria5.recebendo_calor = false;
                game->inimigo_escadaria5.recebendo_calor_jogador = false;
                game->inimigo_escadaria5.recebendo_calor_soprador = false;

                game->inimigo_lab_liquido.recebendo_calor = false;
                game->inimigo_lab_liquido.recebendo_calor_jogador = false;
                game->inimigo_lab_liquido.recebendo_calor_soprador = false;
                game->inimigo_lab_liquido.sendo_atraido_ima = false;
                game->inimigo_lab_liquido.vel_x_arremesso = 0.0f;
                game->inimigo_lab_liquido.agua_atual = 0.0f;

                game->inimigo_lab_gasoso.recebendo_calor = false;
                game->inimigo_lab_gasoso.recebendo_calor_jogador = false;
                game->inimigo_lab_gasoso.recebendo_calor_soprador = false;
                game->inimigo_lab_gasoso.sendo_atraido_ima = false;
                game->inimigo_lab_gasoso.vel_x_arremesso = 0.0f;
                game->inimigo_lab_gasoso.agua_atual = 0.0f;

                game->inimigo_lab_solidos.recebendo_calor = false;
                game->inimigo_lab_solidos.recebendo_calor_jogador = false;
                game->inimigo_lab_solidos.recebendo_calor_soprador = false;
                game->inimigo_ala_medica.recebendo_calor = false;
                game->inimigo_ala_medica.recebendo_calor_jogador = false;
                game->inimigo_ala_medica.recebendo_calor_soprador = false;
                game->inimigo_banheiro.recebendo_calor = false;
                game->inimigo_banheiro.recebendo_calor_jogador = false;
                game->inimigo_banheiro.recebendo_calor_soprador = false;

                if (game->sala_atual == 1) {
                    float player_left = game->faxineiro.x - game->faxineiro.w / 2.0;
                    float player_right = game->faxineiro.x + game->faxineiro.w / 2.0;
                    float player_top = game->faxineiro.y - game->faxineiro.h / 2.0;
                    float player_bottom = game->faxineiro.y + game->faxineiro.h / 2.0;

                    float prop_x = 322.0;
                    float prop_y = 161.0;
                    float prop_w = 73.0;
                    float prop_h = 42.0;

                    bool encostando_prop = (player_right > prop_x) && (player_left < prop_x + prop_w) &&
                                           (player_bottom > prop_y) && (player_top < prop_y + prop_h);

                    if (!encostando_prop) {
                        game->prop_na_frente = (player_bottom < 200.0);
                    }
                }

                if (game->estado_fade == 1) {
                    garantir_background_sala(game, game->proxima_sala);
                    game->alpha_fade += 15;
                    if (game->alpha_fade >= 255) { game->alpha_fade = 255; game->estado_fade = 2; game->timer_fade = 0; }
                }
                else if (game->estado_fade == 2) {
                    garantir_background_sala(game, game->proxima_sala);
                    game->timer_fade++;
                    if (game->timer_fade == 30) {
                        game->sala_atual = game->proxima_sala;
                        garantir_background_sala(game, game->sala_atual);
                        liberar_backgrounds_nao_usados(game, game->sala_atual, -1);
                        if (game->sala_atual == ESTUFA_SALA_ID) {
                            configurar_refil_estufa(game);
                            if (!game->inimigo_estufa.ativo || game->inimigo_estufa.numero_atomico <= 0) {
                                sortear_e_configurar_inimigo_estufa(&game->inimigo_estufa);
                            }
                        }
                        game->inimigo_estufa.timer_poca_estufa = 0.0f;
                        game->faxineiro.x = game->proximo_x;
                        game->faxineiro.y = game->proximo_chao_y - (game->faxineiro.h / 2.0);
                        game->faxineiro.vel_y = 0;
                        game->faxineiro.no_chao = true;
                        game->faxineiro.escalando = false;
                        game->terminal_sala9_aberto = false;
                        game->tablet_deposito_aberto = false;
                        game->terminal_central_aberto = false;
                        for (int t = 0; t < MAX_TEXTOS_FLUTUANTES; t++) game->textos_flutuantes[t].ativo = false;
                        for (int p = 0; p < MAX_PARTICULAS; p++) {
                            game->particulas[p].vida = 0.0f;
                            game->particulas[p].ativa = false;
                        }
                        if (!game->faxineiro.morreu) {
                            salvar_jogo(game->nome_jogador, game->sala_atual, &game->faxineiro,
                                        &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                        game->refis_agua, game->baterias, game->kit_medico,
                                        &game->anomalia, &game->inimigo_eletrica, &game->inimigo_escadaria5,
                                        &game->capsula_deposito, &game->inimigo_lab_liquido, &game->inimigo_lab_gasoso,
                                        &game->inimigo_lab_solidos, &game->inimigo_ala_medica, &game->inimigo_banheiro,
                                        game->puzzle_eletrica_resolvido, game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                            salvar_estado_sala19(game);
                        }
                    }
                    if (game->timer_fade >= 60) game->estado_fade = 3;
                }
                else if (game->estado_fade == 3) {
                    game->alpha_fade -= 15;
                    if (game->alpha_fade <= 0) {
                        game->alpha_fade = 0;
                        game->estado_fade = 0;
                        liberar_backgrounds_nao_usados(game, game->sala_atual, -1);
                    }
                }
                garantir_backgrounds_transicao(game);

                float dt_ctx = 1.0f / (float)FPS;
                if (game->modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN ||
                    game->modo_contexto == CONTEXTO_SCAN_ZOOM ||
                    game->modo_contexto == CONTEXTO_IMA_ZOOM) {
                    if (game->estado_fade == 0) {
                        game->timer_bloqueio_contexto += dt_ctx;
                        if (CONTEXTO_ZOOM_DURACAO_SEG > 0.0001f) {
                            game->progresso_zoom_contexto += dt_ctx / CONTEXTO_ZOOM_DURACAO_SEG;
                            if (game->progresso_zoom_contexto > 1.0f) {
                                game->progresso_zoom_contexto = 1.0f;
                            }
                        } else {
                            game->progresso_zoom_contexto = 1.0f;
                        }
                    }
                } else {
                    if (game->modo_contexto != CONTEXTO_NENHUM && game->estado_fade == 0) {
                        game->timer_bloqueio_contexto += dt_ctx;
                    }
                    if (game->progresso_zoom_contexto > 0.0f) {
                        if (CONTEXTO_ZOOM_OUT_DURACAO_SEG > 0.0001f) {
                            game->progresso_zoom_contexto -= dt_ctx / CONTEXTO_ZOOM_OUT_DURACAO_SEG;
                            if (game->progresso_zoom_contexto <= 0.0f) {
                                game->progresso_zoom_contexto = 0.0f;
                                game->alvo_zoom_contexto = ZOOM_ALVO_NENHUM;
                            }
                        } else {
                            game->progresso_zoom_contexto = 0.0f;
                            game->alvo_zoom_contexto = ZOOM_ALVO_NENHUM;
                        }
                    }
                }

                if ((game->modo_contexto == CONTEXTO_FALA_FAXINEIRO || game->modo_contexto == CONTEXTO_IMA_ZOOM) &&
                    game->timer_bloqueio_contexto >= CONTEXTO_TEMPO_BLOQUEIO_INPUT) {
                    ALLEGRO_KEYBOARD_STATE kbd_ctx;
                    al_get_keyboard_state(&kbd_ctx);
                    bool move_esq = al_key_down(&kbd_ctx, game->controles.tecla_esquerda) || al_key_down(&kbd_ctx, ALLEGRO_KEY_A) || al_key_down(&kbd_ctx, ALLEGRO_KEY_LEFT);
                    bool move_dir = al_key_down(&kbd_ctx, game->controles.tecla_direita) || al_key_down(&kbd_ctx, ALLEGRO_KEY_D) || al_key_down(&kbd_ctx, ALLEGRO_KEY_RIGHT);
                    bool acao_pulo = al_key_down(&kbd_ctx, game->controles.tecla_pular) || al_key_down(&kbd_ctx, ALLEGRO_KEY_SPACE);
                    bool acao_ent = al_key_down(&kbd_ctx, game->controles.tecla_entrar) || al_key_down(&kbd_ctx, ALLEGRO_KEY_W) || al_key_down(&kbd_ctx, ALLEGRO_KEY_UP);
                    bool acao_desc = al_key_down(&kbd_ctx, ALLEGRO_KEY_S) || al_key_down(&kbd_ctx, ALLEGRO_KEY_DOWN);
                    bool acao_peg = al_key_down(&kbd_ctx, game->controles.tecla_pegar);
                    bool acao_sol = al_key_down(&kbd_ctx, game->controles.tecla_soltar);
                    bool acao_ati = al_key_down(&kbd_ctx, game->controles.tecla_atirar) || game->input.atirando;

                    if (move_esq || move_dir || acao_pulo || acao_ent || acao_desc || acao_peg || acao_sol || acao_ati) {
                        game->modo_contexto = CONTEXTO_NENHUM;
                        game->timer_bloqueio_contexto = 0.0f;
                        if (move_esq && !move_dir) game->input.eixo_x = -1.0f;
                        else if (move_dir && !move_esq) game->input.eixo_x = 1.0f;
                        if (acao_pulo) game->input.pulo = true;
                        if (acao_ent) game->input.acao_entrar = true;
                        if (acao_desc) game->input.acao_descer = true;
                        if (acao_peg) game->input.acao_pegar = true;
                        if (acao_sol) game->input.acao_soltar = true;
                    }
                }

                if (game->modo_scanner == SCANNER_ESCANEANDO) {
                    game->tempo_scan -= (1.0f / (float)FPS);
                    if (game->tempo_scan <= 0.0f) {
                        game->tempo_scan = 0.0f;
                        int z_escaneado = game->elemento_foco_id;
                        printf("[SCAN-DBG] SCAN CONCLUIDO: Z=%d valido=%d ja_descoberto=%d sala=%d\n",
                               z_escaneado, (int)scanner_id_valido(z_escaneado),
                               (z_escaneado >= 0 && z_escaneado <= MAX_ELEMENTOS) ? (int)game->descoberto_global[z_escaneado] : -1,
                               game->sala_atual);
                        if (scanner_id_valido(z_escaneado)) {
                            game->descoberto_run[z_escaneado] = true;
                            if (!game->descoberto_global[z_escaneado]) {
                                game->descoberto_global[z_escaneado] = true;
                                game->novo_na_tabela[z_escaneado] = true;
                                const char *descobridor = (game->nome_jogador[0] != '\0') ? game->nome_jogador : "Faxineiro";
                                strncpy(game->descobridor_global[z_escaneado], descobridor, sizeof(game->descobridor_global[z_escaneado]) - 1);
                                game->descobridor_global[z_escaneado][sizeof(game->descobridor_global[z_escaneado]) - 1] = '\0';
                            }
                            /* Persiste o historico em TODA conclusao de scan, mesmo para
                               elementos ja descobertos. Garante que o save.dat/progresso
                               reflitam o estado em memoria da sessao atual. */
                            printf("[SCAN-DBG] SCAN CONCLUIDO: persistindo (desc=%d novo=%d)\n",
                                   scan_dbg_conta(game->descoberto_global), scan_dbg_conta(game->novo_na_tabela));
                            salvar_progresso_tabela(game->descoberto_global, game->descobridor_global, game->novo_na_tabela);
                            atualizar_scan_no_save(game->descoberto_global, game->descobridor_global, game->novo_na_tabela, game->descoberto_run);
                        } else {
                            printf("[SCAN-DBG] SCAN CONCLUIDO: Z invalido -> NADA persistido\n");
                        }
                        game->modo_scanner = SCANNER_DETALHES;

                        // Fala pós-scan: Césio (FALA_SCAN_CESIO) tem prioridade absoluta em qualquer sala;
                        // senão na Sala 1 exibe a reação com a água
                        if (eh_elemento_cesio(z_escaneado)) {
                            ativar_fala_faxineiro(game, FALA_SCAN_CESIO);
                        } else if (game->modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN) {
                            Inimigo *inimigo_sala1 = obter_inimigo_da_sala(game, game->sala_atual);
                            ativar_fala_faxineiro(game, obter_fala_reacao_agua_inimigo(inimigo_sala1));
                        } else if (game->modo_contexto == CONTEXTO_SCAN_ZOOM) {
                            game->modo_contexto = CONTEXTO_NENHUM;
                            game->timer_bloqueio_contexto = 0.0f;
                        }
                    }
                }

                if (game->faxineiro.morreu) {
                    fechar_scanner_limpo(game);
                    game->modo_contexto = CONTEXTO_NENHUM;
                } else if (game->modo_scanner != SCANNER_FECHADO) {
                    game->timer_inatividade_scanner += (1.0f / (float)FPS);
                    if (game->timer_inatividade_scanner >= SCANNER_TEMPO_AUTO_FECHAR_SEG) {
                        fechar_scanner_limpo(game);
                    }
                } else {
                    game->timer_inatividade_scanner = 0.0f;
                }

                if (game->modo_contexto == CONTEXTO_NENHUM) {
                    if (game->arma_mop.no_chao && game->arma_mop.sala_origem == game->sala_atual) {
                        game->arma_mop.vel_y += GRAVIDADE;
                        game->arma_mop.y += game->arma_mop.vel_y;
                        float largura_mop_sprite = game->arma_mop.sprite ? al_get_bitmap_width(game->arma_mop.sprite) : 10.0;
                        for (int p = 0; p < TOTAL_PLATAFORMAS; p++) {
                            if (game->mundo_plataformas[p].sala != game->sala_atual) continue;
                            Plataforma plat = game->mundo_plataformas[p];
                            if ((game->arma_mop.x + largura_mop_sprite / 2 > plat.x) && (game->arma_mop.x - largura_mop_sprite / 2 < plat.x + plat.w) &&
                                (game->arma_mop.y >= plat.y) && (game->arma_mop.y - game->arma_mop.vel_y <= plat.y + 5.0)) {
                                game->arma_mop.y = plat.y; game->arma_mop.vel_y = 0; break;
                            }
                        }
                    }

                    if (game->arma_soprador.no_chao && game->arma_soprador.sala_origem == game->sala_atual) {
                        game->arma_soprador.vel_y += GRAVIDADE;
                        game->arma_soprador.y += game->arma_soprador.vel_y;
                        float largura_sop_sprite = game->arma_soprador.sprite ? al_get_bitmap_width(game->arma_soprador.sprite) : 14.0f;
                        for (int p = 0; p < TOTAL_PLATAFORMAS; p++) {
                            if (game->mundo_plataformas[p].sala != game->sala_atual) continue;
                            Plataforma plat = game->mundo_plataformas[p];
                            if ((game->arma_soprador.x + largura_sop_sprite / 2 > plat.x) && (game->arma_soprador.x - largura_sop_sprite / 2 < plat.x + plat.w) &&
                                (game->arma_soprador.y >= plat.y) && (game->arma_soprador.y - game->arma_soprador.vel_y <= plat.y + 5.0)) {
                                game->arma_soprador.y = plat.y; game->arma_soprador.vel_y = 0; break;
                            }
                        }
                    }

                    if (game->arma_ima.no_chao && game->arma_ima.sala_origem == game->sala_atual) {
                        game->arma_ima.vel_y += GRAVIDADE;
                        game->arma_ima.y += game->arma_ima.vel_y;
                        float largura_ima_sprite = game->arma_ima.sprite ? al_get_bitmap_width(game->arma_ima.sprite) : 10.0f;
                        for (int p = 0; p < TOTAL_PLATAFORMAS; p++) {
                            if (game->mundo_plataformas[p].sala != game->sala_atual) continue;
                            Plataforma plat = game->mundo_plataformas[p];
                            if ((game->arma_ima.x + largura_ima_sprite / 2 > plat.x) && (game->arma_ima.x - largura_ima_sprite / 2 < plat.x + plat.w) &&
                                (game->arma_ima.y >= plat.y) && (game->arma_ima.y - game->arma_ima.vel_y <= plat.y + 5.0)) {
                                game->arma_ima.y = plat.y; game->arma_ima.vel_y = 0; break;
                            }
                        }
                    }

                    Inimigo *inimigo_sala = obter_inimigo_da_sala(game, game->sala_atual);

                    atualizar_jogador(&game->faxineiro, &game->input, &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                                      &game->soprador, game->refis_agua, TOTAL_REFIS_MAPA,
                                      game->baterias, TOTAL_BATERIAS_MAPA, game->kit_medico,
                                      &game->item_scanner, &game->pilula_antirad,
                                      inimigo_sala, game->mundo_plataformas, TOTAL_PLATAFORMAS,
                                      game->mundo_escadas, TOTAL_ESCADAS, game->mundo_portas, TOTAL_PORTAS,
                                      game->projeteis, MAX_PROJETEIS, game->particulas, MAX_PARTICULAS,
                                      game->textos_flutuantes, MAX_TEXTOS_FLUTUANTES,
                                      &game->sala_atual, &game->estado_fade, &game->proxima_sala, &game->proximo_x, &game->proximo_chao_y,
                                      game->puzzle_eletrica_resolvido, &game->terminal_sala9_aberto, &game->mapa_estacao_aberto,
                                      &game->tablet_deposito_aberto, &game->terminal_central_aberto, game->protocolo_cancelado,
                                      (game->sala_atual == SALA19_SALA_ID && !game->alavanca_ativada_inimigo));

                    if (game->estado_fade == 0 && !game->faxineiro.morreu) {
                        if (game->faxineiro.possui_ima &&
                            game->faxineiro.arma_equipada == ARMA_IMA &&
                            !game->tutorial_ima_feito) {
                            game->tutorial_ima_feito = true;
                            game->faxineiro.tutorial_ima_feito = true;
                            game->modo_contexto = CONTEXTO_IMA_ZOOM;
                            game->alvo_zoom_contexto = ZOOM_ALVO_JOGADOR;
                            game->timer_bloqueio_contexto = 0.0f;
                            game->progresso_zoom_contexto = 0.0f;
                            for (int t = 0; t < MAX_TEXTOS_FLUTUANTES; t++) {
                                if (game->textos_flutuantes[t].ativo &&
                                    strcmp(game->textos_flutuantes[t].texto, FALA_FLUTUANTE_PEGAR_IMA) == 0) {
                                    game->textos_flutuantes[t].ativo = false;
                                }
                            }
                            limpar_inputs_contexto(game);
                        }

                    }


                    if (game->estado_fade == 0 && game->input.acao_entrar && !game->faxineiro.escalando) {
                        float player_left = game->faxineiro.x - game->faxineiro.body_w / 2.0f;
                        float player_right = game->faxineiro.x + game->faxineiro.body_w / 2.0f;
                        float player_top = (game->faxineiro.y + game->faxineiro.h / 2.0f) - game->faxineiro.body_h;
                        float player_bottom = game->faxineiro.y + game->faxineiro.h / 2.0f;

                        for (int e = 0; e < TOTAL_ELEVADORES; e++) {
                            Elevador elev = game->mundo_elevadores[e];
                            if (elev.sala != game->sala_atual) continue;

                            bool colide_elev = (player_right > elev.x) && (player_left < elev.x + elev.w) &&
                                               (player_bottom > elev.y) && (player_top < elev.y + elev.h);
                            if (colide_elev) {
                                bool ja_existe_ativo = false;
                                for (int t = 0; t < MAX_TEXTOS_FLUTUANTES; t++) {
                                    if (game->textos_flutuantes[t].ativo) {
                                        ja_existe_ativo = true;
                                        break;
                                    }
                                }

                                if (!ja_existe_ativo) {
                                    for (int t = 0; t < MAX_TEXTOS_FLUTUANTES; t++) {
                                        if (!game->textos_flutuantes[t].ativo) {
                                            game->textos_flutuantes[t].x = game->faxineiro.x;
                                            game->textos_flutuantes[t].y = player_top - 10.0f;
                                            strncpy(game->textos_flutuantes[t].texto, FALA_FLUTUANTE_ELEVADOR_SEM_ENERGIA, sizeof(game->textos_flutuantes[t].texto) - 1);
                                            game->textos_flutuantes[t].texto[sizeof(game->textos_flutuantes[t].texto) - 1] = '\0';
                                            game->textos_flutuantes[t].alpha = 255.0f;
                                            game->textos_flutuantes[t].timer = 60;
                                            game->textos_flutuantes[t].ativo = true;
                                            game->textos_flutuantes[t].cor = al_map_rgb(255, 255, 255);
                                            break;
                                        }
                                    }
                                }
                                game->input.acao_entrar = false;
                                break;
                            }
                        }
                    }

                    for (int t = 0; t < MAX_TEXTOS_FLUTUANTES; t++) {
                        if (!game->textos_flutuantes[t].ativo) continue;
                        game->textos_flutuantes[t].y -= 0.4f;
                        game->textos_flutuantes[t].timer--;
                        game->textos_flutuantes[t].alpha = (255.0f * (float)game->textos_flutuantes[t].timer) / 60.0f;
                        if (game->textos_flutuantes[t].timer <= 0 || game->textos_flutuantes[t].alpha <= 0.0f) {
                            game->textos_flutuantes[t].alpha = 0.0f;
                            game->textos_flutuantes[t].ativo = false;
                        }
                    }

                    if (game->sala_atual == 1 && !game->sala1_tutorial_feito &&
                        game->anomalia.ativo && !game->anomalia.morto &&
                        game->anomalia.sala_origem == 1 && game->anomalia.timer_agro <= 0) {
                        game->anomalia.x = SALA1_INIMIGO_SPAWN_X;
                        game->anomalia.y = SALA1_INIMIGO_SPAWN_Y;
                        game->anomalia.vel_x_atual = 0.0f;
                        game->anomalia.direcao_atual = DIR_ESQUERDA;
                        game->anomalia.timer_patrulha = 60;
                    }

                    if (inimigo_sala && inimigo_sala->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO &&
                        inimigo_sala->boss_vitoria_timer > 0.0f) {
                        inimigo_sala->boss_vitoria_timer -= 1.0f / (float)FPS;
                        if (inimigo_sala->boss_vitoria_timer < 0.0f) inimigo_sala->boss_vitoria_timer = 0.0f;
                    }

                    atualizar_inimigo(inimigo_sala, &game->faxineiro,
                                      game->mundo_plataformas, TOTAL_PLATAFORMAS, game->mundo_escadas, TOTAL_ESCADAS,
                                      game->sala_atual, game->estado_fade, game->projeteis, MAX_PROJETEIS,
                                      game->particulas, MAX_PARTICULAS,
                                      game->marcas_fuligem, MAX_MARCAS_FULIGEM,
                                       game->textos_flutuantes, MAX_TEXTOS_FLUTUANTES,
                                       &game->puzzle_eletrica_resolvido, &game->protocolo_cancelado,
                                       game->baterias, TOTAL_BATERIAS_MAPA);

                    /* Sala 19: alavanca + maquina de refrigerante (mecanica Refratario_Blindado) */
                    if (game->sala_atual == SALA19_SALA_ID && inimigo_sala == &game->inimigo_refratario_central && !game->faxineiro.morreu) {
                        float dt = 1.0f / (float)FPS;
                        float ponta_x, ponta_y;
                        obter_ponta_trigger_alavanca_sala19(game->alavanca_angulo, &ponta_x, &ponta_y);

                        /* ativacao APENAS quando Refratario_Blindado cai (vy>0) sobre a ponta alta/gatilho */
                        bool inimigo_caindo_ponta = (inimigo_sala->ativo && !inimigo_sala->morto && inimigo_sala->vel_y > 0.0f) &&
                            (fabsf(inimigo_sala->x - ponta_x) <= SALA19_ALAVANCA_PONTA_TOL_X) &&
                            ((inimigo_sala->y + inimigo_sala->h * 0.5f) >= (ponta_y - SALA19_ALAVANCA_PONTA_TOL_Y)) &&
                            ((inimigo_sala->y + inimigo_sala->h * 0.5f) <= (ponta_y + 12.0f));

                        if (!game->alavanca_ativada_inimigo && inimigo_caindo_ponta) {
                            game->alavanca_ativada_inimigo = true;
                            game->alavanca_angulo_alvo = SALA19_ALAVANCA_ANGULO_INIMIGO_RAD;
                            game->alavanca_anim_t = 0.0f;
                            game->alavanca_anim_dur = SALA19_ALAVANCA_ANIM_DURACAO_SEG;
                            salvar_estado_sala19(game);
                        }

                        /* animação suave da alavanca (0.5s) */
                        if (game->alavanca_anim_t < game->alavanca_anim_dur) {
                            float ang_inicio = game->alavanca_angulo;
                            /* interpolar a partir do estado atual em direção ao alvo com easing suave */
                            float restante = game->alavanca_angulo_alvo - game->alavanca_angulo;
                            float passo = dt / fmaxf(0.001f, (game->alavanca_anim_dur - game->alavanca_anim_t));
                            if (passo > 1.0f) passo = 1.0f;
                            float ease = passo * passo * (3.0f - 2.0f * passo);
                            game->alavanca_angulo += restante * ease;
                            game->alavanca_anim_t += dt;
                            if (game->alavanca_anim_t >= game->alavanca_anim_dur) {
                                game->alavanca_angulo = game->alavanca_angulo_alvo;
                            }
                            (void)ang_inicio;
                            /* enquanto não lançou, máquina acompanha a ponta da alavanca */
                            if (!game->maquina_refri_lancada) {
                                obter_pos_repouso_maquina_sala19(game->alavanca_angulo, &game->maquina_refri_x, &game->maquina_refri_y);
                            }
                        }

                        /* catapulta quando rotação do inimigo completa e ainda não lançou */
                        if (game->alavanca_ativada_inimigo && !game->maquina_refri_lancada &&
                            game->alavanca_anim_t >= game->alavanca_anim_dur) {
                            game->maquina_refri_lancada = true;
                            game->maquina_refri_resolvida = false;
                            game->maquina_refri_angulo = 0.0f;
                            float alvo_x = game->faxineiro.x;
                            float alvo_y = game->faxineiro.y;
                            float distx = alvo_x - game->maquina_refri_x;
                            float disty = alvo_y - (game->maquina_refri_y + MAQUINA_REFRI_H);
                            float t_voo = MAQUINA_REFRI_TEMPO_VOO_SEG;
                            if (t_voo < 0.15f) t_voo = 0.15f;
                            float frames = t_voo * (float)FPS;
                            game->maquina_refri_vx = distx / frames;
                            game->maquina_refri_vy = (disty - 0.5f * MAQUINA_REFRI_GRAVIDADE * frames * frames) / frames;
                        }

                        /* física da máquina em parábola */
                        if (game->maquina_refri_lancada && game->maquina_refri_ativa && !game->maquina_refri_resolvida) {
                            game->maquina_refri_vy += MAQUINA_REFRI_GRAVIDADE;
                            game->maquina_refri_x += game->maquina_refri_vx;
                            game->maquina_refri_y += game->maquina_refri_vy;
                            /* rotação progressiva até 90° durante o voo */
                            game->maquina_refri_angulo += MAQUINA_REFRI_ROTACAO_VEL_RAD * dt;
                            if (game->maquina_refri_angulo > MAQUINA_REFRI_ANGULO_VOO_RAD) {
                                game->maquina_refri_angulo = MAQUINA_REFRI_ANGULO_VOO_RAD;
                            }
                            float mcx = game->maquina_refri_x + MAQUINA_REFRI_W * 0.5f;
                            float mcy = game->maquina_refri_y + MAQUINA_REFRI_H * 0.5f;
                            float pcx = game->faxineiro.x;
                            float pcy = (game->faxineiro.y + (game->faxineiro.h * 0.5f)) - (game->faxineiro.body_h * 0.5f);
                            if ((fabsf(pcx - mcx) <= (game->faxineiro.body_w * 0.5f + MAQUINA_REFRI_W * 0.5f + MAQUINA_REFRI_HITBOX_INFLAR_X)) &&
                                (fabsf(pcy - mcy) <= (game->faxineiro.body_h * 0.5f + MAQUINA_REFRI_H * 0.5f + MAQUINA_REFRI_HITBOX_INFLAR_Y))) {
                                game->faxineiro.barra_vida = 0.0f;
                                game->faxineiro.morreu = true;
                                game->maquina_refri_resolvida = true;
                            }
                            /* pouso no chão: não atravessa, fica tombada 90°; letal só em voo ativo */
                            float chao_y = MAQUINA_REFRI_CHAO_Y;
                            float ang_pouso = MAQUINA_REFRI_ANGULO_POUSO_RAD;
                            float c = fabsf(cosf(ang_pouso));
                            float s = fabsf(sinf(ang_pouso));
                            float half_h_rot = (MAQUINA_REFRI_W * s + MAQUINA_REFRI_H * c) * 0.5f;
                            float cx_m = game->maquina_refri_x + MAQUINA_REFRI_W * 0.5f;
                            float cy_m = game->maquina_refri_y + MAQUINA_REFRI_H * 0.5f;
                            if (cy_m + half_h_rot >= chao_y) {
                                cy_m = chao_y - half_h_rot + MAQUINA_REFRI_POUSO_OFFSET_Y;
                                game->maquina_refri_x = cx_m - MAQUINA_REFRI_W * 0.5f;
                                game->maquina_refri_y = cy_m - MAQUINA_REFRI_H * 0.5f;
                                game->maquina_refri_vx = 0.0f;
                                game->maquina_refri_vy = 0.0f;
                                game->maquina_refri_angulo = ang_pouso;
                                game->maquina_refri_resolvida = true; /* encerra voo; não mais letal */
                                salvar_estado_sala19(game);
                            }
                            if (game->maquina_refri_x < -MAQUINA_REFRI_OFFSCREEN_MARGEM ||
                                game->maquina_refri_x > (LARGURA_MAPA + MAQUINA_REFRI_OFFSCREEN_MARGEM)) {
                                game->maquina_refri_resolvida = true;
                                salvar_estado_sala19(game);
                            }
                        }

                        /* morte se refratario cair na cabeca do jogador */
                        if (inimigo_sala->ativo && !inimigo_sala->morto) {
                            float distx_h = fabsf(inimigo_sala->x - game->faxineiro.x);
                            float inimigo_top = inimigo_sala->y - (inimigo_sala->h * 0.5f);
                            float player_top = (game->faxineiro.y + (game->faxineiro.h * 0.5f)) - game->faxineiro.body_h;
                            if (distx_h <= (inimigo_sala->w * 0.5f + game->faxineiro.body_w * 0.5f) &&
                                inimigo_sala->vel_y > 0.0f &&
                                inimigo_sala->y > game->faxineiro.y &&
                                inimigo_top <= (player_top + 8.0f)) {
                                game->faxineiro.barra_vida = 0.0f;
                                game->faxineiro.morreu = true;
                            }
                        }
                    }

                    atualizar_particulas(game->particulas, MAX_PARTICULAS);

                    if (game->modo_contexto == CONTEXTO_NENHUM &&
                        game->sala_atual == 1 &&
                        game->estado_fade == 0 &&
                        !game->sala1_tutorial_feito &&
                        game->anomalia.ativo &&
                        !game->anomalia.morto &&
                        game->anomalia.sala_origem == 1 &&
                        !game->faxineiro.morreu) {
                        float abs_dist_x = fabsf(game->faxineiro.x - game->anomalia.x);
                        float player_top = (game->faxineiro.y + (game->faxineiro.h * 0.5f)) - game->faxineiro.body_h;
                        float player_bottom = game->faxineiro.y + (game->faxineiro.h * 0.5f);
                        float anomalia_top = game->anomalia.y - (game->anomalia.h * 0.5f);
                        float anomalia_bottom = game->anomalia.y + (game->anomalia.h * 0.5f);
                        bool toque_vertical = (player_bottom >= anomalia_top) && (player_top <= anomalia_bottom);
                        bool inimigo_notou = (game->anomalia.timer_agro > 0) ||
                                             (abs_dist_x <= game->anomalia.raio_visao && toque_vertical);

                        if (inimigo_notou) {
                            game->anomalia.timer_agro = 300;
                            game->anomalia.alvo_x = game->faxineiro.x;
                            game->anomalia.vel_x_atual = 0.0f;
                            game->anomalia.direcao_atual = (game->faxineiro.x < game->anomalia.x) ? DIR_ESQUERDA : DIR_DIREITA;
                            game->sala1_tutorial_feito = true;
                            game->faxineiro.tutorial_sala1_feito = true;
                            int z_sala1 = game->anomalia.numero_atomico;
                            bool ja_escaneado = scanner_id_valido(z_sala1) && game->descoberto_run[z_sala1];
                            if (!ja_escaneado) {
                                game->modo_contexto = CONTEXTO_SALA1_ZOOM_SCAN;
                                game->alvo_zoom_contexto = ZOOM_ALVO_INIMIGO;
                                game->timer_bloqueio_contexto = 0.0f;
                                game->progresso_zoom_contexto = 0.0f;
                                limpar_inputs_contexto(game);
                            }
                        }
                    }
                }

                if (game->faxineiro.morreu) {
                    game->alpha_game_over += (255.0f / (1.75f * (float)FPS));
                    if (game->alpha_game_over > 255.0f) {
                        game->alpha_game_over = 255.0f;
                    }
                }
            }
        }

        if (game->redesenhar && al_is_event_queue_empty(game->fila_eventos)) {
            game->redesenhar = false;

            ALLEGRO_TRANSFORM camera_ui; al_identity_transform(&camera_ui); al_scale_transform(&camera_ui, (float)LARGURA_JANELA / LARGURA_MAPA, (float)ALTURA_JANELA / ALTURA_MAPA);
            float largura_camera = (game->estado_jogo == ESTADO_JOGANDO || game->estado_jogo == ESTADO_PAUSADO) && (game->sala_atual == 0) ? (LARGURA_MAPA / 2.0) : LARGURA_MAPA;
            float altura_camera = (game->estado_jogo == ESTADO_JOGANDO || game->estado_jogo == ESTADO_PAUSADO) && (game->sala_atual == 0) ? (ALTURA_MAPA / 2.0) : ALTURA_MAPA;
            ALLEGRO_TRANSFORM camera_jogo; al_identity_transform(&camera_jogo); al_scale_transform(&camera_jogo, (float)LARGURA_JANELA / largura_camera, (float)ALTURA_JANELA / altura_camera);

            al_clear_to_color(al_map_rgb(30, 30, 30));

            if (game->estado_jogo == ESTADO_MENU_PRINCIPAL || game->estado_jogo == ESTADO_CONFIRMAR_NOVO_JOGO || game->estado_jogo == ESTADO_DIGITAR_NOME || game->estado_jogo == ESTADO_RECORDES || game->estado_jogo == ESTADO_CONFIGURACOES) {
                al_use_transform(&camera_ui);
                if (game->estado_jogo == ESTADO_MENU_PRINCIPAL && game->sprites.bg_menu) {
                    float bw = (float)al_get_bitmap_width(game->sprites.bg_menu);
                    float bh = (float)al_get_bitmap_height(game->sprites.bg_menu);
                    if (bw > 0.0f && bh > 0.0f) {
                        al_draw_scaled_bitmap(game->sprites.bg_menu, 0.0f, 0.0f, bw, bh,
                                              0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA, 0);
                    }
                }
                if (game->estado_jogo == ESTADO_RECORDES) {
                    RecordeRun recordes[MAX_RECORDES];
                    int total_recordes = carregar_recordes(recordes, MAX_RECORDES);
                    desenhar_recordes_lista(recordes, total_recordes, game->mostrar_hitbox, game->fonte);
                } else {
                    desenhar_ui(game->estado_jogo, game->opcao_menu, game->opcao_confirma, game->opcao_pause,
                                game->opcao_config, game->slot_sendo_remapeado, &game->controles,
                                game->nome_jogador, game->fonte);
                }
            }
            else if (game->estado_jogo == MENU_TABELA_PERIODICA) {
                al_use_transform(&camera_ui);
                desenhar_menu_tabela_periodica(game->elemento_tabela_selecionado, game->frame_anim_tabela,
                                               game->descoberto_global, game->descobridor_global, game->novo_na_tabela,
                                               game->mostrar_botao_reset_tabela,
                                               &game->anomalia, game->fonte, &game->sprites);
            }
            else if (game->estado_jogo == ESTADO_CUTSCENE_ABERTURA) {
                al_use_transform(&camera_ui);
                desenhar_cutscene_abertura(game->etapa_cutscene, game->cutscene_timer_etapa, game->cutscene_timer_skip,
                                           game->sprites.bg_estacao, game->sprites.bg_estacao2, game->fonte);
            }
            else if (game->estado_jogo == ESTADO_CUTSCENE_FUGA) {
                al_use_transform(&camera_ui);
                desenhar_cutscene_fuga(game->etapa_fuga, game->fuga_timer, game->fuga_anim_tempo,
                                       game->nave_fuga_x, game->nave_fuga_y,
                                       game->sprites.backgrounds[EVACUACAO_SALA_ID],
                                       game->sprites.bg_estacao, game->sprites.bg_estacao2,
                                       game->sprites.sprite_nave, game->fonte);
            }
            else if (game->estado_jogo == ESTADO_VITORIA) {
                al_use_transform(&camera_ui);
                desenhar_tela_vitoria(game->opcao_vitoria, game->alpha_vitoria, game->fonte);
            }
            else if (game->estado_jogo == ESTADO_JOGANDO || game->estado_jogo == ESTADO_PAUSADO) {
                Inimigo *inimigo_sala = obter_inimigo_da_sala(game, game->sala_atual);
                al_use_transform(&camera_jogo);
                desenhar_mundo(game->sala_atual, &game->faxineiro, inimigo_sala,
                               &game->arma_mop, &game->arma_soprador, &game->arma_ima,
                               &game->soprador, game->refis_agua, TOTAL_REFIS_MAPA,
                               game->baterias, TOTAL_BATERIAS_MAPA, game->kit_medico,
                               &game->item_scanner, &game->pilula_antirad,
                               game->projeteis, MAX_PROJETEIS, game->particulas, MAX_PARTICULAS,
                               game->marcas_fuligem, MAX_MARCAS_FULIGEM,
                               game->mundo_plataformas, TOTAL_PLATAFORMAS,
                               game->mundo_escadas, TOTAL_ESCADAS, game->mundo_portas, TOTAL_PORTAS,
                               game->mundo_elevadores, TOTAL_ELEVADORES, game->textos_flutuantes, MAX_TEXTOS_FLUTUANTES,
                               &game->sprites, game->prop_na_frente, game->estado_fade, game->alpha_fade,
                               game->alpha_game_over, game->opcao_game_over,
                               game->modo_scanner, game->tempo_scan, game->elemento_foco_id, game->descoberto_run,
                               game->puzzle_eletrica_resolvido, game->terminal_sala9_aberto, game->mapa_estacao_aberto,
                               game->tablet_deposito_aberto, game->terminal_central_aberto, game->protocolo_cancelado,
                               game->tentativas_cancelar_negado, game->terminal_central_negado_timer,
                               game->terminal_central_input,
                               game->terminal_central_historico, game->terminal_central_historico_tipo,
                               game->terminal_central_historico_total, game->terminal_central_scroll,
                               game->maquina_refri_ativa, game->maquina_refri_lancada, game->maquina_refri_resolvida,
                               game->alavanca_angulo, game->maquina_refri_x, game->maquina_refri_y, game->maquina_refri_angulo,
                               game->modo_contexto, game->alvo_zoom_contexto, game->progresso_zoom_contexto, game->texto_fala_faxineiro,
                               game->mostrar_hitbox, game->jogador_na_nave, game->fonte, largura_camera, altura_camera);

                if (game->sala_atual == EVACUACAO_SALA_ID && game->estado_fade != 1) {
                    desenhar_nave_sala18(&game->sprites, game->nave.x, game->nave.y,
                                         game->nave.jogador_dentro, game->nave.jogador_perto,
                                         game->nave.negado_timer, game->fonte);
                    if (game->estado_fade == 2 && game->alpha_fade > 0) {
                        al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA,
                                                 al_map_rgba(0, 0, 0, game->alpha_fade));
                    }
                }

                if (game->estado_jogo == ESTADO_PAUSADO) {
                    al_use_transform(&camera_ui);
                    desenhar_ui(game->estado_jogo, game->opcao_menu, game->opcao_confirma, game->opcao_pause,
                                game->opcao_config, game->slot_sendo_remapeado, &game->controles,
                                game->nome_jogador, game->fonte);
                }
            }

            al_flip_display();
        }
    }
}

void game_cleanup(Game *game) {
    if (game->sprites.sprite_prop1) al_destroy_bitmap(game->sprites.sprite_prop1);
    if (game->sprites.sprite_prop2) al_destroy_bitmap(game->sprites.sprite_prop2);
    if (game->sprites.sprite_prop3) al_destroy_bitmap(game->sprites.sprite_prop3);
    if (game->sprites.sprite_choque) al_destroy_bitmap(game->sprites.sprite_choque);
    if (game->sprites.sprite_choque2) al_destroy_bitmap(game->sprites.sprite_choque2);
    if (game->sprites.sprite_chao) al_destroy_bitmap(game->sprites.sprite_chao);
    if (game->sprites.sprite_escada) al_destroy_bitmap(game->sprites.sprite_escada);
    if (game->sprites.sprite_escada_vertical) al_destroy_bitmap(game->sprites.sprite_escada_vertical);
    if (game->sprites.sprite_porta_fechada) al_destroy_bitmap(game->sprites.sprite_porta_fechada);
    if (game->sprites.sprite_porta_meio) al_destroy_bitmap(game->sprites.sprite_porta_meio);
    if (game->sprites.sprite_porta_aberta) al_destroy_bitmap(game->sprites.sprite_porta_aberta);
    if (game->sprites.sprite_porta_exit_fechada) al_destroy_bitmap(game->sprites.sprite_porta_exit_fechada);
    if (game->sprites.sprite_porta_exit_meio) al_destroy_bitmap(game->sprites.sprite_porta_exit_meio);
    if (game->sprites.sprite_porta_exit_aberta) al_destroy_bitmap(game->sprites.sprite_porta_exit_aberta);

    for (int f = 0; f < 4; f++) {
        if (game->faxineiro.sprites[f]) al_destroy_bitmap(game->faxineiro.sprites[f]);
    }
    for (int i = 0; i < 5; i++) {
        if (game->anomalia.sprites_normal[i]) al_destroy_bitmap(game->anomalia.sprites_normal[i]);
        if (game->anomalia.sprites_bre[i]) al_destroy_bitmap(game->anomalia.sprites_bre[i]);
    }
    if (game->anomalia.sprite_olho) al_destroy_bitmap(game->anomalia.sprite_olho);
    if (game->anomalia.sprite_olho_m) al_destroy_bitmap(game->anomalia.sprite_olho_m);
    for (int i = 0; i < MAX_SALAS; i++) {
        if (game->sprites.backgrounds[i]) al_destroy_bitmap(game->sprites.backgrounds[i]);
    }
    if (game->sprites.bg_hub) al_destroy_bitmap(game->sprites.bg_hub);
    if (game->sprites.bg_estacao) al_destroy_bitmap(game->sprites.bg_estacao);
    if (game->sprites.bg_estacao2) al_destroy_bitmap(game->sprites.bg_estacao2);
    if (game->sprites.bg_menu) al_destroy_bitmap(game->sprites.bg_menu);
    if (game->sprites.bg_escadaria) al_destroy_bitmap(game->sprites.bg_escadaria);
    if (game->sprites.sprite_nave) al_destroy_bitmap(game->sprites.sprite_nave);
    if (game->arma_mop.sprite) al_destroy_bitmap(game->arma_mop.sprite);
    if (game->sprites.sprite_bateria) al_destroy_bitmap(game->sprites.sprite_bateria);
    if (game->sprites.sprite_refil) al_destroy_bitmap(game->sprites.sprite_refil);
    if (game->sprites.sprite_soprador) al_destroy_bitmap(game->sprites.sprite_soprador);
    if (game->sprites.sprite_ima) al_destroy_bitmap(game->sprites.sprite_ima);
    if (game->sprites.sprite_medkit) al_destroy_bitmap(game->sprites.sprite_medkit);
    if (game->sprites.sprite_hud_vida) al_destroy_bitmap(game->sprites.sprite_hud_vida);
    if (game->sprites.sprite_hud_agua) al_destroy_bitmap(game->sprites.sprite_hud_agua);
    if (game->sprites.sprite_hud_bateria) al_destroy_bitmap(game->sprites.sprite_hud_bateria);
    if (game->sprites.sprite_hud_caveira) al_destroy_bitmap(game->sprites.sprite_hud_caveira);
    if (game->sprites.sprite_scanner) al_destroy_bitmap(game->sprites.sprite_scanner);
    if (game->sprites.sprite_anti_radiacao) al_destroy_bitmap(game->sprites.sprite_anti_radiacao);
    if (game->sprites.sprite_aura_antirad) al_destroy_bitmap(game->sprites.sprite_aura_antirad);
    if (game->sprites.sprite_aura_medkit) al_destroy_bitmap(game->sprites.sprite_aura_medkit);
    if (game->sprites.sprite_aura_bateria) al_destroy_bitmap(game->sprites.sprite_aura_bateria);
    if (game->sprites.sprite_aura_refil) al_destroy_bitmap(game->sprites.sprite_aura_refil);
    if (game->sprites.sprite_aura_equipavel) al_destroy_bitmap(game->sprites.sprite_aura_equipavel);
    if (game->sprites.sprite_mini_mapa) al_destroy_bitmap(game->sprites.sprite_mini_mapa);
    if (game->sprites.sprite_mapa) al_destroy_bitmap(game->sprites.sprite_mapa);
    render_definir_sprite_capsula_nuclear(NULL);
    if (game->sprites.sprite_capsula_nuclear) al_destroy_bitmap(game->sprites.sprite_capsula_nuclear);
    if (game->sprites.sprite_gasoso_normal) al_destroy_bitmap(game->sprites.sprite_gasoso_normal);
    if (game->sprites.sprite_gasoso_bre) al_destroy_bitmap(game->sprites.sprite_gasoso_bre);
    if (game->sprites.sprite_golem_termossensivel_5) al_destroy_bitmap(game->sprites.sprite_golem_termossensivel_5);
    if (game->sprites.sprite_golem_termossensivel_5_bre) al_destroy_bitmap(game->sprites.sprite_golem_termossensivel_5_bre);
    if (game->sprites.sprite_radioativo_fissil) al_destroy_bitmap(game->sprites.sprite_radioativo_fissil);
    if (game->sprites.sprite_radioativo_fissil_bre) al_destroy_bitmap(game->sprites.sprite_radioativo_fissil_bre);
    if (game->sprites.sprite_estrutural_condutor) al_destroy_bitmap(game->sprites.sprite_estrutural_condutor);
    if (game->sprites.sprite_estrutural_condutor_bre) al_destroy_bitmap(game->sprites.sprite_estrutural_condutor_bre);
    if (game->sprites.sprite_magnetico) al_destroy_bitmap(game->sprites.sprite_magnetico);
    if (game->sprites.sprite_magnetico_bre) al_destroy_bitmap(game->sprites.sprite_magnetico_bre);
    if (game->sprites.sprite_metal_baixa_fusao) al_destroy_bitmap(game->sprites.sprite_metal_baixa_fusao);
    if (game->sprites.sprite_metal_baixa_fusao_bre) al_destroy_bitmap(game->sprites.sprite_metal_baixa_fusao_bre);
    if (game->sprites.sprite_reativo_agua) al_destroy_bitmap(game->sprites.sprite_reativo_agua);
    if (game->sprites.sprite_reativo_agua_bre) al_destroy_bitmap(game->sprites.sprite_reativo_agua_bre);
    if (game->sprites.sprite_refratario_blindado &&
        game->sprites.sprite_refratario_blindado != game->sprites.sprite_golem_termossensivel_5) {
        al_destroy_bitmap(game->sprites.sprite_refratario_blindado);
    }
    if (game->sprites.sprite_refratario_blindado_bre &&
        game->sprites.sprite_refratario_blindado_bre != game->sprites.sprite_golem_termossensivel_5_bre) {
        al_destroy_bitmap(game->sprites.sprite_refratario_blindado_bre);
    }
    if (game->sprites.sprite_maquina) al_destroy_bitmap(game->sprites.sprite_maquina);
    if (game->sprites.sprite_boss) al_destroy_bitmap(game->sprites.sprite_boss);
    if (game->sprites.sprite_boss_bre) al_destroy_bitmap(game->sprites.sprite_boss_bre);
    if (game->sprites.sprite_metal) al_destroy_bitmap(game->sprites.sprite_metal);
    if (game->sprites.sprite_tablet) al_destroy_bitmap(game->sprites.sprite_tablet);
    if (game->fonte) al_destroy_font(game->fonte);
    if (game->timer) al_destroy_timer(game->timer);
    if (game->fila_eventos) al_destroy_event_queue(game->fila_eventos);
    if (game->tela) al_destroy_display(game->tela);
}
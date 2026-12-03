#include "player.h"
#include "physics.h"
#include "weapon.h"
#include "elementos.h"
#include "enemy.h"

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
                       bool porta_sala19_bloqueada) {

    (void)protocolo_cancelado;
    if (*estado_fade != 0) return;

    float limite_min_x = (*sala_atual == 10) ? ESTUFA_PAREDE_INVISIVEL_X : 0.0f;
    float limite_mapa_x = (*sala_atual == 0) ? (LARGURA_MAPA / 2.0f) : LARGURA_MAPA;

    // Sala 9: Terminal de Emergência interativo (x = 240, chão y = 254) - acionado com [E]
    if (terminal_sala9_aberto) {
        if (*sala_atual != 9 || faxineiro->morreu || fabsf(faxineiro->x - 240.0f) > 40.0f) {
            *terminal_sala9_aberto = false;
        } else if (fabsf(faxineiro->x - 240.0f) <= 32.0f && input->acao_pegar) {
            *terminal_sala9_aberto = !(*terminal_sala9_aberto);
            input->acao_pegar = false;
        }
    }

    // Sala 4 (Depósito Químico): Tablet caído no chão ao lado da cápsula nuclear - acionado com [E]
    if (tablet_deposito_aberto) {
        if (*sala_atual != DEPOSITO_SALA_ID || faxineiro->morreu ||
            fabsf(faxineiro->x - DEPOSITO_TABLET_X) > DEPOSITO_TABLET_RAIO_FECHAR) {
            *tablet_deposito_aberto = false;
        } else if (fabsf(faxineiro->x - DEPOSITO_TABLET_X) <= DEPOSITO_TABLET_RAIO_ACAO && input->acao_pegar) {
            *tablet_deposito_aberto = !(*tablet_deposito_aberto);
            input->acao_pegar = false;
        }
    }

    // Mini Mapa da Estação no HUB (logo abaixo dos números dos andares, x = MINI_MAPA_X) - acionado com [E]
    if (mapa_estacao_aberto) {
        bool eh_hub_atual = sala_eh_hub(*sala_atual);
        if (!eh_hub_atual || faxineiro->morreu || fabsf(faxineiro->x - MINI_MAPA_X) > MINI_MAPA_RAIO_FECHAR) {
            *mapa_estacao_aberto = false;
        } else if (fabsf(faxineiro->x - MINI_MAPA_X) <= MINI_MAPA_RAIO_ACAO && input->acao_pegar) {
            *mapa_estacao_aberto = !(*mapa_estacao_aberto);
            input->acao_pegar = false;
        }
    }

    // Sala 21 (Central): Terminal de comunicacao Neuron/Terra.
    // Abertura por [E] tratada no evento de tecla em game.c; [ESC] e a unica saida do modal.
    if (*terminal_central_aberto) {
        input->acao_pegar = false;
        if (*sala_atual != CENTRAL_SALA_ID || faxineiro->morreu ||
            fabsf(faxineiro->x - TERMINAL_CENTRAL_X) > TERMINAL_CENTRAL_RAIO_FECHAR) {
            *terminal_central_aberto = false;
        }
    }

    bool modal_ui_aberto = (*terminal_sala9_aberto || *tablet_deposito_aberto || *mapa_estacao_aberto || *terminal_central_aberto);
    if (faxineiro->morreu) {
        input->eixo_x = 0.0f;
        input->pulo = false;
        input->atirando = false;
        input->acao_pegar = false;
        input->acao_soltar = false;
        input->acao_entrar = false;
        input->acao_descer = false;
        faxineiro->escalando = false;
        faxineiro->esta_andando = false;
        faxineiro->frame_atual = 0;
        soprador->ativo = false;
        faxineiro->ima_ativo = false;
    } else if (modal_ui_aberto) {
        input->eixo_x = 0.0f;
        input->pulo = false;
        input->atirando = false;
        input->acao_soltar = false;
        input->acao_entrar = false;
        input->acao_descer = false;
        faxineiro->escalando = false;
        faxineiro->esta_andando = false;
        soprador->ativo = false;
        faxineiro->ima_ativo = false;
    }

    if (faxineiro->morreu) {
        if (fabsf(faxineiro->vel_x_knockback) > 0.01f) {
            faxineiro->x += faxineiro->vel_x_knockback;
            faxineiro->vel_x_knockback *= 0.86f;
            if (fabsf(faxineiro->vel_x_knockback) < 0.05f) faxineiro->vel_x_knockback = 0.0f;
            if (faxineiro->x - faxineiro->body_w / 2.0f < limite_min_x) faxineiro->x = limite_min_x + faxineiro->body_w / 2.0f;
            if (faxineiro->x + faxineiro->body_w / 2.0f > limite_mapa_x) faxineiro->x = limite_mapa_x - faxineiro->body_w / 2.0f;
        }

        faxineiro->vel_y += GRAVIDADE;
        faxineiro->y += faxineiro->vel_y;
        faxineiro->no_chao = false;
        resolve_platform_collisions(faxineiro->x, &faxineiro->y, faxineiro->w, faxineiro->h, &faxineiro->vel_y, &faxineiro->no_chao, *sala_atual, plataformas, total_plat, false, false);
        resolve_ladder_collisions(faxineiro->x, &faxineiro->y, faxineiro->w, faxineiro->h, &faxineiro->vel_y, &faxineiro->no_chao, 0.0f, *sala_atual, escadas, total_escadas, false);
        if (faxineiro->y + faxineiro->h / 2.0 > ALTURA_MAPA) {
            faxineiro->y = ALTURA_MAPA - (faxineiro->h / 2.0);
            faxineiro->vel_y = 0;
            faxineiro->no_chao = true;
        }
        atualizar_projeteis(projeteis, max_proj, *sala_atual,
                            plataformas, total_plat, escadas, total_escadas,
                            particulas, max_particulas);
        return;
    }

    if (faxineiro->timer_dano > 0) {
        faxineiro->timer_dano--;
    }
    if (faxineiro->timer_efeito_termico > 0) {
        faxineiro->timer_efeito_termico--;
        if (particulas != NULL && (faxineiro->timer_efeito_termico % 3 == 0)) {
            float rx = (((float)(rand() % 100) / 100.0f) - 0.5f) * faxineiro->body_w;
            float ry = ((float)(rand() % 100) / 100.0f) * faxineiro->body_h;
            float px = faxineiro->x + rx;
            float py = (faxineiro->y + (faxineiro->h / 2.0f)) - ry;
            instanciar_particula(particulas, max_particulas, px, py, 0.0f, -0.8f, 16.0f, PARTICULA_CALOR, al_map_rgb(255, 110, 20), 4.0f);
        }
    }

    if (faxineiro->timer_atravessar_plat > 0) {
        faxineiro->timer_atravessar_plat--;
    }

    // Verificar se o jogador está apoiado sobre uma plataforma atravessável e apertou S para descer
    bool iniciou_descida_plataforma = false;
    if (faxineiro->no_chao && input->acao_descer) {
        float pe_atual_plat = faxineiro->y + faxineiro->h / 2.0f;
        for (int p = 0; p < total_plat; p++) {
            if (plataformas[p].sala != *sala_atual || !plataformas[p].atravessavel) continue;
            Plataforma pl = plataformas[p];
            if (faxineiro->x + faxineiro->w / 2.0f > pl.x &&
                faxineiro->x - faxineiro->w / 2.0f < pl.x + pl.w &&
                fabsf(pe_atual_plat - pl.y) <= 4.0f) {
                faxineiro->timer_atravessar_plat = 3;
                faxineiro->y = pl.y - (faxineiro->h / 2.0f) + ELETRICA_PLAT_DESCER_IMPULSO_Y;
                if (faxineiro->vel_y < ELETRICA_PLAT_DESCER_VEL_Y_INICIAL) {
                    faxineiro->vel_y = ELETRICA_PLAT_DESCER_VEL_Y_INICIAL;
                }
                faxineiro->no_chao = false;
                faxineiro->escalando = false;
                iniciou_descida_plataforma = true;
                break;
            }
        }
    }

    // Verificar contato com escada vertical estilo marinheiro (direcao == 0)
    int indice_escada_vertical = -1;
    for (int e = 0; e < total_escadas; e++) {
        if (escadas[e].sala != *sala_atual || escadas[e].direcao != 0) continue;
        Escada esc = escadas[e];
        float player_left = faxineiro->x - faxineiro->body_w / 2.0f;
        float player_right = faxineiro->x + faxineiro->body_w / 2.0f;
        float player_top = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
        float player_bottom = faxineiro->y + faxineiro->h / 2.0f;

        if (player_right > esc.x && player_left < esc.x + esc.w &&
            player_bottom >= esc.y - 4.0f && player_top < esc.y + esc.h) {
            indice_escada_vertical = e;
            break;
        }
    }

    if (indice_escada_vertical == -1) {
        faxineiro->escalando = false;
    } else if (!faxineiro->escalando && !iniciou_descida_plataforma && faxineiro->timer_atravessar_plat <= 0) {
        Escada esc_v = escadas[indice_escada_vertical];
        float pe_atual = faxineiro->y + faxineiro->h / 2.0f;
        if (esc_v.y > 0.0f) {
            bool no_topo_escada = (pe_atual <= esc_v.y + 2.0f);
            bool na_base_escada = (pe_atual >= esc_v.y + esc_v.h - 2.0f);
            if ((no_topo_escada && input->acao_descer) ||
                (na_base_escada && input->acao_entrar) ||
                (!no_topo_escada && !na_base_escada && (input->acao_entrar || input->acao_descer))) {
                faxineiro->escalando = true;
                faxineiro->vel_y = 0.0f;
                faxineiro->no_chao = false;
                if (no_topo_escada && input->acao_descer) {
                    faxineiro->y += 2.0f;
                }
            }
        } else if (input->acao_entrar || input->acao_descer) {
            faxineiro->escalando = true;
            faxineiro->vel_y = 0.0f;
            faxineiro->no_chao = false;
        }
    }

    // Proximidade e animação das portas
    for (int i = 0; i < total_portas; i++) {
        if (portas[i].sala_origem != *sala_atual ||
            portas[i].tipo == 2 || portas[i].tipo == PORTA_TIPO_INVISIVEL_DEBUG) continue;

        bool prox_x = (faxineiro->x + faxineiro->w / 2 > portas[i].x - 15) &&
                      (faxineiro->x - faxineiro->w / 2 < portas[i].x + portas[i].w + 15);

        float chao_porta = portas[i].y + portas[i].h;
        float pe_jogador = faxineiro->y + faxineiro->h / 2.0;
        bool mesmo_nivel = (fabs(pe_jogador - chao_porta) <= 5.0);

        bool porta_19_21_travada = (*sala_atual == SALA19_SALA_ID &&
                                    portas[i].destino_sala == CENTRAL_SALA_ID &&
                                    porta_sala19_bloqueada);

        if (prox_x && mesmo_nivel) {
            portas[i].jogador_perto = true;
            if (porta_19_21_travada) {
                portas[i].timer_animacao = 0; /* porta permanece fechada enquanto bloqueada */
            } else if (portas[i].timer_animacao < 30) {
                portas[i].timer_animacao++;
            }
        } else {
            portas[i].jogador_perto = false;
            if (portas[i].timer_animacao > 0) portas[i].timer_animacao--;
        }
    }

    // Interação de entrada nas portas normais (desativada durante escalada ou sobre a escada vertical)
    if (input->acao_entrar && !faxineiro->escalando && indice_escada_vertical == -1) {
        for (int i = 0; i < total_portas; i++) {
            Porta p = portas[i];
            if (p.sala_origem != *sala_atual ||
                p.tipo == 2 || p.tipo == PORTA_TIPO_INVISIVEL_DEBUG) continue;

            float chao_porta = p.y + p.h;
            float pe_jogador = faxineiro->y + faxineiro->h / 2.0;

            if (faxineiro->x > p.x && faxineiro->x < p.x + p.w && fabs(pe_jogador - chao_porta) <= 5.0) {
                if (*sala_atual == LAB_SOLIDOS_SALA_ID && anomalia && anomalia->boss_porta_bloqueada) {
                    instanciar_texto_flutuante(textos, max_textos, faxineiro->x,
                                               (faxineiro->y + (faxineiro->h * 0.5f)) - faxineiro->body_h - 10.0f,
                                               FALA_BOSS_ZERO_SAIDA_BLOQUEADA, al_map_rgb(255, 90, 70));
                    input->acao_entrar = false;
                    break;
                }

                if (*sala_atual == SALA19_SALA_ID && p.destino_sala == CENTRAL_SALA_ID &&
                    porta_sala19_bloqueada) {
                    instanciar_texto_flutuante(textos, max_textos, faxineiro->x,
                                               (faxineiro->y + (faxineiro->h * 0.5f)) - faxineiro->body_h - 10.0f,
                                               FALA_PORTA_SALA19_BLOQUEADA, al_map_rgb(255, 90, 70));
                    input->acao_entrar = false;
                    break;
                }

                *estado_fade = 1;
                *proxima_sala = p.destino_sala;

                for (int j = 0; j < total_portas; j++) {
                    if (portas[j].sala_origem == p.destino_sala && portas[j].destino_sala == *sala_atual) {
                        *proximo_x = portas[j].x + (portas[j].w / 2.0);
                        *proximo_chao_y = (portas[j].tipo == 2) ? 180.0 : (portas[j].y + portas[j].h);
                        break;
                    }
                }

                input->acao_entrar = false;
                if (*sala_atual == anomalia->sala_origem && anomalia->ativo && !anomalia->morto &&
                    !inimigo_preso_laboratorio(anomalia)) {
                    float abs_dist_x = fabs(faxineiro->x - anomalia->x);
                    float player_top = (faxineiro->y + faxineiro->h / 2.0) - faxineiro->body_h;
                    float player_bottom = faxineiro->y + faxineiro->h / 2.0;
                    float anomalia_top = anomalia->y - anomalia->h / 2.0;
                    float anomalia_bottom = anomalia->y + anomalia->h / 2.0;

                    float margem_vertical = (*sala_atual == ELETRICA_SALA_ID || faxineiro->tutorial_sala1_feito)
                        ? ELETRICA_INIMIGO_DETECCAO_VERTICAL : 0.0f;
                    bool toque_vertical = (player_bottom >= anomalia_top - margem_vertical) &&
                                          (player_top <= anomalia_bottom + margem_vertical);

                    if (abs_dist_x <= anomalia->raio_visao && toque_vertical) {
                        anomalia->timer_agro = ELETRICA_INIMIGO_TEMPO_AGRO_FRAMES;
                        anomalia->alvo_x = p.x + p.w / 2;
                    }
                }
                break;
            }
        }
    }

    bool em_areia_movedica = false;
    if (*sala_atual == anomalia->sala_origem && anomalia->ativo &&
        anomalia->frame_atual >= 1 && anomalia->frame_atual <= 3 &&
        !inimigo_preso_laboratorio(anomalia)) {
        float p_left_chk = faxineiro->x - faxineiro->body_w / 2.0f;
        float p_right_chk = faxineiro->x + faxineiro->body_w / 2.0f;
        float p_top_chk = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
        float p_bottom_chk = faxineiro->y + faxineiro->h / 2.0f;

        bool col_visc_x = (p_right_chk > anomalia->x - anomalia->w / 2.0f) && (p_left_chk < anomalia->x + anomalia->w / 2.0f);
        bool col_visc_y = (p_bottom_chk >= anomalia->y - anomalia->h / 2.0f - 2.0f) && (p_top_chk <= anomalia->y + anomalia->h / 2.0f);
        if (col_visc_x && col_visc_y) {
            em_areia_movedica = true;
        }
    }

    float velocidade_atual = em_areia_movedica ? (faxineiro->velocidade * 0.45f) : faxineiro->velocidade;
    float vel_x_aplicada = input->eixo_x * velocidade_atual + faxineiro->vel_x_knockback;
    if (fabsf(faxineiro->vel_x_knockback) > 0.01f) {
        faxineiro->vel_x_knockback *= 0.86f;
        if (fabsf(faxineiro->vel_x_knockback) < 0.05f) faxineiro->vel_x_knockback = 0.0f;
    }
    float futuro_x = faxineiro->x + vel_x_aplicada;

    if (faxineiro->escalando && indice_escada_vertical != -1) {
        Escada esc = escadas[indice_escada_vertical];

        if (input->eixo_x == 0) {
            faxineiro->x = esc.x + (esc.w / 2.0);
        } else {
            faxineiro->x = futuro_x;
            if (input->eixo_x > 0) faxineiro->direcao_atual = DIR_DIREITA;
            else if (input->eixo_x < 0) faxineiro->direcao_atual = DIR_ESQUERDA;

            if (!input->acao_entrar && !input->acao_descer) {
                float pe_jogador = faxineiro->y + faxineiro->h / 2.0;
                for (int p = 0; p < total_plat; p++) {
                    if (plataformas[p].sala != *sala_atual) continue;
                    if (fabs(pe_jogador - plataformas[p].y) <= 10.0) {
                        faxineiro->y = plataformas[p].y - (faxineiro->h / 2.0);
                        break;
                    }
                }
            }

            if (faxineiro->x - faxineiro->body_w / 2.0 < limite_min_x) faxineiro->x = limite_min_x + faxineiro->body_w / 2.0;
            if (faxineiro->x + faxineiro->body_w / 2.0 > limite_mapa_x) faxineiro->x = limite_mapa_x - faxineiro->body_w / 2.0;

            float player_left = faxineiro->x - faxineiro->body_w / 2.0;
            float player_right = faxineiro->x + faxineiro->body_w / 2.0;
            if (player_right <= esc.x || player_left >= esc.x + esc.w) {
                faxineiro->escalando = false;
            }
        }

        if (faxineiro->escalando) {
            faxineiro->vel_y = 0;
            faxineiro->no_chao = false;

            if (input->acao_entrar) {
                faxineiro->y -= velocidade_atual;
            } else if (input->acao_descer) {
                faxineiro->y += velocidade_atual;
            }

            float min_y = (esc.y > 0.0f)
                ? (esc.y - (faxineiro->h / 2.0f))
                : (esc.y + faxineiro->body_h - (faxineiro->h / 2.0f));
            float max_y = esc.y + esc.h - (faxineiro->h / 2.0f);

            // Escadaria 04 (Sala 29): inimigo magnetico preso no topo bloqueia o topo, mas nao impede subida pela escada
            bool topo_escada4_bloqueado = false;
            if (*sala_atual == 29 && anomalia && anomalia->ativo && anomalia->sala_origem == 29 &&
                anomalia->preso_topo_escada) {
                topo_escada4_bloqueado = true;
            }

            if (faxineiro->y <= min_y) {
                faxineiro->y = min_y;
                if (esc.y > 0.0f && input->acao_entrar) {
                    faxineiro->escalando = false;
                    faxineiro->no_chao = true;
                    faxineiro->vel_y = 0.0f;
                }
            }
            if (faxineiro->y >= max_y) {
                faxineiro->y = max_y;
                if (esc.y > 0.0f && input->acao_descer) {
                    faxineiro->escalando = false;
                    faxineiro->no_chao = true;
                    faxineiro->vel_y = 0.0f;
                }
            }

            // Transição entre andares pelas caixas invisíveis (tipo == 2) no topo e base da escada
            float player_left = faxineiro->x - faxineiro->body_w / 2.0;
            float player_right = faxineiro->x + faxineiro->body_w / 2.0;
            float player_top = (faxineiro->y + faxineiro->h / 2.0) - faxineiro->body_h;
            float player_bottom = faxineiro->y + faxineiro->h / 2.0;

            for (int i = 0; i < total_portas; i++) {
                Porta p = portas[i];
                if (p.sala_origem != *sala_atual || p.tipo != 2) continue;

                bool colide_caixa = (player_right > p.x) && (player_left < p.x + p.w) &&
                                    (player_bottom > p.y) && (player_top < p.y + p.h);
                bool caixa_topo = (p.y < ALTURA_MAPA / 2.0);

                // Desativa o gatilho de subida da Escadaria 04 enquanto o inimigo magnetico ocupa o topo
                if (caixa_topo && topo_escada4_bloqueado) {
                    continue;
                }

                if (colide_caixa && ((caixa_topo && input->acao_entrar) || (!caixa_topo && input->acao_descer))) {
                    *estado_fade = 1;
                    *proxima_sala = p.destino_sala;
                    *proximo_x = p.x + (p.w / 2.0);
                    *proximo_chao_y = 180.0;

                    for (int j = 0; j < total_portas; j++) {
                        if (portas[j].sala_origem == p.destino_sala && portas[j].destino_sala == *sala_atual) {
                            *proximo_x = portas[j].x + (portas[j].w / 2.0);
                            *proximo_chao_y = (portas[j].tipo == 2) ? 180.0 : (portas[j].y + portas[j].h);
                            break;
                        }
                    }
                    break;
                }
            }
        }
    }

    if (!faxineiro->escalando) {
        // Colisão horizontal com escadas/rampas (sala 19: sem bloqueio por trás)
        for (int e = 0; e < total_escadas; e++) {
            if (escadas[e].sala != *sala_atual || escadas[e].direcao == 0) continue;
            Escada esc = escadas[e];
            float pe_jogador = faxineiro->y + faxineiro->h / 2.0;

            if (pe_jogador > esc.y + 4.0 && pe_jogador - faxineiro->h < esc.y + esc.h) {
                if (*sala_atual == SALA19_SALA_ID) continue;
                if (esc.direcao == 1) {
                    if (vel_x_aplicada < 0 && faxineiro->x - faxineiro->w / 2.0 >= esc.x + esc.w - 5.0 && futuro_x - faxineiro->w / 2.0 < esc.x + esc.w) {
                        futuro_x = esc.x + esc.w + faxineiro->w / 2.0;
                    }
                } else if (esc.direcao == -1) {
                    if (vel_x_aplicada > 0 && faxineiro->x + faxineiro->w / 2.0 <= esc.x + 5.0 && futuro_x + faxineiro->w / 2.0 > esc.x) {
                        futuro_x = esc.x - faxineiro->w / 2.0;
                    }
                }
            }
        }

        if (!colisao_prop3_banheiro_ativo(futuro_x, faxineiro->y, faxineiro->w, faxineiro->h, *sala_atual, false)) {
            faxineiro->x = futuro_x;
        }
        if (input->eixo_x > 0) faxineiro->direcao_atual = DIR_DIREITA; else if (input->eixo_x < 0) faxineiro->direcao_atual = DIR_ESQUERDA;

        if (faxineiro->x - faxineiro->body_w / 2 < limite_min_x) faxineiro->x = limite_min_x + faxineiro->body_w / 2;
        if (faxineiro->x + faxineiro->body_w / 2 > limite_mapa_x) faxineiro->x = limite_mapa_x - faxineiro->body_w / 2;

        // Gravidade e movimento vertical
        faxineiro->vel_y += GRAVIDADE;
        faxineiro->y += faxineiro->vel_y;
        faxineiro->no_chao = false;

        // Resolução de colisões com plataformas e escadas (respeitando o grace timer de descida com S)
        bool ignorar_plat_atravessavel = input->acao_descer || (faxineiro->timer_atravessar_plat > 0);
        resolve_platform_collisions(faxineiro->x, &faxineiro->y, faxineiro->w, faxineiro->h, &faxineiro->vel_y, &faxineiro->no_chao, *sala_atual, plataformas, total_plat, ignorar_plat_atravessavel, false);
        resolve_ladder_collisions(faxineiro->x, &faxineiro->y, faxineiro->w, faxineiro->h, &faxineiro->vel_y, &faxineiro->no_chao, input->eixo_x, *sala_atual, escadas, total_escadas, ignorar_plat_atravessavel);

        if (faxineiro->y + faxineiro->h / 2.0 > ALTURA_MAPA) {
            faxineiro->y = ALTURA_MAPA - (faxineiro->h / 2.0);
            faxineiro->vel_y = 0;
            faxineiro->no_chao = true;
        }
    }

    // Sala 11 (Fase da Elétrica): Barreira de choque vertical (altura que impede pulo limpo por cima) e knockback oposto
    // Desativada definitivamente assim que o inimigo condutor fecha o circuito (puzzle_eletrica_resolvido == true)
    if (*sala_atual == ELETRICA_SALA_ID && (ELETRICA_CHOQUE_SEMPRE_ATIVO || !puzzle_eletrica_resolvido)) {
        if (ELETRICA_CHOQUE_EMITIR_FAISCAS_CONTINUAS && particulas != NULL) {
            static int timer_faisca_chao = 0;
            timer_faisca_chao++;
            if (timer_faisca_chao >= ELETRICA_FAISCA_INTERVALO_FRAMES) {
                timer_faisca_chao = 0;
                for (int f = 0; f < ELETRICA_FAISCA_QTD_POR_CICLO; f++) {
                    float pct_x = (float)(rand() % 100) / 100.0f;
                    float pct_y = (float)(rand() % 100) / 100.0f;
                    float fx = ELETRICA_CHOQUE_X1 + pct_x * ELETRICA_CHOQUE_W;
                    float fy = ELETRICA_CHOQUE_BASE_Y - 1.0f - (pct_y * (ELETRICA_CHOQUE_H - 2.0f));
                    float fvx = (((float)(rand() % 200) / 100.0f) - 1.0f) * ELETRICA_FAISCA_VEL_X_MAX;
                    float fvy = -(ELETRICA_FAISCA_VEL_Y_MIN +
                                  ((float)(rand() % 100) / 100.0f) * (ELETRICA_FAISCA_VEL_Y_MAX - ELETRICA_FAISCA_VEL_Y_MIN));
                    float dist_ate_topo = fy - ELETRICA_CHOQUE_TOPO_Y;
                    float vida_max_coluna = (fabsf(fvy) > 0.1f) ? (dist_ate_topo / fabsf(fvy)) + 4.0f : ELETRICA_FAISCA_VIDA_FRAMES;
                    float vida_faisca = (vida_max_coluna < ELETRICA_FAISCA_VIDA_FRAMES) ? vida_max_coluna : ELETRICA_FAISCA_VIDA_FRAMES;
                    if (vida_faisca < 5.0f) vida_faisca = 5.0f;
                    ALLEGRO_COLOR cor_faisca = (rand() % 2 == 0)
                        ? al_map_rgb(255, 240, 90)
                        : al_map_rgb(100, 235, 255);
                    instanciar_particula(particulas, max_particulas, fx, fy, fvx, fvy,
                                         vida_faisca, PARTICULA_CHOQUE, cor_faisca, ELETRICA_FAISCA_TAMANHO);
                }
            }
        }

        float p_left_chq = faxineiro->x - faxineiro->body_w / 2.0f;
        float p_right_chq = faxineiro->x + faxineiro->body_w / 2.0f;
        float p_top_chq = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
        float p_bottom_chq = faxineiro->y + faxineiro->h / 2.0f;

        // Hitbox vertical configurável (ELETRICA_CHOQUE_TOPO_Y até ELETRICA_CHOQUE_BASE_Y) que impede pulo por cima
        float chq_x1 = ELETRICA_CHOQUE_X1;
        float chq_x2 = ELETRICA_CHOQUE_X2;
        float chq_y1 = ELETRICA_CHOQUE_TOPO_Y;
        float chq_y2 = ELETRICA_CHOQUE_BASE_Y;

        if (p_right_chq > chq_x1 && p_left_chq < chq_x2 &&
            p_bottom_chq > chq_y1 && p_top_chq < chq_y2) {
            // Direção horizontal oposta ao movimento/aproximação do jogador
            float dir_kb_choque = 0.0f;
            if (input->eixo_x > 0.01f || vel_x_aplicada > 0.05f) {
                dir_kb_choque = -1.0f;
            } else if (input->eixo_x < -0.01f || vel_x_aplicada < -0.05f) {
                dir_kb_choque = 1.0f;
            } else if (faxineiro->x < ELETRICA_CHOQUE_X) {
                dir_kb_choque = -1.0f;
            } else if (faxineiro->x > ELETRICA_CHOQUE_X) {
                dir_kb_choque = 1.0f;
            } else if (faxineiro->direcao_atual == DIR_DIREITA) {
                dir_kb_choque = -1.0f;
            } else {
                dir_kb_choque = 1.0f;
            }

            faxineiro->vel_x_knockback = dir_kb_choque * ELETRICA_CHOQUE_KNOCKBACK_X;
            faxineiro->vel_y = ELETRICA_CHOQUE_KNOCKBACK_Y;
            faxineiro->no_chao = false;
            faxineiro->escalando = false;

            if (dir_kb_choque < 0.0f && faxineiro->x + faxineiro->body_w / 2.0f > chq_x1) {
                faxineiro->x = chq_x1 - (faxineiro->body_w / 2.0f) - 1.0f;
            } else if (dir_kb_choque > 0.0f && faxineiro->x - faxineiro->body_w / 2.0f < chq_x2) {
                faxineiro->x = chq_x2 + (faxineiro->body_w / 2.0f) + 1.0f;
            }

            if (faxineiro->timer_dano == 0 && !faxineiro->debug_invulneravel) {
                faxineiro->barra_vida -= ELETRICA_CHOQUE_DANO;
                if (faxineiro->barra_vida < 0.0f) faxineiro->barra_vida = 0.0f;
                faxineiro->timer_dano = ELETRICA_CHOQUE_COOLDOWN_FRAMES;
                if (faxineiro->barra_vida <= 0.0f) {
                    faxineiro->morreu = true;
                }
            }

            if (particulas != NULL) {
                for (int f = 0; f < ELETRICA_FAISCA_QTD_IMPACTO; f++) {
                    float fx = ELETRICA_CHOQUE_X1 + ((float)(rand() % 100) / 100.0f) * ELETRICA_CHOQUE_W;
                    float fy = ELETRICA_CHOQUE_BASE_Y - 1.0f - (((float)(rand() % 100) / 100.0f) * ELETRICA_CHOQUE_H);
                    float fvx = (((float)(rand() % 200) / 100.0f) - 1.0f) * (ELETRICA_FAISCA_VEL_X_MAX * 1.5f);
                    float fvy = -(ELETRICA_FAISCA_VEL_Y_MIN + ((float)(rand() % 100) / 100.0f) * ELETRICA_FAISCA_VEL_Y_MAX);
                    ALLEGRO_COLOR cor_imp = (f % 2 == 0) ? al_map_rgb(255, 245, 110) : al_map_rgb(120, 240, 255);
                    instanciar_particula(particulas, max_particulas, fx, fy, fvx, fvy,
                                         ELETRICA_FAISCA_VIDA_FRAMES, PARTICULA_CHOQUE, cor_imp, ELETRICA_FAISCA_TAMANHO + 1.0f);
                }
            }
        }
    }

    // Colisão com Inimigo (Golem Termossensível)
    if (*sala_atual == anomalia->sala_origem && anomalia->ativo &&
        !inimigo_preso_laboratorio(anomalia)) {
        float p_left = faxineiro->x - faxineiro->body_w / 2.0f;
        float p_right = faxineiro->x + faxineiro->body_w / 2.0f;
        float p_top = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
        float p_bottom = faxineiro->y + faxineiro->h / 2.0f;
        float pe_anterior = (faxineiro->y - faxineiro->vel_y) + faxineiro->h / 2.0f;

        bool colide_corpo_x = (p_right > anomalia->x - anomalia->w / 2.0f) && (p_left < anomalia->x + anomalia->w / 2.0f);
        bool colide_corpo_y = (p_bottom >= anomalia->y - anomalia->h / 2.0f - 1.0f) && (p_top <= anomalia->y + anomalia->h / 2.0f);

        bool colide_inimigo_x = (faxineiro->x + faxineiro->w / 2.0f > anomalia->x - anomalia->w / 2.0f) &&
                                (faxineiro->x - faxineiro->w / 2.0f < anomalia->x + anomalia->w / 2.0f);
        bool colide_inimigo_y = (faxineiro->y + faxineiro->h / 2.0f >= anomalia->y - anomalia->h / 2.0f - 1.0f) &&
                                (faxineiro->y - faxineiro->h / 2.0f <= anomalia->y + anomalia->h / 2.0f);

        bool eh_capsula_decaimento = (anomalia->tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) ||
                                     (anomalia->numero_atomico > 0 && anomalia->numero_atomico <= MAX_ELEMENTOS &&
                                      tabela_periodica[anomalia->numero_atomico].tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO);

        if (eh_capsula_decaimento) {
            // Contato direto com a cápsula de decaimento nuclear sobe a radiação na hora (sem tratar como inimigo comum)
            if (((colide_inimigo_x && colide_inimigo_y) || (colide_corpo_x && colide_corpo_y)) &&
                !faxineiro->debug_invulneravel) {
                faxineiro->barra_radio += (DEPOSITO_CAPSULA_RAD_POR_SEG / (float)FPS);
                if (faxineiro->barra_radio > 100.0f) faxineiro->barra_radio = 100.0f;
                float teto_vida = 100.0f - faxineiro->barra_radio;
                if (teto_vida < 0.0f) teto_vida = 0.0f;
                if (faxineiro->barra_vida > teto_vida) {
                    faxineiro->barra_vida = teto_vida;
                }
            }
        } else {
            if ((colide_inimigo_x && colide_inimigo_y) || (colide_corpo_x && colide_corpo_y)) {
                anomalia->recebendo_calor = true;
                anomalia->recebendo_calor_jogador = true;

                // Dano elétrico e empurrão (knockback) se o inimigo estiver eletrificado pelo curto-circuito (apenas enquanto a energia não foi desativada)
                if (anomalia->timer_eletrificado > 0.0f && (*sala_atual != ELETRICA_SALA_ID || !puzzle_eletrica_resolvido)) {
                    if (faxineiro->timer_dano <= 0 && !faxineiro->debug_invulneravel) {
                        faxineiro->barra_vida -= 15.0f;
                        if (faxineiro->barra_vida < 0.0f) {
                            faxineiro->barra_vida = 0.0f;
                        }
                        faxineiro->timer_dano = 60;
                        instanciar_texto_flutuante(textos, max_textos, faxineiro->x, p_top - 10.0f, "-15", al_map_rgb(255, 240, 60));
                    }
                    float dir_choque = (faxineiro->x < anomalia->x) ? -1.0f : 1.0f;
                    faxineiro->vel_x_knockback = dir_choque * 4.5f;
                    faxineiro->vel_y = -3.0f;
                    faxineiro->no_chao = false;
                    faxineiro->escalando = false;
                }

                // Dano térmico por "tick" (I-Frames de 60 frames / 1s) ao colidir com elemento quente (>= 525 °C / Ponto de Draper)
                if (anomalia->temperatura >= PONTO_DRAPER && faxineiro->timer_dano <= 0 && !faxineiro->debug_invulneravel) {
                    faxineiro->barra_vida -= 10.0f;
                    if (faxineiro->barra_vida < 0.0f) {
                        faxineiro->barra_vida = 0.0f;
                    }
                    faxineiro->timer_dano = 60;
                    instanciar_texto_flutuante(textos, max_textos, faxineiro->x, p_top - 10.0f, "-10", al_map_rgb(255, 0, 0));
                }
            }

            if (anomalia->frame_atual == 0) {
            // Estágio 1 (100% Sólido): Plataforma firme por cima; se morto, pode ser empurrado pelas laterais
            float topo_inimigo = anomalia->y - anomalia->h / 2.0f;
            bool sobre_topo_x = (p_right > anomalia->x - anomalia->w / 2.0f + 2.0f) &&
                                (p_left < anomalia->x + anomalia->w / 2.0f - 2.0f);

            if (!faxineiro->escalando && faxineiro->vel_y >= 0.0f && sobre_topo_x &&
                pe_anterior <= topo_inimigo + 4.0f && p_bottom >= topo_inimigo - 1.0f) {
                faxineiro->y = topo_inimigo - faxineiro->h / 2.0f;
                faxineiro->vel_y = 0.0f;
                faxineiro->no_chao = true;
                anomalia->recebendo_calor = true;
                anomalia->recebendo_calor_jogador = true;
            } else if (anomalia->morto && colide_corpo_x && p_bottom > topo_inimigo + 4.0f && p_top < anomalia->y + anomalia->h / 2.0f) {
                // Empurrar carcaça sólida horizontalmente
                anomalia->recebendo_calor = true;
                anomalia->recebendo_calor_jogador = true;
                float empurrao = input->eixo_x * (faxineiro->velocidade * 0.65f);
                if (input->eixo_x > 0.0f && faxineiro->x < anomalia->x) {
                    float novo_inim_x = anomalia->x + empurrao;
                    for (int e = 0; e < total_escadas; e++) {
                        if (escadas[e].sala != *sala_atual || escadas[e].direcao == 0) continue;
                        Escada esc = escadas[e];
                        if (anomalia->y + anomalia->h / 2.0f > esc.y + 4.0f && anomalia->y - anomalia->h / 2.0f < esc.y + esc.h) {
                            if (esc.direcao == -1 && novo_inim_x + anomalia->w / 2.0f > esc.x) {
                                novo_inim_x = esc.x - anomalia->w / 2.0f;
                            }
                        }
                    }
                    if (novo_inim_x + anomalia->w / 2.0f > limite_mapa_x) {
                        novo_inim_x = limite_mapa_x - anomalia->w / 2.0f;
                    }
                    anomalia->x = novo_inim_x;
                    faxineiro->x = anomalia->x - anomalia->w / 2.0f - faxineiro->body_w / 2.0f;
                } else if (input->eixo_x < 0.0f && faxineiro->x > anomalia->x) {
                    float novo_inim_x = anomalia->x + empurrao;
                    for (int e = 0; e < total_escadas; e++) {
                        if (escadas[e].sala != *sala_atual || escadas[e].direcao == 0) continue;
                        Escada esc = escadas[e];
                        if (anomalia->y + anomalia->h / 2.0f > esc.y + 4.0f && anomalia->y - anomalia->h / 2.0f < esc.y + esc.h) {
                            if (esc.direcao == 1 && novo_inim_x - anomalia->w / 2.0f < esc.x + esc.w) {
                                novo_inim_x = esc.x + esc.w + anomalia->w / 2.0f;
                            }
                        }
                    }
                    if (novo_inim_x - anomalia->w / 2.0f < limite_min_x) {
                        novo_inim_x = limite_min_x + anomalia->w / 2.0f;
                    }
                    anomalia->x = novo_inim_x;
                    faxineiro->x = anomalia->x + anomalia->w / 2.0f + faxineiro->body_w / 2.0f;
                } else {
                    if (faxineiro->x < anomalia->x) {
                        faxineiro->x = anomalia->x - anomalia->w / 2.0f - faxineiro->body_w / 2.0f;
                    } else {
                        faxineiro->x = anomalia->x + anomalia->w / 2.0f + faxineiro->body_w / 2.0f;
                    }
                }
                if (faxineiro->x - faxineiro->body_w / 2.0f < limite_min_x) faxineiro->x = limite_min_x + faxineiro->body_w / 2.0f;
                if (faxineiro->x + faxineiro->body_w / 2.0f > limite_mapa_x) faxineiro->x = limite_mapa_x - faxineiro->body_w / 2.0f;
            }
        } else if (anomalia->frame_atual >= 1 && anomalia->frame_atual <= 3) {
            // Estágios 2, 3 e 4 (Viscoso / Areia Movediça): O topo afunda proporcionalmente ao progresso de fusão
            DadosElemento dados_anom = tabela_periodica[anomalia->numero_atomico];
            float pf = dados_anom.ponto_fusao;
            float progresso_fusao = 0.0f;
            if (anomalia->tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO || pf >= TEMP_INDETERMINADA) {
                progresso_fusao = 0.0f;
            } else if (pf <= 20.0f) {
                progresso_fusao = (anomalia->temperatura >= pf) ? 1.0f : 0.0f;
            } else {
                float janela = (pf - 20.0f) * 0.25f;
                if (janela > 40.0f) janela = 40.0f;
                float inicio_fusao = pf - janela;
                if (janela > 0.0001f && anomalia->temperatura >= inicio_fusao) {
                    progresso_fusao = (anomalia->temperatura - inicio_fusao) / janela;
                }
            }
            if (progresso_fusao < 0.0f) progresso_fusao = 0.0f;
            if (progresso_fusao > 1.0f) progresso_fusao = 1.0f;

            float afundamento = progresso_fusao * (anomalia->h * 0.65f);
            float topo_efetivo = (anomalia->y - anomalia->h / 2.0f) + afundamento;
            bool sobre_visc_x = (p_right > anomalia->x - anomalia->w / 2.0f + 2.0f) &&
                                (p_left < anomalia->x + anomalia->w / 2.0f - 2.0f);

            if (!faxineiro->escalando && faxineiro->vel_y >= 0.0f && sobre_visc_x &&
                pe_anterior <= topo_efetivo + 5.0f && p_bottom >= topo_efetivo - 1.5f) {
                faxineiro->y = topo_efetivo - faxineiro->h / 2.0f;
                faxineiro->vel_y = 0.0f;
                faxineiro->no_chao = true;
                em_areia_movedica = true;
                anomalia->recebendo_calor = true;
                anomalia->recebendo_calor_jogador = true;
            }
        }
        // Estágio 5 (frame_atual == 4, 100% Líquido): Poça no chão, atravessa livremente sem bloqueio
        }
    }

    // Pulo (desativado enquanto estiver escalando)
    if (!faxineiro->escalando && input->pulo && faxineiro->no_chao) {
        faxineiro->vel_y = em_areia_movedica ? (FORCA_PULO * 0.7f) : FORCA_PULO;
        faxineiro->no_chao = false;
    }

    // Animação
    bool movendo_agora = (input->eixo_x != 0) || (faxineiro->escalando && (input->acao_entrar || input->acao_descer));
    if (movendo_agora != faxineiro->esta_andando) {
        faxineiro->esta_andando = movendo_agora;
        faxineiro->frame_atual = 0;
        faxineiro->tempo_animacao = 0;
    }
    faxineiro->tempo_animacao++;
    int limite_tempo = faxineiro->esta_andando ? 10 : 30;
    if (faxineiro->tempo_animacao >= limite_tempo) {
        faxineiro->tempo_animacao = 0; faxineiro->frame_atual++;
        if (faxineiro->esta_andando) { if (faxineiro->frame_atual > 3) faxineiro->frame_atual = 0; }
        else { if (faxineiro->frame_atual > 1) faxineiro->frame_atual = 0; }
    }

    // Itens (Mop, Soprador e Ima) - Pegar
    if (input->acao_pegar) {
        float player_top_item = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
        bool mop_alcance = false;
        float dist_sq_mop = 999999.0f;
        if (arma_mop->no_chao && arma_mop->sala_origem == *sala_atual && !faxineiro->possui_mop) {
            float dx_item = faxineiro->x - arma_mop->x;
            float dy_item = faxineiro->y - arma_mop->y;
            dist_sq_mop = (dx_item * dx_item) + (dy_item * dy_item);
            if (dist_sq_mop <= (arma_mop->raio_interacao * arma_mop->raio_interacao)) {
                mop_alcance = true;
            }
        }

        bool sop_alcance = false;
        float dist_sq_sop = 999999.0f;
        if (arma_soprador->no_chao && arma_soprador->sala_origem == *sala_atual && !faxineiro->possui_soprador) {
            float dx_sop = faxineiro->x - arma_soprador->x;
            float dy_sop = faxineiro->y - arma_soprador->y;
            dist_sq_sop = (dx_sop * dx_sop) + (dy_sop * dy_sop);
            if (dist_sq_sop <= (arma_soprador->raio_interacao * arma_soprador->raio_interacao)) {
                sop_alcance = true;
            }
        }

        bool ima_alcance = false;
        float dist_sq_ima = 999999.0f;
        if (arma_ima && arma_ima->no_chao && arma_ima->sala_origem == *sala_atual && !faxineiro->possui_ima) {
            float dx_ima = faxineiro->x - arma_ima->x;
            float dy_ima = faxineiro->y - arma_ima->y;
            dist_sq_ima = (dx_ima * dx_ima) + (dy_ima * dy_ima);
            if (dist_sq_ima <= (arma_ima->raio_interacao * arma_ima->raio_interacao)) {
                ima_alcance = true;
            }
        }

        // Pega com sucesso O PRIMEIRO item detectado na colisão (o mais próximo); para o segundo aperta E de novo
        if (mop_alcance && (!sop_alcance || dist_sq_mop <= dist_sq_sop) && (!ima_alcance || dist_sq_mop <= dist_sq_ima)) {
            arma_mop->no_chao = false;
            faxineiro->possui_mop = true;
            if (faxineiro->arma_slot_1 == ARMA_NENHUMA) {
                faxineiro->arma_slot_1 = ARMA_MOP;
            } else if (faxineiro->arma_slot_2 == ARMA_NENHUMA) {
                faxineiro->arma_slot_2 = ARMA_MOP;
            } else if (faxineiro->arma_slot_3 == ARMA_NENHUMA) {
                faxineiro->arma_slot_3 = ARMA_MOP;
            }
            if (faxineiro->arma_equipada == ARMA_NENHUMA) {
                faxineiro->arma_equipada = ARMA_MOP;
            }
            instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top_item - 10.0f, FALA_FLUTUANTE_PEGAR_MOP, al_map_rgb(255, 255, 255));
            input->acao_pegar = false;
        } else if (sop_alcance && (!ima_alcance || dist_sq_sop <= dist_sq_ima)) {
            arma_soprador->no_chao = false;
            faxineiro->possui_soprador = true;
            if (faxineiro->arma_slot_1 == ARMA_NENHUMA) {
                faxineiro->arma_slot_1 = ARMA_SOPRADOR;
            } else if (faxineiro->arma_slot_2 == ARMA_NENHUMA) {
                faxineiro->arma_slot_2 = ARMA_SOPRADOR;
            } else if (faxineiro->arma_slot_3 == ARMA_NENHUMA) {
                faxineiro->arma_slot_3 = ARMA_SOPRADOR;
            }
            if (faxineiro->arma_equipada == ARMA_NENHUMA) {
                faxineiro->arma_equipada = ARMA_SOPRADOR;
            }
            instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top_item - 10.0f, FALA_FLUTUANTE_PEGAR_SOPRADOR, al_map_rgb(255, 255, 255));
            input->acao_pegar = false;
        } else if (ima_alcance) {
            arma_ima->no_chao = false;
            faxineiro->possui_ima = true;
            if (faxineiro->arma_slot_1 == ARMA_NENHUMA) {
                faxineiro->arma_slot_1 = ARMA_IMA;
            } else if (faxineiro->arma_slot_2 == ARMA_NENHUMA) {
                faxineiro->arma_slot_2 = ARMA_IMA;
            } else if (faxineiro->arma_slot_3 == ARMA_NENHUMA) {
                faxineiro->arma_slot_3 = ARMA_IMA;
            }
            faxineiro->arma_equipada = ARMA_IMA;
            instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top_item - 10.0f, FALA_FLUTUANTE_PEGAR_IMA, al_map_rgb(130, 210, 255));
            input->acao_pegar = false;
        }

        faxineiro->possui_arma = (faxineiro->possui_mop || faxineiro->possui_soprador || faxineiro->possui_ima);
    }

    // Itens (Mop, Soprador e Ima) - Soltar arma equipada
    if (input->acao_soltar) {
        if (faxineiro->arma_equipada == ARMA_MOP && faxineiro->possui_mop) {
            arma_mop->no_chao = true;
            arma_mop->x = faxineiro->x;
            arma_mop->y = faxineiro->y;
            arma_mop->vel_y = 0.0f;
            arma_mop->sala_origem = *sala_atual;
            faxineiro->possui_mop = false;
            if (faxineiro->arma_slot_1 == ARMA_MOP) {
                faxineiro->arma_slot_1 = faxineiro->arma_slot_2;
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_2 == ARMA_MOP) {
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_3 == ARMA_MOP) {
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            }
            faxineiro->arma_equipada = faxineiro->arma_slot_1;
            input->acao_soltar = false;
        } else if (faxineiro->arma_equipada == ARMA_SOPRADOR && faxineiro->possui_soprador) {
            arma_soprador->no_chao = true;
            arma_soprador->x = faxineiro->x;
            arma_soprador->y = faxineiro->y;
            arma_soprador->vel_y = 0.0f;
            arma_soprador->sala_origem = *sala_atual;
            faxineiro->possui_soprador = false;
            if (faxineiro->arma_slot_1 == ARMA_SOPRADOR) {
                faxineiro->arma_slot_1 = faxineiro->arma_slot_2;
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_2 == ARMA_SOPRADOR) {
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_3 == ARMA_SOPRADOR) {
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            }
            faxineiro->arma_equipada = faxineiro->arma_slot_1;
            input->acao_soltar = false;
        } else if (faxineiro->arma_equipada == ARMA_IMA && faxineiro->possui_ima && arma_ima) {
            arma_ima->no_chao = true;
            arma_ima->x = faxineiro->x;
            arma_ima->y = faxineiro->y;
            arma_ima->vel_y = 0.0f;
            arma_ima->sala_origem = *sala_atual;
            faxineiro->possui_ima = false;
            faxineiro->ima_ativo = false;
            if (anomalia) {
                anomalia->sendo_atraido_ima = false;
                anomalia->vel_x_arremesso = 0.0f;
            }
            if (faxineiro->arma_slot_1 == ARMA_IMA) {
                faxineiro->arma_slot_1 = faxineiro->arma_slot_2;
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_2 == ARMA_IMA) {
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_3 == ARMA_IMA) {
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            }
            faxineiro->arma_equipada = faxineiro->arma_slot_1;
            input->acao_soltar = false;
        } else {
            input->acao_soltar = false;
        }
        faxineiro->possui_arma = (faxineiro->possui_mop || faxineiro->possui_soprador || faxineiro->possui_ima);
    }

    if (faxineiro->cooldown > 0) faxineiro->cooldown--;

    // Disparo do Mop, Soprador Térmico, Ímã e atualização de projéteis
    bool mop_equipado = (faxineiro->arma_equipada == ARMA_MOP && faxineiro->possui_mop);
    bool soprador_equipado = (faxineiro->arma_equipada == ARMA_SOPRADOR && faxineiro->possui_soprador);
    bool ima_equipado = (faxineiro->arma_equipada == ARMA_IMA && faxineiro->possui_ima);
    if (input->atirando && mop_equipado) {
        disparar_arma_jogador(faxineiro, projeteis, max_proj, textos, max_textos);
    }
    atualizar_soprador(faxineiro, soprador, input->atirando && soprador_equipado, particulas, max_particulas, textos, max_textos);
    atualizar_ima(faxineiro, input->atirando && ima_equipado, anomalia, *sala_atual, baterias, total_baterias, particulas, max_particulas, textos, max_textos);
    atualizar_projeteis(projeteis, max_proj, *sala_atual,
                        plataformas, total_plat, escadas, total_escadas,
                        particulas, max_particulas);

    // Hitbox de chamas do Soprador Térmico aquece a anomalia
    if (soprador->ativo && *sala_atual == anomalia->sala_origem && anomalia->ativo &&
        !inimigo_preso_laboratorio(anomalia)) {
        bool chama_x = (soprador->x + soprador->w > anomalia->x - anomalia->w / 2.0f) &&
                       (soprador->x < anomalia->x + anomalia->w / 2.0f);
        bool chama_y = (soprador->y + soprador->h > anomalia->y - anomalia->h / 2.0f) &&
                       (soprador->y < anomalia->y + anomalia->h / 2.0f);
        if (chama_x && chama_y) {
            anomalia->recebendo_calor = true;
            anomalia->recebendo_calor_soprador = true;
        }
    }

    // Coleta de itens consumíveis (refis_agua, baterias, kit_medico, scanner, pilula_antirad)
    float dt = 1.0f / (float)FPS;
    float player_left = faxineiro->x - faxineiro->body_w / 2.0f;
    float player_right = faxineiro->x + faxineiro->body_w / 2.0f;
    float player_top = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
    float player_bottom = faxineiro->y + faxineiro->h / 2.0f;

    if (refis_agua) {
        for (int r = 0; r < total_refis; r++) {
            Coletavel *refil_agua = &refis_agua[r];
            if (refil_agua->cooldown_aviso > 0.0f) {
                refil_agua->cooldown_aviso -= dt;
                if (refil_agua->cooldown_aviso < 0.0f) refil_agua->cooldown_aviso = 0.0f;
            }
            if (refil_agua->ativo && refil_agua->sala == *sala_atual) {
                bool col_agua = (player_right > refil_agua->x) && (player_left < refil_agua->x + refil_agua->w) &&
                                (player_bottom > refil_agua->y) && (player_top < refil_agua->y + refil_agua->h);
                if (col_agua) {
                    if (faxineiro->refil_agua_qtd < MAX_REFIL_AGUA) {
                        faxineiro->refil_agua_qtd++;
                        refil_agua->ativo = false;
                        instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, FALA_FLUTUANTE_PEGAR_REFIL_AGUA, al_map_rgb(255, 255, 255));
                    } else if (refil_agua->cooldown_aviso <= 0.0f) {
                        instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, FALA_FLUTUANTE_SEM_ESPACO, al_map_rgb(255, 255, 255));
                        refil_agua->cooldown_aviso = 1.5f;
                    }
                }
            }
        }
    }

    if (baterias) {
        for (int b = 0; b < total_baterias; b++) {
            Coletavel *bateria = &baterias[b];
            if (bateria->cooldown_aviso > 0.0f) {
                bateria->cooldown_aviso -= dt;
                if (bateria->cooldown_aviso < 0.0f) bateria->cooldown_aviso = 0.0f;
            }
            if (bateria->ativo && bateria->sala == *sala_atual) {
                bool bateria_acoplada_ao_inimigo = (anomalia && anomalia->ativo && !anomalia->morto &&
                                                    anomalia->bateria_acoplada == b);
                bool col_bat = (player_right > bateria->x) && (player_left < bateria->x + bateria->w) &&
                               (player_bottom > bateria->y) && (player_top < bateria->y + bateria->h);
                bool col_inimigo_bat = bateria_acoplada_ao_inimigo &&
                                       (player_right > anomalia->x - anomalia->w * 0.5f) &&
                                       (player_left < anomalia->x + anomalia->w * 0.5f) &&
                                       (player_bottom > anomalia->y - anomalia->h * 0.5f) &&
                                       (player_top < anomalia->y + anomalia->h * 0.5f);
                if (bateria_acoplada_ao_inimigo ? col_inimigo_bat : col_bat) {
                    if (faxineiro->bateria_qtd < MAX_BATERIA) {
                        faxineiro->bateria_qtd++;
                        bateria->ativo = false;
                        if (bateria_acoplada_ao_inimigo) anomalia->bateria_acoplada = -1;
                        instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, FALA_FLUTUANTE_PEGAR_BATERIA, al_map_rgb(255, 255, 255));
                    } else if (bateria->cooldown_aviso <= 0.0f) {
                        instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, FALA_FLUTUANTE_SEM_ESPACO, al_map_rgb(255, 255, 255));
                        bateria->cooldown_aviso = 1.5f;
                    }
                }
            }
        }
    }

    if (kit_medico) {
        for (int i = 0; i < TOTAL_KITS_MEDICOS_MAPA; i++) {
            Coletavel *kit = &kit_medico[i];
            if (kit->ativo && kit->sala == *sala_atual) {
                bool col_kit = (player_right > kit->x) && (player_left < kit->x + kit->w) &&
                               (player_bottom > kit->y) && (player_top < kit->y + kit->h);
                if (col_kit) {
                    float teto_vida = 100.0f - faxineiro->barra_radio;
                    if (teto_vida < 0.0f) teto_vida = 0.0f;
                    float cura = teto_vida - faxineiro->barra_vida;
                    if (cura < 0.0f) cura = 0.0f;
                    char buffer[32];
                    sprintf(buffer, "+%.0f", cura);
                    instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, buffer, al_map_rgb(0, 255, 0));
                    faxineiro->barra_vida = teto_vida;
                    kit->ativo = false;
                }
            }
        }
    }

    // Scanner é habilidade nativa e permanente do jogador
    (void)item_scanner;
    faxineiro->possui_scanner = true;

    if (pilula_antirad && pilula_antirad->ativo && pilula_antirad->sala == *sala_atual) {
        bool col_rad = (player_right > pilula_antirad->x) && (player_left < pilula_antirad->x + pilula_antirad->w) &&
                        (player_bottom > pilula_antirad->y) && (player_top < pilula_antirad->y + pilula_antirad->h);
        if (col_rad) {
            float reducao = 0.0f;
            if (faxineiro->barra_radio > 0.0f) {
                reducao = (faxineiro->barra_radio < 25.0f) ? faxineiro->barra_radio : 25.0f;
                faxineiro->barra_radio -= reducao;
                if (faxineiro->barra_radio < 0.0f) faxineiro->barra_radio = 0.0f;
            }
            char texto[32];
            sprintf(texto, "-%.0f RAD", reducao);
            instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, texto, al_map_rgb(39, 220, 60));
            pilula_antirad->ativo = false;
        }
    }

    // Aura de Radiação à distância para inimigos radioativos móveis (a cápsula de decaimento irradia apenas no contato direto)
    if (*sala_atual == anomalia->sala_origem && anomalia->ativo &&
        !inimigo_preso_laboratorio(anomalia) &&
        anomalia->tipo_grupo_gameplay != GRUPO_GP_INSTAVEL_DECAIMENTO &&
        !(anomalia->numero_atomico > 0 && anomalia->numero_atomico <= MAX_ELEMENTOS &&
          tabela_periodica[anomalia->numero_atomico].tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) &&
        (tabela_periodica[anomalia->numero_atomico].radioativo ||
         anomalia->tipo_grupo_gameplay == GRUPO_GP_RADIOATIVO_FISSIL)) {
        float p_centro_x = faxineiro->x;
        float p_centro_y = (faxineiro->y + faxineiro->h / 2.0f) - (faxineiro->body_h / 2.0f);
        float dx_rad = p_centro_x - anomalia->x;
        float dy_rad = p_centro_y - anomalia->y;
        float dist_rad = sqrtf(dx_rad * dx_rad + dy_rad * dy_rad);
        float raio_rad = (anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO)
            ? BOSS_ZERO_RAIO_RADIACAO : RAIO_AURA_RADIACAO;
        if (dist_rad <= raio_rad) {
            float fator_rad_boss = (anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO &&
                                    anomalia->boss_fragmentos_ativos == 0) ? 3.0f : 1.0f;
            if (anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO && anomalia->boss_fase == 2) {
                fator_rad_boss *= BOSS_ZERO_FASE2_RAD_FATOR;
            }
            faxineiro->barra_radio += (fator_rad_boss / (float)FPS);
            if (faxineiro->barra_radio > 100.0f) faxineiro->barra_radio = 100.0f;
            float teto_vida = 100.0f - faxineiro->barra_radio;
            if (teto_vida < 0.0f) teto_vida = 0.0f;
            if (faxineiro->barra_vida > teto_vida) {
                faxineiro->barra_vida = teto_vida;
            }
        }
    }

    // Contato com nuvens químicas persistentes (Vapor Radioativo e Nuvem Ácida)
    if (particulas != NULL && max_particulas > 0 && !faxineiro->morreu) {
        bool tocou_nuvem_rad = false;
        bool tocou_nuvem_acida = false;

        for (int i = 0; i < max_particulas; i++) {
            if (!particulas[i].ativa || particulas[i].vida <= 0.0f) continue;
            if (particulas[i].tipo != PARTICULA_NUVEM_RAD && particulas[i].tipo != PARTICULA_NUVEM_ACIDA) continue;

            float pw = (particulas[i].largura > 0.0f) ? particulas[i].largura : particulas[i].tamanho;
            float ph = (particulas[i].altura > 0.0f) ? particulas[i].altura : particulas[i].tamanho;
            float nx1 = particulas[i].x - (pw * 0.5f);
            float nx2 = particulas[i].x + (pw * 0.5f);
            float ny1 = particulas[i].y - (ph * 0.5f);
            float ny2 = particulas[i].y + (ph * 0.5f);

            if (player_right > nx1 && player_left < nx2 && player_bottom > ny1 && player_top < ny2) {
                if (particulas[i].tipo == PARTICULA_NUVEM_RAD) {
                    tocou_nuvem_rad = true;
                } else if (particulas[i].tipo == PARTICULA_NUVEM_ACIDA) {
                    tocou_nuvem_acida = true;
                }
            }
        }

        if (tocou_nuvem_rad && !faxineiro->debug_invulneravel) {
            faxineiro->barra_radio += (3.5f / (float)FPS);
            if (faxineiro->barra_radio > 100.0f) faxineiro->barra_radio = 100.0f;
            float teto_vida = 100.0f - faxineiro->barra_radio;
            if (teto_vida < 0.0f) teto_vida = 0.0f;
            if (faxineiro->barra_vida > teto_vida) {
                faxineiro->barra_vida = teto_vida;
            }
        }

        if (tocou_nuvem_acida && faxineiro->timer_dano <= 0 && !faxineiro->debug_invulneravel) {
            float dano_acido = 8.0f;
            faxineiro->barra_vida -= dano_acido;
            if (faxineiro->barra_vida < 0.0f) faxineiro->barra_vida = 0.0f;
            faxineiro->timer_dano = 60;
            instanciar_texto_flutuante(textos, max_textos, faxineiro->x, player_top - 10.0f, "-8", al_map_rgb(245, 215, 35));
        }
    }

    // Verificação de morte (barra_vida <= 0% ou barra_radio >= 100%)
    if (!faxineiro->debug_invulneravel &&
        (faxineiro->barra_vida <= 0.0f || faxineiro->barra_radio >= 100.0f)) {
        if (faxineiro->barra_vida < 0.0f) faxineiro->barra_vida = 0.0f;
        if (faxineiro->barra_radio > 100.0f) faxineiro->barra_radio = 100.0f;

        faxineiro->morreu = true;
        remove(caminho_arquivo_save());
        faxineiro->timer_dano = 0;
        faxineiro->escalando = false;
        faxineiro->esta_andando = false;
        faxineiro->frame_atual = 0;
        soprador->ativo = false;
        faxineiro->ima_ativo = false;

        input->eixo_x = 0.0f;
        input->pulo = false;
        input->atirando = false;
        input->acao_pegar = false;
        input->acao_soltar = false;
        input->acao_entrar = false;
        input->acao_descer = false;

        // Larga automaticamente no chão o item/arma que estiver segurando na mão no momento da morte
        if (faxineiro->arma_equipada == ARMA_MOP && faxineiro->possui_mop) {
            arma_mop->no_chao = true;
            arma_mop->x = faxineiro->x;
            arma_mop->y = faxineiro->y;
            arma_mop->vel_y = 0.0f;
            arma_mop->sala_origem = *sala_atual;
            faxineiro->possui_mop = false;
            if (faxineiro->arma_slot_1 == ARMA_MOP) {
                faxineiro->arma_slot_1 = faxineiro->arma_slot_2;
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_2 == ARMA_MOP) {
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_3 == ARMA_MOP) {
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            }
            faxineiro->arma_equipada = ARMA_NENHUMA;
        } else if (faxineiro->arma_equipada == ARMA_SOPRADOR && faxineiro->possui_soprador) {
            arma_soprador->no_chao = true;
            arma_soprador->x = faxineiro->x;
            arma_soprador->y = faxineiro->y;
            arma_soprador->vel_y = 0.0f;
            arma_soprador->sala_origem = *sala_atual;
            faxineiro->possui_soprador = false;
            if (faxineiro->arma_slot_1 == ARMA_SOPRADOR) {
                faxineiro->arma_slot_1 = faxineiro->arma_slot_2;
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_2 == ARMA_SOPRADOR) {
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_3 == ARMA_SOPRADOR) {
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            }
            faxineiro->arma_equipada = ARMA_NENHUMA;
        } else if (faxineiro->arma_equipada == ARMA_IMA && faxineiro->possui_ima && arma_ima) {
            arma_ima->no_chao = true;
            arma_ima->x = faxineiro->x;
            arma_ima->y = faxineiro->y;
            arma_ima->vel_y = 0.0f;
            arma_ima->sala_origem = *sala_atual;
            faxineiro->possui_ima = false;
            faxineiro->ima_ativo = false;
            if (anomalia) {
                anomalia->sendo_atraido_ima = false;
                anomalia->vel_x_arremesso = 0.0f;
            }
            if (faxineiro->arma_slot_1 == ARMA_IMA) {
                faxineiro->arma_slot_1 = faxineiro->arma_slot_2;
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_2 == ARMA_IMA) {
                faxineiro->arma_slot_2 = faxineiro->arma_slot_3;
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            } else if (faxineiro->arma_slot_3 == ARMA_IMA) {
                faxineiro->arma_slot_3 = ARMA_NENHUMA;
            }
            faxineiro->arma_equipada = ARMA_NENHUMA;
        }
        faxineiro->possui_arma = (faxineiro->possui_mop || faxineiro->possui_soprador || faxineiro->possui_ima);
    }
}

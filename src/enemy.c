#include "enemy.h"
#include "physics.h"
#include "elementos.h"
#include "weapon.h"

static void limitar_inimigo_caixa_laboratorio(Inimigo *anomalia, float caixa_y1, float caixa_y2) {
    if (!anomalia) return;

    float min_y = caixa_y1 + (anomalia->h / 2.0f);
    float max_y = caixa_y2 - (anomalia->h / 2.0f);
    if (anomalia->y < min_y) {
        anomalia->y = min_y;
        anomalia->vel_y = 0.0f;
    } else if (anomalia->y > max_y) {
        anomalia->y = max_y;
        anomalia->vel_y = 0.0f;
    }
}

void instanciar_particula(Particula *particulas, int max_particulas,
                          float x, float y, float vx, float vy,
                          float vida_maxima, int tipo, ALLEGRO_COLOR cor, float tamanho) {
    if (!particulas || max_particulas <= 0) return;

    int slot = -1;
    for (int i = 0; i < max_particulas; i++) {
        if (particulas[i].vida <= 0.0f) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        return;
    }

    particulas[slot].x = x;
    particulas[slot].y = y;
    particulas[slot].vx = vx;
    particulas[slot].vy = vy;
    particulas[slot].vida = vida_maxima;
    particulas[slot].vida_maxima = (vida_maxima > 0.0f) ? vida_maxima : 1.0f;
    particulas[slot].tipo = tipo;
    particulas[slot].cor = cor;
    particulas[slot].tamanho = tamanho;
    particulas[slot].largura = tamanho;
    particulas[slot].altura = tamanho;
    particulas[slot].ativa = true;
}

static void instanciar_particula_retangular(Particula *particulas, int max_particulas,
                                            float x, float y, float vx, float vy,
                                            float vida_maxima, int tipo, ALLEGRO_COLOR cor,
                                            float largura, float altura) {
    if (!particulas || max_particulas <= 0) return;

    int slot = -1;
    for (int i = 0; i < max_particulas; i++) {
        if (!particulas[i].ativa || particulas[i].vida <= 0.0f) {
            slot = i;
            break;
        }
    }
    if (slot == -1) {
        return;
    }

    particulas[slot].x = x;
    particulas[slot].y = y;
    particulas[slot].vx = vx;
    particulas[slot].vy = vy;
    particulas[slot].vida = vida_maxima;
    particulas[slot].vida_maxima = (vida_maxima > 0.0f) ? vida_maxima : 1.0f;
    particulas[slot].tipo = tipo;
    particulas[slot].cor = cor;
    particulas[slot].tamanho = largura;
    particulas[slot].largura = largura;
    particulas[slot].altura = altura;
    particulas[slot].ativa = true;
}

static void registrar_marca_fuligem(MarcaFuligem *marcas, int max_marcas, int sala, float x, float y) {
    if (!marcas || max_marcas <= 0) return;

    int slot = 0;
    for (int i = 0; i < max_marcas; i++) {
        if (!marcas[i].ativo) {
            slot = i;
            break;
        }
    }
    marcas[slot].ativo = true;
    marcas[slot].sala = sala;
    marcas[slot].x = x;
    marcas[slot].y = y;
    marcas[slot].semente = rand();
}

static void executar_explosao_choque_eletrica(Jogador *faxineiro, int sala_atual,
                                              Particula *particulas, int max_particulas,
                                              MarcaFuligem *marcas_fuligem, int max_marcas) {
    float exp_x = ELETRICA_CHOQUE_X;
    float chao_y = ELETRICA_CHOQUE_BASE_Y;
    float exp_y = ELETRICA_CHOQUE_BASE_Y - (ELETRICA_CHOQUE_H * 0.5f);

    // 1. Marca permanente de fuligem na posição do choque/circuito elétrico
    registrar_marca_fuligem(marcas_fuligem, max_marcas, ELETRICA_SALA_ID, exp_x, chao_y);

    // 2. Partículas da explosão do choque/arco elétrico (PARTICULA_EXPLOSAO + PARTICULA_CHOQUE)
    if (sala_atual == ELETRICA_SALA_ID && particulas && max_particulas > 0) {
        int qtd_particulas = 35 + (rand() % 11);
        for (int i = 0; i < qtd_particulas; i++) {
            float angulo = ((float)(rand() % 3600) / 3600.0f) * 2.0f * ALLEGRO_PI;
            float vel = 1.0f + ((float)(rand() % 380) / 100.0f);
            float vx = cosf(angulo) * vel;
            float vy = sinf(angulo) * vel - 0.45f;
            float larg = 2.0f + (float)(rand() % 7);
            float alt  = 2.0f + (float)(rand() % 7);
            float vida = 20.0f + (float)(rand() % 26);

            ALLEGRO_COLOR cor_p;
            int paleta = rand() % 5;
            if (paleta == 0) {
                cor_p = al_map_rgb(255, 255, 255); // Branco
            } else if (paleta == 1) {
                cor_p = al_map_rgb(255, 215, 0);   // Amarelo Ouro
            } else if (paleta == 2) {
                cor_p = al_map_rgb(255, 115, 15);  // Laranja Quente
            } else if (paleta == 3) {
                cor_p = al_map_rgb(230, 35, 20);   // Vermelho
            } else {
                cor_p = al_map_rgb(95, 95, 100);   // Cinza Fumaça
            }

            float offset_x = (((float)(rand() % 100) / 100.0f) - 0.5f) * 16.0f;
            float offset_y = (((float)(rand() % 100) / 100.0f) - 0.5f) * 20.0f;
            instanciar_particula_retangular(particulas, max_particulas,
                                            exp_x + offset_x, exp_y + offset_y,
                                            vx, vy, vida, PARTICULA_EXPLOSAO, cor_p, larg, alt);
        }

        int qtd_faiscas = 18;
        for (int f = 0; f < qtd_faiscas; f++) {
            float angulo = ((float)(rand() % 3600) / 3600.0f) * 2.0f * ALLEGRO_PI;
            float vel = 1.6f + ((float)(rand() % 320) / 100.0f);
            float vx = cosf(angulo) * vel;
            float vy = sinf(angulo) * vel - 0.5f;
            ALLEGRO_COLOR cor_f = (f % 2 == 0)
                ? al_map_rgb(255, 245, 110)
                : al_map_rgb(100, 235, 255);
            instanciar_particula(particulas, max_particulas,
                                 exp_x, exp_y, vx, vy,
                                 18.0f + (float)(rand() % 12), PARTICULA_CHOQUE, cor_f,
                                 ELETRICA_FAISCA_TAMANHO + 1.0f);
        }
    }

    // 3. Dano em área e knockback no jogador caso esteja dentro do raio da explosão elétrica
    float raio_explosao = ELETRICA_CHOQUE_EXPLOSAO_RAIO;
    if (faxineiro && !faxineiro->morreu && sala_atual == ELETRICA_SALA_ID) {
        float jog_cx = faxineiro->x;
        float jog_cy = (faxineiro->y + (faxineiro->h / 2.0f)) - (faxineiro->body_h / 2.0f);
        float dx = jog_cx - exp_x;
        float dy = jog_cy - exp_y;
        float dist = sqrtf((dx * dx) + (dy * dy));

        if (dist <= raio_explosao) {
            if (!faxineiro->debug_invulneravel) {
                float dano = ELETRICA_CHOQUE_EXPLOSAO_DANO_MAX * (1.0f - (dist / raio_explosao));
                if (dano < 5.0f) dano = 5.0f;
                faxineiro->barra_vida -= dano;
                if (faxineiro->barra_vida < 0.0f) {
                    faxineiro->barra_vida = 0.0f;
                }
                float teto_vida = 100.0f - faxineiro->barra_radio;
                if (teto_vida < 0.0f) teto_vida = 0.0f;
                if (faxineiro->barra_vida > teto_vida) {
                    faxineiro->barra_vida = teto_vida;
                }
                if (faxineiro->barra_vida <= 0.0f) {
                    faxineiro->morreu = true;
                }

                faxineiro->timer_dano = 60;
                faxineiro->timer_efeito_termico = 45;
            }

            float dir_kb = (dx >= 0.0f) ? 1.0f : -1.0f;
            faxineiro->vel_x_knockback = dir_kb * ((dist < (raio_explosao * 0.5f)) ? 5.2f : 3.4f);
            faxineiro->vel_y = (dist < (raio_explosao * 0.5f)) ? -4.2f : -3.0f;
            faxineiro->no_chao = false;
            faxineiro->escalando = false;
            faxineiro->direcao_atual = (dir_kb > 0.0f) ? DIR_ESQUERDA : DIR_DIREITA;
        }
    }
}

static void executar_explosao_quimica(Inimigo *anomalia, Jogador *faxineiro, int sala_atual,
                                      Particula *particulas, int max_particulas,
                                      MarcaFuligem *marcas_fuligem, int max_marcas,
                                      TextoFlutuante *textos, int max_textos) {
    float exp_x = anomalia->x;
    float exp_y = anomalia->y;
    float chao_y = anomalia->y + (anomalia->h / 2.0f);

    // 1. Remoção de água (a explosão com água não gera calor nem aumenta a temperatura)
    anomalia->agua_atual = 0.0f;
    anomalia->timer_resfriamento = 0;

    if (!anomalia->morto) {
        anomalia->timer_agro = 300;
    }

    // 2. Marca permanente de fuligem no background
    registrar_marca_fuligem(marcas_fuligem, max_marcas, sala_atual, exp_x, chao_y);

    // 3. Partículas de Explosão em Pixel Art (30 a 45 quadrados e retângulos de 2x2 a 8x8 px)
    int qtd_particulas = 35 + (rand() % 11);
    for (int i = 0; i < qtd_particulas; i++) {
        float angulo = ((float)(rand() % 3600) / 3600.0f) * 2.0f * ALLEGRO_PI;
        float vel = 1.0f + ((float)(rand() % 380) / 100.0f);
        float vx = cosf(angulo) * vel;
        float vy = sinf(angulo) * vel - 0.45f;
        float larg = 2.0f + (float)(rand() % 7); // 2 a 8 px
        float alt  = 2.0f + (float)(rand() % 7); // 2 a 8 px
        float vida = 20.0f + (float)(rand() % 26);

        ALLEGRO_COLOR cor_p;
        int paleta = rand() % 5;
        if (paleta == 0) {
            cor_p = al_map_rgb(255, 255, 255); // Branco
        } else if (paleta == 1) {
            cor_p = al_map_rgb(255, 215, 0);   // Amarelo Ouro
        } else if (paleta == 2) {
            cor_p = al_map_rgb(255, 115, 15);  // Laranja Quente
        } else if (paleta == 3) {
            cor_p = al_map_rgb(230, 35, 20);   // Vermelho
        } else {
            cor_p = al_map_rgb(95, 95, 100);   // Cinza Fumaça
        }

        float offset_x = (((float)(rand() % 100) / 100.0f) - 0.5f) * 16.0f;
        float offset_y = (((float)(rand() % 100) / 100.0f) - 0.5f) * 14.0f;
        instanciar_particula_retangular(particulas, max_particulas,
                                        exp_x + offset_x, exp_y + offset_y,
                                        vx, vy, vida, PARTICULA_EXPLOSAO, cor_p, larg, alt);
    }

    // 3.1 Partículas de VAPOR geradas instantaneamente pela água fervendo com o calor da explosão química
    int qtd_vapor_exp = 25 + (rand() % 16);
    for (int i = 0; i < qtd_vapor_exp; i++) {
        float vx = (((float)(rand() % 200) / 100.0f) - 1.0f) * 1.5f; // expansão lateral
        float vy = -((float)(rand() % 150) / 100.0f) - 0.7f;          // dispersão para cima
        float vida_vapor = 35.0f + (float)(rand() % 25);
        float tam_vapor = 2.5f + (float)(rand() % 20) / 10.0f;
        unsigned char tom = (unsigned char)(215 + (rand() % 41));    // translúcido branco / cinza-claro
        ALLEGRO_COLOR cor_vapor = al_map_rgb(tom, tom, tom);
        float offset_x = (((float)(rand() % 100) / 100.0f) - 0.5f) * 20.0f;
        float offset_y = (((float)(rand() % 100) / 100.0f) - 0.5f) * 16.0f;
        instanciar_particula(particulas, max_particulas,
                             exp_x + offset_x, exp_y + offset_y,
                             vx, vy, vida_vapor, PARTICULA_VAPOR, cor_vapor, tam_vapor);
    }

    // 4. Raio de Explosão (90.0f pixels): Dano, Knockback e Efeito Térmico no Jogador
    float raio_explosao = 90.0f;
    if (faxineiro && !faxineiro->morreu && sala_atual == anomalia->sala_origem) {
        float jog_cx = faxineiro->x;
        float jog_cy = (faxineiro->y + (faxineiro->h / 2.0f)) - (faxineiro->body_h / 2.0f);
        float dx = jog_cx - exp_x;
        float dy = jog_cy - exp_y;
        float dist = sqrtf((dx * dx) + (dy * dy));

        if (dist <= raio_explosao) {
            float dano = 50.0f * (1.0f - (dist / raio_explosao));
            if (dano < 0.0f) dano = 0.0f;
            if (!faxineiro->debug_invulneravel) {
                faxineiro->barra_vida -= dano;
                if (faxineiro->barra_vida < 0.0f) {
                    faxineiro->barra_vida = 0.0f;
                }
                float teto_vida = 100.0f - faxineiro->barra_radio;
                if (teto_vida < 0.0f) teto_vida = 0.0f;
                if (faxineiro->barra_vida > teto_vida) {
                    faxineiro->barra_vida = teto_vida;
                }

                faxineiro->timer_dano = 60;
                faxineiro->timer_efeito_termico = 45;

                char msg_dano[32];
                snprintf(msg_dano, sizeof(msg_dano), "-%.0f", dano);
                float topo_jog = (faxineiro->y + (faxineiro->h / 2.0f)) - faxineiro->body_h;
                instanciar_texto_flutuante(textos, max_textos, faxineiro->x, topo_jog - 12.0f, msg_dano, al_map_rgb(255, 90, 20));
            }

            float dir_kb = (dx >= 0.0f) ? 1.0f : -1.0f;
            faxineiro->vel_x_knockback = dir_kb * ((dist < (raio_explosao * 0.5f)) ? 5.2f : 3.4f);
            faxineiro->vel_y = (dist < (raio_explosao * 0.5f)) ? -4.2f : -3.0f;
            faxineiro->no_chao = false;
            faxineiro->escalando = false;

            // Orientar o jogador de frente para a explosão para que, se morrer, caia de costas para trás
            faxineiro->direcao_atual = (dir_kb > 0.0f) ? DIR_ESQUERDA : DIR_DIREITA;
        }
    }
}

static void processar_poca_estufa(Inimigo *anomalia, Jogador *faxineiro, int sala_atual,
                                  Particula *particulas, int max_particulas,
                                  MarcaFuligem *marcas_fuligem, int max_marcas,
                                  TextoFlutuante *textos, int max_textos, float dt) {
    bool eh_reativo_agua = (anomalia->tipo_grupo_gameplay == GRUPO_GP_REATIVO_AGUA);
    if (sala_atual != ESTUFA_SALA_ID || anomalia->sala_origem != ESTUFA_SALA_ID ||
        !eh_reativo_agua || !anomalia->ativo || anomalia->morto) {
        anomalia->timer_poca_estufa = 0.0f;
        return;
    }

    float e_esq = anomalia->x - (anomalia->w * 0.5f);
    float e_dir = anomalia->x + (anomalia->w * 0.5f);
    float e_topo = anomalia->y - (anomalia->h * 0.5f);
    float e_base = anomalia->y + (anomalia->h * 0.5f);
    bool contato = (e_dir > ESTUFA_POCA_X) &&
                   (e_esq < ESTUFA_POCA_X + ESTUFA_POCA_W) &&
                   (e_base > ESTUFA_POCA_Y) &&
                   (e_topo < ESTUFA_POCA_Y + ESTUFA_POCA_H);

    if (!contato) {
        anomalia->timer_poca_estufa = 0.0f;
        return;
    }

    anomalia->agua_atual = 100.0f;
    anomalia->timer_poca_estufa += dt;
    if (anomalia->timer_poca_estufa >= ESTUFA_POCA_INTERVALO_EXPLOSAO_SEG) {
        anomalia->timer_poca_estufa = 0.0f;
        executar_explosao_quimica(anomalia, faxineiro, sala_atual,
                                  particulas, max_particulas,
                                  marcas_fuligem, max_marcas,
                                  textos, max_textos);
    }
}

void instanciar_splash_agua(Particula *particulas, int max_particulas, float x, float y, float vel_x_tiro) {
    if (!particulas || max_particulas <= 0) return;

    int qtd_splash = 5 + (rand() % 4); // 5 a 8 partículas
    float dir_rebote = (vel_x_tiro >= 0.0f) ? -1.0f : 1.0f;

    for (int i = 0; i < qtd_splash; i++) {
        float vx = dir_rebote * (0.5f + ((float)(rand() % 100) / 100.0f) * 1.6f);
        float vy = (((float)(rand() % 200) / 100.0f) - 1.15f) * 1.3f;
        float vida = 12.0f + (float)(rand() % 10);
        float tamanho = 1.5f + ((float)(rand() % 10) / 10.0f) * 1.0f;
        ALLEGRO_COLOR cor_splash = al_map_rgb(0, 150, 255);
        instanciar_particula(particulas, max_particulas, x, y, vx, vy, vida, PARTICULA_GOTA, cor_splash, tamanho);
    }
}

static void instanciar_evaporacao_agua(Particula *particulas, int max_particulas, const Inimigo *anomalia, int qtd_vapor) {
    if (!particulas || max_particulas <= 0 || !anomalia) return;

    for (int v = 0; v < qtd_vapor; v++) {
        float rx = ((float)(rand() % 1000) / 1000.0f) - 0.5f;
        float ry = ((float)(rand() % 1000) / 1000.0f) - 0.5f;
        float px = anomalia->x + rx * (anomalia->w * 0.90f);
        float py = anomalia->y + ry * (anomalia->h * 0.70f);
        float vx = (((float)(rand() % 100) / 100.0f) - 0.5f) * 0.55f;
        float vy = -(0.50f + ((float)(rand() % 100) / 100.0f) * 0.85f);
        float vida_vapor = 28.0f + (float)(rand() % 24);
        float tam_vapor = 2.0f + ((float)(rand() % 15) / 10.0f);
        unsigned char tom = (unsigned char)(210 + (rand() % 46));
        ALLEGRO_COLOR cor_vapor = al_map_rgb(tom, tom, tom);
        instanciar_particula(particulas, max_particulas, px, py, vx, vy, vida_vapor, PARTICULA_VAPOR, cor_vapor, tam_vapor);
    }
}

static void instanciar_fumaca_elemento(Particula *particulas, int max_particulas, const Inimigo *anomalia, const DadosElemento *elem, int qtd) {
    if (!particulas || max_particulas <= 0 || !anomalia || !elem || qtd <= 0) return;
    ALLEGRO_COLOR cor_fumaca = al_map_rgb(elem->cor_r, elem->cor_g, elem->cor_b);
    for (int i = 0; i < qtd; i++) {
        float rx = (((float)(rand() % 1000) / 1000.0f) - 0.5f) * anomalia->w;
        float ry = (((float)(rand() % 1000) / 1000.0f) - 0.5f) * anomalia->h;
        float vx = (((float)(rand() % 100) / 100.0f) - 0.5f) * 0.30f;
        float vy = -(0.10f + ((float)(rand() % 100) / 100.0f) * 0.45f);
        float vida = 28.0f + (float)(rand() % 28);
        float tam = 2.0f + ((float)(rand() % 18) / 10.0f);
        instanciar_particula(particulas, max_particulas, anomalia->x + rx, anomalia->y + ry, vx, vy, vida, PARTICULA_VAPOR, cor_fumaca, tam);
    }
}

static void instanciar_nuvem_persistente(Particula *particulas, int max_particulas, const Inimigo *anomalia, int tipo_nuvem) {
    if (!particulas || max_particulas <= 0 || !anomalia) return;

    int qtd_nuvem = 22 + (rand() % 7);
    for (int n = 0; n < qtd_nuvem; n++) {
        float rx = (((float)(rand() % 1000) / 1000.0f) - 0.5f) * (anomalia->w + 12.0f);
        float ry = (((float)(rand() % 1000) / 1000.0f) - 0.5f) * (anomalia->h + 6.0f) - 4.0f;
        float vx = (((float)(rand() % 200) / 100.0f) - 1.0f) * 0.08f;
        float vy = (((float)(rand() % 200) / 100.0f) - 1.1f) * 0.06f;
        float vida = 180.0f + (float)(rand() % 121); // ~3 a 5 segundos a 60 FPS
        float larg = 7.0f + (float)(rand() % 7);
        float alt  = 5.0f + (float)(rand() % 6);

        ALLEGRO_COLOR cor_nuvem;
        if (tipo_nuvem == PARTICULA_NUVEM_RAD) {
            unsigned char r = (unsigned char)(35 + (rand() % 35));
            unsigned char g = (unsigned char)(200 + (rand() % 56));
            unsigned char b = (unsigned char)(45 + (rand() % 35));
            cor_nuvem = al_map_rgb(r, g, b);
        } else {
            unsigned char r = (unsigned char)(230 + (rand() % 26));
            unsigned char g = (unsigned char)(195 + (rand() % 55));
            unsigned char b = (unsigned char)(15 + (rand() % 30));
            cor_nuvem = al_map_rgb(r, g, b);
        }

        instanciar_particula_retangular(particulas, max_particulas,
                                        anomalia->x + rx, anomalia->y + ry,
                                        vx, vy, vida, tipo_nuvem, cor_nuvem, larg, alt);
    }
}

void configurar_boss_elemento_zero(Inimigo *anomalia) {
    if (!anomalia) return;

    anomalia->boss_fragmentos_ativos = BOSS_ZERO_FRAGMENTOS;
    for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
        anomalia->boss_fragmento_ativo[i] = true;
        anomalia->boss_fragmento_estado[i] = BOSS_FRAG_ORBITANDO;
        anomalia->boss_fragmento_angulo[i] =
            ((float)i * 2.0f * ALLEGRO_PI / (float)BOSS_ZERO_FRAGMENTOS) - (ALLEGRO_PI * 0.5f);
        anomalia->boss_fragmento_x[i] = anomalia->x + cosf(anomalia->boss_fragmento_angulo[i]) * BOSS_ZERO_ORBITA_RAIO;
        anomalia->boss_fragmento_y[i] = anomalia->y + sinf(anomalia->boss_fragmento_angulo[i]) * BOSS_ZERO_ORBITA_RAIO * 0.30f;
        anomalia->boss_fragmento_vx[i] = 0.0f;
        anomalia->boss_fragmento_vy[i] = 0.0f;
        anomalia->boss_fragmento_tempo[i] = 0.0f;
    }

    anomalia->boss_timer_lancamento = BOSS_ZERO_LANCAMENTO_INTERVALO;
    anomalia->boss_timer_trilha = 0.0f;
    anomalia->boss_colapsando = false;
    anomalia->boss_colapso_timer = 0.0f;
    anomalia->boss_vitoria_timer = 0.0f;
    anomalia->boss_travessia_timer = 0.0f;
    anomalia->boss_flash_timer = 0.0f;

    anomalia->boss_fase = 1;
    anomalia->boss_fase2_tempo = 0.0f;
    anomalia->boss_ataque_atual = BOSS_ATAQUE_NENHUM;
    anomalia->boss_ataque_seguinte = BOSS_ATAQUE_GIRO;
    anomalia->boss_ataque_timer = 0.0f;
    anomalia->boss_intervalo_timer = BOSS_ZERO_INTERVALO_ATAQUE;
    anomalia->boss_investida_dx = 1.0f;
    anomalia->boss_investida_dy = 0.0f;
    anomalia->boss_investida_timer = 0.0f;
    anomalia->boss_fragmento_ataque = -1;
    anomalia->boss_porta_bloqueada = false;
    anomalia->boss_entrada_feita = false;
    anomalia->boss_entrada_estado = BOSS_ENTRADA_PENDENTE;
    anomalia->boss_entrada_timer = 0.0f;
    anomalia->boss_fragmento_porta = -1;
    anomalia->boss_exposto = false;
    anomalia->boss_canalizando = false;
    anomalia->boss_atordoado = false;
    anomalia->boss_atordoado_timer = 0.0f;
    anomalia->boss_zigzag_timer = 0.0f;
    anomalia->boss_zigzag_direcao = 1.0f;
    anomalia->boss_flutuacao_fase = 0.0f;
    anomalia->boss_alternar_ataque_fase2 = false;
    anomalia->temperatura = TEMP_ESTACAO;
}

static void instanciar_nuvem_radioativa_boss(Particula *particulas, int max_particulas,
                                             float x, float y, int quantidade) {
    if (!particulas || max_particulas <= 0) return;

    for (int i = 0; i < quantidade; i++) {
        float angulo = ((float)(rand() % 3600) / 3600.0f) * 2.0f * ALLEGRO_PI;
        float vel = 0.15f + ((float)(rand() % 100) / 100.0f) * 0.45f;
        float vx = cosf(angulo) * vel;
        float vy = sinf(angulo) * vel - 0.12f;
        float larg = 7.0f + (float)(rand() % 7);
        float alt = 5.0f + (float)(rand() % 6);
        unsigned char r = (unsigned char)(35 + (rand() % 35));
        unsigned char g = (unsigned char)(200 + (rand() % 56));
        unsigned char b = (unsigned char)(45 + (rand() % 35));
        ALLEGRO_COLOR cor = al_map_rgb(r, g, b);
        instanciar_particula_retangular(particulas, max_particulas, x, y, vx, vy,
                                        BOSS_ZERO_NUVEM_VIDA, PARTICULA_NUVEM_RAD, cor, larg, alt);
    }
}

static void obter_posicao_orbita_boss(const Inimigo *anomalia, int indice, float *x, float *y) {
    if (!anomalia || !x || !y) return;

    float angulo = anomalia->boss_fragmento_angulo[indice];
    *x = anomalia->x + cosf(angulo) * BOSS_ZERO_ORBITA_RAIO;
    *y = anomalia->y + sinf(angulo) * BOSS_ZERO_ORBITA_RAIO * 0.30f;
}

static int contar_fragmentos_orbitando(const Inimigo *anomalia) {
    if (!anomalia) return 0;

    int total = 0;
    for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
        if (anomalia->boss_fragmento_ativo[i] && anomalia->boss_fragmento_estado[i] == BOSS_FRAG_ORBITANDO) {
            total++;
        }
    }
    return total;
}

static int selecionar_fragmento_boss_zero(const Inimigo *anomalia, int estado) {
    if (!anomalia) return -1;

    for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
        if (anomalia->boss_fragmento_ativo[i] && anomalia->boss_fragmento_estado[i] == estado) {
            return i;
        }
    }
    return -1;
}

static void soltar_fragmento_boss_zero(Inimigo *anomalia, int indice) {
    if (!anomalia || indice < 0 || indice >= BOSS_ZERO_FRAGMENTOS) return;
    if (!anomalia->boss_fragmento_ativo[indice]) return;

    anomalia->boss_fragmento_estado[indice] = BOSS_FRAG_CAINDO;
    anomalia->boss_fragmento_vx[indice] = ((float)(rand() % 200) / 100.0f) - 1.0f;
    anomalia->boss_fragmento_vy[indice] = -0.6f - ((float)(rand() % 100) / 100.0f);
    anomalia->boss_fragmento_tempo[indice] = 0.0f;
}

static void aplicar_dano_jogador_boss_zero(Jogador *faxineiro, float dano,
                                           TextoFlutuante *textos, int max_textos) {
    if (!faxineiro || faxineiro->morreu || faxineiro->debug_invulneravel || faxineiro->timer_dano > 0) return;

    faxineiro->barra_vida -= dano;
    if (faxineiro->barra_vida < 0.0f) faxineiro->barra_vida = 0.0f;
    faxineiro->timer_dano = BOSS_ZERO_METAL_COOLDOWN;

    char msg_dano[16];
    snprintf(msg_dano, sizeof(msg_dano), "-%.0f", dano);
    float topo_jog = (faxineiro->y + (faxineiro->h * 0.5f)) - faxineiro->body_h;
    instanciar_texto_flutuante(textos, max_textos, faxineiro->x, topo_jog - 12.0f, msg_dano,
                               al_map_rgb(255, 110, 70));
}

static void aplicar_dano_boss_zero(Inimigo *anomalia, int indice_fragmento, float dano) {
    if (!anomalia || anomalia->morto) return;

    if (indice_fragmento >= 0 && indice_fragmento < BOSS_ZERO_FRAGMENTOS &&
        anomalia->boss_fragmento_ativo[indice_fragmento]) {
        anomalia->boss_fragmento_ativo[indice_fragmento] = false;
        anomalia->boss_fragmento_estado[indice_fragmento] = BOSS_FRAG_ORBITANDO;
        anomalia->boss_fragmento_tempo[indice_fragmento] = 0.0f;
        anomalia->boss_fragmentos_ativos--;
        if (anomalia->boss_fragmentos_ativos < 0) anomalia->boss_fragmentos_ativos = 0;
    }

    anomalia->boss_flash_timer = BOSS_ZERO_FLASH_SEG;
    anomalia->hp -= dano;
    if (anomalia->hp < 0.0f) anomalia->hp = 0.0f;

    if (anomalia->hp <= 0.0f && !anomalia->boss_colapsando) {
        anomalia->boss_colapsando = true;
        anomalia->boss_colapso_timer = BOSS_ZERO_COLAPSO_SEG;
        anomalia->vel_x_atual = 0.0f;
        anomalia->vel_y = 0.0f;
        anomalia->boss_ataque_atual = BOSS_ATAQUE_NENHUM;
        anomalia->boss_canalizando = false;
        anomalia->boss_exposto = false;
        for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
            anomalia->boss_fragmento_vx[i] = 0.0f;
            anomalia->boss_fragmento_vy[i] = 0.0f;
        }
    }
}

static float boss_zero_nivel_alvo(const Inimigo *anomalia, const Jogador *faxineiro) {
    if (!anomalia || !faxineiro) return BOSS_ZERO_Y_BASE;

    float alvo = faxineiro->y;
    float melhor = BOSS_ZERO_Y_BASE;
    float dist_melhor = fabsf(alvo - melhor);

    float niveis[4] = {
        BOSS_ZERO_Y_BASE,
        BOSS_ZERO_NIVEL_PLAT1_Y,
        BOSS_ZERO_NIVEL_PLAT2_Y,
        BOSS_ZERO_NIVEL_PLAT3_Y
    };
    for (int i = 0; i < 4; i++) {
        float dist = fabsf(alvo - niveis[i]);
        if (dist < dist_melhor) {
            dist_melhor = dist;
            melhor = niveis[i];
        }
    }
    return melhor;
}

static void recuar_boss_zero_limite_radiacao(Inimigo *anomalia, const Jogador *faxineiro,
                                             float vel_recuo, bool *moveu) {
    if (!anomalia || !faxineiro || !moveu) return;

    float jog_cx = faxineiro->x;
    float jog_cy = (faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f);
    float dx = jog_cx - anomalia->x;
    float dy = jog_cy - anomalia->y;
    float distancia = sqrtf((dx * dx) + (dy * dy));
    if (distancia >= BOSS_ZERO_DISTANCIA_MINIMA - BOSS_ZERO_DISTANCIA_TOLERANCIA) return;

    float direcao = (dx >= 0.0f) ? -1.0f : 1.0f;
    float dest_x = anomalia->x + (direcao * vel_recuo);
    float min_x = anomalia->w * 0.5f;
    float max_x = (float)LARGURA_MAPA - min_x;

    if (dest_x < min_x || dest_x > max_x) {
        float niveis[4] = {
            BOSS_ZERO_Y_BASE,
            BOSS_ZERO_NIVEL_PLAT1_Y,
            BOSS_ZERO_NIVEL_PLAT2_Y,
            BOSS_ZERO_NIVEL_PLAT3_Y
        };
        float melhor_y = anomalia->y;
        float maior_dist_y = fabsf(melhor_y - jog_cy);
        for (int i = 0; i < 4; i++) {
            float dist_y = fabsf(niveis[i] - jog_cy);
            if (dist_y > maior_dist_y) {
                maior_dist_y = dist_y;
                melhor_y = niveis[i];
            }
        }
        anomalia->y += (melhor_y > anomalia->y) ? (vel_recuo * 0.75f) : -(vel_recuo * 0.75f);
        if (anomalia->y > BOSS_ZERO_Y_BASE) anomalia->y = BOSS_ZERO_Y_BASE;
        if (anomalia->y < BOSS_ZERO_NIVEL_PLAT3_Y - BOSS_ZERO_FLUTUACAO) {
            anomalia->y = BOSS_ZERO_NIVEL_PLAT3_Y - BOSS_ZERO_FLUTUACAO;
        }
        anomalia->vel_x_atual = 0.0f;
    } else {
        anomalia->x = dest_x;
        anomalia->vel_x_atual = direcao * vel_recuo;
    }

    anomalia->vel_y = 0.0f;
    *moveu = true;
}

static float boss_zero_fator_velocidade(const Inimigo *anomalia) {
    if (!anomalia || anomalia->hp_max <= 0.0f) return 1.0f;
    float progresso = 1.0f - (anomalia->hp / anomalia->hp_max);
    if (progresso < 0.0f) progresso = 0.0f;
    if (progresso > 1.0f) progresso = 1.0f;
    return 1.0f + (2.0f * progresso);
}

static void finalizar_ataque_boss_zero(Inimigo *anomalia, int proximo_ataque) {
    if (!anomalia) return;

    anomalia->boss_ataque_atual = BOSS_ATAQUE_NENHUM;
    anomalia->boss_ataque_timer = 0.0f;
    anomalia->boss_investida_timer = 0.0f;
    anomalia->boss_canalizando = false;
    anomalia->boss_exposto = false;
    anomalia->boss_intervalo_timer = BOSS_ZERO_INTERVALO_ATAQUE;
    anomalia->boss_ataque_seguinte = proximo_ataque;
    if (anomalia->boss_fragmento_ataque >= 0 &&
        anomalia->boss_fragmento_ataque < BOSS_ZERO_FRAGMENTOS &&
        anomalia->boss_fragmento_ativo[anomalia->boss_fragmento_ataque]) {
        int frag = anomalia->boss_fragmento_ataque;
        if (anomalia->boss_fragmento_estado[frag] == BOSS_FRAG_GIRO ||
            anomalia->boss_fragmento_estado[frag] == BOSS_FRAG_QUICANDO ||
            anomalia->boss_fragmento_estado[frag] == BOSS_FRAG_TELEGUIADO) {
            anomalia->boss_fragmento_estado[frag] = BOSS_FRAG_VOLTANDO;
            anomalia->boss_fragmento_tempo[frag] = 0.0f;
        }
    }
    anomalia->boss_fragmento_ataque = -1;
}

static void interromper_quicando_boss_zero(Inimigo *anomalia) {
    if (!anomalia || anomalia->boss_ataque_atual != BOSS_ATAQUE_QUICANDO) return;

    int frag = anomalia->boss_fragmento_ataque;
    if (frag < 0 || frag >= BOSS_ZERO_FRAGMENTOS ||
        !anomalia->boss_fragmento_ativo[frag]) {
        frag = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_QUICANDO);
    }
    if (frag >= 0) soltar_fragmento_boss_zero(anomalia, frag);

    finalizar_ataque_boss_zero(anomalia, anomalia->boss_fase == 2
                               ? BOSS_ATAQUE_ALINHAMENTO : BOSS_ATAQUE_TELEGUIADO);
}

static void atualizar_angulo_metal_boss_zero(Inimigo *anomalia, int indice) {
    if (!anomalia || indice < 0 || indice >= BOSS_ZERO_FRAGMENTOS) return;

    int estado = anomalia->boss_fragmento_estado[indice];
    if (estado == BOSS_FRAG_ORBITANDO || estado == BOSS_FRAG_GIRO ||
        estado == BOSS_FRAG_PORTA || estado == BOSS_FRAG_NO_CHAO) return;

    float vx = anomalia->boss_fragmento_vx[indice];
    float vy = anomalia->boss_fragmento_vy[indice];
    if ((vx * vx + vy * vy) > 0.0001f) {
        anomalia->boss_fragmento_angulo[indice] = atan2f(vy, vx);
    }
}

static void atualizar_fragmentos_boss_zero(Inimigo *anomalia, Jogador *faxineiro,
                                            Plataforma *plataformas, int total_plat,
                                            TextoFlutuante *textos, int max_textos, float dt) {
    if (!anomalia) return;

    float jog_cx = faxineiro ? faxineiro->x : -1000.0f;
    float jog_cy = faxineiro
        ? ((faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f))
        : -1000.0f;
    float metade = (BOSS_ZERO_FRAGMENTO_TAM * 0.5f) + 4.0f;
    float margem_x = BOSS_ZERO_FRAGMENTO_TAM * 0.5f;
    float margem_y = BOSS_ZERO_FRAGMENTO_TAM * 0.5f;
    float pe_anterior = 0.0f;
    float pe_atual = 0.0f;

    for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
        if (!anomalia->boss_fragmento_ativo[i]) continue;

        float ox = 0.0f;
        float oy = 0.0f;
        obter_posicao_orbita_boss(anomalia, i, &ox, &oy);
        int estado = anomalia->boss_fragmento_estado[i];

        if (estado == BOSS_FRAG_ORBITANDO) {
            anomalia->boss_fragmento_x[i] = ox;
            anomalia->boss_fragmento_y[i] = oy;
            anomalia->boss_fragmento_vx[i] = 0.0f;
            anomalia->boss_fragmento_vy[i] = 0.0f;
            continue;
        }

        if (estado == BOSS_FRAG_PORTA) {
            anomalia->boss_fragmento_x[i] = BOSS_ZERO_PORTA_X;
            anomalia->boss_fragmento_y[i] = BOSS_ZERO_PORTA_Y;
            anomalia->boss_fragmento_vx[i] = 0.0f;
            anomalia->boss_fragmento_vy[i] = 0.0f;
            continue;
        }

        if (estado == BOSS_FRAG_NO_CHAO) {
            anomalia->boss_fragmento_vx[i] = 0.0f;
            anomalia->boss_fragmento_vy[i] = 0.0f;
            continue;
        }

        if (estado == BOSS_FRAG_GIRO) {
            float angulo = anomalia->boss_fragmento_angulo[i];
            anomalia->boss_fragmento_x[i] = anomalia->x + cosf(angulo) * BOSS_ZERO_ORBITA_RAIO * 0.72f;
            anomalia->boss_fragmento_y[i] = anomalia->y + sinf(angulo) * BOSS_ZERO_ORBITA_RAIO * 0.32f;
        } else if (estado == BOSS_FRAG_INDO) {
            anomalia->boss_fragmento_x[i] += anomalia->boss_fragmento_vx[i];
            anomalia->boss_fragmento_y[i] += anomalia->boss_fragmento_vy[i];
            anomalia->boss_fragmento_tempo[i] += dt;
            if (anomalia->boss_fragmento_tempo[i] >= 1.1f) {
                anomalia->boss_fragmento_estado[i] = BOSS_FRAG_VOLTANDO;
                anomalia->boss_fragmento_tempo[i] = 0.0f;
            }
        } else if (estado == BOSS_FRAG_QUICANDO) {
            float dx = jog_cx - anomalia->boss_fragmento_x[i];
            float dy = jog_cy - anomalia->boss_fragmento_y[i];
            float dist = sqrtf((dx * dx) + (dy * dy));
            if (dist < 0.001f) {
                dx = 1.0f;
                dy = 0.0f;
                dist = 1.0f;
            }
            anomalia->boss_fragmento_vx[i] += (dx / dist) * 0.07f;
            anomalia->boss_fragmento_vy[i] += (dy / dist) * 0.07f;
            float vel = sqrtf((anomalia->boss_fragmento_vx[i] * anomalia->boss_fragmento_vx[i]) +
                              (anomalia->boss_fragmento_vy[i] * anomalia->boss_fragmento_vy[i]));
            if (vel > BOSS_ZERO_QUICANDO_VEL) {
                float escala = BOSS_ZERO_QUICANDO_VEL / vel;
                anomalia->boss_fragmento_vx[i] *= escala;
                anomalia->boss_fragmento_vy[i] *= escala;
            }
            anomalia->boss_fragmento_x[i] += anomalia->boss_fragmento_vx[i];
            anomalia->boss_fragmento_y[i] += anomalia->boss_fragmento_vy[i];

            if (anomalia->boss_fragmento_x[i] < margem_x) {
                anomalia->boss_fragmento_x[i] = margem_x;
                anomalia->boss_fragmento_vx[i] = fabsf(anomalia->boss_fragmento_vx[i]);
            } else if (anomalia->boss_fragmento_x[i] > (float)LARGURA_MAPA - margem_x) {
                anomalia->boss_fragmento_x[i] = (float)LARGURA_MAPA - margem_x;
                anomalia->boss_fragmento_vx[i] = -fabsf(anomalia->boss_fragmento_vx[i]);
            }
            if (anomalia->boss_fragmento_y[i] < BOSS_ZERO_TETO_Y + margem_y) {
                anomalia->boss_fragmento_y[i] = BOSS_ZERO_TETO_Y + margem_y;
                anomalia->boss_fragmento_vy[i] = fabsf(anomalia->boss_fragmento_vy[i]);
            } else if (anomalia->boss_fragmento_y[i] > BOSS_ZERO_CHAO_Y - margem_y) {
                anomalia->boss_fragmento_y[i] = BOSS_ZERO_CHAO_Y - margem_y;
                anomalia->boss_fragmento_vy[i] = -fabsf(anomalia->boss_fragmento_vy[i]);
            }

            anomalia->boss_fragmento_tempo[i] += dt;
            if (dist <= metade || anomalia->boss_fragmento_tempo[i] >= BOSS_ZERO_QUICANDO_MAX_SEG) {
                anomalia->boss_fragmento_estado[i] = BOSS_FRAG_VOLTANDO;
                anomalia->boss_fragmento_tempo[i] = 0.0f;
            }
        } else if (estado == BOSS_FRAG_TELEGUIADO) {
            float dx = jog_cx - anomalia->boss_fragmento_x[i];
            float dy = jog_cy - anomalia->boss_fragmento_y[i];
            float dist = sqrtf((dx * dx) + (dy * dy));
            if (dist < 0.001f) {
                dx = 1.0f;
                dy = 0.0f;
                dist = 1.0f;
            }
            anomalia->boss_fragmento_vx[i] = (dx / dist) * BOSS_ZERO_TELEGUIADO_VEL;
            anomalia->boss_fragmento_vy[i] = (dy / dist) * BOSS_ZERO_TELEGUIADO_VEL;
            anomalia->boss_fragmento_x[i] += anomalia->boss_fragmento_vx[i];
            anomalia->boss_fragmento_y[i] += anomalia->boss_fragmento_vy[i];
            anomalia->boss_fragmento_tempo[i] += dt;
            if (anomalia->boss_fragmento_tempo[i] >= BOSS_ZERO_TELEGUIADO_MAX_SEG) {
                soltar_fragmento_boss_zero(anomalia, i);
            }
        } else if (estado == BOSS_FRAG_VOLTANDO) {
            float dx = ox - anomalia->boss_fragmento_x[i];
            float dy = oy - anomalia->boss_fragmento_y[i];
            float dist = sqrtf((dx * dx) + (dy * dy));
            if (dist <= BOSS_ZERO_VOLTA_VEL) {
                anomalia->boss_fragmento_x[i] = ox;
                anomalia->boss_fragmento_y[i] = oy;
                anomalia->boss_fragmento_vx[i] = 0.0f;
                anomalia->boss_fragmento_vy[i] = 0.0f;
                anomalia->boss_fragmento_estado[i] = BOSS_FRAG_ORBITANDO;
            } else {
                anomalia->boss_fragmento_vx[i] = (dx / dist) * BOSS_ZERO_VOLTA_VEL;
                anomalia->boss_fragmento_vy[i] = (dy / dist) * BOSS_ZERO_VOLTA_VEL;
                anomalia->boss_fragmento_x[i] += anomalia->boss_fragmento_vx[i];
                anomalia->boss_fragmento_y[i] += anomalia->boss_fragmento_vy[i];
            }
        } else if (estado == BOSS_FRAG_CAINDO) {
            pe_anterior = anomalia->boss_fragmento_y[i] + margem_y - anomalia->boss_fragmento_vy[i];
            anomalia->boss_fragmento_vy[i] += BOSS_ZERO_GRAVIDADE_METAL;
            anomalia->boss_fragmento_vx[i] *= 0.99f;
            anomalia->boss_fragmento_x[i] += anomalia->boss_fragmento_vx[i];
            anomalia->boss_fragmento_y[i] += anomalia->boss_fragmento_vy[i];
            pe_atual = anomalia->boss_fragmento_y[i] + margem_y;

            for (int p = 0; p < total_plat; p++) {
                if (plataformas[p].sala != anomalia->sala_origem) continue;
                Plataforma plat = plataformas[p];
                bool colide_x = (anomalia->boss_fragmento_x[i] + margem_x > plat.x) &&
                                (anomalia->boss_fragmento_x[i] - margem_x < plat.x + plat.w);
                if (colide_x && anomalia->boss_fragmento_vy[i] >= 0.0f &&
                    pe_anterior <= plat.y + 0.1f && pe_atual >= plat.y) {
                    anomalia->boss_fragmento_y[i] = plat.y - margem_y;
                    anomalia->boss_fragmento_vx[i] = 0.0f;
                    anomalia->boss_fragmento_vy[i] = 0.0f;
                    anomalia->boss_fragmento_estado[i] = BOSS_FRAG_NO_CHAO;
                    anomalia->boss_fragmento_angulo[i] = 0.0f;
                    break;
                }
            }

            if (anomalia->boss_fragmento_estado[i] == BOSS_FRAG_CAINDO &&
                pe_atual >= BOSS_ZERO_CHAO_Y) {
                anomalia->boss_fragmento_y[i] = BOSS_ZERO_CHAO_Y - margem_y;
                anomalia->boss_fragmento_vx[i] = 0.0f;
                anomalia->boss_fragmento_vy[i] = 0.0f;
                anomalia->boss_fragmento_estado[i] = BOSS_FRAG_NO_CHAO;
            anomalia->boss_fragmento_angulo[i] = 0.0f;
            }
            atualizar_angulo_metal_boss_zero(anomalia, i);
            continue;
        }

        if (estado == BOSS_FRAG_ARREMESSO_PORTA) {
            float dx = BOSS_ZERO_PORTA_X - anomalia->boss_fragmento_x[i];
            float dy = BOSS_ZERO_PORTA_Y - anomalia->boss_fragmento_y[i];
            float dist = sqrtf((dx * dx) + (dy * dy));
            float passo = BOSS_ZERO_ARREMESSO_PORTA_VEL;
            if (dist <= passo || dist < 0.001f) {
                anomalia->boss_fragmento_x[i] = BOSS_ZERO_PORTA_X;
                anomalia->boss_fragmento_y[i] = BOSS_ZERO_PORTA_Y;
                anomalia->boss_fragmento_vx[i] = 0.0f;
                anomalia->boss_fragmento_vy[i] = 0.0f;
                anomalia->boss_fragmento_estado[i] = BOSS_FRAG_PORTA;
                anomalia->boss_fragmento_angulo[i] = 0.0f;
                anomalia->boss_porta_bloqueada = true;
                anomalia->boss_entrada_feita = true;
                anomalia->boss_entrada_estado = BOSS_ENTRADA_CONCLUIDA;
                anomalia->boss_entrada_timer = 0.0f;
                anomalia->boss_fragmento_porta = -1;
            } else {
                anomalia->boss_fragmento_vx[i] = (dx / dist) * passo;
                anomalia->boss_fragmento_vy[i] = (dy / dist) * passo;
                anomalia->boss_fragmento_x[i] += anomalia->boss_fragmento_vx[i];
                anomalia->boss_fragmento_y[i] += anomalia->boss_fragmento_vy[i];
                anomalia->boss_fragmento_tempo[i] += dt;
            }

            if (faxineiro && !faxineiro->morreu) {
            float raio_x = metade + (faxineiro->w * 0.5f);
            float raio_y = metade + (faxineiro->body_h * 0.5f);
            if (fabsf(anomalia->boss_fragmento_x[i] - jog_cx) <= raio_x &&
                fabsf(anomalia->boss_fragmento_y[i] - jog_cy) <= raio_y) {
                aplicar_dano_jogador_boss_zero(faxineiro, BOSS_ZERO_DANO_METAL, textos, max_textos);
            }
        }
            atualizar_angulo_metal_boss_zero(anomalia, i);
            continue;
        }

        atualizar_angulo_metal_boss_zero(anomalia, i);
        if (faxineiro && !faxineiro->morreu &&
            fabsf(anomalia->boss_fragmento_x[i] - jog_cx) <= metade &&
            fabsf(anomalia->boss_fragmento_y[i] - jog_cy) <= metade) {
            aplicar_dano_jogador_boss_zero(faxineiro, BOSS_ZERO_DANO_METAL, textos, max_textos);
        }
    }
}

static void processar_projeteis_boss_zero(Inimigo *anomalia, Jogador *faxineiro, int sala_atual,
                                          Projetil *projeteis, int max_proj,
                                          Particula *particulas, int max_particulas,
                                          MarcaFuligem *marcas_fuligem, int max_marcas,
                                          TextoFlutuante *textos, int max_textos) {
    if (!anomalia || !projeteis || sala_atual != anomalia->sala_origem ||
        anomalia->boss_colapsando || !anomalia->ativo) return;

    for (int i = 0; i < max_proj; i++) {
        if (!projeteis[i].ativo) continue;

        bool acertou = false;
        bool bloqueado = false;
        bool acertou_centro = false;
        int fragmento = -1;
        float impacto_x = projeteis[i].x;
        float impacto_y = projeteis[i].y;

        for (int f = 0; f < BOSS_ZERO_FRAGMENTOS; f++) {
            if (!anomalia->boss_fragmento_ativo[f]) continue;
            float metade = (BOSS_ZERO_FRAGMENTO_TAM * 0.5f) + 4.0f;
            if (fabsf(projeteis[i].x - anomalia->boss_fragmento_x[f]) <= metade &&
                fabsf(projeteis[i].y - anomalia->boss_fragmento_y[f]) <= metade) {
                acertou = true;
                impacto_x = anomalia->boss_fragmento_x[f];
                impacto_y = anomalia->boss_fragmento_y[f];
                (void)anomalia->boss_fragmento_estado[f];
                bloqueado = true;
                break;
            }
        }

        if (!acertou) {
            acertou_centro =
                (projeteis[i].x > anomalia->x - BOSS_ZERO_RAIO_ESFERA) &&
                (projeteis[i].x < anomalia->x + BOSS_ZERO_RAIO_ESFERA) &&
                (projeteis[i].y > anomalia->y - BOSS_ZERO_RAIO_ESFERA) &&
                (projeteis[i].y < anomalia->y + BOSS_ZERO_RAIO_ESFERA);
            if (acertou_centro) {
                acertou = true;
                impacto_x = projeteis[i].x;
                impacto_y = projeteis[i].y;

                if (anomalia->boss_fase == 2) {
                    bloqueado = false;
                } else if (anomalia->boss_exposto &&
                           (anomalia->boss_ataque_atual == BOSS_ATAQUE_TELEGUIADO ||
                            anomalia->boss_ataque_atual == BOSS_ATAQUE_QUICANDO)) {
                    bloqueado = false;
                } else if (contar_fragmentos_orbitando(anomalia) > 0) {
                    bloqueado = true;
                } else {
                    fragmento = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_INDO);
                    if (fragmento < 0) fragmento = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_VOLTANDO);
                }
            }
        }

        if (!acertou) continue;
        projeteis[i].ativo = false;

        if (fragmento >= 0) {
            instanciar_splash_agua(particulas, max_particulas, impacto_x, impacto_y, projeteis[i].vel_x);
            aplicar_dano_boss_zero(anomalia, fragmento, BOSS_ZERO_DANO_POR_GOTA);
            continue;
        }

        if (bloqueado || projeteis[i].tipo != PROJETIL_AGUA) {
            instanciar_splash_agua(particulas, max_particulas, impacto_x, impacto_y, projeteis[i].vel_x);
            continue;
        }

        executar_explosao_quimica(anomalia, faxineiro, sala_atual,
                                  particulas, max_particulas,
                                  marcas_fuligem, max_marcas,
                                  textos, max_textos);
        instanciar_evaporacao_agua(particulas, max_particulas, anomalia, 10 + (rand() % 6));

        if (anomalia->boss_fase == 2) {
            instanciar_nuvem_persistente(particulas, max_particulas, anomalia, PARTICULA_NUVEM_ACIDA);
            instanciar_nuvem_radioativa_boss(particulas, max_particulas, impacto_x, impacto_y, 8 + (rand() % 5));
            interromper_quicando_boss_zero(anomalia);
            aplicar_dano_boss_zero(anomalia, -1, anomalia->hp_max * BOSS_ZERO_DANO_FASE2_FRACAO);
            continue;
        }

        if (acertou_centro && anomalia->boss_exposto &&
            anomalia->boss_ataque_atual == BOSS_ATAQUE_QUICANDO) {
            instanciar_nuvem_radioativa_boss(particulas, max_particulas, impacto_x, impacto_y,
                                             14 + (rand() % 7));
            interromper_quicando_boss_zero(anomalia);
            aplicar_dano_boss_zero(anomalia, -1, anomalia->hp_max * BOSS_ZERO_DANO_FASE1_FRACAO);
            continue;
        }

        if (acertou_centro && anomalia->boss_exposto &&
            anomalia->boss_ataque_atual == BOSS_ATAQUE_TELEGUIADO) {
            int tele = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_TELEGUIADO);
            if (tele >= 0) soltar_fragmento_boss_zero(anomalia, tele);
            instanciar_nuvem_radioativa_boss(particulas, max_particulas, impacto_x, impacto_y,
                                             14 + (rand() % 7));
            finalizar_ataque_boss_zero(anomalia, BOSS_ATAQUE_GIRO);
            aplicar_dano_boss_zero(anomalia, -1, anomalia->hp_max * BOSS_ZERO_DANO_FASE1_FRACAO);
            continue;
        }

        instanciar_nuvem_radioativa_boss(particulas, max_particulas, impacto_x, impacto_y,
                                         12 + (rand() % 7));
        if (acertou_centro) {
            aplicar_dano_boss_zero(anomalia, -1, anomalia->hp_max * BOSS_ZERO_DANO_FASE1_FRACAO);
        } else {
            aplicar_dano_boss_zero(anomalia, fragmento, BOSS_ZERO_DANO_POR_GOTA);
        }
    }
}

static void definir_vetor_investida_boss_zero(Inimigo *anomalia, const Jogador *faxineiro) {
    if (!anomalia) return;

    float dx = faxineiro ? (faxineiro->x - anomalia->x) : 1.0f;
    float dy = faxineiro
        ? (((faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f)) - anomalia->y)
        : 0.0f;
    float dist = sqrtf((dx * dx) + (dy * dy));
    if (dist < 0.001f) {
        dx = 1.0f;
        dy = 0.0f;
        dist = 1.0f;
    }
    anomalia->boss_investida_dx = dx / dist;
    anomalia->boss_investida_dy = dy / dist;
    anomalia->boss_investida_timer = BOSS_ZERO_INVESTIDA_MAX_SEG;
}

static void iniciar_ataque_boss_zero(Inimigo *anomalia, Jogador *faxineiro) {
    if (!anomalia) return;

    int ataque = anomalia->boss_ataque_seguinte;
    int proximo = BOSS_ATAQUE_GIRO;
    int fragmento = -1;

    if (ataque == BOSS_ATAQUE_GIRO) {
        proximo = BOSS_ATAQUE_QUICANDO;
        fragmento = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_ORBITANDO);
        if (fragmento < 0) {
            finalizar_ataque_boss_zero(anomalia, proximo);
            return;
        }
        anomalia->boss_fragmento_estado[fragmento] = BOSS_FRAG_GIRO;
        anomalia->boss_fragmento_tempo[fragmento] = 0.0f;
        anomalia->boss_ataque_timer = BOSS_ZERO_GIRO_SEG;
        anomalia->boss_canalizando = true;
        definir_vetor_investida_boss_zero(anomalia, faxineiro);
    } else if (ataque == BOSS_ATAQUE_QUICANDO) {
        proximo = anomalia->boss_fase == 2 ? BOSS_ATAQUE_ALINHAMENTO : BOSS_ATAQUE_TELEGUIADO;
        fragmento = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_ORBITANDO);
        if (fragmento < 0) {
            finalizar_ataque_boss_zero(anomalia, proximo);
            return;
        }
        float ox = 0.0f;
        float oy = 0.0f;
        obter_posicao_orbita_boss(anomalia, fragmento, &ox, &oy);
        anomalia->boss_fragmento_x[fragmento] = ox;
        anomalia->boss_fragmento_y[fragmento] = oy;
        anomalia->boss_fragmento_vx[fragmento] = 1.1f;
        anomalia->boss_fragmento_vy[fragmento] = -BOSS_ZERO_QUICANDO_VEL;
        anomalia->boss_fragmento_tempo[fragmento] = 0.0f;
        anomalia->boss_fragmento_estado[fragmento] = BOSS_FRAG_QUICANDO;
        anomalia->boss_ataque_timer = BOSS_ZERO_QUICANDO_MAX_SEG;
        anomalia->boss_exposto = true;
    } else if (ataque == BOSS_ATAQUE_TELEGUIADO) {
        proximo = BOSS_ATAQUE_GIRO;
        fragmento = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_ORBITANDO);
        if (fragmento < 0) {
            finalizar_ataque_boss_zero(anomalia, proximo);
            return;
        }
        float dx = faxineiro ? (faxineiro->x - anomalia->x) : 1.0f;
        float dy = faxineiro
            ? (((faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f)) - anomalia->y)
            : 0.0f;
        float dist = sqrtf((dx * dx) + (dy * dy));
        if (dist < 0.001f) {
            dx = 1.0f;
            dy = 0.0f;
            dist = 1.0f;
        }
        float ox = 0.0f;
        float oy = 0.0f;
        obter_posicao_orbita_boss(anomalia, fragmento, &ox, &oy);
        anomalia->boss_fragmento_x[fragmento] = ox;
        anomalia->boss_fragmento_y[fragmento] = oy;
        anomalia->boss_fragmento_vx[fragmento] = (dx / dist) * BOSS_ZERO_TELEGUIADO_VEL;
        anomalia->boss_fragmento_vy[fragmento] = (dy / dist) * BOSS_ZERO_TELEGUIADO_VEL;
        anomalia->boss_fragmento_tempo[fragmento] = 0.0f;
        anomalia->boss_fragmento_estado[fragmento] = BOSS_FRAG_TELEGUIADO;
        anomalia->boss_ataque_timer = BOSS_ZERO_TELEGUIADO_MAX_SEG;
        anomalia->boss_exposto = true;
    } else if (ataque == BOSS_ATAQUE_ALINHAMENTO) {
        proximo = BOSS_ATAQUE_QUICANDO;
        anomalia->boss_ataque_timer = 0.0f;
        anomalia->boss_canalizando = false;
        anomalia->boss_alternar_ataque_fase2 = true;
    } else {
        finalizar_ataque_boss_zero(anomalia, anomalia->boss_fase == 2
                                   ? BOSS_ATAQUE_ALINHAMENTO : BOSS_ATAQUE_GIRO);
        return;
    }

    anomalia->boss_ataque_atual = ataque;
    anomalia->boss_fragmento_ataque = fragmento;
    anomalia->boss_intervalo_timer = 0.0f;
}

static void atualizar_rampa_temperatura_fase2_boss_zero(Inimigo *anomalia, float dt) {
    if (!anomalia || anomalia->boss_fase != 2) return;

    anomalia->boss_fase2_tempo += dt;
    if (anomalia->boss_fase2_tempo < 0.0f) anomalia->boss_fase2_tempo = 0.0f;

    float progresso = anomalia->boss_fase2_tempo / BOSS_ZERO_FASE2_RAMPA_SEG;
    if (progresso < 0.0f) progresso = 0.0f;
    if (progresso > 1.0f) progresso = 1.0f;

    anomalia->temperatura = BOSS_ZERO_FASE2_TEMP_INICIAL +
        (BOSS_ZERO_FASE2_TEMP - BOSS_ZERO_FASE2_TEMP_INICIAL) * progresso;
}

static void atualizar_boss_elemento_zero(Inimigo *anomalia, Jogador *faxineiro, int sala_atual,
                                          Plataforma *plataformas, int total_plat,
                                          Projetil *projeteis, int max_proj,
                                          Particula *particulas, int max_particulas,
                                          MarcaFuligem *marcas_fuligem, int max_marcas,
                                          TextoFlutuante *textos, int max_textos,
                                          bool *protocolo_cancelado, float dt) {
    if (!anomalia) return;

    anomalia->frame_atual = 0;
    anomalia->estado_atual = SOLIDO;
    anomalia->timer_agro = 0;
    anomalia->timer_alerta = 0.0f;
    anomalia->alerta_jogador_ativo = false;
    anomalia->timer_resfriamento = 0;
    anomalia->vel_x_arremesso = 0.0f;
    anomalia->sendo_atraido_ima = false;

    if (anomalia->boss_flash_timer > 0.0f) {
        anomalia->boss_flash_timer -= dt;
        if (anomalia->boss_flash_timer < 0.0f) anomalia->boss_flash_timer = 0.0f;
    }

    if (anomalia->boss_colapsando) {
        anomalia->boss_colapso_timer -= dt;
        if (anomalia->boss_colapso_timer < 0.0f) anomalia->boss_colapso_timer = 0.0f;

        if (sala_atual == anomalia->sala_origem && particulas && max_particulas > 0) {
            for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
                float angulo = ((float)(rand() % 3600) / 3600.0f) * 2.0f * ALLEGRO_PI;
                float raio = 16.0f + (float)(rand() % 26);
                float px = anomalia->x + cosf(angulo) * raio;
                float py = anomalia->y + sinf(angulo) * raio * 0.45f;
                ALLEGRO_COLOR cor = al_map_rgb(150, 110, 190);
                instanciar_particula_retangular(particulas, max_particulas, px, py,
                                                cosf(angulo) * 0.4f, sinf(angulo) * 0.4f,
                                                18.0f, PARTICULA_EXPLOSAO, cor, 3.0f, 3.0f);
            }
        }

        if (anomalia->boss_colapso_timer <= 0.0f) {
            anomalia->boss_colapsando = false;
            anomalia->morto = true;
            anomalia->vel_x_atual = 0.0f;
            anomalia->vel_y = 0.0f;
            anomalia->boss_exposto = false;
            anomalia->boss_canalizando = false;
            anomalia->boss_atordoado = false;
            anomalia->boss_flash_timer = 0.0f;
            anomalia->boss_ataque_atual = BOSS_ATAQUE_NENHUM;

            if (anomalia->boss_porta_bloqueada) {
                int porta = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_PORTA);
                if (porta >= 0) soltar_fragmento_boss_zero(anomalia, porta);
                anomalia->boss_porta_bloqueada = false;
            }

            executar_explosao_quimica(anomalia, faxineiro, sala_atual,
                                      particulas, max_particulas,
                                      marcas_fuligem, max_marcas,
                                      textos, max_textos);
            instanciar_evaporacao_agua(particulas, max_particulas, anomalia, 24 + (rand() % 12));
            instanciar_nuvem_radioativa_boss(particulas, max_particulas, anomalia->x, anomalia->y, 26 + (rand() % 10));
            anomalia->ativo = false;
            anomalia->boss_porta_bloqueada = false;
            anomalia->boss_vitoria_timer = BOSS_ZERO_AVISO_SEG;
            if (protocolo_cancelado) *protocolo_cancelado = true;
        }
        return;
    }

    if (!anomalia->ativo || anomalia->morto) return;

    if (sala_atual == anomalia->sala_origem) {
        if (anomalia->boss_entrada_estado == BOSS_ENTRADA_PENDENTE) {
            anomalia->boss_entrada_estado = BOSS_ENTRADA_OBSERVANDO;
            anomalia->boss_entrada_timer = 0.0f;
        }

        if (anomalia->boss_entrada_estado == BOSS_ENTRADA_OBSERVANDO) {
            anomalia->boss_entrada_timer += dt;
            if (anomalia->boss_entrada_timer >= BOSS_ZERO_ENTRADA_ESPERA_SEG) {
                anomalia->boss_entrada_estado = BOSS_ENTRADA_ALERTA;
                anomalia->boss_entrada_timer = 0.0f;
            }
        }

        if (anomalia->boss_entrada_estado == BOSS_ENTRADA_ALERTA ||
            anomalia->boss_entrada_estado == BOSS_ENTRADA_ARREMESSANDO) {
            anomalia->alerta_jogador_ativo = true;
            anomalia->timer_alerta = BOSS_ZERO_ALERTA_SEG;
        }

        if (anomalia->boss_entrada_estado == BOSS_ENTRADA_ALERTA) {
            anomalia->boss_entrada_timer += dt;
            if (anomalia->boss_entrada_timer >= BOSS_ZERO_ALERTA_SEG) {
                int porta = selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_ORBITANDO);
                if (porta >= 0) {
                    float ox = 0.0f;
                    float oy = 0.0f;
                    obter_posicao_orbita_boss(anomalia, porta, &ox, &oy);
                    anomalia->boss_fragmento_x[porta] = ox;
                    anomalia->boss_fragmento_y[porta] = oy;
                    anomalia->boss_fragmento_vx[porta] = 0.0f;
                    anomalia->boss_fragmento_vy[porta] = 0.0f;
                    anomalia->boss_fragmento_tempo[porta] = 0.0f;
                    anomalia->boss_fragmento_estado[porta] = BOSS_FRAG_ARREMESSO_PORTA;
                    anomalia->boss_fragmento_porta = porta;
                    anomalia->boss_entrada_estado = BOSS_ENTRADA_ARREMESSANDO;
                } else {
                    anomalia->boss_porta_bloqueada = true;
                    anomalia->boss_entrada_feita = true;
                    anomalia->boss_entrada_estado = BOSS_ENTRADA_CONCLUIDA;
                }
                anomalia->boss_entrada_timer = 0.0f;
            }
        }
    }

    if (sala_atual == anomalia->sala_origem &&
        anomalia->boss_entrada_estado != BOSS_ENTRADA_CONCLUIDA) {
        atualizar_fragmentos_boss_zero(anomalia, faxineiro, plataformas, total_plat,
                                       textos, max_textos, dt);
        processar_projeteis_boss_zero(anomalia, faxineiro, sala_atual,
                                      projeteis, max_proj,
                                      particulas, max_particulas,
                                      marcas_fuligem, max_marcas,
                                      textos, max_textos);
        return;
    }

    if (anomalia->boss_fase == 1 &&
        anomalia->hp <= anomalia->hp_max * BOSS_ZERO_FASE2_HP_FRACAO) {
        anomalia->boss_fase = 2;
        anomalia->boss_fase2_tempo = 0.0f;
        if (anomalia->temperatura < BOSS_ZERO_FASE2_TEMP_INICIAL) {
            anomalia->temperatura = BOSS_ZERO_FASE2_TEMP_INICIAL;
        }
        anomalia->boss_ataque_atual = BOSS_ATAQUE_NENHUM;
        anomalia->boss_ataque_seguinte = BOSS_ATAQUE_ALINHAMENTO;
    anomalia->boss_intervalo_timer = BOSS_ZERO_INTERVALO_ATAQUE / boss_zero_fator_velocidade(anomalia);
        anomalia->boss_ataque_timer = 0.0f;
        anomalia->boss_canalizando = false;
        anomalia->boss_exposto = false;
        anomalia->boss_atordoado = false;
        anomalia->boss_atordoado_timer = 0.0f;
        anomalia->boss_alternar_ataque_fase2 = false;
        if (anomalia->boss_fragmento_ataque >= 0 &&
            anomalia->boss_fragmento_ataque < BOSS_ZERO_FRAGMENTOS &&
            anomalia->boss_fragmento_ativo[anomalia->boss_fragmento_ataque]) {
            int frag = anomalia->boss_fragmento_ataque;
            if (anomalia->boss_fragmento_estado[frag] == BOSS_FRAG_GIRO ||
                anomalia->boss_fragmento_estado[frag] == BOSS_FRAG_QUICANDO ||
                anomalia->boss_fragmento_estado[frag] == BOSS_FRAG_TELEGUIADO) {
                anomalia->boss_fragmento_estado[frag] = BOSS_FRAG_VOLTANDO;
            }
        }
        anomalia->boss_fragmento_ataque = -1;
        instanciar_nuvem_radioativa_boss(particulas, max_particulas, anomalia->x, anomalia->y,
                                         28 + (rand() % 12));
    }

    atualizar_rampa_temperatura_fase2_boss_zero(anomalia, dt);

    for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
        anomalia->boss_fragmento_angulo[i] += 0.035f + ((anomalia->boss_fase == 2) ? 0.02f : 0.0f);
    }

    atualizar_fragmentos_boss_zero(anomalia, faxineiro, plataformas, total_plat,
                                   textos, max_textos, dt);
    processar_projeteis_boss_zero(anomalia, faxineiro, sala_atual,
                                  projeteis, max_proj,
                                  particulas, max_particulas,
                                  marcas_fuligem, max_marcas,
                                  textos, max_textos);
    if (anomalia->boss_colapsando || !anomalia->ativo || anomalia->morto) return;

    float jog_cx = faxineiro ? faxineiro->x : anomalia->x;
    float jog_cy = faxineiro
        ? ((faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f))
        : anomalia->y;
    float alvo_y = boss_zero_nivel_alvo(anomalia, faxineiro);
    bool moveu = false;
    anomalia->vel_x_atual = 0.0f;
    anomalia->vel_y = 0.0f;

    if (anomalia->boss_atordoado) {
        anomalia->boss_atordoado_timer -= dt;
        if (anomalia->boss_atordoado_timer <= 0.0f) {
            anomalia->boss_atordoado_timer = 0.0f;
            anomalia->boss_atordoado = false;
        }
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_NENHUM) {
        if (anomalia->boss_intervalo_timer > 0.0f) {
            anomalia->boss_intervalo_timer -= dt;
        } else {
            iniciar_ataque_boss_zero(anomalia, faxineiro);
        }

        if (anomalia->boss_ataque_atual == BOSS_ATAQUE_NENHUM &&
            sala_atual == anomalia->sala_origem && faxineiro) {
            float fator_vel = boss_zero_fator_velocidade(anomalia);
            anomalia->boss_travessia_timer += dt;
            if (anomalia->boss_travessia_timer >= BOSS_ZERO_TRAVESSIA_SEG) {
                anomalia->boss_travessia_timer = 0.0f;
                if (faxineiro) {
                    float dx = jog_cx - anomalia->x;
                    float dy = jog_cy - anomalia->y;
                    float dist = sqrtf((dx * dx) + (dy * dy));
                    if (dist > 0.001f) {
                        anomalia->vel_x_atual = (dx / dist) * BOSS_ZERO_FASE2_VEL * fator_vel * 1.8f;
                        anomalia->vel_y = (dy / dist) * BOSS_ZERO_FASE2_VEL * fator_vel * 1.8f;
                        anomalia->x += anomalia->vel_x_atual;
                        anomalia->y += anomalia->vel_y;
                        moveu = true;
                    }
                }
            }

            if (anomalia->boss_fase == 2) {
                float vel = BOSS_ZERO_FASE2_VEL * fator_vel;
                float alvo_x = jog_cx + anomalia->boss_zigzag_direcao * BOSS_ZERO_ZIGZAG_AMPLITUDE;
                if (fabsf(anomalia->x - alvo_x) < 6.0f ||
                    anomalia->x <= anomalia->w * 0.5f + 2.0f ||
                    anomalia->x >= (float)LARGURA_MAPA - anomalia->w * 0.5f - 2.0f) {
                    anomalia->boss_zigzag_direcao *= -1.0f;
                    alvo_x = jog_cx + anomalia->boss_zigzag_direcao * BOSS_ZERO_ZIGZAG_AMPLITUDE;
                }
                anomalia->boss_zigzag_timer += dt;
                if (fabsf(alvo_x - anomalia->x) > 2.0f) {
                    anomalia->vel_x_atual = (alvo_x > anomalia->x) ? vel : -vel;
                    anomalia->x += anomalia->vel_x_atual;
                    moveu = true;
                }
                if (fabsf(jog_cx - anomalia->x) < BOSS_ZERO_DISTANCIA_MINIMA * 0.6f) {
                    anomalia->x += (jog_cx > anomalia->x) ? -vel : vel;
                    moveu = true;
                }
                if (fabsf(alvo_y - anomalia->y) > 1.0f) {
                    anomalia->vel_y = (alvo_y > anomalia->y) ? vel * 0.75f : -vel * 0.75f;
                    anomalia->y += anomalia->vel_y;
                    moveu = true;
                }
            } else {
                float vel = faxineiro->velocidade * BOSS_ZERO_PERSEGUICAO_FATOR * fator_vel;
                float dx = jog_cx - anomalia->x;
                float dy = jog_cy - anomalia->y;
                float distancia = sqrtf((dx * dx) + (dy * dy));
                if (distancia > BOSS_ZERO_DISTANCIA_MINIMA - BOSS_ZERO_DISTANCIA_TOLERANCIA) {
                    anomalia->vel_x_atual = (dx > 0.0f) ? vel : -vel;
                    anomalia->x += anomalia->vel_x_atual;
                    moveu = true;
                }
                if (fabsf(alvo_y - anomalia->y) > 1.0f) {
                    anomalia->vel_y = (alvo_y > anomalia->y) ? vel * 0.75f : -vel * 0.75f;
                    anomalia->y += anomalia->vel_y;
                    moveu = true;
                }
                recuar_boss_zero_limite_radiacao(anomalia, faxineiro,
                                                 faxineiro->velocidade * BOSS_ZERO_RECUO_FATOR * fator_vel,
                                                 &moveu);
            }
        }

        if (moveu) {
            anomalia->direcao_atual = (anomalia->vel_x_atual > 0.0f) ? DIR_DIREITA : DIR_ESQUERDA;
        }
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_GIRO) {
        anomalia->boss_ataque_timer -= dt;
        if (anomalia->boss_ataque_timer <= 0.0f) {
            anomalia->boss_ataque_atual = BOSS_ATAQUE_INVESTIDA;
            anomalia->boss_investida_timer = BOSS_ZERO_INVESTIDA_MAX_SEG;
            anomalia->boss_canalizando = false;
        }
        moveu = true;
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_INVESTIDA) {
        float vel = BOSS_ZERO_INVESTIDA_VEL;
        anomalia->vel_x_atual = anomalia->boss_investida_dx * vel;
        anomalia->vel_y = anomalia->boss_investida_dy * vel;
        anomalia->x += anomalia->vel_x_atual;
        anomalia->y += anomalia->vel_y;
        anomalia->boss_investida_timer -= dt;
        moveu = true;

        if (faxineiro && !faxineiro->morreu &&
            fabsf(anomalia->x - faxineiro->x) <= (anomalia->w * 0.5f) + (faxineiro->w * 0.5f) &&
            fabsf(anomalia->y - ((faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f))) <=
                (anomalia->h * 0.5f) + (faxineiro->body_h * 0.5f)) {
            aplicar_dano_jogador_boss_zero(faxineiro, BOSS_ZERO_DANO_INVESTIDA, textos, max_textos);
        }

        float min_x = anomalia->w * 0.5f;
        float max_x = (float)LARGURA_MAPA - (anomalia->w * 0.5f);
        if (anomalia->boss_investida_timer <= 0.0f ||
            anomalia->x <= min_x || anomalia->x >= max_x ||
            anomalia->y <= BOSS_ZERO_NIVEL_PLAT3_Y - BOSS_ZERO_FLUTUACAO ||
            anomalia->y >= BOSS_ZERO_Y_BASE + BOSS_ZERO_FLUTUACAO) {
            finalizar_ataque_boss_zero(anomalia, BOSS_ATAQUE_QUICANDO);
        }
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_QUICANDO) {
        anomalia->boss_exposto = true;
        anomalia->boss_ataque_timer -= dt;
        if (selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_QUICANDO) < 0 ||
            anomalia->boss_ataque_timer <= 0.0f) {
            finalizar_ataque_boss_zero(anomalia, anomalia->boss_fase == 2
                                       ? BOSS_ATAQUE_ALINHAMENTO : BOSS_ATAQUE_TELEGUIADO);
        }
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_TELEGUIADO) {
        anomalia->boss_exposto = true;
        anomalia->boss_ataque_timer -= dt;
        if (selecionar_fragmento_boss_zero(anomalia, BOSS_FRAG_TELEGUIADO) < 0 ||
            anomalia->boss_ataque_timer <= 0.0f) {
            finalizar_ataque_boss_zero(anomalia, BOSS_ATAQUE_GIRO);
        }
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_ALINHAMENTO) {
        float vel = BOSS_ZERO_FASE2_VEL;
        if (fabsf(alvo_y - anomalia->y) > 3.0f) {
            anomalia->vel_y = (alvo_y > anomalia->y) ? vel : -vel;
            anomalia->y += anomalia->vel_y;
            moveu = true;
        } else {
            float dx = jog_cx - anomalia->x;
            if (fabsf(dx) > BOSS_ZERO_DISTANCIA_MINIMA) {
                anomalia->vel_x_atual = (dx > 0.0f) ? vel * 0.5f : -vel * 0.5f;
                anomalia->x += anomalia->vel_x_atual;
                moveu = true;
            }
            anomalia->boss_canalizando = true;
            anomalia->boss_ataque_timer += dt;
            if (anomalia->boss_ataque_timer >= BOSS_ZERO_CANALIZACAO_SEG) {
                anomalia->boss_canalizando = false;
                anomalia->boss_ataque_atual = BOSS_ATAQUE_INVESTIDA_RAPIDA;
                definir_vetor_investida_boss_zero(anomalia, faxineiro);
            }
        }
    } else if (anomalia->boss_ataque_atual == BOSS_ATAQUE_INVESTIDA_RAPIDA) {
        float vel = BOSS_ZERO_INVESTIDA_FASE2_VEL;
        anomalia->vel_x_atual = anomalia->boss_investida_dx * vel;
        anomalia->vel_y = anomalia->boss_investida_dy * vel;
        anomalia->x += anomalia->vel_x_atual;
        anomalia->y += anomalia->vel_y;
        anomalia->boss_investida_timer -= dt;
        moveu = true;

        if (faxineiro && !faxineiro->morreu &&
            fabsf(anomalia->x - faxineiro->x) <= (anomalia->w * 0.5f) + (faxineiro->w * 0.5f) &&
            fabsf(anomalia->y - ((faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f))) <=
                (anomalia->h * 0.5f) + (faxineiro->body_h * 0.5f)) {
            aplicar_dano_jogador_boss_zero(faxineiro, BOSS_ZERO_DANO_INVESTIDA, textos, max_textos);
        }

        float min_x = anomalia->w * 0.5f;
        float max_x = (float)LARGURA_MAPA - (anomalia->w * 0.5f);
        if (anomalia->x <= min_x || anomalia->x >= max_x) {
            anomalia->x = (anomalia->x <= min_x) ? min_x : max_x;
            anomalia->boss_atordoado = true;
            anomalia->boss_atordoado_timer = BOSS_ZERO_ATORDOADO_SEG;
            finalizar_ataque_boss_zero(anomalia, anomalia->boss_alternar_ataque_fase2
                                       ? BOSS_ATAQUE_QUICANDO : BOSS_ATAQUE_ALINHAMENTO);
            anomalia->boss_alternar_ataque_fase2 = !anomalia->boss_alternar_ataque_fase2;
        } else if (anomalia->boss_investida_timer <= 0.0f ||
                   anomalia->y <= BOSS_ZERO_NIVEL_PLAT3_Y - BOSS_ZERO_FLUTUACAO ||
                   anomalia->y >= BOSS_ZERO_Y_BASE + BOSS_ZERO_FLUTUACAO) {
            finalizar_ataque_boss_zero(anomalia, anomalia->boss_alternar_ataque_fase2
                                       ? BOSS_ATAQUE_QUICANDO : BOSS_ATAQUE_ALINHAMENTO);
            anomalia->boss_alternar_ataque_fase2 = !anomalia->boss_alternar_ataque_fase2;
        }
    }

    float min_x = anomalia->w * 0.5f;
    float max_x = (float)LARGURA_MAPA - (anomalia->w * 0.5f);
    if (anomalia->x < min_x) anomalia->x = min_x;
    if (anomalia->x > max_x) anomalia->x = max_x;
    if (anomalia->y > BOSS_ZERO_Y_BASE) anomalia->y = BOSS_ZERO_Y_BASE;
    if (anomalia->y < BOSS_ZERO_NIVEL_PLAT3_Y - BOSS_ZERO_FLUTUACAO) {
        anomalia->y = BOSS_ZERO_NIVEL_PLAT3_Y - BOSS_ZERO_FLUTUACAO;
    }

    if (moveu && anomalia->boss_ataque_atual == BOSS_ATAQUE_NENHUM) {
        anomalia->boss_timer_trilha -= dt;
        if (anomalia->boss_timer_trilha <= 0.0f) {
            float intervalo = (anomalia->boss_fase == 2)
                ? BOSS_ZERO_TRAILHA_FASE2_INTERVALO : BOSS_ZERO_TRAILHA_INTERVALO;
            int quantidade = (anomalia->boss_fase == 2) ? 4 : 2;
            anomalia->boss_timer_trilha = intervalo;
            instanciar_nuvem_radioativa_boss(particulas, max_particulas,
                                             anomalia->x, anomalia->y, quantidade);
        }
    } else {
        anomalia->boss_timer_trilha = 0.0f;
    }

    anomalia->tempo_animacao++;
    if (anomalia->tempo_animacao >= 30) {
        anomalia->tempo_animacao = 0;
        anomalia->frame_animacao = 1 - anomalia->frame_animacao;
    }
}

int g_ticks_hover_itens = 0;

void atualizar_particulas(Particula *particulas, int max_particulas) {
    g_ticks_hover_itens++;
    if (g_ticks_hover_itens >= 120) {
        g_ticks_hover_itens = 0;
    }

    if (!particulas) return;

    for (int i = 0; i < max_particulas; i++) {
        if (!particulas[i].ativa || particulas[i].vida <= 0.0f) {
            particulas[i].ativa = false;
            continue;
        }

        particulas[i].x += particulas[i].vx;
        particulas[i].y += particulas[i].vy;

        if (particulas[i].tipo == PARTICULA_GOTA) {
            particulas[i].vy += 0.07f;
        } else if (particulas[i].tipo == PARTICULA_VAPOR) {
            particulas[i].tamanho += 0.06f;
        } else if (particulas[i].tipo == PARTICULA_CALOR) {
            float progresso = 1.0f - (particulas[i].vida / particulas[i].vida_maxima);
            if (progresso < 0.0f) progresso = 0.0f;
            if (progresso > 1.0f) progresso = 1.0f;
            particulas[i].tamanho = 4.0f + (4.0f * progresso);
        } else if (particulas[i].tipo == PARTICULA_EXPLOSAO) {
            particulas[i].vx *= 0.91f;
            particulas[i].vy *= 0.91f;
            particulas[i].vy += 0.03f;
        } else if (particulas[i].tipo == PARTICULA_CHOQUE) {
            particulas[i].vx *= 0.85f;
            particulas[i].vy *= 0.85f;
        } else if (particulas[i].tipo == PARTICULA_NUVEM_RAD || particulas[i].tipo == PARTICULA_NUVEM_ACIDA) {
            particulas[i].vx *= 0.985f;
            particulas[i].vy *= 0.985f;
            particulas[i].largura += 0.012f;
            particulas[i].altura += 0.008f;
            particulas[i].tamanho = particulas[i].largura;
        }

        particulas[i].vida -= 1.0f;
        if (particulas[i].vida <= 0.0f) {
            particulas[i].vida = 0.0f;
            particulas[i].ativa = false;
        }
    }
}

static void atualizar_bateria_acoplada(Inimigo *anomalia, Coletavel *baterias, int total_baterias) {
    if (!anomalia || !baterias) return;
    // O acoplamento/arraste de bateria existe apenas no Banheiro (Sala 23).
    // Sem este limite, inimigos de outras salas (ex.: Sala 11) roubavam a
    // bateria de outro slot e a reposicionavam para a propria sala.
    if (anomalia->sala_origem != BANHEIROS_SALA_ID) {
        anomalia->bateria_acoplada = -1;
        return;
    }
    int idx = anomalia->bateria_acoplada;
    if (idx < 0 || idx >= total_baterias) {
        if (anomalia->ativo && !anomalia->morto) {
            for (int b = 0; b < total_baterias; b++) {
                Coletavel *bat = &baterias[b];
                if (!bat->ativo || bat->sala != anomalia->sala_origem) continue;
                bool col = (anomalia->x + anomalia->w * 0.5f > bat->x) &&
                           (anomalia->x - anomalia->w * 0.5f < bat->x + bat->w) &&
                           (anomalia->y + anomalia->h * 0.5f > bat->y) &&
                           (anomalia->y - anomalia->h * 0.5f < bat->y + bat->h);
                if (col) { anomalia->bateria_acoplada = b; idx = b; break; }
            }
        }
        if (idx < 0 || idx >= total_baterias) return;
    }
    Coletavel *bat = &baterias[idx];
    if (!bat->ativo) { anomalia->bateria_acoplada = -1; return; }
    bat->sala = anomalia->sala_origem;
    bat->x = anomalia->x - (bat->w * 0.5f) + BANHEIROS_BATERIA_ACOPLADA_OFFSET_X;
    bat->y = anomalia->y - (bat->h * 0.5f) + BANHEIROS_BATERIA_ACOPLADA_OFFSET_Y;
}

void atualizar_inimigo(Inimigo *anomalia, Jogador *faxineiro,
                        Plataforma *plataformas, int total_plat, Escada *escadas, int total_escadas,
                        int sala_atual, int estado_fade, Projetil *projeteis, int max_proj,
                        Particula *particulas, int max_particulas,
                        MarcaFuligem *marcas_fuligem, int max_marcas,
                        TextoFlutuante *textos, int max_textos,
                        bool *puzzle_eletrica_resolvido, bool *protocolo_cancelado,
                        Coletavel *baterias, int total_baterias) {

    if (!anomalia->ativo) {
        return;
    }

    DadosElemento dados_anomalia = tabela_periodica[anomalia->numero_atomico];
    float caixa_x1 = 0.0f;
    float caixa_y1 = 0.0f;
    float caixa_x2 = 0.0f;
    float caixa_y2 = 0.0f;
    if (anomalia->sala_origem == LAB_LIQUIDO_SALA_ID) {
        caixa_x1 = LAB_LIQUIDO_CAIXA_X1;
        caixa_y1 = LAB_LIQUIDO_CAIXA_Y1;
        caixa_x2 = LAB_LIQUIDO_CAIXA_X2;
        caixa_y2 = LAB_LIQUIDO_CAIXA_Y2;
    } else if (anomalia->sala_origem == LAB_GASOSO_SALA_ID) {
        caixa_x1 = LAB_GASOSO_CAIXA_X1;
        caixa_y1 = LAB_GASOSO_CAIXA_Y1;
        caixa_x2 = LAB_GASOSO_CAIXA_X2;
        caixa_y2 = LAB_GASOSO_CAIXA_Y2;
    }
    bool eh_caixa_laboratorio = (caixa_x2 > caixa_x1 && caixa_y2 > caixa_y1);
    // Inimigo do Banheiro (Sala 23): ancorado na plataforma superior, nunca desce de nivel
    bool eh_inimigo_banheiro = (anomalia->sala_origem == BANHEIROS_SALA_ID);
    if (eh_caixa_laboratorio) {
        anomalia->sendo_atraido_ima = false;
        anomalia->vel_x_arremesso = 0.0f;
        anomalia->recebendo_calor = false;
        anomalia->recebendo_calor_jogador = false;
        anomalia->recebendo_calor_soprador = false;
        anomalia->agua_atual = 0.0f;
    }
    float limite_min_anomalia = (anomalia->sala_origem == 10) ? ESTUFA_PAREDE_INVISIVEL_X : 0.0f;
    float limite_anomalia = (anomalia->sala_origem == 0) ? (LARGURA_MAPA / 2.0f) : LARGURA_MAPA;
    if (eh_caixa_laboratorio) {
        limite_min_anomalia = caixa_x1 + (anomalia->w / 2.0f);
        limite_anomalia = caixa_x2 - (anomalia->w / 2.0f);
    }

    float dt = 1.0f / (float)FPS;

    if (anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO) {
        atualizar_boss_elemento_zero(anomalia, faxineiro, sala_atual,
                                     plataformas, total_plat,
                                     projeteis, max_proj,
                                     particulas, max_particulas,
                                     marcas_fuligem, max_marcas,
                                     textos, max_textos,
                                     protocolo_cancelado, dt);
        return;
    }

    bool eh_instavel_decaimento = (anomalia->tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) ||
                                  (strcmp(dados_anomalia.grupo_gameplay, "Instavel_Decaimento_Nuclear") == 0);

    // Cápsula estática de Decaimento Nuclear (Instavel_Decaimento_Nuclear):
    // não se move, não possui IA de inimigo, não recebe dano, não aquece e não é puxada pelo ímã.
    if (eh_instavel_decaimento) {
        anomalia->vel_x_atual = 0.0f;
        anomalia->vel_y = 0.0f;
        anomalia->vel_x_arremesso = 0.0f;
        anomalia->no_chao = true;
        anomalia->sendo_atraido_ima = false;
        anomalia->recebendo_calor = false;
        anomalia->recebendo_calor_jogador = false;
        anomalia->recebendo_calor_soprador = false;
        anomalia->temperatura = TEMP_ESTACAO;
        anomalia->agua_atual = 0.0f;
        anomalia->frame_atual = 0;
        anomalia->frame_animacao = 0;
        anomalia->timer_agro = 0;
        anomalia->timer_patrulha = 0;
        anomalia->timer_alerta = 0.0f;
        anomalia->alerta_jogador_ativo = false;
        anomalia->timer_eletrificado = 0.0f;
        anomalia->morto = false;
        if (anomalia->hp_max <= 0.0f) anomalia->hp_max = 100.0f;
        anomalia->hp = anomalia->hp_max;
        return;
    }

    if (anomalia->timer_cooldown_choque > 0.0f) {
        anomalia->timer_cooldown_choque -= dt;
        if (anomalia->timer_cooldown_choque < 0.0f) {
            anomalia->timer_cooldown_choque = 0.0f;
        }
    }

    // Sala 11 (Elétrica): Fechamento do circuito e desativação definitiva da energia pelo inimigo Estrutural_Condutor
    if (anomalia->sala_origem == ELETRICA_SALA_ID &&
        (anomalia->tipo_grupo_gameplay == GRUPO_GP_ESTRUTURAL_CONDUTOR ||
         strcmp(dados_anomalia.grupo_gameplay, "Estrutural_Condutor") == 0)) {
        float circuito_x1 = ELETRICA_CHOQUE_X1;
        float circuito_x2 = ELETRICA_CHOQUE_X2;
        float circuito_y1 = ELETRICA_CHOQUE_TOPO_Y;
        float circuito_y2 = ELETRICA_CHOQUE_BASE_Y;

        bool toca_circuito_x = (anomalia->x + anomalia->w / 2.0f >= circuito_x1) &&
                               (anomalia->x - anomalia->w / 2.0f <= circuito_x2);
        bool toca_circuito_y = (anomalia->y + anomalia->h / 2.0f >= circuito_y1) &&
                               (anomalia->y - anomalia->h / 2.0f <= circuito_y2);

        if (puzzle_eletrica_resolvido && !(*puzzle_eletrica_resolvido)) {
            if (toca_circuito_x && toca_circuito_y && anomalia->timer_eletrificado <= 0.0f) {
                anomalia->timer_eletrificado = ELETRICA_ELETROCUTADO_DURACAO_SEG;
                anomalia->vel_x_atual = 0.0f;
                anomalia->vel_x_arremesso = 0.0f;
                anomalia->sendo_atraido_ima = false;
            }
        } else if (puzzle_eletrica_resolvido && *puzzle_eletrica_resolvido) {
            anomalia->timer_eletrificado = 0.0f;
        }
    }

    if (anomalia->timer_eletrificado > 0.0f) {
        anomalia->timer_eletrificado -= dt;
        anomalia->vel_x_atual = 0.0f;
        anomalia->vel_x_arremesso = 0.0f;
        anomalia->sendo_atraido_ima = false;

        // Durante os 3.0s de eletrocussão, emite faíscas de choque (PARTICULA_CHOQUE) simultaneamente ao aquecimento
        if (anomalia->timer_eletrificado > 0.0f &&
            sala_atual == anomalia->sala_origem &&
            particulas != NULL && max_particulas > 0) {
            for (int f = 0; f < 2; f++) {
                float pct_x = (float)(rand() % 100) / 100.0f;
                float pct_y = (float)(rand() % 100) / 100.0f;
                float fx = ELETRICA_CHOQUE_X1 + pct_x * ELETRICA_CHOQUE_W;
                float fy = ELETRICA_CHOQUE_BASE_Y - 1.0f - (pct_y * (ELETRICA_CHOQUE_H - 2.0f));
                float fvx = (((float)(rand() % 200) / 100.0f) - 1.0f) * ELETRICA_FAISCA_VEL_X_MAX;
                float fvy = -(ELETRICA_FAISCA_VEL_Y_MIN +
                              ((float)(rand() % 100) / 100.0f) * (ELETRICA_FAISCA_VEL_Y_MAX - ELETRICA_FAISCA_VEL_Y_MIN));
                ALLEGRO_COLOR cor_faisca = (rand() % 2 == 0)
                    ? al_map_rgb(255, 240, 90)
                    : al_map_rgb(100, 235, 255);
                instanciar_particula(particulas, max_particulas, fx, fy, fvx, fvy,
                                     ELETRICA_FAISCA_VIDA_FRAMES, PARTICULA_CHOQUE,
                                     cor_faisca, ELETRICA_FAISCA_TAMANHO);
            }
        }

        if (anomalia->timer_eletrificado <= 0.0f) {
            anomalia->timer_eletrificado = 0.0f;
            anomalia->timer_cooldown_choque = ELETRICA_INIMIGO_COOLDOWN_CHOQUE;
            anomalia->temperatura = ELETRICA_ELETROCUTADO_TEMP_MAX;
            if (anomalia->sala_origem == ELETRICA_SALA_ID &&
                puzzle_eletrica_resolvido && !(*puzzle_eletrica_resolvido)) {
                *puzzle_eletrica_resolvido = true;
                if (particulas != NULL) {
                    for (int p = 0; p < max_particulas; p++) {
                        if (particulas[p].ativa && particulas[p].tipo == PARTICULA_CHOQUE) {
                            particulas[p].ativa = false;
                        }
                    }
                }
                executar_explosao_choque_eletrica(faxineiro, sala_atual,
                                                  particulas, max_particulas,
                                                  marcas_fuligem, max_marcas);
            }
        }
    }

    float chao_max_y = (anomalia->sala_origem == 18 || (anomalia->sala_origem >= 26 && anomalia->sala_origem <= 30))
        ? 180.0f
        : ((anomalia->sala_origem == 0) ? 127.0f : 254.0f);
    float pf_atual = dados_anomalia.ponto_fusao;
    float pe_atual = dados_anomalia.ponto_ebulicao;
    bool banheiro_pode_sair_plataforma = (eh_inimigo_banheiro &&
                                          pe_atual > 20.0f && pe_atual < TEMP_INDETERMINADA_CSV &&
                                          anomalia->temperatura >= pe_atual);

    bool anomalia_quer_descer = false;
    if (!anomalia->morto && anomalia->timer_agro > 0 && faxineiro->y > anomalia->y + 15.0f) {
        anomalia_quer_descer = true;
    }
        if (eh_inimigo_banheiro && !banheiro_pode_sair_plataforma) {
            anomalia_quer_descer = false;
        }

    if (anomalia->preso_topo_escada) {
        // Inimigo magnetico preso no topo da escada: imovel, sem travar a subida do jogador pela escada.
        anomalia->vel_x_atual = 0.0f;
        anomalia->vel_y = 0.0f;
        anomalia->no_chao = true;
        anomalia->timer_alerta = 0.0f;
        anomalia->alerta_jogador_ativo = false;
    } else if (anomalia->sendo_atraido_ima) {
        // Enquanto está preso no campo magnético do "ima", a IA e a gravidade ficam suspensas
        anomalia->vel_x_atual = 0.0f;
        anomalia->vel_y = 0.0f;
        if (anomalia->timer_alerta > 0.0f) {
            anomalia->timer_alerta -= (1.0f / (float)FPS);
            if (anomalia->timer_alerta < 0.0f) anomalia->timer_alerta = 0.0f;
        }
    } else if (fabsf(anomalia->vel_x_arremesso) > 0.05f) {
        // Movimento de arremesso após soltar o botão do "ima"
        if (anomalia->timer_alerta > 0.0f) {
            anomalia->timer_alerta -= (1.0f / (float)FPS);
            if (anomalia->timer_alerta < 0.0f) anomalia->timer_alerta = 0.0f;
        }
        anomalia->vel_x_atual = 0.0f;
        float novo_x = anomalia->x + anomalia->vel_x_arremesso;
        if (novo_x - anomalia->w / 2.0f < limite_min_anomalia) {
            novo_x = limite_min_anomalia + anomalia->w / 2.0f;
            anomalia->vel_x_arremesso = 0.0f;
        } else if (novo_x + anomalia->w / 2.0f > limite_anomalia) {
            novo_x = limite_anomalia - anomalia->w / 2.0f;
            anomalia->vel_x_arremesso = 0.0f;
        }
        anomalia->x = novo_x;

        if (eh_caixa_laboratorio) {
            anomalia->vel_y = 0.0f;
        } else {
            anomalia->vel_y += GRAVIDADE;
            anomalia->y += anomalia->vel_y;
            anomalia->no_chao = false;
        bool banheiro_pode_atravessar_prop3 = eh_inimigo_banheiro &&
            ((pf_atual > 20.0f && pf_atual < TEMP_INDETERMINADA && anomalia->temperatura > pf_atual) ||
             (pe_atual > 20.0f && pe_atual < TEMP_INDETERMINADA_CSV && anomalia->temperatura > pe_atual));
        resolve_platform_collisions(anomalia->x, &anomalia->y, anomalia->w, anomalia->h, &anomalia->vel_y, &anomalia->no_chao, anomalia->sala_origem, plataformas, total_plat, false, banheiro_pode_atravessar_prop3 || anomalia->estado_atual == LIQUIDO);
        if (!banheiro_pode_atravessar_prop3 && anomalia->estado_atual != LIQUIDO &&
            colisao_prop3_banheiro_ativo(anomalia->x, anomalia->y, anomalia->w, anomalia->h, anomalia->sala_origem, false)) {
            float prop_x = BANHEIROS_PROP3_X + BANHEIROS_PROP3_HITBOX_OFFSET_X;
            float prop_y = BANHEIROS_PROP3_Y + BANHEIROS_PROP3_HITBOX_OFFSET_Y;
            float prop_w = BANHEIROS_PROP3_HITBOX_W;
            float prop_h = BANHEIROS_PROP3_HITBOX_H;
            float anom_esq = anomalia->x - anomalia->w * 0.5f;
            float anom_dir = anomalia->x + anomalia->w * 0.5f;
            float anom_topo = anomalia->y - anomalia->h * 0.5f;
            float anom_base = anomalia->y + anomalia->h * 0.5f;
            float overlap_x = fminf(anom_dir, prop_x + prop_w) - fmaxf(anom_esq, prop_x);
            float overlap_y = fminf(anom_base, prop_y + prop_h) - fmaxf(anom_topo, prop_y);
            if (overlap_x > 0.0f && overlap_y > 0.0f) {
                if (overlap_y <= overlap_x && anomalia->vel_y >= 0.0f && anom_topo < prop_y) {
                    anomalia->y = prop_y - (anomalia->h * 0.5f);
                    anomalia->vel_y = 0.0f;
                    anomalia->no_chao = true;
                } else if (overlap_y < overlap_x) {
                    anomalia->y = prop_y + prop_h + (anomalia->h * 0.5f);
                    if (anomalia->vel_y < 0.0f) anomalia->vel_y = 0.0f;
                } else {
                    if (anomalia->x < prop_x + prop_w * 0.5f) anomalia->x = prop_x - (anomalia->w * 0.5f);
                    else anomalia->x = prop_x + prop_w + (anomalia->w * 0.5f);
                    anomalia->vel_x_arremesso = 0.0f;
                }
            }
        }
            resolve_ladder_collisions(anomalia->x, &anomalia->y, anomalia->w, anomalia->h, &anomalia->vel_y, &anomalia->no_chao, anomalia->vel_x_arremesso, anomalia->sala_origem, escadas, total_escadas, false);
            if (anomalia->y + anomalia->h / 2.0f > chao_max_y) {
                anomalia->y = chao_max_y - anomalia->h / 2.0f;
                anomalia->vel_y = 0.0f;
                anomalia->no_chao = true;
            }
            if (anomalia->y - anomalia->h / 2.0f < 0.0f) {
                anomalia->y = anomalia->h / 2.0f;
                if (anomalia->vel_y < 0.0f) anomalia->vel_y = 0.0f;
            }
        }
        if (eh_caixa_laboratorio) limitar_inimigo_caixa_laboratorio(anomalia, caixa_y1, caixa_y2);

        anomalia->vel_x_arremesso *= (anomalia->no_chao ? 0.78f : 0.93f);
        if (fabsf(anomalia->vel_x_arremesso) <= 0.05f) {
            anomalia->vel_x_arremesso = 0.0f;
        }
    } else {
        if (eh_instavel_decaimento) {
            // Resquício / pote radioativo estacionário
            anomalia->vel_x_atual = 0.0f;
            anomalia->timer_agro = 0;
            anomalia->timer_alerta = 0.0f;
            anomalia->alerta_jogador_ativo = false;
        } else if (!anomalia->morto && anomalia->timer_eletrificado <= 0.0f) {
            if (anomalia->timer_alerta > 0.0f) {
                anomalia->timer_alerta -= (1.0f / (float)FPS);
                if (anomalia->timer_alerta < 0.0f) {
                    anomalia->timer_alerta = 0.0f;
                }
            }

            // Visão e Agro (inclui detecção vertical ampliada quando o jogador está em cima da plataforma)
            if (sala_atual == anomalia->sala_origem && estado_fade == 0) {
                float abs_dist_x = fabs(faxineiro->x - anomalia->x);
                float player_top = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
                float player_bottom = faxineiro->y + faxineiro->h / 2.0f;
                float anomalia_top = anomalia->y - anomalia->h / 2.0f;
                float anomalia_bottom = anomalia->y + anomalia->h / 2.0f;

                float margem_vertical = 0.0f;
                if (eh_caixa_laboratorio) {
                    margem_vertical = LAB_INIMIGO_DETECCAO_VERTICAL;
                } else if (anomalia->sala_origem == ELETRICA_SALA_ID ||
                           (faxineiro && faxineiro->tutorial_sala1_feito)) {
                    margem_vertical = ELETRICA_INIMIGO_DETECCAO_VERTICAL;
                } else if (anomalia->sala_origem == SALA19_SALA_ID) {
                    margem_vertical = SALA19_REFRATARIO_DETECCAO_VERTICAL;
                }
                bool toque_vertical = (player_bottom >= anomalia_top - margem_vertical) &&
                                      (player_top <= anomalia_bottom + margem_vertical);

                bool eh_refratario_sala19 = (anomalia->sala_origem == SALA19_SALA_ID);
                bool avistou_jogador = (abs_dist_x <= anomalia->raio_visao && toque_vertical);
                if (eh_refratario_sala19 && anomalia->alerta_jogador_ativo && sala_atual == anomalia->sala_origem) {
                    /* Persistência: após avistar o jogador na sala 19, mantém perseguição */
                    avistou_jogador = true;
                }

                if (avistou_jogador) {
                    if (!anomalia->alerta_jogador_ativo || anomalia->timer_agro <= 0) {
                        anomalia->timer_alerta = INIMIGO_TEMPO_ALERTA_SEG;
                        anomalia->alerta_jogador_ativo = true;
                    }
                    anomalia->timer_agro = eh_refratario_sala19 ? SALA19_REFRATARIO_AGRO_FRAMES : ELETRICA_INIMIGO_TEMPO_AGRO_FRAMES;
                    float alvo_x = faxineiro->x;
                    if (eh_caixa_laboratorio) {
                        if (alvo_x < limite_min_anomalia) alvo_x = limite_min_anomalia;
                        if (alvo_x > limite_anomalia) alvo_x = limite_anomalia;
                    }
                    anomalia->alvo_x = alvo_x;
                }
            }

            // Movimentação por IA
            if (anomalia->timer_agro > 0) {
                anomalia->timer_agro--;
                if (anomalia->x < anomalia->alvo_x - anomalia->velocidade) {
                    anomalia->vel_x_atual = anomalia->velocidade;
                    anomalia->direcao_atual = DIR_DIREITA;
                } else if (anomalia->x > anomalia->alvo_x + anomalia->velocidade) {
                    anomalia->vel_x_atual = -anomalia->velocidade;
                    anomalia->direcao_atual = DIR_ESQUERDA;
                } else {
                    anomalia->vel_x_atual = 0;
                }

                if (anomalia->timer_agro <= 0) {
                    anomalia->raio_visao = (anomalia->sala_origem == ELETRICA_SALA_ID)
                        ? ELETRICA_INIMIGO_RAIO_VISAO
                        : ((anomalia->sala_origem == SALA19_SALA_ID) ? SALA19_REFRATARIO_RAIO_VISAO : 180.0f);
                    anomalia->alerta_jogador_ativo = false;
                }
            } else {
                anomalia->alerta_jogador_ativo = false;
                if (anomalia->timer_patrulha <= 0) {
                    anomalia->timer_patrulha = 60 + (rand() % 120);
                    int acao = rand() % 3;
                    if (acao == 0) {
                        anomalia->vel_x_atual = 0;
                    } else if (acao == 1) {
                        anomalia->vel_x_atual = -(anomalia->velocidade * 0.5f);
                        anomalia->direcao_atual = DIR_ESQUERDA;
                    } else {
                        anomalia->vel_x_atual = (anomalia->velocidade * 0.5f);
                        anomalia->direcao_atual = DIR_DIREITA;
                    }
                } else {
                    anomalia->timer_patrulha--;
                }
            }
        } else if (anomalia->timer_eletrificado > 0.0f) {
            anomalia->vel_x_atual = 0.0f;
            if (anomalia->timer_alerta > 0.0f) {
                anomalia->timer_alerta -= (1.0f / (float)FPS);
                if (anomalia->timer_alerta < 0.0f) anomalia->timer_alerta = 0.0f;
            }
        } else {
            // Corpo pós-morte: para de patrulhar imediatamente e congela animação _bre
            anomalia->vel_x_atual = 0.0f;
            anomalia->timer_agro = 0;
            anomalia->timer_alerta = 0.0f;
            anomalia->alerta_jogador_ativo = false;
            anomalia->frame_animacao = 0;
            anomalia->tempo_animacao = 0;
        }

        bool eh_gas_flutuante = (anomalia->estado_atual == GASOSO) ||
                                (anomalia->tipo_grupo_gameplay == GRUPO_GP_GAS) ||
                                (dados_anomalia.estado_fisico_20C == GASOSO);
        if (eh_gas_flutuante && !anomalia->morto && anomalia->timer_eletrificado <= 0.0f) {
            anomalia->no_chao = false;
            if (anomalia->timer_agro > 0 && sala_atual == anomalia->sala_origem) {
                float alvo_y = faxineiro->y;
                float min_alvo_y = eh_caixa_laboratorio ? (caixa_y1 + (anomalia->h / 2.0f)) : (anomalia->h / 2.0f);
                float max_alvo_y = eh_caixa_laboratorio ? (caixa_y2 - (anomalia->h / 2.0f)) : (chao_max_y - (anomalia->h / 2.0f));
                if (alvo_y < min_alvo_y) alvo_y = min_alvo_y;
                if (alvo_y > max_alvo_y) alvo_y = max_alvo_y;
                if (anomalia->y < alvo_y - 2.0f) {
                    anomalia->vel_y = LAB_GAS_VEL_FLUTUACAO;
                } else if (anomalia->y > alvo_y + 2.0f) {
                    anomalia->vel_y = -LAB_GAS_VEL_FLUTUACAO;
                } else {
                    anomalia->vel_y = 0.0f;
                }
            } else {
                anomalia->vel_y = sinf((float)g_ticks_hover_itens * 0.045f) * LAB_GAS_VEL_FLUTUACAO;
            }
            anomalia->y += anomalia->vel_y;
            if (eh_caixa_laboratorio) {
                float min_y = caixa_y1 + (anomalia->h / 2.0f);
                float max_y = caixa_y2 - (anomalia->h / 2.0f);
                if (anomalia->y < min_y) { anomalia->y = min_y; if (anomalia->vel_y < 0.0f) anomalia->vel_y = 0.0f; }
                if (anomalia->y > max_y) { anomalia->y = max_y; if (anomalia->vel_y > 0.0f) anomalia->vel_y = 0.0f; }
            } else {
                if (anomalia->y - anomalia->h / 2.0f < 0.0f) {
                    anomalia->y = anomalia->h / 2.0f;
                    if (anomalia->vel_y < 0.0f) anomalia->vel_y = 0.0f;
                }
                if (anomalia->y + anomalia->h / 2.0f > chao_max_y) {
                    anomalia->y = chao_max_y - anomalia->h / 2.0f;
                    if (anomalia->vel_y > 0.0f) anomalia->vel_y = 0.0f;
                }
            }
        } else if (eh_gas_flutuante) {
            anomalia->vel_y = 0.0f;
            anomalia->no_chao = false;
        } else if (eh_caixa_laboratorio) {
            float base_max_y = caixa_y2 - LAB_LIQUIDO_BASE_MARGEM - (anomalia->h / 2.0f);
            if (anomalia->y < base_max_y - 0.01f) {
                anomalia->vel_y += GRAVIDADE;
                anomalia->y += anomalia->vel_y;
                if (anomalia->y > base_max_y) {
                    anomalia->y = base_max_y;
                    anomalia->vel_y = 0.0f;
                }
                anomalia->no_chao = false;
            } else {
                anomalia->y = base_max_y;
                anomalia->vel_y = 0.0f;
                anomalia->no_chao = true;
            }
        } else {
            anomalia->vel_y += GRAVIDADE;
            anomalia->y += anomalia->vel_y;
            anomalia->no_chao = false;

            // Colisões verticais com plataformas e escadas
        bool banheiro_pode_atravessar_prop3 = eh_inimigo_banheiro &&
            ((pf_atual > 20.0f && pf_atual < TEMP_INDETERMINADA && anomalia->temperatura > pf_atual) ||
             (pe_atual > 20.0f && pe_atual < TEMP_INDETERMINADA_CSV && anomalia->temperatura > pe_atual));
            resolve_platform_collisions(anomalia->x, &anomalia->y, anomalia->w, anomalia->h, &anomalia->vel_y, &anomalia->no_chao, anomalia->sala_origem, plataformas, total_plat, anomalia_quer_descer, banheiro_pode_atravessar_prop3 || anomalia->estado_atual == LIQUIDO);
        if (!banheiro_pode_atravessar_prop3 && anomalia->estado_atual != LIQUIDO &&
            colisao_prop3_banheiro_ativo(anomalia->x, anomalia->y, anomalia->w, anomalia->h, anomalia->sala_origem, false)) {
            float prop_x = BANHEIROS_PROP3_X + BANHEIROS_PROP3_HITBOX_OFFSET_X;
            float prop_y = BANHEIROS_PROP3_Y + BANHEIROS_PROP3_HITBOX_OFFSET_Y;
            float prop_w = BANHEIROS_PROP3_HITBOX_W;
            float prop_h = BANHEIROS_PROP3_HITBOX_H;
            float anom_esq = anomalia->x - anomalia->w * 0.5f;
            float anom_dir = anomalia->x + anomalia->w * 0.5f;
            float anom_topo = anomalia->y - anomalia->h * 0.5f;
            float anom_base = anomalia->y + anomalia->h * 0.5f;
            float overlap_x = fminf(anom_dir, prop_x + prop_w) - fmaxf(anom_esq, prop_x);
            float overlap_y = fminf(anom_base, prop_y + prop_h) - fmaxf(anom_topo, prop_y);
            if (overlap_x > 0.0f && overlap_y > 0.0f) {
                if (overlap_y <= overlap_x && anomalia->vel_y >= 0.0f && anom_topo < prop_y) {
                    anomalia->y = prop_y - (anomalia->h * 0.5f);
                    anomalia->vel_y = 0.0f;
                    anomalia->no_chao = true;
                } else if (overlap_y < overlap_x) {
                    anomalia->y = prop_y + prop_h + (anomalia->h * 0.5f);
                    if (anomalia->vel_y < 0.0f) anomalia->vel_y = 0.0f;
                } else {
                    if (anomalia->x < prop_x + prop_w * 0.5f) {
                        anomalia->x = prop_x - (anomalia->w * 0.5f);
                    } else {
                        anomalia->x = prop_x + prop_w + (anomalia->w * 0.5f);
                    }
                    anomalia->vel_x_atual = 0.0f;
                }
            }
        }
            resolve_ladder_collisions(anomalia->x, &anomalia->y, anomalia->w, anomalia->h, &anomalia->vel_y, &anomalia->no_chao, anomalia->vel_x_atual, anomalia->sala_origem, escadas, total_escadas, anomalia_quer_descer);
            if (anomalia->y + anomalia->h / 2.0f > chao_max_y) {
                anomalia->y = chao_max_y - anomalia->h / 2.0f;
                anomalia->vel_y = 0.0f;
                anomalia->no_chao = true;
            }

            if (anomalia->caindo_pos_gasoso && anomalia->no_chao) {
                float base = anomalia->y + anomalia->h / 2.0f;
                float jog_esq = faxineiro->x - faxineiro->body_w / 2.0f;
                float jog_dir = faxineiro->x + faxineiro->body_w / 2.0f;
                float jog_topo = (faxineiro->y + faxineiro->h / 2.0f) - faxineiro->body_h;
                float jog_base = faxineiro->y + faxineiro->h / 2.0f;
                float anom_esq = anomalia->x - anomalia->w / 2.0f;
                float anom_dir = anomalia->x + anomalia->w / 2.0f;
                float anom_topo = anomalia->y - anomalia->h / 2.0f;
                bool caiu_em_cima = (anom_esq < jog_dir && anom_dir > jog_esq &&
                                     base >= jog_topo - 6.0f && anom_topo <= jog_base &&
                                     anomalia->y < faxineiro->y);
                if (caiu_em_cima && faxineiro->timer_dano <= 0 && !faxineiro->morreu && !faxineiro->debug_invulneravel) {
                    faxineiro->barra_vida -= 15.0f;
                    if (faxineiro->barra_vida < 0.0f) faxineiro->barra_vida = 0.0f;
                    faxineiro->timer_dano = 60;
                    instanciar_texto_flutuante(textos, max_textos, faxineiro->x, jog_topo - 12.0f, "-15", al_map_rgb(255, 120, 60));
                }
                anomalia->caindo_pos_gasoso = false;
            }
            if (anomalia->y - anomalia->h / 2.0f < 0.0f) {
                anomalia->y = anomalia->h / 2.0f;
                if (anomalia->vel_y < 0.0f) anomalia->vel_y = 0.0f;
            }
        }
        if (eh_caixa_laboratorio) limitar_inimigo_caixa_laboratorio(anomalia, caixa_y1, caixa_y2);

        // Detecção de paredes e bordas
        if (anomalia->vel_x_atual != 0) {
            float futuro_x = anomalia->x + anomalia->vel_x_atual;
            bool bateu_parede = (futuro_x - anomalia->w / 2 < limite_min_anomalia || futuro_x + anomalia->w / 2 > limite_anomalia);

            // Na Sala 11, durante patrulha ociosa (sem perseguir o jogador), evita entrar sozinho na zona de choque
            if (anomalia->sala_origem == ELETRICA_SALA_ID && anomalia->timer_agro <= 0) {
                float margem_patrulha = 6.0f;
                if (anomalia->vel_x_atual > 0.0f &&
                    anomalia->x + anomalia->w / 2.0f <= ELETRICA_CHOQUE_X1 &&
                    futuro_x + anomalia->w / 2.0f > ELETRICA_CHOQUE_X1 - margem_patrulha) {
                    bateu_parede = true;
                } else if (anomalia->vel_x_atual < 0.0f &&
                           anomalia->x - anomalia->w / 2.0f >= ELETRICA_CHOQUE_X2 &&
                           futuro_x - anomalia->w / 2.0f < ELETRICA_CHOQUE_X2 + margem_patrulha) {
                    bateu_parede = true;
                }
            }

            for (int e = 0; e < total_escadas; e++) {
                if (escadas[e].sala != anomalia->sala_origem) continue;
                Escada esc = escadas[e];
                float pe_anomalia = anomalia->y + anomalia->h / 2.0;

                if (pe_anomalia > esc.y + 4.0 && pe_anomalia - anomalia->h < esc.y + esc.h) {
                    if (anomalia->sala_origem == SALA19_SALA_ID) continue;
                    if (esc.direcao == 1 && anomalia->vel_x_atual < 0 && anomalia->x - anomalia->w / 2.0 >= esc.x + esc.w - 5.0 && futuro_x - anomalia->w / 2.0 < esc.x + esc.w) {
                        bateu_parede = true;
                    } else if (esc.direcao == -1 && anomalia->vel_x_atual > 0 && anomalia->x + anomalia->w / 2.0 <= esc.x + 5.0 && futuro_x + anomalia->w / 2.0 > esc.x) {
                        bateu_parede = true;
                    }
                }
            }

            bool chao_frente = false;
            if (eh_caixa_laboratorio) {
                chao_frente = true;
            } else if (anomalia->no_chao) {
                float borda_x = anomalia->x + (anomalia->vel_x_atual > 0 ? anomalia->w / 2 : -anomalia->w / 2) + anomalia->vel_x_atual;
                float base_y = anomalia->y + anomalia->h / 2.0;

                for (int p = 0; p < total_plat; p++) {
                    if (plataformas[p].sala != anomalia->sala_origem) continue;
                    Plataforma plat = plataformas[p];
                    if (borda_x >= plat.x && borda_x <= plat.x + plat.w) {
                        if (fabs(base_y - plat.y) <= 45.0) {
                            chao_frente = true; break;
                        }
                    }
                }

                if (!chao_frente) {
                    for (int e = 0; e < total_escadas; e++) {
                        if (escadas[e].sala != anomalia->sala_origem) continue;
                        Escada esc = escadas[e];
                        if (esc.direcao == 0) continue;
                        if (borda_x >= esc.x - 5.0 && borda_x <= esc.x + esc.w + 5.0) {
                            float calc_x = borda_x;
                            if (calc_x < esc.x) calc_x = esc.x;
                            if (calc_x > esc.x + esc.w) calc_x = esc.x + esc.w;
                            float progresso = (calc_x - esc.x) / esc.w;
                            float chao_rampa_y = (esc.direcao == 1) ? (esc.y + esc.h - (progresso * esc.h)) : (esc.y + (progresso * esc.h));
                            if (fabs(base_y - chao_rampa_y) <= 45.0) {
                                chao_frente = true; break;
                            }
                        }
                    }
                }
            } else {
                chao_frente = true;
            }

            if (bateu_parede || (anomalia->no_chao && !chao_frente && !anomalia_quer_descer)) {
                if (anomalia->timer_agro <= 0) {
                    anomalia->vel_x_atual = -anomalia->vel_x_atual;
                    anomalia->direcao_atual = (anomalia->vel_x_atual > 0) ? DIR_DIREITA : DIR_ESQUERDA;
                    anomalia->timer_patrulha = 60;
                } else {
                    anomalia->vel_x_atual = 0;
                }
            } else {
                anomalia->x = futuro_x;
            }
        }
        if (anomalia->x - anomalia->w / 2.0f < limite_min_anomalia) {
            anomalia->x = limite_min_anomalia + anomalia->w / 2.0f;
            if (eh_caixa_laboratorio) anomalia->vel_x_atual = 0.0f;
        }
        if (anomalia->x + anomalia->w / 2.0f > limite_anomalia) {
            anomalia->x = limite_anomalia - anomalia->w / 2.0f;
            if (eh_caixa_laboratorio) anomalia->vel_x_atual = 0.0f;
        }
        if (eh_inimigo_banheiro) {
            if (!banheiro_pode_sair_plataforma) {
                // Mantem o inimigo do banheiro ancorado na mesma plataforma, mesmo ao perseguir o jogador
                anomalia->y = BANHEIROS_INIMIGO_Y;
                anomalia->vel_y = 0.0f;
                anomalia->no_chao = true;
            }
        }
    }
    if (eh_caixa_laboratorio) limitar_inimigo_caixa_laboratorio(anomalia, caixa_y1, caixa_y2);

    // Colisão com Projéteis
    for (int i = 0; i < max_proj; i++) {
        if (eh_caixa_laboratorio) continue;
        if (projeteis[i].ativo) {
            if (sala_atual == anomalia->sala_origem) {
                bool acertou_monstro_x = (projeteis[i].x > anomalia->x - anomalia->w / 2.0f) && (projeteis[i].x < anomalia->x + anomalia->w / 2.0f);
                bool acertou_monstro_y = (projeteis[i].y > anomalia->y - anomalia->h / 2.0f) && (projeteis[i].y < anomalia->y + anomalia->h / 2.0f);

                if (acertou_monstro_x && acertou_monstro_y) {
                    if (projeteis[i].tipo == PROJETIL_AGUA) {
                        bool eh_explosao = anomalia->explode_na_agua ||
                                           (strcmp(dados_anomalia.reacao_agua, "Explosao") == 0) ||
                                           (strcmp(dados_anomalia.reacao_agua, "Explosao Violenta") == 0);
                        if (eh_explosao) {
                            projeteis[i].ativo = false;
                            executar_explosao_quimica(anomalia, faxineiro, sala_atual,
                                                      particulas, max_particulas,
                                                      marcas_fuligem, max_marcas,
                                                      textos, max_textos);
                            continue;
                        }

                        instanciar_splash_agua(particulas, max_particulas, projeteis[i].x, projeteis[i].y, projeteis[i].vel_x);
                        bool eh_resfriamento = (anomalia->tipo_reacao_agua == REACAO_RESFRIAMENTO_4X) ||
                                               (strcmp(dados_anomalia.reacao_agua, "Resfriamento") == 0) ||
                                               (strcmp(dados_anomalia.reacao_agua, "Resfriamento 4x") == 0);
                        if (eh_resfriamento) {
                            anomalia->timer_resfriamento = 300;
                        }

                        bool eh_efervescencia = (anomalia->tipo_reacao_agua == REACAO_EFERVESCENCIA_H2) ||
                                                (strcmp(dados_anomalia.reacao_agua, "Efervescencia H2") == 0);
                        bool eh_vapor_radioativo = (anomalia->tipo_reacao_agua == REACAO_VAPOR_RADIOATIVO) ||
                                                   (strcmp(dados_anomalia.reacao_agua, "Vapor Radioativo") == 0);
                        bool eh_empurrao_gasoso = (anomalia->tipo_reacao_agua == REACAO_EMPURRAO_GASOSO) ||
                                                  (strcmp(dados_anomalia.reacao_agua, "Empurrao Gasoso") == 0);
                        bool eh_nuvem_acida = (anomalia->tipo_reacao_agua == REACAO_NUVEM_ACIDA) ||
                                              (strcmp(dados_anomalia.reacao_agua, "Nuvem Acida") == 0);
                        bool eh_moderacao_nuclear = (anomalia->tipo_reacao_agua == REACAO_MODERACAO_NUCLEAR) ||
                                                    (strcmp(dados_anomalia.reacao_agua, "Moderacao Nuclear") == 0);

                        if (eh_efervescencia) {
                            // 1. Efervescencia H2: mesmo efeito visual de evaporação
                            instanciar_evaporacao_agua(particulas, max_particulas, anomalia, 12 + (rand() % 6));
                        } else if (eh_vapor_radioativo) {
                            // 2. Vapor Radioativo: efeito de evaporação + nuvem verde radioativa persistente (~3 a 5s)
                            instanciar_evaporacao_agua(particulas, max_particulas, anomalia, 12 + (rand() % 6));
                            instanciar_nuvem_persistente(particulas, max_particulas, anomalia, PARTICULA_NUVEM_RAD);
                        } else if (eh_empurrao_gasoso) {
                            // 3. Empurrao Gasoso: efeito de evaporação + knockback no inimigo e no jogador próximo
                            instanciar_evaporacao_agua(particulas, max_particulas, anomalia, 14 + (rand() % 6));
                            float dir_tiro = (projeteis[i].vel_x >= 0.0f) ? 1.0f : -1.0f;
                            anomalia->vel_x_arremesso = dir_tiro * 4.2f;
                            if (anomalia->no_chao) {
                                anomalia->vel_y = -1.6f;
                                anomalia->no_chao = false;
                            }
                            if (faxineiro && !faxineiro->morreu) {
                                float p_centro_y = (faxineiro->y + faxineiro->h / 2.0f) - (faxineiro->body_h / 2.0f);
                                float dx_jog = faxineiro->x - anomalia->x;
                                float dy_jog = p_centro_y - anomalia->y;
                                float dist_jog = sqrtf(dx_jog * dx_jog + dy_jog * dy_jog);
                                if (dist_jog <= 68.0f) {
                                    float dir_empurrao_jog = (dx_jog > 2.0f) ? 1.0f : ((dx_jog < -2.0f) ? -1.0f : -dir_tiro);
                                    faxineiro->vel_x_knockback = dir_empurrao_jog * 4.5f;
                                    if (faxineiro->no_chao) {
                                        faxineiro->vel_y = -2.0f;
                                        faxineiro->no_chao = false;
                                    }
                                }
                            }
                        } else if (eh_nuvem_acida) {
                            // 4. Nuvem Acida: efeito de evaporação + nuvem amarela persistente (~3 a 5s) que causa dano
                            instanciar_evaporacao_agua(particulas, max_particulas, anomalia, 12 + (rand() % 6));
                            instanciar_nuvem_persistente(particulas, max_particulas, anomalia, PARTICULA_NUVEM_ACIDA);
                        } else if (eh_moderacao_nuclear) {
                            // 5. Moderacao Nuclear: placeholder seguro
                            (void)0;
                        }

                        anomalia->agua_atual += 25.0f;
                        if (anomalia->agua_atual > 100.0f) {
                            anomalia->agua_atual = 100.0f;
                        }
                    }
                    projeteis[i].ativo = false;

                    if (!anomalia->morto) {
                        anomalia->raio_visao = 180.0f * 5.0f;
                        anomalia->timer_agro = 300;
                        anomalia->alvo_x = faxineiro->x;
                    }
                }
            }
        }
    }

    processar_poca_estufa(anomalia, faxineiro, sala_atual,
                          particulas, max_particulas,
                          marcas_fuligem, max_marcas,
                          textos, max_textos, dt);

    // Termodinâmica, choque térmico e evaporação
    if (anomalia->timer_resfriamento > 0) {
        anomalia->timer_resfriamento--;
    }

    float teto_temperatura = 1500.0f;
    if (anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO) {
        teto_temperatura = (BOSS_ZERO_FASE2_TEMP > 800.0f) ? BOSS_ZERO_FASE2_TEMP : 1500.0f;
    }
    bool permite_calor_jogador = anomalia->recebendo_calor_jogador && !eh_caixa_laboratorio;
    bool permite_calor_soprador = anomalia->recebendo_calor_soprador && !eh_caixa_laboratorio;

    if (anomalia->timer_eletrificado > 0.0f) {
        float duracao_choque = (ELETRICA_ELETROCUTADO_DURACAO_SEG > 0.0001f) ? ELETRICA_ELETROCUTADO_DURACAO_SEG : 3.0f;
        float taxa_aquecimento_choque = (ELETRICA_ELETROCUTADO_TEMP_MAX - (float)TEMP_ESTACAO) / duracao_choque;
        anomalia->temperatura += taxa_aquecimento_choque * dt;

        float progresso_choque = 1.0f - (anomalia->timer_eletrificado / duracao_choque);
        if (progresso_choque < 0.0f) progresso_choque = 0.0f;
        if (progresso_choque > 1.0f) progresso_choque = 1.0f;
        float temp_alvo_choque = (float)TEMP_ESTACAO + progresso_choque * (ELETRICA_ELETROCUTADO_TEMP_MAX - (float)TEMP_ESTACAO);
        if (anomalia->temperatura < temp_alvo_choque) {
            anomalia->temperatura = temp_alvo_choque;
        }
        if (anomalia->temperatura > ELETRICA_ELETROCUTADO_TEMP_MAX) {
            anomalia->temperatura = ELETRICA_ELETROCUTADO_TEMP_MAX;
        }
    } else if (permite_calor_soprador) {
        if (anomalia->temperatura < 800.0f) {
            anomalia->temperatura += (100.0f / (float)FPS);
            if (anomalia->temperatura > 800.0f) {
                anomalia->temperatura = 800.0f;
            }
        }
    } else if (permite_calor_jogador && anomalia->temperatura < TEMP_JOGADOR) {
        anomalia->temperatura += 1.0f * dt;
        if (anomalia->temperatura > TEMP_JOGADOR) {
            anomalia->temperatura = TEMP_JOGADOR;
        }
    } else {
        float multiplicador_agua = (anomalia->agua_atual > 0.0f) ? 4.0f : 1.0f;
        float reducao_temperatura = multiplicador_agua * (2.0f * anomalia->temperatura / 100.0f);
        anomalia->temperatura -= (reducao_temperatura / 60.0f);

        if (permite_calor_jogador && anomalia->temperatura < TEMP_JOGADOR) {
            anomalia->temperatura = TEMP_JOGADOR;
        }
    }

    atualizar_bateria_acoplada(anomalia, baterias, total_baterias);

    if (anomalia->agua_atual > 0.0f) {
        float evaporacao_por_segundo = (anomalia->temperatura / 10.0f);
        bool reacao_emite_vapor = (anomalia->tipo_reacao_agua == REACAO_EFERVESCENCIA_H2) ||
                                  (anomalia->tipo_reacao_agua == REACAO_VAPOR_RADIOATIVO) ||
                                  (anomalia->tipo_reacao_agua == REACAO_EMPURRAO_GASOSO) ||
                                  (anomalia->tipo_reacao_agua == REACAO_NUVEM_ACIDA) ||
                                  (strcmp(dados_anomalia.reacao_agua, "Efervescencia H2") == 0) ||
                                  (strcmp(dados_anomalia.reacao_agua, "Vapor Radioativo") == 0) ||
                                  (strcmp(dados_anomalia.reacao_agua, "Empurrao Gasoso") == 0) ||
                                  (strcmp(dados_anomalia.reacao_agua, "Nuvem Acida") == 0);

        if (sala_atual == anomalia->sala_origem && particulas != NULL) {
            // 3. Feedback Visual do Estado "Molhado" (Gotas Azuis: 1 ou 2 por frame)
            int qtd_gotas = 1 + (rand() % 2);
            for (int g = 0; g < qtd_gotas; g++) {
                float rx = ((float)(rand() % 1000) / 1000.0f) - 0.5f;
                float ry = ((float)(rand() % 1000) / 1000.0f) - 0.5f;
                float px = anomalia->x + rx * (anomalia->w * 0.85f);
                float py = anomalia->y + ry * (anomalia->h * 0.85f);
                float vx = (((float)(rand() % 100) / 100.0f) - 0.5f) * 0.12f;
                float vy = 0.45f + ((float)(rand() % 100) / 100.0f) * 0.45f;
                float vida_gota = 14.0f + (float)(rand() % 10);
                float tam_gota = 1.2f + ((float)(rand() % 10) / 10.0f) * 0.8f;
                ALLEGRO_COLOR cor_gota = al_map_rgb(60, 175, 255);
                instanciar_particula(particulas, max_particulas, px, py, vx, vy, vida_gota, PARTICULA_GOTA, cor_gota, tam_gota);
            }

            // 4. Feedback Visual de Evaporação (Vapor Branco/Cinza quando temperatura > 100.0 °C ou reação química gasosa/vapor)
            if (anomalia->temperatura > 100.0f || reacao_emite_vapor) {
                float temp_efetiva = (anomalia->temperatura > 100.0f) ? anomalia->temperatura : 140.0f;
                float taxa_vapor = (temp_efetiva / 10.0f) * 0.06f;
                int qtd_vapor = (int)taxa_vapor;
                float chance_extra = taxa_vapor - (float)qtd_vapor;
                if (((float)(rand() % 1000) / 1000.0f) < chance_extra) {
                    qtd_vapor++;
                }

                instanciar_evaporacao_agua(particulas, max_particulas, anomalia, qtd_vapor);
            }
        }

        anomalia->agua_atual -= (evaporacao_por_segundo / 60.0f);
        if (anomalia->agua_atual <= 0.0f) {
            anomalia->agua_atual = 0.0f;
        }
    }

    if (anomalia->temperatura < 20.0f) anomalia->temperatura = 20.0f;
    if (anomalia->temperatura > teto_temperatura) anomalia->temperatura = teto_temperatura;

    // Mapeamento dos 5 estágios visuais de viscosidade com fórmula contínua (janela de 25% limitada a 40 °C)
    // Durante a eletrocussão e enquanto esfria naturalmente pós-choque (sem soprador térmico), mantém o estado sólido
    float pf = dados_anomalia.ponto_fusao;
    float pe = dados_anomalia.ponto_ebulicao;
    int estado_anterior = anomalia->estado_atual;
    bool tem_ebulicao_valida = (pe > 20.0f && pe < TEMP_INDETERMINADA_CSV);
    bool em_ebulicao = tem_ebulicao_valida && (anomalia->temperatura >= pe);
    bool manter_solido_choque = (anomalia->timer_eletrificado > 0.0f) ||
                                (anomalia->sala_origem == ELETRICA_SALA_ID &&
                                 anomalia->frame_atual == 0 &&
                                 !anomalia->recebendo_calor_soprador);

    if (em_ebulicao && !eh_instavel_decaimento) {
        // Qualquer elemento entra em modo gasoso ao atingir/ultrapassar Ponto_Ebulicao_C.
        anomalia->estado_atual = GASOSO;
        anomalia->frame_atual = 4;
    } else if (manter_solido_choque || eh_instavel_decaimento || pf >= TEMP_INDETERMINADA) {
        anomalia->estado_atual = SOLIDO;
        anomalia->frame_atual = 0;
    } else if (anomalia->tipo_grupo_gameplay == GRUPO_GP_GAS || dados_anomalia.estado_fisico_20C == GASOSO) {
        anomalia->estado_atual = GASOSO;
        anomalia->frame_atual = 4;
    } else if (anomalia->tipo_grupo_gameplay == GRUPO_GP_LIQUIDO || dados_anomalia.estado_fisico_20C == LIQUIDO || pf <= 20.0f) {
        if (anomalia->temperatura >= pf) {
            anomalia->estado_atual = LIQUIDO;
            anomalia->frame_atual = 4;
        } else {
            anomalia->estado_atual = SOLIDO;
            anomalia->frame_atual = 0;
        }
    } else if (anomalia->temperatura >= pf) {
        anomalia->estado_atual = LIQUIDO;
        anomalia->frame_atual = 4; // Estágio 5: 100% Líquido (estritamente em temp >= ponto_fusao)
    } else {
        anomalia->estado_atual = SOLIDO;
        float janela = (pf - 20.0f) * 0.25f;
        if (janela > 40.0f) janela = 40.0f;
        float inicio_fusao = pf - janela;

        if (anomalia->temperatura < inicio_fusao || janela <= 0.0001f) {
            anomalia->frame_atual = 0; // Estágio 1: 100% Sólido
        } else {
            float progresso = (anomalia->temperatura - inicio_fusao) / janela;
            if (progresso < 0.0f) progresso = 0.0f;
            if (progresso > 1.0f) progresso = 1.0f;

            if (progresso < 0.33f) {
                anomalia->frame_atual = 1; // Estágio 2: Levemente macio
            } else if (progresso < 0.66f) {
                anomalia->frame_atual = 2; // Estágio 3: Viscoso
            } else {
                anomalia->frame_atual = 3; // Estágio 4: Muito viscoso
            }
        }
    }

    bool elegivel_fumaca_fusao = (anomalia->tipo_grupo_gameplay != GRUPO_GP_METAL_TERMO_FASE1) &&
                                  !eh_instavel_decaimento;
    if (tem_ebulicao_valida && !eh_instavel_decaimento) {
        if (estado_anterior != GASOSO && anomalia->estado_atual == GASOSO) {
            instanciar_fumaca_elemento(particulas, max_particulas, anomalia, &dados_anomalia, 48);
            anomalia->caindo_pos_gasoso = false;
        } else if (estado_anterior == GASOSO && anomalia->estado_atual != GASOSO) {
            instanciar_fumaca_elemento(particulas, max_particulas, anomalia, &dados_anomalia, 48);
            anomalia->caindo_pos_gasoso = !anomalia->no_chao;
        }
    }
    if (elegivel_fumaca_fusao && tem_ebulicao_valida && pf > 20.0f && pf < TEMP_INDETERMINADA_CSV &&
        anomalia->temperatura >= pf && anomalia->temperatura < pe && !anomalia->morto) {
        if ((rand() % 12) == 0) {
            instanciar_fumaca_elemento(particulas, max_particulas, anomalia, &dados_anomalia, 1);
        }
    }
    if (anomalia->estado_atual == GASOSO) {
        anomalia->caindo_pos_gasoso = false;
    } else if (anomalia->no_chao) {
        anomalia->caindo_pos_gasoso = false;
    }

    if (!anomalia->morto || anomalia->timer_eletrificado > 0.0f) {
        int intervalo_anim = (anomalia->timer_eletrificado > 0.0f) ? 4 : 30;
        anomalia->tempo_animacao++;
        if (anomalia->tempo_animacao >= intervalo_anim) {
            anomalia->tempo_animacao = 0;
            anomalia->frame_animacao = 1 - anomalia->frame_animacao;
        }
    } else {
        anomalia->tempo_animacao = 0;
        anomalia->frame_animacao = 0;
    }
}

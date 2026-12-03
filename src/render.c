#include "render.h"
#include "elementos.h"

static ALLEGRO_BITMAP *g_sprite_capsula_nuclear = NULL;

void render_definir_sprite_capsula_nuclear(ALLEGRO_BITMAP *sprite) {
    g_sprite_capsula_nuclear = sprite;
}

typedef struct {
    ALLEGRO_TRANSFORM transform;
    int op;
    int src;
    int dst;
    ALLEGRO_COLOR cor_blend;
    int clip_x1;
    int clip_y1;
    int clip_x2;
    int clip_y2;
} EstadoDesenho;

static void salvar_estado_desenho(EstadoDesenho *estado) {
    al_copy_transform(&estado->transform, al_get_current_transform());
    al_get_blender(&estado->op, &estado->src, &estado->dst);
    estado->cor_blend = al_get_blend_color();
    al_get_clipping_rectangle(&estado->clip_x1, &estado->clip_y1, &estado->clip_x2, &estado->clip_y2);
}

static void restaurar_estado_desenho(const EstadoDesenho *estado) {
    al_set_clipping_rectangle(estado->clip_x1, estado->clip_y1, estado->clip_x2, estado->clip_y2);
    al_set_blend_color(estado->cor_blend);
    al_set_blender(estado->op, estado->src, estado->dst);
    al_use_transform(&estado->transform);
}

static void usar_blender_padrao(void) {
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);
}

static void usar_blender_aditivo(void) {
    al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_ONE);
}

static ALLEGRO_COLOR aplicar_alpha_cor(ALLEGRO_COLOR cor, unsigned char alpha) {
    unsigned char r, g, b;
    al_unmap_rgb(cor, &r, &g, &b);
    return al_map_rgba(r, g, b, alpha);
}

static float obter_hover_itens_no_chao(void) {
    const int deslocamento_extra_ciclo[4] = { 0, 1, 2, 1 };
    int passo_hover = (g_ticks_hover_itens / 30) % 4;
    if (passo_hover < 0) passo_hover = 0;
    return -1.0f - (float)deslocamento_extra_ciclo[passo_hover];
}

static bool boss_zero_deve_usar_bre(const Inimigo *anomalia) {
    if (!anomalia) return false;
    return anomalia->frame_animacao == 1 ||
           anomalia->boss_colapsando ||
           anomalia->boss_entrada_estado == BOSS_ENTRADA_ALERTA ||
           anomalia->boss_entrada_estado == BOSS_ENTRADA_ARREMESSANDO ||
           anomalia->boss_exposto ||
           anomalia->boss_atordoado ||
           anomalia->boss_canalizando ||
           anomalia->boss_flash_timer > 0.0f ||
           anomalia->timer_eletrificado > 0.0f;
}

static ALLEGRO_BITMAP *selecionar_sprite_boss_zero(const GameSprites *sprites, bool usa_bre) {
    if (!sprites) return NULL;
    ALLEGRO_BITMAP *sprite = usa_bre ? sprites->sprite_boss_bre : sprites->sprite_boss;
    if (!sprite) sprite = sprites->sprite_boss ? sprites->sprite_boss : sprites->sprite_boss_bre;
    return sprite;
}

static void desenhar_olhos_inimigo_base(const Inimigo *anomalia, ALLEGRO_COLOR cor_elemento,
                                        unsigned char alpha, float centro_x, float centro_y,
                                        float escala_x, float escala_y);

static bool desenhar_sprite_boss_centralizada(ALLEGRO_BITMAP *sprite, float x, float y,
                                              float w, float h, ALLEGRO_COLOR cor) {
    if (!sprite || w <= 0.0f || h <= 0.0f) return false;

    float sw = (float)al_get_bitmap_width(sprite);
    float sh = (float)al_get_bitmap_height(sprite);
    if (sw <= 0.0f || sh <= 0.0f) return false;

    float escala = (w / sw < h / sh) ? (w / sw) : (h / sh);
    float dw = sw * escala;
    float dh = sh * escala;
    al_draw_tinted_scaled_bitmap(sprite, cor, 0.0f, 0.0f, sw, sh,
                                 x + ((w - dw) * 0.5f), y + ((h - dh) * 0.5f),
                                 dw, dh, 0);
    return true;
}

static void obter_deslocamento_visual_boss_zero(const Inimigo *anomalia, float *tremor_x,
                                                float *tremor_y, float *flutuacao_y) {
    if (!tremor_x || !tremor_y || !flutuacao_y) return;
    *tremor_x = 0.0f;
    *tremor_y = 0.0f;
    *flutuacao_y = 0.0f;
    if (!anomalia) return;

    if (anomalia->boss_colapsando) {
        float progresso = 1.0f - (anomalia->boss_colapso_timer / BOSS_ZERO_COLAPSO_SEG);
        if (progresso < 0.0f) progresso = 0.0f;
        if (progresso > 1.0f) progresso = 1.0f;
        float amplitude = 1.0f + (progresso * 3.0f);
        float t = (float)al_get_time() * 65.0f;
        *tremor_x = sinf(t) * amplitude;
        *tremor_y = cosf(t * 1.3f) * amplitude * 0.5f;
    }

    *flutuacao_y = anomalia->morto ? 0.0f : obter_hover_itens_no_chao();
}

static void desenhar_fragmentos_boss_zero(const Inimigo *anomalia, const GameSprites *sprites,
                                          float tremor_x, float tremor_y, float flutuacao) {
    if (!anomalia) return;

    float metade_frag = (BOSS_ZERO_FRAGMENTO_TAM * 0.5f) + 4.0f;
    ALLEGRO_BITMAP *sprite_metal = sprites ? sprites->sprite_metal : NULL;
    bool tem_metal = sprite_metal &&
                     al_get_bitmap_width(sprite_metal) > 0 &&
                     al_get_bitmap_height(sprite_metal) > 0;

    for (int i = 0; i < BOSS_ZERO_FRAGMENTOS; i++) {
        if (!anomalia->boss_fragmento_ativo[i]) continue;

        bool na_porta = (anomalia->boss_fragmento_estado[i] == BOSS_FRAG_PORTA);
        bool indo_porta = (anomalia->boss_fragmento_estado[i] == BOSS_FRAG_ARREMESSO_PORTA);
        float fx = anomalia->boss_fragmento_x[i] + tremor_x;
float fy = anomalia->boss_fragmento_y[i] + tremor_y +
                    ((na_porta || indo_porta || anomalia->boss_fragmento_estado[i] == BOSS_FRAG_NO_CHAO) ? 0.0f : flutuacao);
        bool orbitando = (anomalia->boss_fragmento_estado[i] == BOSS_FRAG_ORBITANDO);
        bool cor_neutra = orbitando || anomalia->boss_canalizando;
        ALLEGRO_COLOR cor_frag = (na_porta || indo_porta)
            ? al_map_rgb(255, 80, 70)
            : (cor_neutra
                ? al_map_rgb(175, 165, 190)
                : al_map_rgb(175, 165, 190));

        EstadoDesenho estado_frag;
        salvar_estado_desenho(&estado_frag);
        usar_blender_aditivo();
        restaurar_estado_desenho(&estado_frag);

        if (tem_metal) {
            float sw = (float)al_get_bitmap_width(sprite_metal);
            float sh = (float)al_get_bitmap_height(sprite_metal);
            float tam = metade_frag * 2.0f;
            al_draw_tinted_scaled_rotated_bitmap(sprite_metal, cor_frag,
                                                 sw * 0.5f, sh * 0.5f, fx, fy,
                                                 tam / sw, tam / sh,
                                                  (na_porta || anomalia->boss_fragmento_estado[i] == BOSS_FRAG_NO_CHAO) ? 0.0f : anomalia->boss_fragmento_angulo[i], 0);
        } else {
            al_draw_filled_rectangle(fx - metade_frag - 1.5f, fy - metade_frag - 1.5f,
                                     fx + metade_frag + 1.5f, fy + metade_frag + 1.5f,
                                     al_map_rgb(25, 15, 40));
            al_draw_filled_rectangle(fx - metade_frag + 1.0f, fy - metade_frag + 1.0f,
                                     fx + metade_frag - 1.0f, fy + metade_frag - 1.0f,
                                     cor_frag);
            al_draw_rectangle(fx - metade_frag, fy - metade_frag,
                              fx + metade_frag, fy + metade_frag, al_map_rgb(255, 255, 255), 1.5f);
        }
    }
}

static void desenhar_boss_elemento_zero(const Inimigo *anomalia, ALLEGRO_COLOR cor_elem,
                                        const GameSprites *sprites) {
    if (!anomalia) return;

    float tremor_x = 0.0f;
    float tremor_y = 0.0f;
    float flutuacao = 0.0f;
    obter_deslocamento_visual_boss_zero(anomalia, &tremor_x, &tremor_y, &flutuacao);
    float cx = anomalia->x + tremor_x;
    float cy = anomalia->y + tremor_y + flutuacao;
    float raio = anomalia->w * 0.38f;

    ALLEGRO_BITMAP *sprite_boss = selecionar_sprite_boss_zero(sprites,
                                                               boss_zero_deve_usar_bre(anomalia));

    if (sprite_boss && al_get_bitmap_width(sprite_boss) > 0 && al_get_bitmap_height(sprite_boss) > 0) {
        desenhar_sprite_quente(sprite_boss, cx, cy, anomalia->w, anomalia->h, 0,
                               anomalia->temperatura, anomalia->frame_atual, cor_elem, 255);
    } else {
        ALLEGRO_COLOR cor_borda = cor_elem;
        ALLEGRO_COLOR cor_centro = al_map_rgb(85, 35, 135);
        obter_cores_temperatura(anomalia->temperatura, &cor_borda, &cor_centro);
        al_draw_filled_circle(cx, cy, raio, cor_centro);
        al_draw_circle(cx, cy, raio, cor_borda, 2.0f);
        al_draw_filled_circle(cx, cy, raio * 0.42f, cor_borda);
    }

    float escala_olhos_x = (sprite_boss && al_get_bitmap_width(sprite_boss) > 0)
        ? (float)al_get_bitmap_width(sprite_boss) / 40.0f : anomalia->w / 40.0f;
    float escala_olhos_y = (sprite_boss && al_get_bitmap_height(sprite_boss) > 0)
        ? (float)al_get_bitmap_height(sprite_boss) / 30.0f : anomalia->h / 30.0f;
    desenhar_olhos_inimigo_base(anomalia, cor_elem, 255, cx, cy,
                                escala_olhos_x, escala_olhos_y);

    if (anomalia->boss_atordoado && !anomalia->morto) {
        for (int i = 0; i < 3; i++) {
            float ax = cx - 10.0f + (i * 10.0f);
            float ay = cy - raio - 10.0f - (i % 2) * 4.0f;
            al_draw_filled_rectangle(ax - 2.0f, ay - 2.0f, ax + 2.0f, ay + 2.0f,
                                     al_map_rgb(255, 240, 80));
        }
    }

    desenhar_fragmentos_boss_zero(anomalia, sprites, tremor_x, tremor_y, flutuacao);
}

static const char *obter_nome_sala(int sala) {
    static const char *nomes[MAX_SALAS] = {
        "Limpeza (Andar 4)",
        "Armazem geral (Andar 4)",
        "Hall 5 (Andar 5)",
        "Hall 4 (Andar 4)",
        "Deposito quimico (Andar 4)",
        "Desconhecida",
        "Hall 3 (Andar 3)",
        "Lab solidos (Andar 2)",
        "Desconhecida",
        "Entrada/saida carga (Andar 4)",
        "Estufa/reciclagem (Andar 5)",
        "Eletrica (Andar 5)",
        "Hall 2 (Andar 2)",
        "Lab liquidos (Andar 3)",
        "Desconhecida",
        "Hall 1 (Andar 1)",
        "Lab gasosos (Andar 3)",
        "Desconhecida",
        "Evacuacao (Andar 1)",
        "Area comum (Andar 1)",
        "Ala medica (Andar 2)",
        "Central (Andar 1)",
        "Dormitorios (Andar 1)",
        "Banheiros (Andar 1)",
        "Desconhecida",
        "Desconhecida",
        "Escadaria 1 (Andar 1)",
        "Escadaria 2 (Andar 2)",
        "Escadaria 3 (Andar 3)",
        "Escadaria 4 (Andar 4)",
        "Escadaria 5 (Andar 5)",
        "Desconhecida"
    };
    if (sala >= 0 && sala < MAX_SALAS) return nomes[sala];
    return "Desconhecida";
}

static unsigned char clamp_canal_rgb(float valor) {
    if (valor < 0.0f) return 0;
    if (valor > 255.0f) return 255;
    return (unsigned char)(valor + 0.5f);
}

static float lerp_float(float a, float b, float ratio) {
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    return a + (b - a) * ratio;
}

void obter_cores_temperatura(float temp, ALLEGRO_COLOR *cor_borda, ALLEGRO_COLOR *cor_centro) {
    float r_borda = 255.0f, g_borda = 255.0f, b_borda = 255.0f;
    float r_centro = 255.0f, g_centro = 255.0f, b_centro = 255.0f;

    if (temp < 400.0f) {
        // < 400 °C: Branco (255, 255, 255)
        r_borda = 255.0f; g_borda = 255.0f; b_borda = 255.0f;
        r_centro = 255.0f; g_centro = 255.0f; b_centro = 255.0f;
    } else if (temp < 700.0f) {
        // 400 °C a 700 °C: Interpola de Branco (255, 255, 255) para Vermelho Vivo (255, 20, 20)
        float ratio = (temp - 400.0f) / (700.0f - 400.0f);
        r_borda = lerp_float(255.0f, 255.0f, ratio);
        g_borda = lerp_float(255.0f, 20.0f, ratio);
        b_borda = lerp_float(255.0f, 20.0f, ratio);
        r_centro = r_borda; g_centro = g_borda; b_centro = b_borda;
    } else if (temp < 900.0f) {
        // 700 °C a 900 °C: Interpola de Vermelho Vivo (255, 20, 20) para Laranja (255, 100, 0)
        float ratio = (temp - 700.0f) / (900.0f - 700.0f);
        r_borda = lerp_float(255.0f, 255.0f, ratio);
        g_borda = lerp_float(20.0f, 100.0f, ratio);
        b_borda = lerp_float(20.0f, 0.0f, ratio);
        r_centro = r_borda; g_centro = g_borda; b_centro = b_borda;
    } else if (temp <= 1100.0f) {
        // 900 °C a 1100 °C: Interpola de Laranja (255, 100, 0) para Amarelo Ouro (255, 210, 0)
        float ratio = (temp - 900.0f) / (1100.0f - 900.0f);
        r_borda = lerp_float(255.0f, 255.0f, ratio);
        g_borda = lerp_float(100.0f, 210.0f, ratio);
        b_borda = lerp_float(0.0f, 0.0f, ratio);
        r_centro = r_borda; g_centro = g_borda; b_centro = b_borda;
    } else {
        // > 1100 °C: cor_borda = Amarelo Ouro (255, 210, 0), cor_centro = Branco (255, 255, 255)
        r_borda = 255.0f; g_borda = 210.0f; b_borda = 0.0f;
        r_centro = 255.0f; g_centro = 255.0f; b_centro = 255.0f;
    }

    if (cor_borda) {
        *cor_borda = al_map_rgb(clamp_canal_rgb(r_borda), clamp_canal_rgb(g_borda), clamp_canal_rgb(b_borda));
    }
    if (cor_centro) {
        *cor_centro = al_map_rgb(clamp_canal_rgb(r_centro), clamp_canal_rgb(g_centro), clamp_canal_rgb(b_centro));
    }
}

ALLEGRO_COLOR obter_cor_temperatura(float temp) {
    ALLEGRO_COLOR cor_borda;
    obter_cores_temperatura(temp, &cor_borda, NULL);
    return cor_borda;
}

void desenhar_sprite_quente(ALLEGRO_BITMAP *sprite, float centro_x, float centro_y, float larg_fallback, float alt_fallback, int flags, float temp, int frame_atual, ALLEGRO_COLOR cor_elemento, unsigned char alpha) {
    ALLEGRO_COLOR cor_borda, cor_centro;
    obter_cores_temperatura(temp, &cor_borda, &cor_centro);
    float fator_alpha = (float)alpha / 255.0f;

    unsigned char er, eg, eb;
    al_unmap_rgb(cor_elemento, &er, &eg, &eb);

    unsigned char br, bg, bb;
    al_unmap_rgb(cor_borda, &br, &bg, &bb);

    // Combina o tint RGB do elemento com a incandescência térmica acima de 400 °C
    ALLEGRO_COLOR tint_base;
    if (temp < 400.0f) {
        tint_base = al_map_rgba(er, eg, eb, alpha);
    } else if (temp < 700.0f) {
        float ratio_inc = (temp - 400.0f) / 300.0f;
        unsigned char r_mix = clamp_canal_rgb(lerp_float((float)er, (float)br, ratio_inc));
        unsigned char g_mix = clamp_canal_rgb(lerp_float((float)eg, (float)bg, ratio_inc));
        unsigned char b_mix = clamp_canal_rgb(lerp_float((float)eb, (float)bb, ratio_inc));
        tint_base = al_map_rgba(r_mix, g_mix, b_mix, alpha);
    } else {
        tint_base = aplicar_alpha_cor(cor_borda, alpha);
    }

    float alpha_aura = 0.0f;
    float alpha_centro = 0.0f;
    if (temp < 400.0f) {
        alpha_aura = 0.0f;
        alpha_centro = 0.0f;
    } else if (temp <= 525.0f) {
        float razao = (temp - 400.0f) / 125.0f;
        alpha_aura = lerp_float(0.0f, 0.15f, razao);
        alpha_centro = lerp_float(0.0f, 0.4f, razao);
    } else {
        alpha_aura = 0.15f;
        alpha_centro = 0.4f;
    }

    float r_borda_f = (float)br / 255.0f;
    float g_borda_f = (float)bg / 255.0f;
    float b_borda_f = (float)bb / 255.0f;

    unsigned char cr, cg, cb;
    al_unmap_rgb(cor_centro, &cr, &cg, &cb);
    float r_centro_f = (float)cr / 255.0f;
    float g_centro_f = (float)cg / 255.0f;
    float b_centro_f = (float)cb / 255.0f;

    ALLEGRO_COLOR tint_aura = al_map_rgba_f(r_borda_f, g_borda_f, b_borda_f, alpha_aura * fator_alpha);
    ALLEGRO_COLOR tint_nucleo = al_map_rgba_f(r_centro_f, g_centro_f, b_centro_f, alpha_centro * fator_alpha);

    const float offsets_x[4] = { -3.0f,  3.0f,  0.0f,  0.0f };
    const float offsets_y[4] = {  0.0f,  0.0f, -3.0f,  3.0f };

    if (sprite != NULL) {
        float larg_img = al_get_bitmap_width(sprite);
        float alt_img = al_get_bitmap_height(sprite);
        float base_x = centro_x - (larg_img / 2.0f);
        float base_y = centro_y - (alt_img / 2.0f);

        // Passo 1 (Base): Desenha normalmente com tint_base (Cor do Elemento + Incandescência)
        al_draw_tinted_bitmap(sprite, tint_base, base_x, base_y, flags);

        if (temp >= 400.0f) {
            EstadoDesenho estado;
            salvar_estado_desenho(&estado);
            usar_blender_aditivo();

            // Passo 2 (Aura/Offsets): 4 offsets no modo ALLEGRO_ADD usando cor_borda com opacidade alpha_aura
            for (int i = 0; i < 4; i++) {
                al_draw_tinted_bitmap(sprite, tint_aura, base_x + offsets_x[i], base_y + offsets_y[i], flags);
            }

            // Passo 3 (Núcleo): Sprite centralizado 1 vez no modo ALLEGRO_ADD usando cor_centro com opacidade alpha_centro
            al_draw_tinted_bitmap(sprite, tint_nucleo, base_x, base_y, flags);

            restaurar_estado_desenho(&estado);
        }
    } else {
        ALLEGRO_COLOR cor_base = tint_base;
        if (temp < 400.0f) {
            float fator_estagio = 1.0f - ((float)frame_atual * 0.08f);
            cor_base = al_map_rgba(clamp_canal_rgb((float)er * fator_estagio),
                                   clamp_canal_rgb((float)eg * fator_estagio),
                                   clamp_canal_rgb((float)eb * fator_estagio),
                                   alpha);
        }

        float x1 = centro_x - larg_fallback / 2.0f;
        float y1 = centro_y - alt_fallback / 2.0f;
        float x2 = centro_x + larg_fallback / 2.0f;
        float y2 = centro_y + alt_fallback / 2.0f;

        // Passo 1 (Base)
        al_draw_filled_rectangle(x1, y1, x2, y2, cor_base);

        if (temp >= 400.0f) {
            EstadoDesenho estado;
            salvar_estado_desenho(&estado);
            usar_blender_aditivo();

            // Passo 2 (Aura/Offsets)
            for (int i = 0; i < 4; i++) {
                al_draw_filled_rectangle(x1 + offsets_x[i], y1 + offsets_y[i],
                                         x2 + offsets_x[i], y2 + offsets_y[i], tint_aura);
            }

            // Passo 3 (Núcleo)
            al_draw_filled_rectangle(x1, y1, x2, y2, tint_nucleo);

            restaurar_estado_desenho(&estado);
        }
    }
}

static void desenhar_olhos_inimigo_base(const Inimigo *anomalia, ALLEGRO_COLOR cor_elemento,
                                        unsigned char alpha, float centro_x, float centro_y,
                                        float escala_x, float escala_y) {
    if (!anomalia) return;
    if (escala_x <= 0.0f) escala_x = 1.0f;
    if (escala_y <= 0.0f) escala_y = 1.0f;

    unsigned char alpha_olhos = inimigo_preso_laboratorio(anomalia)
        ? (unsigned char)LAB_OLHOS_ALPHA
        : alpha;
    EstadoDesenho estado;
    salvar_estado_desenho(&estado);
    usar_blender_padrao();

    ALLEGRO_COLOR cor_olho = aplicar_alpha_cor(cor_elemento, alpha_olhos);
    ALLEGRO_COLOR cor_pupila = al_map_rgba(20, 20, 20, alpha_olhos);

    int estagio = anomalia->frame_atual;
    if (estagio < 0) estagio = 0;
    if (estagio > 4) estagio = 4;

    // Os olhos acompanham o derretimento nos 5 estágios (40x30 px) e a respiração (_bre) quando vivo
    const float offsets_olho_y[5] = { 11.0f, 13.0f, 15.0f, 18.0f, 22.0f };
    float base_x = centro_x - (20.0f * escala_x);
    float base_y = centro_y - (15.0f * escala_y);

    float olho_y = base_y + (offsets_olho_y[estagio] * escala_y);
    if (!anomalia->morto && anomalia->frame_animacao == 1) {
        olho_y += escala_y;
    }
    if (anomalia->tipo_grupo_gameplay == GRUPO_GP_GAS) {
        olho_y -= 4.0f * escala_y;
    }

    bool inv_v = (anomalia->tipo_grupo_gameplay == GRUPO_GP_MAGNETICO && !anomalia->ima_normalizado);

    float olho1_x, olho2_x;
    if (anomalia->direcao_atual == DIR_ESQUERDA) {
        olho1_x = base_x + (12.0f * escala_x);
        olho2_x = base_x + (20.0f * escala_x);
    } else {
        olho1_x = base_x + (17.0f * escala_x);
        olho2_x = base_x + (25.0f * escala_x);
    }

    ALLEGRO_BITMAP *spr_olho = anomalia->morto ? anomalia->sprite_olho_m : anomalia->sprite_olho;
    int flag_olho = inv_v ? ALLEGRO_FLIP_VERTICAL : 0;
    if (spr_olho != NULL) {
        float larg_olho = (float)al_get_bitmap_width(spr_olho);
        float alt_olho = (float)al_get_bitmap_height(spr_olho);
        float olho_y_draw = olho_y;
        if (inv_v) olho_y_draw = base_y + (30.0f * escala_y) - (olho_y - base_y) - (alt_olho * escala_y);
        if (escala_x == 1.0f && escala_y == 1.0f) {
            al_draw_tinted_bitmap(spr_olho, cor_olho, olho1_x, olho_y_draw, flag_olho);
            al_draw_tinted_bitmap(spr_olho, cor_olho, olho2_x, olho_y_draw, flag_olho);
        } else if (larg_olho > 0.0f && alt_olho > 0.0f) {
            al_draw_tinted_scaled_bitmap(spr_olho, cor_olho, 0.0f, 0.0f, larg_olho, alt_olho,
                                         olho1_x, olho_y_draw, larg_olho * escala_x, alt_olho * escala_y, flag_olho);
            al_draw_tinted_scaled_bitmap(spr_olho, cor_olho, 0.0f, 0.0f, larg_olho, alt_olho,
                                         olho2_x, olho_y_draw, larg_olho * escala_x, alt_olho * escala_y, flag_olho);
        }
    } else {
        // Fallback geométrico em pixel-art para o par de olhos (3x3 px)
        float larg_px = 1.0f * escala_x;
        float alt_px = 1.0f * escala_y;
        float fim_x = 3.0f * escala_x;
        float fim_y = 3.0f * escala_y;
        float xs[2] = { olho1_x, olho2_x };
        float olho_y_draw = inv_v ? (base_y + (30.0f * escala_y) - (olho_y - base_y) - fim_y) : olho_y;
        for (int i = 0; i < 2; i++) {
            float ox = xs[i];
            if (anomalia->morto) {
                al_draw_filled_rectangle(ox, olho_y_draw, ox + larg_px, olho_y_draw + alt_px, cor_olho);
                al_draw_filled_rectangle(ox + (2.0f * escala_x), olho_y_draw,
                                         ox + fim_x, olho_y_draw + alt_px, cor_olho);
                al_draw_filled_rectangle(ox + larg_px, olho_y_draw + alt_px,
                                         ox + (2.0f * escala_x), olho_y_draw + (2.0f * escala_y), cor_olho);
                al_draw_filled_rectangle(ox, olho_y_draw + (2.0f * escala_y),
                                         ox + larg_px, olho_y_draw + fim_y, cor_olho);
                al_draw_filled_rectangle(ox + (2.0f * escala_x), olho_y_draw + (2.0f * escala_y),
                                         ox + fim_x, olho_y_draw + fim_y, cor_olho);
            } else {
                al_draw_filled_rectangle(ox, olho_y_draw, ox + fim_x, olho_y_draw + fim_y, cor_olho);
                al_draw_filled_rectangle(ox + larg_px, olho_y_draw + alt_px,
                                         ox + (2.0f * escala_x), olho_y_draw + (2.0f * escala_y), cor_pupila);
            }
        }
    }

    restaurar_estado_desenho(&estado);
}

void desenhar_olhos_inimigo(const Inimigo *anomalia, ALLEGRO_COLOR cor_elemento, unsigned char alpha) {
    if (!anomalia || !anomalia->ativo) return;
    desenhar_olhos_inimigo_base(anomalia, cor_elemento, alpha,
                                anomalia->x, anomalia->y, 1.0f, 1.0f);
}

void desenhar_marcas_fuligem(const MarcaFuligem *marcas, int max_marcas, int sala_atual) {
    if (!marcas) return;

    ALLEGRO_COLOR cor_fuligem_escura = al_map_rgba_f(0.04f, 0.04f, 0.05f, 0.38f);
    ALLEGRO_COLOR cor_fuligem_media  = al_map_rgba_f(0.09f, 0.09f, 0.11f, 0.35f);
    ALLEGRO_COLOR cor_fuligem_cinza  = al_map_rgba_f(0.16f, 0.16f, 0.18f, 0.28f);

    for (int i = 0; i < max_marcas; i++) {
        if (!marcas[i].ativo || marcas[i].sala != sala_atual) continue;

        float fx = marcas[i].x;
        float fy = marcas[i].y;

        // Manchas pixeladas na parede de fundo e chão ao redor da explosão
        al_draw_filled_rectangle(fx - 26.0f, fy - 18.0f, fx + 26.0f, fy + 2.0f,  cor_fuligem_cinza);
        al_draw_filled_rectangle(fx - 20.0f, fy - 24.0f, fx + 20.0f, fy - 2.0f,  cor_fuligem_media);
        al_draw_filled_rectangle(fx - 14.0f, fy - 28.0f, fx + 14.0f, fy - 6.0f,  cor_fuligem_media);
        al_draw_filled_rectangle(fx - 16.0f, fy - 14.0f, fx + 16.0f, fy + 1.0f,  cor_fuligem_escura);
        al_draw_filled_rectangle(fx - 10.0f, fy - 20.0f, fx + 10.0f, fy,         cor_fuligem_escura);
        al_draw_filled_rectangle(fx - 30.0f, fy - 4.0f,  fx + 30.0f, fy + 3.0f,  cor_fuligem_escura);
        al_draw_filled_rectangle(fx - 24.0f, fy - 10.0f, fx - 16.0f, fy - 4.0f,  cor_fuligem_cinza);
        al_draw_filled_rectangle(fx + 15.0f, fy - 12.0f, fx + 25.0f, fy - 5.0f,  cor_fuligem_cinza);
        al_draw_filled_rectangle(fx - 6.0f,  fy - 32.0f, fx + 6.0f,  fy - 24.0f, cor_fuligem_cinza);
    }
}

void desenhar_particulas(Particula *particulas, int max_particulas) {
    if (!particulas) return;

    for (int i = 0; i < max_particulas; i++) {
        if (particulas[i].vida <= 0.0f || particulas[i].vida_maxima <= 0.0f) continue;

        float ratio_vida = particulas[i].vida / particulas[i].vida_maxima;
        if (ratio_vida < 0.0f) ratio_vida = 0.0f;
        if (ratio_vida > 1.0f) ratio_vida = 1.0f;

        unsigned char r, g, b, a;
        al_unmap_rgba(particulas[i].cor, &r, &g, &b, &a);

        if (particulas[i].tipo == PARTICULA_GOTA) {
            unsigned char alpha_gota = clamp_canal_rgb(ratio_vida * 230.0f);
            ALLEGRO_COLOR cor_gota = al_map_rgba(r, g, b, alpha_gota);
            float metade = particulas[i].tamanho * 0.5f;
            if (metade < 0.5f) metade = 0.5f;
            al_draw_filled_rectangle(particulas[i].x - metade, particulas[i].y - metade,
                                     particulas[i].x + metade, particulas[i].y + metade, cor_gota);
        } else if (particulas[i].tipo == PARTICULA_VAPOR) {
            unsigned char alpha_vapor = clamp_canal_rgb(ratio_vida * 150.0f);
            ALLEGRO_COLOR cor_vapor = al_map_rgba(r, g, b, alpha_vapor);
            float metade = particulas[i].tamanho * 0.5f;
            if (metade < 0.6f) metade = 0.6f;
            al_draw_filled_rectangle(particulas[i].x - metade, particulas[i].y - metade,
                                     particulas[i].x + metade, particulas[i].y + metade, cor_vapor);
        } else if (particulas[i].tipo == PARTICULA_CALOR) {
            unsigned char alpha_calor = clamp_canal_rgb(ratio_vida * 128.0f);
            ALLEGRO_COLOR cor_calor = al_map_rgba(r, g, b, alpha_calor);
            float largura = 1.0f;
            float altura = 4.0f + (4.0f * (1.0f - ratio_vida));
            float metade_h = altura * 0.5f;
            al_draw_filled_rectangle(particulas[i].x, particulas[i].y - metade_h,
                                     particulas[i].x + largura, particulas[i].y + metade_h, cor_calor);
        } else if (particulas[i].tipo == PARTICULA_EXPLOSAO) {
            unsigned char alpha_exp = clamp_canal_rgb(ratio_vida * 245.0f);
            ALLEGRO_COLOR cor_exp = al_map_rgba(r, g, b, alpha_exp);
            float pw = (particulas[i].largura > 0.0f) ? particulas[i].largura : particulas[i].tamanho;
            float ph = (particulas[i].altura > 0.0f) ? particulas[i].altura : particulas[i].tamanho;
            al_draw_filled_rectangle(particulas[i].x - pw * 0.5f, particulas[i].y - ph * 0.5f,
                                     particulas[i].x + pw * 0.5f, particulas[i].y + ph * 0.5f, cor_exp);
        } else if (particulas[i].tipo == PARTICULA_CHOQUE) {
            unsigned char alpha_chk = clamp_canal_rgb(ratio_vida * (float)a);
            ALLEGRO_COLOR cor_chk = al_map_rgba(r, g, b, alpha_chk);
            float pw = (particulas[i].largura > 0.0f) ? particulas[i].largura : particulas[i].tamanho;
            float ph = (particulas[i].altura > 0.0f) ? particulas[i].altura : particulas[i].tamanho;
            al_draw_filled_rectangle(particulas[i].x - pw * 0.5f, particulas[i].y - ph * 0.5f,
                                     particulas[i].x + pw * 0.5f, particulas[i].y + ph * 0.5f, cor_chk);
        } else if (particulas[i].tipo == PARTICULA_NUVEM_RAD || particulas[i].tipo == PARTICULA_NUVEM_ACIDA) {
            unsigned char alpha_nuvem = clamp_canal_rgb(ratio_vida * 135.0f);
            ALLEGRO_COLOR cor_nuvem = al_map_rgba(r, g, b, alpha_nuvem);
            float pw = (particulas[i].largura > 0.0f) ? particulas[i].largura : particulas[i].tamanho;
            float ph = (particulas[i].altura > 0.0f) ? particulas[i].altura : particulas[i].tamanho;
            al_draw_filled_rectangle(particulas[i].x - pw * 0.5f, particulas[i].y - ph * 0.5f,
                                     particulas[i].x + pw * 0.5f, particulas[i].y + ph * 0.5f, cor_nuvem);
        }
    }
}

void desenhar_segmento_bateria(float x, float y, ALLEGRO_COLOR cor) {
    // Escadinha diagonal de 8 pixels (1 + 2 + 2 + 2 + 1 pixels) para as 7 divisões inferiores
    al_draw_filled_rectangle(x + 3.0f, y,        x + 4.0f, y + 1.0f, cor);
    al_draw_filled_rectangle(x + 2.0f, y + 1.0f, x + 4.0f, y + 2.0f, cor);
    al_draw_filled_rectangle(x + 1.0f, y + 2.0f, x + 3.0f, y + 3.0f, cor);
    al_draw_filled_rectangle(x,        y + 3.0f, x + 2.0f, y + 4.0f, cor);
    al_draw_filled_rectangle(x,        y + 4.0f, x + 1.0f, y + 5.0f, cor);
}

void desenhar_segmento_bateria_topo(float x, float y, ALLEGRO_COLOR cor) {
    // 1ª divisão (a mais do topo): 3 linhas alinhadas à esquerda (4px, 2px, 1px)
    al_draw_filled_rectangle(x, y,        x + 4.0f, y + 1.0f, cor);
    al_draw_filled_rectangle(x, y + 1.0f, x + 2.0f, y + 2.0f, cor);
    al_draw_filled_rectangle(x, y + 2.0f, x + 1.0f, y + 3.0f, cor);
}

void desenhar_icone_refil_agua(float x, float y, ALLEGRO_COLOR cor) {
    // Ícone de Refil de Água (Azul): 3 linhas de altura (1px centralizado, 3px, 3px)
    al_draw_filled_rectangle(x + 1.0f, y,        x + 2.0f, y + 1.0f, cor);
    al_draw_filled_rectangle(x,        y + 1.0f, x + 3.0f, y + 2.0f, cor);
    al_draw_filled_rectangle(x,        y + 2.0f, x + 3.0f, y + 3.0f, cor);
}

void desenhar_icone_bateria_guardada(float x, float y, ALLEGRO_COLOR cor) {
    // Ícone de Bateria Guardada (Amarelo): 1 linha com 1px de altura e 4px de largura
    al_draw_filled_rectangle(x, y, x + 4.0f, y + 1.0f, cor);
}

void desenhar_hud_jogador(Jogador *faxineiro, GameSprites *sprites) {
    // =========================================================================
    // Transformação local de Escala Global do HUD (2x / 200%)
    // =========================================================================
    ALLEGRO_TRANSFORM trans_original;
    al_copy_transform(&trans_original, al_get_current_transform());

    ALLEGRO_TRANSFORM hud_transform;
    al_identity_transform(&hud_transform);
    al_scale_transform(&hud_transform, 2.0f, 2.0f);
    al_compose_transform(&hud_transform, &trans_original);
    al_use_transform(&hud_transform);

    // =========================================================================
    // Variáveis de posição e offset do HUD (facilmente ajustáveis)
    // =========================================================================
    float base_x = 3.0f;
    float base_y = 3.0f;

    // Offsets da Barra de Vida/Radiação (barra_vida.png: 64x8) e Caveira (9x8)
    float offset_vida_x = 0.0f;
    float offset_vida_y = 0.0f;
    float offset_preenchimento_vida_x = 7.0f;
    float offset_preenchimento_vida_y = 2.0f;
    float largura_max_vida = 56.0f;
    float altura_preenchimento_vida = 4.0f;
    float offset_caveira_x = 63.0f;
    float offset_caveira_y = 0.0f;

    // Offsets da Barra Vertical de Água (barra_agua.png: 8x62) e Refis Guardados (-1 no X, -3 no Y)
    float offset_agua_x = -1.0f;
    float offset_agua_y = 7.0f;
    float offset_preenchimento_agua_x = 3.0f;
    float offset_preenchimento_agua_y = 3.0f;
    float largura_preenchimento_agua = 4.0f;
    float altura_max_agua = 58.0f;
    float offset_icone_agua_x = 1.0f;
    float offset_icone_agua_y = 1.0f;
    float espacamento_icone_agua_y = 6.0f;

    // Offsets da Barra Vertical de Bateria (barra_bateria.png: 7x59), 8 Segmentos e Baterias Guardadas (-2 no X, -5 no Y)
    float offset_bateria_x = 8.0f;
    float offset_bateria_y = 8.0f;
    float offset_segmento_bateria_x = 1.0f;
    float offset_segmento_bateria_y_base = 53.0f;
    float espacamento_segmento_bateria_y = 6.0f;
    float offset_topo_bateria_x = 1.0f;
    float offset_topo_bateria_y = 13.0f;
    float offset_icone_bateria_x = 1.0f;
    float offset_icone_bateria_y = 1.0f;
    float espacamento_icone_bateria_y = 4.0f;

    // Coordenadas base calculadas de cada componente
    float vida_x = base_x + offset_vida_x;
    float vida_y = base_y + offset_vida_y;
    float agua_x = base_x + offset_agua_x;
    float agua_y = base_y + offset_agua_y;
    float bateria_x = base_x + offset_bateria_x;
    float bateria_y = base_y + offset_bateria_y;

    // Cores dos preenchimentos
    ALLEGRO_COLOR cor_vida     = al_map_rgb(173, 40, 40);
    ALLEGRO_COLOR cor_radiacao = al_map_rgb(39, 172, 39);
    ALLEGRO_COLOR cor_agua     = al_map_rgb(60, 160, 255);
    ALLEGRO_COLOR cor_bateria  = al_map_rgb(255, 200, 20);

    // =========================================================================
    // PASSO 1 (Background): Preenchimentos Dinâmicos e Ícones por Código
    // =========================================================================

    // 1.1. Preenchimento de Vida (Vermelho: esquerda -> direita) e Radiação (Verde: direita -> esquerda)
    float fill_vida_x = vida_x + offset_preenchimento_vida_x;
    float fill_vida_y = vida_y + offset_preenchimento_vida_y;

    float pct_vida = faxineiro->barra_vida / 100.0f;
    if (pct_vida < 0.0f) pct_vida = 0.0f;
    if (pct_vida > 1.0f) pct_vida = 1.0f;
    float larg_vida = largura_max_vida * pct_vida;
    if (larg_vida > 0.0f) {
        al_draw_filled_rectangle(fill_vida_x, fill_vida_y,
                                 fill_vida_x + larg_vida, fill_vida_y + altura_preenchimento_vida, cor_vida);
    }

    if (faxineiro->barra_radio > 0.0f) {
        float pct_radio = faxineiro->barra_radio / 100.0f;
        if (pct_radio < 0.0f) pct_radio = 0.0f;
        if (pct_radio > 1.0f) pct_radio = 1.0f;
        float larg_radio = largura_max_vida * pct_radio;
        float radio_x2 = fill_vida_x + largura_max_vida;
        float radio_x1 = radio_x2 - larg_radio;
        al_draw_filled_rectangle(radio_x1, fill_vida_y,
                                 radio_x2, fill_vida_y + altura_preenchimento_vida, cor_radiacao);
    }

    // 1.2. Preenchimento da Barra de Água (apenas se possuir o Mop)
    if (faxineiro->possui_mop) {
        float pct_agua = faxineiro->barra_agua / 100.0f;
        if (pct_agua < 0.0f) pct_agua = 0.0f;
        if (pct_agua > 1.0f) pct_agua = 1.0f;

        int total_linhas_agua = (int)altura_max_agua;
        int linhas_preenchidas = (int)ceilf(altura_max_agua * pct_agua);
        int linha_inicial = (total_linhas_agua - linhas_preenchidas) + 1;
        if (linha_inicial < 1) linha_inicial = 1;

        float fill_agua_x = agua_x + offset_preenchimento_agua_x;
        float fill_agua_y = agua_y + offset_preenchimento_agua_y;

        // Linha 1 = topo absoluto do preenchimento; omite o pixel da 1ª coluna (X=0) nas linhas 1, 6, 7, 12 e 13
        for (int linha = linha_inicial; linha <= total_linhas_agua; linha++) {
            bool pular_primeira_coluna = (linha == 1 || linha == 6 || linha == 7 || linha == 12 || linha == 13);
            float x_inicio = pular_primeira_coluna ? (fill_agua_x + 1.0f) : fill_agua_x;
            float y_linha = fill_agua_y + (float)(linha - 1);
            al_draw_filled_rectangle(x_inicio, y_linha,
                                     fill_agua_x + largura_preenchimento_agua, y_linha + 1.0f, cor_agua);
        }
    }

    // 1.3. Preenchimento dos 8 Blocos de Bateria (se possuir o Soprador ou o Ima)
    if (faxineiro->possui_soprador || faxineiro->possui_ima) {
        int segmentos_ativos = 0;
        if (faxineiro->barra_bateria > 0.0f) {
            segmentos_ativos = (int)ceilf(faxineiro->barra_bateria / 12.5f);
            if (segmentos_ativos < 1) segmentos_ativos = 1;
            if (segmentos_ativos > 8) segmentos_ativos = 8;
        }

        for (int i = 0; i < segmentos_ativos; i++) {
            if (i < 7) {
                float seg_x = bateria_x + offset_segmento_bateria_x;
                float seg_y = bateria_y + offset_segmento_bateria_y_base - ((float)i * espacamento_segmento_bateria_y);
                desenhar_segmento_bateria(seg_x, seg_y, cor_bateria);
            } else {
                float topo_x = bateria_x + offset_topo_bateria_x;
                float topo_y = bateria_y + offset_topo_bateria_y;
                desenhar_segmento_bateria_topo(topo_x, topo_y, cor_bateria);
            }
        }
    }

    // =========================================================================
    // PASSO 2 (Overlay / Por cima): Sprites de Moldura do HUD
    // =========================================================================
    if (sprites->sprite_hud_vida != NULL) {
        al_draw_bitmap(sprites->sprite_hud_vida, vida_x, vida_y, 0);
    } else {
        al_draw_rectangle(vida_x, vida_y, vida_x + 64.0f, vida_y + 8.0f, al_map_rgb(180, 180, 180), 1.0f);
    }

    if (sprites->sprite_hud_agua != NULL) {
        al_draw_bitmap(sprites->sprite_hud_agua, agua_x, agua_y, 0);
    } else {
        al_draw_rectangle(agua_x, agua_y, agua_x + 8.0f, agua_y + 62.0f, al_map_rgb(180, 180, 180), 1.0f);
    }

    if (sprites->sprite_hud_bateria != NULL) {
        al_draw_bitmap(sprites->sprite_hud_bateria, bateria_x, bateria_y, 0);
    } else {
        al_draw_rectangle(bateria_x, bateria_y, bateria_x + 7.0f, bateria_y + 59.0f, al_map_rgb(180, 180, 180), 1.0f);
    }

    if (faxineiro->barra_radio > 0.0f) {
        float caveira_x = vida_x + offset_caveira_x;
        float caveira_y = vida_y + offset_caveira_y;
        if (sprites->sprite_hud_caveira != NULL) {
            al_draw_bitmap(sprites->sprite_hud_caveira, caveira_x, caveira_y, 0);
        } else {
            al_draw_filled_rectangle(caveira_x, caveira_y, caveira_x + 9.0f, caveira_y + 8.0f, cor_radiacao);
        }
    }

    // =========================================================================
    // PASSO 3 (Foreground / Ícones de Inventário): Desenhados após as molduras
    // para nunca serem sobrepostos pela parte opaca da sprite da moldura
    // =========================================================================
    for (int i = 0; i < faxineiro->refil_agua_qtd && i < 3; i++) {
        float icone_x = agua_x + offset_icone_agua_x;
        float icone_y = agua_y + offset_icone_agua_y + ((float)i * espacamento_icone_agua_y);
        desenhar_icone_refil_agua(icone_x, icone_y, cor_agua);
    }

    for (int i = 0; i < faxineiro->bateria_qtd && i < 3; i++) {
        float icone_x = bateria_x + offset_icone_bateria_x;
        float icone_y = bateria_y + offset_icone_bateria_y + ((float)i * espacamento_icone_bateria_y);
        desenhar_icone_bateria_guardada(icone_x, icone_y, cor_bateria);
    }

    // Restaura a transformação original da câmera
    al_use_transform(&trans_original);
}

bool scanner_id_valido(int id) {
    return id >= BOSS_ZERO_ELEMENTO_ID && id <= MAX_ELEMENTOS &&
           tabela_periodica[id].numero_atomico == id;
}

bool scanner_posicao_dentro_painel(float mouse_x, float mouse_y) {
    return (mouse_x >= SCANNER_PAINEL_X && mouse_x <= (SCANNER_PAINEL_X + SCANNER_PAINEL_W) &&
            mouse_y >= SCANNER_PAINEL_Y && mouse_y <= (SCANNER_PAINEL_Y + SCANNER_PAINEL_H));
}

bool scanner_clique_botao_voltar(float mouse_x, float mouse_y) {
    return (mouse_x >= SCANNER_BTN_VOLTAR_X && mouse_x <= (SCANNER_BTN_VOLTAR_X + SCANNER_BTN_VOLTAR_W) &&
            mouse_y >= SCANNER_BTN_VOLTAR_Y && mouse_y <= (SCANNER_BTN_VOLTAR_Y + SCANNER_BTN_VOLTAR_H));
}

bool scanner_clique_botao_fechar(float mouse_x, float mouse_y) {
    return (mouse_x >= SCANNER_BTN_FECHAR_X && mouse_x <= (SCANNER_BTN_FECHAR_X + SCANNER_BTN_FECHAR_W) &&
            mouse_y >= SCANNER_BTN_FECHAR_Y && mouse_y <= (SCANNER_BTN_FECHAR_Y + SCANNER_BTN_FECHAR_H));
}

int scanner_obter_item_clicado_menu(float mouse_x, float mouse_y, const bool *elemento_descoberto) {
    if (!elemento_descoberto) {
        return -1;
    }
    if (mouse_x < SCANNER_MENU_ITEM_X || mouse_x > (SCANNER_MENU_ITEM_X + SCANNER_MENU_ITEM_W)) {
        return -1;
    }

    int indice_visivel = 0;
    for (int i = BOSS_ZERO_ELEMENTO_ID; i <= MAX_ELEMENTOS; i++) {
        if (scanner_id_valido(i) && elemento_descoberto[i] == true) {
            float item_y = SCANNER_MENU_LIST_Y + ((float)indice_visivel * (SCANNER_MENU_ITEM_H + SCANNER_MENU_ITEM_GAP));
            if (mouse_y >= item_y && mouse_y <= (item_y + SCANNER_MENU_ITEM_H)) {
                return i;
            }
            indice_visivel++;
        }
    }
    return -1;
}

bool scanner_processar_clique_mouse(int *modo_scanner, bool *scanner_ativo, int *elemento_foco_id,
                                    const bool *elemento_descoberto, float mouse_x, float mouse_y) {
    if (!modo_scanner || *modo_scanner == SCANNER_FECHADO) {
        return false;
    }

    // 1. Botão Fechar [X]
    if (scanner_clique_botao_fechar(mouse_x, mouse_y)) {
        *modo_scanner = SCANNER_FECHADO;
        if (scanner_ativo) *scanner_ativo = false;
        return true;
    }

    // 2. Botão Voltar [<- Lista] nos estados de detalhe ou escaneamento
    if (*modo_scanner == SCANNER_ESCANEANDO || *modo_scanner == SCANNER_DETALHES) {
        if (scanner_clique_botao_voltar(mouse_x, mouse_y)) {
            *modo_scanner = SCANNER_MENU;
            return true;
        }
    }

    // 3. Clique em item da lista no estado MENU
    if (*modo_scanner == SCANNER_MENU) {
        int id_clicado = scanner_obter_item_clicado_menu(mouse_x, mouse_y, elemento_descoberto);
        if (id_clicado >= BOSS_ZERO_ELEMENTO_ID) {
            if (elemento_foco_id) *elemento_foco_id = id_clicado;
            *modo_scanner = SCANNER_DETALHES;
            return true;
        }
    }

    // 4. Qualquer outro clique dentro do painel consome o clique
    if (scanner_posicao_dentro_painel(mouse_x, mouse_y)) {
        return true;
    }

    return false;
}

static void desenhar_pote_radioativo_instavel(float cx, float base_y, float escala,
                                              const DadosElemento *elem, float frac_vida, bool morto);

void desenhar_visor_scanner(int modo_scanner, float tempo_scan, int elemento_foco_id,
                            const bool *elemento_descoberto, const Inimigo *anomalia,
                            ALLEGRO_FONT *fonte, const GameSprites *sprites) {
    if (modo_scanner == SCANNER_FECHADO) return;

    EstadoDesenho estado;
    salvar_estado_desenho(&estado);

    ALLEGRO_TRANSFORM trans_ui;
    al_identity_transform(&trans_ui);
    al_scale_transform(&trans_ui, (float)LARGURA_JANELA / LARGURA_MAPA, (float)ALTURA_JANELA / ALTURA_MAPA);
    al_use_transform(&trans_ui);
    al_reset_clipping_rectangle();
    usar_blender_padrao();

    ALLEGRO_TRANSFORM trans_texto;
    al_identity_transform(&trans_texto);
    al_scale_transform(&trans_texto, 0.5f, 0.5f);
    al_compose_transform(&trans_texto, &trans_ui);

    // Fundo do painel: retângulo escuro arredondado com 50% de opacidade (reduzido em 50%)
    al_draw_filled_rounded_rectangle(
        SCANNER_PAINEL_X, SCANNER_PAINEL_Y,
        SCANNER_PAINEL_X + SCANNER_PAINEL_W, SCANNER_PAINEL_Y + SCANNER_PAINEL_H,
        3.0f, 3.0f, al_map_rgba_f(0.0f, 0.0f, 0.0f, 0.5f)
    );

    // Borda tecnológica verde com brilho sutil
    al_draw_rounded_rectangle(
        SCANNER_PAINEL_X, SCANNER_PAINEL_Y,
        SCANNER_PAINEL_X + SCANNER_PAINEL_W, SCANNER_PAINEL_Y + SCANNER_PAINEL_H,
        3.0f, 3.0f, al_map_rgba_f(0.2f, 0.7f, 0.4f, 0.7f), 1.0f
    );

    ALLEGRO_COLOR cor_texto = al_map_rgba_f(1.0f, 1.0f, 1.0f, 0.75f);
    ALLEGRO_COLOR cor_destaque = al_map_rgba_f(0.4f, 1.0f, 0.6f, 0.9f);
    ALLEGRO_COLOR cor_btn_bg = al_map_rgba_f(0.12f, 0.2f, 0.15f, 0.8f);
    ALLEGRO_COLOR cor_btn_borda = al_map_rgba_f(0.3f, 0.8f, 0.5f, 0.85f);

    // Botão Fechar [X] no topo direito
    al_draw_filled_rounded_rectangle(
        SCANNER_BTN_FECHAR_X, SCANNER_BTN_FECHAR_Y,
        SCANNER_BTN_FECHAR_X + SCANNER_BTN_FECHAR_W, SCANNER_BTN_FECHAR_Y + SCANNER_BTN_FECHAR_H,
        1.5f, 1.5f, cor_btn_bg
    );
    al_draw_rounded_rectangle(
        SCANNER_BTN_FECHAR_X, SCANNER_BTN_FECHAR_Y,
        SCANNER_BTN_FECHAR_X + SCANNER_BTN_FECHAR_W, SCANNER_BTN_FECHAR_Y + SCANNER_BTN_FECHAR_H,
        1.5f, 1.5f, cor_btn_borda, 1.0f
    );
    al_use_transform(&trans_texto);
    al_draw_text(fonte, cor_texto, (SCANNER_BTN_FECHAR_X + (SCANNER_BTN_FECHAR_W / 2.0f)) * 2.0f, (SCANNER_BTN_FECHAR_Y + 2.0f) * 2.0f, ALLEGRO_ALIGN_CENTRE, "X");
    al_use_transform(&trans_ui);

    if (modo_scanner == SCANNER_ESCANEANDO || modo_scanner == SCANNER_DETALHES) {
        // Botão [<- Lista] no topo esquerdo
        al_draw_filled_rounded_rectangle(
            SCANNER_BTN_VOLTAR_X, SCANNER_BTN_VOLTAR_Y,
            SCANNER_BTN_VOLTAR_X + SCANNER_BTN_VOLTAR_W, SCANNER_BTN_VOLTAR_Y + SCANNER_BTN_VOLTAR_H,
            1.5f, 1.5f, cor_btn_bg
        );
        al_draw_rounded_rectangle(
            SCANNER_BTN_VOLTAR_X, SCANNER_BTN_VOLTAR_Y,
            SCANNER_BTN_VOLTAR_X + SCANNER_BTN_VOLTAR_W, SCANNER_BTN_VOLTAR_Y + SCANNER_BTN_VOLTAR_H,
            1.5f, 1.5f, cor_btn_borda, 1.0f
        );

        const char *titulo = (modo_scanner == SCANNER_ESCANEANDO) ? "ESCANEANDO..." : "DETALHES";
        al_use_transform(&trans_texto);
        al_draw_text(fonte, cor_texto, (SCANNER_BTN_VOLTAR_X + (SCANNER_BTN_VOLTAR_W / 2.0f)) * 2.0f, (SCANNER_BTN_VOLTAR_Y + 2.0f) * 2.0f, ALLEGRO_ALIGN_CENTRE, "<- Lista");
        al_draw_text(fonte, cor_destaque, (SCANNER_PAINEL_X + 77.5f) * 2.0f, (SCANNER_PAINEL_Y + 5.0f) * 2.0f, ALLEGRO_ALIGN_CENTRE, titulo);
        al_use_transform(&trans_ui);

        // Linha divisória do cabeçalho
        al_draw_line(
            SCANNER_PAINEL_X + 4.0f, SCANNER_PAINEL_Y + 13.0f,
            SCANNER_PAINEL_X + SCANNER_PAINEL_W - 4.0f, SCANNER_PAINEL_Y + 13.0f,
            al_map_rgba_f(0.3f, 0.8f, 0.5f, 0.35f), 1.0f
        );

        // Caixa de exibição do sprite do inimigo (50% menor)
        float box_x = SCANNER_PAINEL_X + 5.0f;
        float box_y = SCANNER_PAINEL_Y + 15.0f;
        float box_w = 27.0f;
        float box_h = 21.0f;

        al_draw_filled_rectangle(box_x, box_y, box_x + box_w, box_y + box_h, al_map_rgba_f(0.05f, 0.1f, 0.08f, 0.7f));
        al_draw_rectangle(box_x, box_y, box_x + box_w, box_y + box_h, al_map_rgba_f(0.3f, 0.7f, 0.5f, 0.6f), 1.0f);

        if (scanner_id_valido(elemento_foco_id) &&
            (tabela_periodica[elemento_foco_id].tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO ||
             elemento_foco_id == BOSS_ZERO_ELEMENTO_ID ||
             (anomalia != NULL && anomalia->sprites_normal[0] != NULL))) {
            DadosElemento elem_prev = tabela_periodica[elemento_foco_id];
            if (elemento_foco_id == BOSS_ZERO_ELEMENTO_ID) {
                ALLEGRO_BITMAP *spr_boss_prev = sprites ? sprites->sprite_boss : NULL;
                if (spr_boss_prev != NULL) {
                    float sw = (float)al_get_bitmap_width(spr_boss_prev);
                    float sh = (float)al_get_bitmap_height(spr_boss_prev);
                    float dw = sw * 0.5f;
                    float dh = sh * 0.5f;
                    float spr_x = box_x + (box_w - dw) / 2.0f;
                    float spr_y = box_y + (box_h - dh) / 2.0f;
                    ALLEGRO_COLOR cor_prev = (modo_scanner == SCANNER_ESCANEANDO)
                        ? al_map_rgba_f(0.0f, 0.0f, 0.0f, 1.0f)
                        : al_map_rgb(elem_prev.cor_r, elem_prev.cor_g, elem_prev.cor_b);
                    al_draw_tinted_scaled_bitmap(spr_boss_prev, cor_prev, 0.0f, 0.0f, sw, sh,
                                                 spr_x, spr_y, dw, dh, 0);
                } else if (modo_scanner != SCANNER_ESCANEANDO) {
                    al_use_transform(&trans_texto);
                    al_draw_text(fonte, cor_destaque, (box_x + (box_w / 2.0f)) * 2.0f,
                                 (box_y + 8.5f) * 2.0f, ALLEGRO_ALIGN_CENTRE, elem_prev.simbolo);
                    al_use_transform(&trans_ui);
                }
            } else if (elem_prev.tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) {
                float cx_pote = box_x + (box_w * 0.5f);
                float by_pote = box_y + box_h - 4.0f;
                if (modo_scanner == SCANNER_ESCANEANDO) {
                    al_draw_filled_rectangle(cx_pote - 6.0f, by_pote - 12.0f, cx_pote + 6.0f, by_pote, al_map_rgba_f(0.0f, 0.0f, 0.0f, 1.0f));
                } else {
                    float frac_sim = 1.0f - (fmodf((float)al_get_time(), 10.0f) / 10.0f);
                    desenhar_pote_radioativo_instavel(cx_pote, by_pote, 1.2f, &elem_prev, frac_sim, false);
                }
            } else {
                int estagio_prev = 0;
                if (elem_prev.ponto_fusao >= TEMP_INDETERMINADA_CSV) {
                    estagio_prev = 0;
                } else if (elem_prev.tipo_grupo_gameplay == GRUPO_GP_GAS || elem_prev.tipo_grupo_gameplay == GRUPO_GP_LIQUIDO || elem_prev.ponto_fusao <= 20.0f) {
                    estagio_prev = 4;
                }
                bool prev_derretido = (elem_prev.tipo_grupo_gameplay != GRUPO_GP_METAL_TERMO_FASE1) &&
                                      (elem_prev.ponto_fusao > 20.0f && elem_prev.ponto_fusao < TEMP_INDETERMINADA_CSV) &&
                                      (elem_prev.ponto_ebulicao > 20.0f && elem_prev.ponto_ebulicao < TEMP_INDETERMINADA_CSV) &&
                                      anomalia && (anomalia->temperatura >= elem_prev.ponto_fusao && anomalia->temperatura < elem_prev.ponto_ebulicao);
                ALLEGRO_BITMAP *spr = anomalia->sprites_normal[estagio_prev] ? anomalia->sprites_normal[estagio_prev] : anomalia->sprites_normal[0];
                if ((elem_prev.tipo_grupo_gameplay == GRUPO_GP_GAS || (estagio_prev == 4 && anomalia->estado_atual == GASOSO)) && sprites && sprites->sprite_gasoso_normal) {
                    spr = sprites->sprite_gasoso_normal;
                } else if (prev_derretido && sprites && sprites->sprite_golem_termossensivel_5) {
                    spr = sprites->sprite_golem_termossensivel_5;
                } else if (sprites && elem_prev.tipo_grupo_gameplay == GRUPO_GP_RADIOATIVO_FISSIL &&
                           sprites->sprite_radioativo_fissil) {
                    spr = sprites->sprite_radioativo_fissil;
                } else if (sprites && elem_prev.tipo_grupo_gameplay == GRUPO_GP_ESTRUTURAL_CONDUTOR &&
                           sprites->sprite_estrutural_condutor) {
                    spr = sprites->sprite_estrutural_condutor;
                } else if (sprites && elem_prev.tipo_grupo_gameplay == GRUPO_GP_MAGNETICO &&
                           sprites->sprite_magnetico) {
                    spr = sprites->sprite_magnetico;
                } else if (sprites && elem_prev.tipo_grupo_gameplay == GRUPO_GP_METAL_BAIXA_FUSAO &&
                           sprites->sprite_metal_baixa_fusao) {
                    spr = sprites->sprite_metal_baixa_fusao;
                } else if (sprites && elem_prev.tipo_grupo_gameplay == GRUPO_GP_REATIVO_AGUA &&
                           sprites->sprite_reativo_agua) {
                    spr = sprites->sprite_reativo_agua;
                } else if (sprites && elem_prev.tipo_grupo_gameplay == GRUPO_GP_REFRATARIO_BLINDADO &&
                           sprites->sprite_refratario_blindado) {
                    spr = sprites->sprite_refratario_blindado;
                }
                const float offsets_olho_y[5] = { 11.0f, 13.0f, 15.0f, 18.0f, 22.0f };
                float sw = (float)al_get_bitmap_width(spr);
                float sh = (float)al_get_bitmap_height(spr);
                float dw = sw * 0.5f;
                float dh = sh * 0.5f;
                float spr_x = box_x + (box_w - dw) / 2.0f;
                float spr_y = box_y + (box_h - dh) / 2.0f;

                bool inv_prev = (elem_prev.tipo_grupo_gameplay == GRUPO_GP_MAGNETICO && !(anomalia && anomalia->ima_normalizado));
                int flag_prev = inv_prev ? ALLEGRO_FLIP_VERTICAL : 0;
                if (modo_scanner == SCANNER_ESCANEANDO) {
                    // Silhueta totalmente preta durante o escaneamento
                    al_draw_tinted_scaled_bitmap(spr, al_map_rgba_f(0.0f, 0.0f, 0.0f, 1.0f), 0.0f, 0.0f, sw, sh, spr_x, spr_y, dw, dh, flag_prev);
                } else {
                    // Sprite com o tint RGB real do elemento ap��s o escaneamento
                    ALLEGRO_COLOR cor_prev = al_map_rgb(elem_prev.cor_r, elem_prev.cor_g, elem_prev.cor_b);
                    al_draw_tinted_scaled_bitmap(spr, cor_prev, 0.0f, 0.0f, sw, sh, spr_x, spr_y, dw, dh, flag_prev);
                    if (anomalia->sprite_olho != NULL) {
                        float ow = (float)al_get_bitmap_width(anomalia->sprite_olho);
                        float oh = (float)al_get_bitmap_height(anomalia->sprite_olho);
                        float oy_off = offsets_olho_y[estagio_prev] * 0.5f;
                        float oy = (flag_prev & ALLEGRO_FLIP_VERTICAL) ? (spr_y + dh - oy_off - oh * 0.5f) : (spr_y + oy_off);
                        al_draw_tinted_scaled_bitmap(anomalia->sprite_olho, cor_prev, 0.0f, 0.0f, ow, oh, spr_x + (17.0f * 0.5f), oy, ow * 0.5f, oh * 0.5f, flag_prev);
                        al_draw_tinted_scaled_bitmap(anomalia->sprite_olho, cor_prev, 0.0f, 0.0f, ow, oh, spr_x + (25.0f * 0.5f), oy, ow * 0.5f, oh * 0.5f, flag_prev);
                    }
                }
            }
        } else {
            if (modo_scanner == SCANNER_ESCANEANDO) {
                al_draw_filled_rectangle(box_x + 4.0f, box_y + 3.0f, box_x + box_w - 4.0f, box_y + box_h - 3.0f, al_map_rgba_f(0.0f, 0.0f, 0.0f, 1.0f));
            } else {
                al_draw_filled_rectangle(box_x + 4.0f, box_y + 3.0f, box_x + box_w - 4.0f, box_y + box_h - 3.0f, al_map_rgba_f(0.2f, 0.5f, 0.35f, 0.8f));
                if (scanner_id_valido(elemento_foco_id)) {
                    al_use_transform(&trans_texto);
                    al_draw_text(fonte, al_map_rgba_f(1.0f, 1.0f, 1.0f, 0.9f), (box_x + (box_w / 2.0f)) * 2.0f, (box_y + 8.5f) * 2.0f, ALLEGRO_ALIGN_CENTRE, tabela_periodica[elemento_foco_id].simbolo);
                    al_use_transform(&trans_ui);
                }
            }
        }

        // Informações no topo ao lado do preview
        float info_x = box_x + box_w + 5.0f;
        float info_y = box_y + 2.0f;

        if (modo_scanner == SCANNER_ESCANEANDO) {
            al_use_transform(&trans_texto);
            al_draw_text(fonte, cor_destaque, info_x * 2.0f, info_y * 2.0f, 0, "Alvo: Anomalia");
            al_draw_textf(fonte, cor_texto, info_x * 2.0f, (info_y + 6.0f) * 2.0f, 0, "Timer: %.1fs", tempo_scan);
            al_use_transform(&trans_ui);

            float prog = (1.0f - (tempo_scan / 3.0f));
            if (prog < 0.0f) prog = 0.0f;
            if (prog > 1.0f) prog = 1.0f;
            al_draw_rectangle(info_x, info_y + 12.5f, info_x + 50.0f, info_y + 16.5f, al_map_rgba_f(0.3f, 0.8f, 0.5f, 0.6f), 1.0f);
            al_draw_filled_rectangle(info_x + 0.5f, info_y + 13.0f, info_x + 0.5f + (prog * 49.0f), info_y + 16.0f, cor_destaque);
        } else {
            if (scanner_id_valido(elemento_foco_id)) {
                al_use_transform(&trans_texto);
                al_draw_textf(fonte, cor_destaque, info_x * 2.0f, (box_y + 8.5f) * 2.0f, 0, "%s (%s)", tabela_periodica[elemento_foco_id].nome, tabela_periodica[elemento_foco_id].simbolo);
                al_use_transform(&trans_ui);
            }
        }

        // Linha divisória da ficha técnica
        al_draw_line(
            SCANNER_PAINEL_X + 4.0f, SCANNER_PAINEL_Y + 38.0f,
            SCANNER_PAINEL_X + SCANNER_PAINEL_W - 4.0f, SCANNER_PAINEL_Y + 38.0f,
            al_map_rgba_f(0.3f, 0.8f, 0.5f, 0.35f), 1.0f
        );

        // Ficha técnica (fonte reduzida em 50% e espaçamento vertical ajustado)
        float tx = (SCANNER_PAINEL_X + 6.0f) * 2.0f;
        float ty = (SCANNER_PAINEL_Y + 40.5f) * 2.0f;
        float lh = 17.0f; // 8.5f de espaçamento vertical no espaço do painel

        al_use_transform(&trans_texto);
        if (modo_scanner == SCANNER_ESCANEANDO) {
            al_draw_text(fonte, cor_texto, tx, ty + (0.0f * lh), 0, "No Atomico:   ???");
            al_draw_text(fonte, cor_texto, tx, ty + (1.0f * lh), 0, "Simbolo:      ???");
            al_draw_text(fonte, cor_texto, tx, ty + (2.0f * lh), 0, "Nome:         ???");
            al_draw_text(fonte, cor_texto, tx, ty + (3.0f * lh), 0, "Categoria:    ???");
            al_draw_text(fonte, cor_texto, tx, ty + (4.0f * lh), 0, "Magnetico:    ???");
            al_draw_text(fonte, cor_texto, tx, ty + (5.0f * lh), 0, "Radioativo:   ???");
            al_draw_text(fonte, cor_texto, tx, ty + (6.0f * lh), 0, "P. Fusao:     ???");
            al_draw_text(fonte, cor_texto, tx, ty + (7.0f * lh), 0, "P. Ebulicao:  ???");
            al_draw_text(fonte, cor_texto, tx, ty + (8.0f * lh), 0, "Reacao Agua:  ???");
        } else {
            if (scanner_id_valido(elemento_foco_id)) {
                DadosElemento elem = tabela_periodica[elemento_foco_id];
                al_draw_textf(fonte, cor_texto, tx, ty + (0.0f * lh), 0, "No Atomico:   %d", elem.numero_atomico);
                al_draw_textf(fonte, cor_texto, tx, ty + (1.0f * lh), 0, "Simbolo:      %s", elem.simbolo);
                al_draw_textf(fonte, cor_texto, tx, ty + (2.0f * lh), 0, "Nome:         %s", elem.nome);
                al_draw_textf(fonte, cor_texto, tx, ty + (3.0f * lh), 0, "Categoria:    %s", elem.categoria);
                al_draw_textf(fonte, cor_texto, tx, ty + (4.0f * lh), 0, "Magnetico:    %s", elem.magnetico ? "Sim" : "Nao");
                al_draw_textf(fonte, cor_texto, tx, ty + (5.0f * lh), 0, "Radioativo:   %s", elem.radioativo ? "Sim" : "Nao");
                if (elem.ponto_fusao >= TEMP_INDETERMINADA_CSV) {
                    al_draw_text(fonte, cor_texto, tx, ty + (6.0f * lh), 0, "P. Fusao:     Indeterminado");
                } else {
                    al_draw_textf(fonte, cor_texto, tx, ty + (6.0f * lh), 0, "P. Fusao:     %.1f C", elem.ponto_fusao);
                }
                if (elem.ponto_ebulicao >= TEMP_INDETERMINADA_CSV) {
                    al_draw_text(fonte, cor_texto, tx, ty + (7.0f * lh), 0, "P. Ebulicao:  Indeterminado");
                } else {
                    al_draw_textf(fonte, cor_texto, tx, ty + (7.0f * lh), 0, "P. Ebulicao:  %.1f C", elem.ponto_ebulicao);
                }
                al_draw_textf(fonte, cor_texto, tx, ty + (8.0f * lh), 0, "Reacao Agua:  %s", elem.reacao_agua);
                if (elemento_foco_id == BOSS_ZERO_ELEMENTO_ID &&
                    anomalia != NULL && anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO) {
                    al_draw_textf(fonte, cor_destaque, tx, ty + (9.0f * lh), 0,
                                  "Temperatura:  %.0f C", anomalia->temperatura);
                }
            }
        }
        al_use_transform(&trans_ui);
    } else if (modo_scanner == SCANNER_MENU) {
        // Cabeçalho do Menu de Elementos Descobertos
        al_use_transform(&trans_texto);
        al_draw_text(fonte, cor_destaque, (SCANNER_PAINEL_X + 58.0f) * 2.0f, (SCANNER_PAINEL_Y + 5.0f) * 2.0f, ALLEGRO_ALIGN_CENTRE, "Anomalias escaneadas");
        al_draw_text(fonte, cor_texto, (SCANNER_PAINEL_X + 5.0f) * 2.0f, (SCANNER_PAINEL_Y + 14.0f) * 2.0f, 0, "Inimigos Catalogados:");
        al_use_transform(&trans_ui);

        // Linha divisória
        al_draw_line(
            SCANNER_PAINEL_X + 4.0f, SCANNER_PAINEL_Y + 20.0f,
            SCANNER_PAINEL_X + SCANNER_PAINEL_W - 4.0f, SCANNER_PAINEL_Y + 20.0f,
            al_map_rgba_f(0.3f, 0.8f, 0.5f, 0.35f), 1.0f
        );

        // Lista vertical de elementos catalogados (apenas descobertos, empilhados sequencialmente)
        int indice_visivel = 0;
        for (int i = BOSS_ZERO_ELEMENTO_ID; i <= MAX_ELEMENTOS; i++) {
            if (!scanner_id_valido(i) || !elemento_descoberto || elemento_descoberto[i] != true) {
                continue;
            }

            float item_x = SCANNER_MENU_ITEM_X;
            float item_y = SCANNER_MENU_LIST_Y + ((float)indice_visivel * (SCANNER_MENU_ITEM_H + SCANNER_MENU_ITEM_GAP));
            float item_w = SCANNER_MENU_ITEM_W;
            float item_h = SCANNER_MENU_ITEM_H;
            indice_visivel++;

            if ((item_y + item_h) > (SCANNER_PAINEL_Y + SCANNER_PAINEL_H - 2.0f)) {
                break;
            }

            // Item descoberto
            al_draw_filled_rounded_rectangle(item_x, item_y, item_x + item_w, item_y + item_h, 2.0f, 2.0f, al_map_rgba_f(0.08f, 0.22f, 0.14f, 0.7f));
            al_draw_rounded_rectangle(item_x, item_y, item_x + item_w, item_y + item_h, 2.0f, 2.0f, al_map_rgba_f(0.3f, 0.8f, 0.5f, 0.75f), 1.0f);

            // Miniatura
            if (tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) {
                float frac_sim = 1.0f - (fmodf((float)al_get_time(), 10.0f) / 10.0f);
                desenhar_pote_radioativo_instavel(item_x + 8.5f, item_y + 12.5f, 1.0f, &tabela_periodica[i], frac_sim, false);
            } else if (anomalia && anomalia->sprites_normal[0] != NULL) {
                int estagio_thumb = 0;
                if (tabela_periodica[i].ponto_fusao >= TEMP_INDETERMINADA_CSV) {
                    estagio_thumb = 0;
                } else if (tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_GAS || tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_LIQUIDO || tabela_periodica[i].ponto_fusao <= 20.0f) {
                    estagio_thumb = 4;
                }
                ALLEGRO_BITMAP *spr_thumb = anomalia->sprites_normal[estagio_thumb] ? anomalia->sprites_normal[estagio_thumb] : anomalia->sprites_normal[0];
                if (tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_GAS && sprites && sprites->sprite_gasoso_normal) {
                    spr_thumb = sprites->sprite_gasoso_normal;
                } else if (sprites && tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_RADIOATIVO_FISSIL &&
                           sprites->sprite_radioativo_fissil) {
                    spr_thumb = sprites->sprite_radioativo_fissil;
                } else if (sprites && tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_ESTRUTURAL_CONDUTOR &&
                           sprites->sprite_estrutural_condutor) {
                    spr_thumb = sprites->sprite_estrutural_condutor;
                } else if (sprites && tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_MAGNETICO &&
                           sprites->sprite_magnetico) {
                    spr_thumb = sprites->sprite_magnetico;
                } else if (sprites && tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_METAL_BAIXA_FUSAO &&
                           sprites->sprite_metal_baixa_fusao) {
                    spr_thumb = sprites->sprite_metal_baixa_fusao;
                } else if (sprites && tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_REATIVO_AGUA &&
                           sprites->sprite_reativo_agua) {
                    spr_thumb = sprites->sprite_reativo_agua;
                } else if (sprites && tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_REFRATARIO_BLINDADO &&
                           sprites->sprite_refratario_blindado) {
                    spr_thumb = sprites->sprite_refratario_blindado;
                }
                const float offsets_olho_y[5] = { 11.0f, 13.0f, 15.0f, 18.0f, 22.0f };
                ALLEGRO_COLOR cor_thumb = al_map_rgb(tabela_periodica[i].cor_r, tabela_periodica[i].cor_g, tabela_periodica[i].cor_b);
                float tx0 = item_x + 2.0f;
                float ty0 = item_y + 2.5f;
                float sx = 13.0f / 40.0f;
                float sy = 10.0f / 30.0f;
                int flag_thumb = (tabela_periodica[i].tipo_grupo_gameplay == GRUPO_GP_MAGNETICO) ? ALLEGRO_FLIP_VERTICAL : 0;
                al_draw_tinted_scaled_bitmap(spr_thumb, cor_thumb, 0, 0, 40, 30, tx0, ty0, 13.0f, 10.0f, flag_thumb);
                if (anomalia->sprite_olho != NULL) {
                    float ow = (float)al_get_bitmap_width(anomalia->sprite_olho);
                    float oh = (float)al_get_bitmap_height(anomalia->sprite_olho);
                    float oy_off = offsets_olho_y[estagio_thumb] * sy;
                    float oy = (flag_thumb & ALLEGRO_FLIP_VERTICAL) ? (ty0 + 10.0f - oy_off - oh * sy) : (ty0 + oy_off);
                    al_draw_tinted_scaled_bitmap(anomalia->sprite_olho, cor_thumb, 0.0f, 0.0f, ow, oh, tx0 + (17.0f * sx), oy, ow * sx, oh * sy, flag_thumb);
                    al_draw_tinted_scaled_bitmap(anomalia->sprite_olho, cor_thumb, 0.0f, 0.0f, ow, oh, tx0 + (25.0f * sx), oy, ow * sx, oh * sy, flag_thumb);
                }
            } else {
                al_use_transform(&trans_texto);
                al_draw_text(fonte, cor_destaque, (item_x + 9.0f) * 2.0f, (item_y + 5.5f) * 2.0f, ALLEGRO_ALIGN_CENTRE, tabela_periodica[i].simbolo);
                al_use_transform(&trans_ui);
            }

            al_use_transform(&trans_texto);
            al_draw_textf(fonte, cor_texto, (item_x + 18.0f) * 2.0f, (item_y + 2.5f) * 2.0f, 0, "%s (%s)", tabela_periodica[i].nome, tabela_periodica[i].simbolo);
            al_draw_textf(fonte, al_map_rgba_f(0.6f, 0.9f, 0.7f, 0.65f), (item_x + 18.0f) * 2.0f, (item_y + 8.5f) * 2.0f, 0, "Z=%d | %s", i, tabela_periodica[i].categoria);
            al_draw_text(fonte, cor_destaque, (item_x + item_w - 3.0f) * 2.0f, (item_y + 5.5f) * 2.0f, ALLEGRO_ALIGN_RIGHT, "[VER]");
            al_use_transform(&trans_ui);
        }
    }

    restaurar_estado_desenho(&estado);
}

static void desenhar_aura_item(ALLEGRO_BITMAP *aura, float centro_x, float base_y) {
    if (!aura) return;
    float aw = (float)al_get_bitmap_width(aura);
    float ah = (float)al_get_bitmap_height(aura);
    al_draw_bitmap(aura, centro_x - (aw / 2.0f), base_y - ah, 0);
}

static void desenhar_aura_item_largura(ALLEGRO_BITMAP *aura, float centro_x, float base_y, float largura_alvo) {
    if (!aura) return;
    float aw = (float)al_get_bitmap_width(aura);
    float ah = (float)al_get_bitmap_height(aura);
    if (aw <= 0.0f || ah <= 0.0f) return;
    float largura = largura_alvo + 2.0f;
    if (largura < 1.0f) largura = 1.0f;
    float escala = largura / aw;
    float altura = ah * escala;
    al_draw_scaled_bitmap(aura, 0, 0, (int)aw, (int)ah,
                          centro_x - (largura / 2.0f), base_y - altura,
                          largura, altura, 0);
}

static void desenhar_pote_radioativo_instavel(float cx, float base_y, float escala,
                                              const DadosElemento *elem, float frac_vida, bool morto) {
    (void)frac_vida;
    (void)morto;

    EstadoDesenho estado;
    salvar_estado_desenho(&estado);
    usar_blender_padrao();

    unsigned char cr = elem ? (unsigned char)elem->cor_r : 90;
    unsigned char cg = elem ? (unsigned char)elem->cor_g : 255;
    unsigned char cb = elem ? (unsigned char)elem->cor_b : 120;
    ALLEGRO_COLOR cor_elem = al_map_rgb(cr, cg, cb);

    float dw = DEPOSITO_CAPSULA_W * escala;
    float dh = DEPOSITO_CAPSULA_H * escala;
    float x0 = cx - (dw * 0.5f);
    float y0 = base_y - dh;

    if (g_sprite_capsula_nuclear != NULL) {
        float sw = (float)al_get_bitmap_width(g_sprite_capsula_nuclear);
        float sh = (float)al_get_bitmap_height(g_sprite_capsula_nuclear);
        dw = sw * escala;
        dh = sh * escala;
        x0 = cx - (dw * 0.5f);
        y0 = base_y - dh;

        // Quadrado/retângulo na cor RGB do elemento sorteado desenhado ATRÁS do centro vazado da sprite
        float margem_x = 2.0f * escala;
        float margem_y = 2.0f * escala;
        al_draw_filled_rectangle(x0 + margem_x, y0 + margem_y,
                                 x0 + dw - margem_x, y0 + dh - margem_y,
                                 cor_elem);

        al_draw_scaled_bitmap(g_sprite_capsula_nuclear,
                              0.0f, 0.0f, sw, sh,
                              x0, y0, dw, dh, 0);
    } else {
        // Fallback seguro caso Instavel_Decaimento_Nuclear.png não esteja presente em disco
        al_draw_filled_rectangle(x0, y0, x0 + dw, y0 + dh, al_map_rgb(255, 246, 0));
        al_draw_rectangle(x0, y0, x0 + dw, y0 + dh, al_map_rgb(136, 131, 0), 1.0f);
        al_draw_filled_rectangle(x0 + 2.0f * escala, y0 + 2.0f * escala,
                                 x0 + dw - 2.0f * escala, y0 + dh - 2.0f * escala,
                                 al_map_rgb(0, 0, 0));
        al_draw_filled_rectangle(x0 + 3.0f * escala, y0 + 3.0f * escala,
                                 x0 + dw - 3.0f * escala, y0 + dh - 3.0f * escala,
                                 cor_elem);
    }

    restaurar_estado_desenho(&estado);
}

static int quebrar_texto_balao_fala(ALLEGRO_FONT *fonte, const char *texto,
                                    float escala_fonte, float largura_max_ui,
                                    char linhas[][96], int max_linhas) {
    if (!texto || texto[0] == '\0' || max_linhas <= 0) return 0;
    if (escala_fonte <= 0.05f) escala_fonte = 0.5f;
    if (largura_max_ui <= 16.0f) largura_max_ui = 64.0f;

    char copia[512];
    strncpy(copia, texto, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    int num_linhas = 0;
    char linha_atual[96];
    linha_atual[0] = '\0';

    char *cursor = copia;
    while (*cursor != '\0') {
        while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n') {
            cursor++;
        }
        if (*cursor == '\0') break;

        char palavra[96];
        int pw = 0;
        while (*cursor != '\0' && *cursor != ' ' && *cursor != '\t' && *cursor != '\n') {
            if (pw < (int)sizeof(palavra) - 1) {
                palavra[pw++] = *cursor;
            }
            cursor++;
        }
        palavra[pw] = '\0';

        if (linha_atual[0] == '\0') {
            strncpy(linha_atual, palavra, sizeof(linha_atual) - 1);
            linha_atual[sizeof(linha_atual) - 1] = '\0';
        } else {
            char candidata[256];
            snprintf(candidata, sizeof(candidata), "%s %s", linha_atual, palavra);
            float larg_cand = fonte ? ((float)al_get_text_width(fonte, candidata) * escala_fonte)
                                    : ((float)strlen(candidata) * 8.0f * escala_fonte);

            if (larg_cand <= largura_max_ui || num_linhas >= max_linhas - 1) {
                strncpy(linha_atual, candidata, sizeof(linha_atual) - 1);
                linha_atual[sizeof(linha_atual) - 1] = '\0';
            } else {
                strncpy(linhas[num_linhas], linha_atual, 95);
                linhas[num_linhas][95] = '\0';
                num_linhas++;
                strncpy(linha_atual, palavra, sizeof(linha_atual) - 1);
                linha_atual[sizeof(linha_atual) - 1] = '\0';
            }
        }
    }

    if (linha_atual[0] != '\0' && num_linhas < max_linhas) {
        strncpy(linhas[num_linhas], linha_atual, 95);
        linhas[num_linhas][95] = '\0';
        num_linhas++;
    }

    if (num_linhas == 0) {
        strncpy(linhas[0], texto, 95);
        linhas[0][95] = '\0';
        num_linhas = 1;
    }

    return num_linhas;
}

static void desenhar_caixa_fala_faxineiro(int sala_atual, const char *texto_fala,
                                          const Jogador *faxineiro, const Inimigo *anomalia,
                                          float cam_x, float cam_y, float view_w, float view_h,
                                          ALLEGRO_FONT *fonte) {
    (void)anomalia;
    if (!fonte || !faxineiro || !texto_fala || texto_fala[0] == '\0') return;
    if (view_w <= 0.0f || view_h <= 0.0f) return;

    float escala_fonte = BALAO_FALA_ESCALA_FONTE;
    if (escala_fonte <= 0.05f) escala_fonte = 0.5f;
    float largura_max_texto = BALAO_FALA_LARGURA_MAX_TEXTO;
    if (largura_max_texto <= 16.0f) largura_max_texto = 64.0f;

    float esc_ui_x = (float)LARGURA_MAPA / view_w;
    float esc_ui_y = (float)ALTURA_MAPA / view_h;

    float p_left_w = faxineiro->x - (faxineiro->body_w * 0.5f);
    float p_right_w = faxineiro->x + (faxineiro->body_w * 0.5f);
    float p_bottom_w = faxineiro->y + (faxineiro->h * 0.5f);
    float p_top_w = p_bottom_w - faxineiro->body_h;

    float ui_p_left = (p_left_w - cam_x) * esc_ui_x;
    float ui_p_right = (p_right_w - cam_x) * esc_ui_x;
    float ui_p_top = (p_top_w - cam_y) * esc_ui_y;
    float ui_p_bottom = (p_bottom_w - cam_y) * esc_ui_y;
    float ui_p_cx = (ui_p_left + ui_p_right) * 0.5f;

    char linhas[BALAO_FALA_MAX_LINHAS][96];
    int num_linhas = quebrar_texto_balao_fala(fonte, texto_fala, escala_fonte,
                                              largura_max_texto, linhas, BALAO_FALA_MAX_LINHAS);

    float max_linha_w = 0.0f;
    for (int i = 0; i < num_linhas; i++) {
        float lw = (float)al_get_text_width(fonte, linhas[i]) * escala_fonte;
        if (lw > max_linha_w) max_linha_w = lw;
    }

    float altura_linha = (float)al_get_font_line_height(fonte) * escala_fonte;
    if (altura_linha <= 0.0f) altura_linha = 8.0f * escala_fonte;
    float espaco_linha = BALAO_FALA_ESPACO_LINHA;
    float texto_h = ((float)num_linhas * altura_linha) + ((float)(num_linhas - 1) * espaco_linha);

    float pad_x = BALAO_FALA_PAD_X;
    float pad_y = BALAO_FALA_PAD_Y;
    float box_w = max_linha_w + (pad_x * 2.0f);
    float box_h = texto_h + (pad_y * 2.0f);
    float gap_x = 5.0f;
    float gap_y = 5.0f;
    float margem = 4.0f;

    bool eh_escadaria = (sala_atual == 18 || (sala_atual >= 26 && sala_atual <= 30));
    bool bloqueado_topo_escada = (eh_escadaria && ui_p_top < 75.0f);

    // Prioridade 1: centralizado horizontalmente acima da cabeça do faxineiro
    float cand_x = ui_p_cx - (box_w * 0.5f);
    float cand_y = ui_p_top - gap_y - box_h;

    bool corta_topo = (cand_y < margem) || bloqueado_topo_escada;
    bool corta_laterais = (cand_x < margem) || ((cand_x + box_w) > ((float)LARGURA_MAPA - margem));

    float box_x = cand_x;
    float box_y = cand_y;

    if (corta_topo || corta_laterais) {
        // Prioridade 2: joga para a direita do jogador (se couber na tela sem cortar à direita)
        float dir_x = ui_p_right + gap_x;
        float lateral_y = ui_p_top + ((ui_p_bottom - ui_p_top) * 0.35f) - (box_h * 0.5f);

        if ((dir_x + box_w) <= ((float)LARGURA_MAPA - margem)) {
            box_x = dir_x;
            box_y = lateral_y;
        } else {
            // Prioridade 3: se cortar à direita (ou não couber à direita), joga para a esquerda do jogador
            box_x = ui_p_left - gap_x - box_w;
            box_y = lateral_y;
        }
    }

    // Clamp seguro nas bordas da tela para nunca ficar fora
    if (box_x < margem) box_x = margem;
    if (box_x + box_w > (float)LARGURA_MAPA - margem) box_x = (float)LARGURA_MAPA - margem - box_w;
    if (box_y < margem) box_y = margem;
    if (box_y + box_h > (float)ALTURA_MAPA - margem) box_y = (float)ALTURA_MAPA - margem - box_h;

    // Visual da caixa de fala: fundo #000000, borda #55b4a6, texto #91dbd2
    al_draw_filled_rectangle(box_x, box_y, box_x + box_w, box_y + box_h, al_map_rgb(0x00, 0x00, 0x00));
    al_draw_rectangle(box_x, box_y, box_x + box_w, box_y + box_h, al_map_rgb(0x55, 0xB4, 0xA6), 1.0f);

    ALLEGRO_TRANSFORM trans_ui;
    al_copy_transform(&trans_ui, al_get_current_transform());

    ALLEGRO_TRANSFORM trans_texto;
    al_identity_transform(&trans_texto);
    al_scale_transform(&trans_texto, escala_fonte, escala_fonte);
    al_compose_transform(&trans_texto, &trans_ui);
    al_use_transform(&trans_texto);

    float centro_x_esc = (box_x + (box_w * 0.5f)) / escala_fonte;
    for (int i = 0; i < num_linhas; i++) {
        float linha_y_ui = box_y + pad_y + ((float)i * (altura_linha + espaco_linha));
        al_draw_text(fonte, al_map_rgb(0x91, 0xDB, 0xD2),
                     centro_x_esc, linha_y_ui / escala_fonte,
                     ALLEGRO_ALIGN_CENTRE, linhas[i]);
    }

    al_use_transform(&trans_ui);
}

static void desenhar_prompt_zoom_contextual(const char *texto_prompt, float alvo_mundo_x, float alvo_topo_mundo_y,
                                            float cam_x, float cam_y, float view_w, float view_h,
                                            ALLEGRO_FONT *fonte) {
    if (!fonte || !texto_prompt || texto_prompt[0] == '\0') return;
    if (view_w <= 0.0f || view_h <= 0.0f) return;

    float esc_ui_x = (float)LARGURA_MAPA / view_w;
    float esc_ui_y = (float)ALTURA_MAPA / view_h;

    float ui_x = (alvo_mundo_x - cam_x) * esc_ui_x;
    float ui_y = (alvo_topo_mundo_y - cam_y) * esc_ui_y - 16.0f;

    float tw = (float)al_get_text_width(fonte, texto_prompt);
    float th = (float)al_get_font_line_height(fonte);
    float meia_w = (tw * 0.5f) + 6.0f;
    float margem = 4.0f;

    if (ui_x - meia_w < margem) ui_x = margem + meia_w;
    if (ui_x + meia_w > (float)LARGURA_MAPA - margem) ui_x = (float)LARGURA_MAPA - margem - meia_w;
    if (ui_y < margem + 3.0f) ui_y = margem + 3.0f;
    if (ui_y + th + 3.0f > (float)ALTURA_MAPA - margem) ui_y = (float)ALTURA_MAPA - margem - th - 3.0f;

    al_draw_text(fonte, al_map_rgb(255, 255, 255), ui_x, ui_y, ALLEGRO_ALIGN_CENTRE, texto_prompt);
}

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
                    bool mostrar_hitbox, bool ocultar_jogador, ALLEGRO_FONT *fonte, float largura_camera, float altura_camera) {

    if (sprites && sprites->sprite_capsula_nuclear != NULL) {
        g_sprite_capsula_nuclear = sprites->sprite_capsula_nuclear;
    }

    float cam_x = 0.0f;
    float cam_y = 0.0f;
    float view_w = largura_camera;
    float view_h = altura_camera;

    bool zoom_inimigo = ((modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN ||
                          modo_contexto == CONTEXTO_SCAN_ZOOM ||
                          alvo_zoom_contexto == ZOOM_ALVO_INIMIGO) &&
                         anomalia && anomalia->ativo && anomalia->sala_origem == sala_atual);
    bool zoom_ima = ((modo_contexto == CONTEXTO_IMA_ZOOM ||
                      alvo_zoom_contexto == ZOOM_ALVO_JOGADOR) &&
                     faxineiro != NULL);

    if (progresso_zoom_contexto > 0.0001f && (zoom_inimigo || zoom_ima)) {
        float t_zoom = progresso_zoom_contexto;
        if (t_zoom < 0.0f) t_zoom = 0.0f;
        if (t_zoom > 1.0f) t_zoom = 1.0f;
        float s_zoom = t_zoom * t_zoom * (3.0f - (2.0f * t_zoom));

        float alvo_x = largura_camera * 0.5f;
        float alvo_y = altura_camera * 0.5f;
        if (modo_contexto == CONTEXTO_IMA_ZOOM ||
            (alvo_zoom_contexto == ZOOM_ALVO_JOGADOR &&
             modo_contexto != CONTEXTO_SALA1_ZOOM_SCAN &&
             modo_contexto != CONTEXTO_SCAN_ZOOM)) {
            if (faxineiro) {
                alvo_x = faxineiro->x;
                alvo_y = (faxineiro->y + (faxineiro->h * 0.5f)) - (faxineiro->body_h * 0.5f);
            }
        } else if (zoom_inimigo) {
            alvo_x = anomalia->x;
            alvo_y = anomalia->y;
        }

        float view_w_fim = largura_camera / CONTEXTO_ZOOM_FATOR;
        float view_h_fim = altura_camera / CONTEXTO_ZOOM_FATOR;
        float cam_x_fim = alvo_x - (view_w_fim * 0.5f);
        float cam_y_fim = alvo_y - (view_h_fim * 0.5f);
        if (cam_x_fim < 0.0f) cam_x_fim = 0.0f;
        if (cam_y_fim < 0.0f) cam_y_fim = 0.0f;
        if (cam_x_fim + view_w_fim > largura_camera) cam_x_fim = largura_camera - view_w_fim;
        if (cam_y_fim + view_h_fim > altura_camera) cam_y_fim = altura_camera - view_h_fim;

        float centro_ini_x = largura_camera * 0.5f;
        float centro_ini_y = altura_camera * 0.5f;
        float centro_fim_x = cam_x_fim + (view_w_fim * 0.5f);
        float centro_fim_y = cam_y_fim + (view_h_fim * 0.5f);

        float zoom_atual = 1.0f + ((CONTEXTO_ZOOM_FATOR - 1.0f) * s_zoom);
        view_w = largura_camera / zoom_atual;
        view_h = altura_camera / zoom_atual;

        float centro_x = centro_ini_x + ((centro_fim_x - centro_ini_x) * s_zoom);
        float centro_y = centro_ini_y + ((centro_fim_y - centro_ini_y) * s_zoom);
        cam_x = centro_x - (view_w * 0.5f);
        cam_y = centro_y - (view_h * 0.5f);
    }

    if (cam_x < 0.0f) cam_x = 0.0f;
    if (cam_y < 0.0f) cam_y = 0.0f;
    if (cam_x + view_w > largura_camera) cam_x = largura_camera - view_w;
    if (cam_y + view_h > altura_camera) cam_y = altura_camera - view_h;

    ALLEGRO_TRANSFORM camera_mundo;
    al_identity_transform(&camera_mundo);
    al_translate_transform(&camera_mundo, -cam_x, -cam_y);
    al_scale_transform(&camera_mundo, (float)LARGURA_JANELA / view_w, (float)ALTURA_JANELA / view_h);
    al_use_transform(&camera_mundo);

    bool eh_escadaria = (sala_atual >= 26 && sala_atual <= 30);
    bool eh_hub = sala_eh_hub(sala_atual);
    al_draw_filled_rectangle(0.0f, 0.0f, largura_camera, altura_camera, al_map_rgb(30, 30, 30));

    if (eh_escadaria) {
        if (sprites->bg_escadaria != NULL) {
            float sw = al_get_bitmap_width(sprites->bg_escadaria);
            float sh = al_get_bitmap_height(sprites->bg_escadaria);
            al_draw_scaled_bitmap(sprites->bg_escadaria, 0.0f, 0.0f, sw, sh, 0.0f, 0.0f, largura_camera, altura_camera, 0);
        }
    } else {
        ALLEGRO_BITMAP *bg_ativo = (sala_atual >= 0 && sala_atual < MAX_SALAS) ? sprites->backgrounds[sala_atual] : NULL;
        if (!bg_ativo && eh_hub) {
            bg_ativo = sprites->bg_hub ? sprites->bg_hub : sprites->backgrounds[2];
        }
        if (bg_ativo != NULL) {
            float sw = al_get_bitmap_width(bg_ativo);
            float sh = al_get_bitmap_height(bg_ativo);
            al_draw_scaled_bitmap(bg_ativo, 0.0f, 0.0f, sw, sh, 0.0f, 0.0f, largura_camera, altura_camera, 0);
        }
    }

    if (eh_escadaria && fonte) {
        int andar_atual = sala_atual - 25;
        float porta_x = 416.0f;
        float porta_y = 84.0f;
        for (int p = 0; p < total_portas; p++) {
            if (portas[p].sala_origem == sala_atual && portas[p].tipo != 2) {
                porta_x = portas[p].x;
                porta_y = portas[p].y;
                break;
            }
        }

        float texto_x = porta_x - 90.0f;
        float texto_y = porta_y + 22.0f;
        float escala_texto = 3.5f;

        ALLEGRO_TRANSFORM transform_anterior = *al_get_current_transform();
        ALLEGRO_TRANSFORM transform_texto;
        al_build_transform(&transform_texto, texto_x, texto_y, escala_texto, escala_texto, 0.0f);
        al_compose_transform(&transform_texto, &transform_anterior);
        al_use_transform(&transform_texto);

        al_draw_textf(fonte, al_map_rgba(210, 220, 230, 190), 0.0f, 0.0f, ALLEGRO_ALIGN_CENTRE, "%02d", andar_atual);

        al_use_transform(&transform_anterior);
    }

    if (eh_hub) {
        int andar_hub = obter_andar_hub(sala_atual);
        float offset_x = HUB_MAPA_BLOCO_OFFSET_X;
        float offset_y = HUB_MAPA_BLOCO_OFFSET_Y;
        float bloco_x = HUB_MAPA_BLOCO_BASE_X + offset_x;
        float bloco_y = HUB_MAPA_BLOCO_BASE_Y + offset_y;

        float texto_x = bloco_x;
        float texto_y = bloco_y;
        float escala_texto = 3.5f;

        if (fonte && andar_hub > 0) {
            ALLEGRO_TRANSFORM transform_anterior = *al_get_current_transform();
            ALLEGRO_TRANSFORM transform_texto;
            al_build_transform(&transform_texto, texto_x, texto_y, escala_texto, escala_texto, 0.0f);
            al_compose_transform(&transform_texto, &transform_anterior);
            al_use_transform(&transform_texto);

            al_draw_textf(fonte, al_map_rgba(210, 220, 230, 190), 0.0f, 0.0f, ALLEGRO_ALIGN_CENTRE, "%02d", andar_hub);

            al_use_transform(&transform_anterior);
        }

        // Mini Mapa da Estação logo abaixo dos números dos andares no HUB (movendo-se junto com o bloco)
        float mini_mapa_top = bloco_y + HUB_MAPA_REL_MINI_MAPA_Y;
        if (sprites->sprite_mini_mapa != NULL) {
            float mw = (float)al_get_bitmap_width(sprites->sprite_mini_mapa);
            al_draw_bitmap(sprites->sprite_mini_mapa, texto_x - (mw * 0.5f), mini_mapa_top, 0);
        } else {
            float mx1 = texto_x - (MINI_MAPA_W * 0.5f);
            float my1 = mini_mapa_top;
            float mx2 = texto_x + (MINI_MAPA_W * 0.5f);
            float my2 = mini_mapa_top + MINI_MAPA_H;
            al_draw_filled_rectangle(mx1, my1, mx2, my2, al_map_rgb(18, 30, 42));
            al_draw_rectangle(mx1, my1, mx2, my2, al_map_rgb(90, 175, 215), 1.0f);
            al_draw_filled_rectangle(mx1 + 3.0f, my1 + 3.0f, mx2 - 3.0f, my1 + 6.0f, al_map_rgb(55, 130, 170));
            al_draw_filled_rectangle(mx1 + 3.0f, my1 + 8.0f, texto_x - 1.0f, my2 - 3.0f, al_map_rgb(45, 105, 140));
            al_draw_filled_rectangle(texto_x + 1.0f, my1 + 8.0f, mx2 - 3.0f, my2 - 3.0f, al_map_rgb(70, 165, 200));
        }

        if (fonte && fabsf(faxineiro->x - texto_x) <= MINI_MAPA_RAIO_PROMPT && !mapa_estacao_aberto) {
            al_draw_text(fonte, al_map_rgb(255, 255, 255), texto_x, mini_mapa_top - 11.0f, ALLEGRO_ALIGN_CENTRE, "[E]");
        }
    }

    // Elevador oculto visualmente (hitbox/lógica de colisão e interação permanecem ativas)
    (void)elevadores;
    (void)total_elevadores;

    ALLEGRO_COLOR cor_porta = al_map_rgb(40, 50, 60);
    for (int p = 0; p < total_portas; p++) {
        if (portas[p].sala_origem != sala_atual) continue;
        Porta porta = portas[p];
        if (porta.tipo == 2 ||
            porta.tipo == PORTA_TIPO_INVISIVEL_DEBUG ||
            porta.tipo == PORTA_TIPO_DEBUG_ATIVA) continue;

        ALLEGRO_BITMAP *sprite_atual = NULL;

        if (porta.tipo == 0) {
            sprite_atual = sprites->sprite_porta_fechada;
            if (porta.timer_animacao > 0 && porta.timer_animacao < 30) sprite_atual = sprites->sprite_porta_meio;
            else if (porta.timer_animacao >= 30) sprite_atual = sprites->sprite_porta_aberta;
        } else if (porta.tipo == 1) {
            sprite_atual = sprites->sprite_porta_exit_fechada;
            if (porta.timer_animacao > 0 && porta.timer_animacao < 30) sprite_atual = sprites->sprite_porta_exit_meio;
            else if (porta.timer_animacao >= 30) sprite_atual = sprites->sprite_porta_exit_aberta;
        }

        if (sprite_atual) {
            float sw = al_get_bitmap_width(sprite_atual); float sh = al_get_bitmap_height(sprite_atual);
            float draw_x = porta.x + (porta.w / 2.0) - (sw / 2.0);
            float draw_y = (porta.y + porta.h) - sh;
            al_draw_bitmap(sprite_atual, draw_x, draw_y, 0);
        } else {
            al_draw_filled_rectangle(porta.x, porta.y, porta.x + porta.w, porta.y + porta.h, cor_porta);
            al_draw_rectangle(porta.x, porta.y, porta.x + porta.w, porta.y + porta.h, al_map_rgb(20, 20, 30), 2.0);
        }
    }

    // Indicador [W] na frente da porta na altura do faxineiro, renderizado ANTES do sprite do jogador (Z-order atrás do jogador)
    if (fonte && faxineiro && !faxineiro->morreu && !faxineiro->escalando) {
        float pe_jogador = faxineiro->y + (faxineiro->h * 0.5f);
        float alt_torso_cabeca = (faxineiro->body_h > 0.0f) ? (faxineiro->body_h * 0.80f) : 42.0f;
        for (int p = 0; p < total_portas; p++) {
            if (portas[p].sala_origem != sala_atual) continue;
            Porta porta = portas[p];
            if (porta.tipo == 2) continue;

            float chao_porta = porta.y + porta.h;
            bool pode_entrar_porta = porta.jogador_perto &&
                                     (faxineiro->x > porta.x) &&
                                     (faxineiro->x < porta.x + porta.w) &&
                                     (fabsf(pe_jogador - chao_porta) <= 5.0f);
            if (pode_entrar_porta) {
                float prompt_w_x = porta.x + (porta.w * 0.5f);
                float prompt_w_y = chao_porta - alt_torso_cabeca;
                if (prompt_w_y < 4.0f) prompt_w_y = 4.0f;
                al_draw_text(fonte, al_map_rgb(255, 255, 255), prompt_w_x, prompt_w_y, ALLEGRO_ALIGN_CENTRE, "[W]");
            }
        }
    }

    ALLEGRO_COLOR cor_plat = al_map_rgb(60, 60, 75);
    ALLEGRO_COLOR cor_borda = al_map_rgb(80, 120, 100);
    for (int p = 0; p < total_plat; p++) {
        if (plataformas[p].sala != sala_atual) continue;
        if (eh_escadaria && sprites->bg_escadaria) continue;
        Plataforma plat = plataformas[p];

        if (sprites->sprite_chao) {
            float sw = al_get_bitmap_width(sprites->sprite_chao);
            float sh = al_get_bitmap_height(sprites->sprite_chao);
            for (float tx = 0; tx < plat.w; tx += sw) {
                float draw_w = (tx + sw > plat.w) ? (plat.w - tx) : sw;
                for (float ty = 0; ty < plat.h; ty += sh) {
                    float draw_h = (ty + sh > plat.h) ? (plat.h - ty) : sh;
                    al_draw_bitmap_region(sprites->sprite_chao, 0, 0, draw_w, draw_h, plat.x + tx, plat.y + ty, 0);
                }
            }
        } else {
            al_draw_filled_rectangle(plat.x, plat.y, plat.x + plat.w, plat.y + plat.h, cor_plat);
            al_draw_line(plat.x, plat.y, plat.x + plat.w, plat.y, cor_borda, 1.0);
        }
    }

    for (int e = 0; e < total_escadas; e++) {
        if (escadas[e].sala != sala_atual) continue;
        Escada esc = escadas[e];

        if (SALA19_ESCADA1_DUP_INVISIVEL &&
            esc.sala == SALA19_SALA_ID &&
            esc.x == SALA19_ESCADA1_DUP_X && esc.y == SALA19_ESCADA1_DUP_Y &&
            esc.w == SALA19_ESCADA1_DUP_W && esc.h == SALA19_ESCADA1_DUP_H) {
            continue;
        }

        if (esc.direcao == 0) {
            if (sprites->sprite_escada_vertical) {
                float sw = al_get_bitmap_width(sprites->sprite_escada_vertical);
                float sh = al_get_bitmap_height(sprites->sprite_escada_vertical);
                for (float ty = 0; ty < esc.h; ty += sh) {
                    float draw_h = (ty + sh > esc.h) ? (esc.h - ty) : sh;
                    al_draw_scaled_bitmap(sprites->sprite_escada_vertical, 0, 0, sw, draw_h, esc.x, esc.y + ty, esc.w, draw_h, 0);
                }
            } else if (!eh_escadaria || !sprites->bg_escadaria) {
                ALLEGRO_COLOR cor_aste = al_map_rgb(130, 145, 160);
                ALLEGRO_COLOR cor_degrau = al_map_rgb(185, 200, 215);
                al_draw_filled_rectangle(esc.x, esc.y, esc.x + 3.0, esc.y + esc.h, cor_aste);
                al_draw_filled_rectangle(esc.x + esc.w - 3.0, esc.y, esc.x + esc.w, esc.y + esc.h, cor_aste);
                for (float ry = esc.y + 6.0; ry < esc.y + esc.h - 2.0; ry += 12.0) {
                    al_draw_filled_rectangle(esc.x + 3.0, ry, esc.x + esc.w - 3.0, ry + 2.0, cor_degrau);
                }
            }
        } else if (sprites->sprite_escada) {
            int flag = (esc.direcao == -1) ? ALLEGRO_FLIP_HORIZONTAL : 0;
            float sw = (float)al_get_bitmap_width(sprites->sprite_escada);
            float sh = (float)al_get_bitmap_height(sprites->sprite_escada);
            al_draw_scaled_bitmap(sprites->sprite_escada, 0.0f, 0.0f, sw, sh, esc.x, esc.y, esc.w, esc.h, flag);
        } else {
            if (esc.direcao == 1) {
                al_draw_filled_triangle(esc.x, esc.y + esc.h, esc.x + esc.w, esc.y + esc.h, esc.x + esc.w, esc.y, al_map_rgb(200, 200, 50));
            } else {
                al_draw_filled_triangle(esc.x, esc.y, esc.x, esc.y + esc.h, esc.x + esc.w, esc.y + esc.h, al_map_rgb(200, 200, 50));
            }
        }
    }

    if (sala_atual == 1 && !prop_na_frente) {
        if (sprites->sprite_prop1) {
            float pw = al_get_bitmap_width(sprites->sprite_prop1);
            float ph = al_get_bitmap_height(sprites->sprite_prop1);
            float novo_w = 73.0;
            float novo_h = 42.0;
            al_draw_scaled_bitmap(sprites->sprite_prop1, 0, 0, pw, ph, 322.0, 161.0, novo_w, novo_h, 0);
        }
    }
    if (sala_atual == ELETRICA_SALA_ID && !ELETRICA_PROP2_NA_FRENTE) {
        if (sprites->sprite_prop2) {
            float pw = (float)al_get_bitmap_width(sprites->sprite_prop2);
            float ph = (float)al_get_bitmap_height(sprites->sprite_prop2);
            float novo_w = ELETRICA_PROP2_USAR_TAMANHO_FIXO ? (ELETRICA_PROP2_W * ELETRICA_PROP2_ESCALA) : (pw * ELETRICA_PROP2_ESCALA);
            float novo_h = ELETRICA_PROP2_USAR_TAMANHO_FIXO ? (ELETRICA_PROP2_H * ELETRICA_PROP2_ESCALA) : (ph * ELETRICA_PROP2_ESCALA);
            al_draw_scaled_bitmap(sprites->sprite_prop2, 0.0f, 0.0f, pw, ph, ELETRICA_PROP2_X, ELETRICA_PROP2_Y, novo_w, novo_h, 0);
        } else if (ELETRICA_PROP2_MOSTRAR_FALLBACK) {
            float dw = ELETRICA_PROP2_W * ELETRICA_PROP2_ESCALA;
            float dh = ELETRICA_PROP2_H * ELETRICA_PROP2_ESCALA;
            al_draw_filled_rectangle(ELETRICA_PROP2_X, ELETRICA_PROP2_Y + 6.0f, ELETRICA_PROP2_X + dw, ELETRICA_PROP2_Y + dh, al_map_rgb(42, 48, 58));
            al_draw_rectangle(ELETRICA_PROP2_X, ELETRICA_PROP2_Y + 6.0f, ELETRICA_PROP2_X + dw, ELETRICA_PROP2_Y + dh, al_map_rgb(95, 110, 130), 1.0f);
        }
    }
    // Marcas permanentes de fuligem no background (atrás de inimigos, itens e personagens)
    desenhar_marcas_fuligem(marcas_fuligem, max_marcas, sala_atual);

    // --- SALA 4 (Depósito Químico): Tablet Caído no Chão ao lado da Cápsula ---
    if (sala_atual == DEPOSITO_SALA_ID) {
        float tab_cx = DEPOSITO_TABLET_X;
        float tab_base_y = DEPOSITO_TABLET_Y;
        float topo_tab = tab_base_y - DEPOSITO_TABLET_H;

        if (sprites && sprites->sprite_tablet != NULL) {
            float tw = (float)al_get_bitmap_width(sprites->sprite_tablet);
            float th = (float)al_get_bitmap_height(sprites->sprite_tablet);
            topo_tab = tab_base_y - th;
            al_draw_bitmap(sprites->sprite_tablet, tab_cx - (tw * 0.5f), topo_tab, 0);
        } else {
            // Fallback seguro caso tablet.png não esteja presente em disco
            float tx1 = tab_cx - (DEPOSITO_TABLET_W * 0.5f);
            float ty1 = tab_base_y - DEPOSITO_TABLET_H;
            float tx2 = tab_cx + (DEPOSITO_TABLET_W * 0.5f);
            float ty2 = tab_base_y;
            al_draw_filled_rectangle(tx1, ty1, tx2, ty2, al_map_rgb(45, 55, 65));
            al_draw_filled_rectangle(tx1 + 1.0f, ty1 + 1.0f, tx2 - 1.0f, ty2 - 1.0f, al_map_rgb(80, 210, 240));
        }

        if (fonte && fabsf(faxineiro->x - tab_cx) <= DEPOSITO_TABLET_RAIO_PROMPT && !tablet_deposito_aberto) {
            al_draw_text(fonte, al_map_rgb(255, 255, 255), tab_cx, topo_tab - 10.0f, ALLEGRO_ALIGN_CENTRE, "[E]");
        }
    }

    // --- SALA 9: Terminal de Emergência ---
    if (sala_atual == 9) {
        float tx1 = 228.0f, ty1 = 216.0f, tx2 = 252.0f;
        // Tela interna preta e moldura vermelha do monitor
        al_draw_filled_rectangle(tx1 + 3.0f, ty1 + 4.0f, tx2 - 3.0f, ty1 + 16.0f, al_map_rgb(20, 12, 16));
        al_draw_rectangle(tx1 + 3.0f, ty1 + 4.0f, tx2 - 3.0f, ty1 + 16.0f, al_map_rgb(120, 40, 40), 1.0f);

        // Indicador luminoso quadrado vermelho piscante
        float ind_cx = 240.0f;
        float ind_cy = ty1 + 10.0f;
        bool pisca_vermelho = (((int)(al_get_time() * 4.0)) % 2) == 0;
        if (pisca_vermelho) {
            al_draw_filled_rectangle(ind_cx - 3.0f, ind_cy - 3.0f, ind_cx + 3.0f, ind_cy + 3.0f, al_map_rgba(255, 40, 40, 90));
            al_draw_filled_rectangle(ind_cx - 2.0f, ind_cy - 2.0f, ind_cx + 2.0f, ind_cy + 2.0f, al_map_rgb(255, 50, 50));
        } else {
            al_draw_filled_rectangle(ind_cx - 2.0f, ind_cy - 2.0f, ind_cx + 2.0f, ind_cy + 2.0f, al_map_rgb(90, 20, 20));
        }

        if (fonte && fabsf(faxineiro->x - 240.0f) <= 28.0f && !terminal_sala9_aberto) {
            al_draw_text(fonte, al_map_rgb(255, 255, 255), 240.0f, ty1 - 12.0f, ALLEGRO_ALIGN_CENTRE, "[E]");
        }
    }

    // --- SALA 21 (Central): Terminal de Comunicação Neuron/Terra ---
    if (sala_atual == CENTRAL_SALA_ID) {
        float tx1 = SALA21_MONITOR_X - (SALA21_MONITOR_W * 0.5f);
        float ty1 = SALA21_MONITOR_Y;
        float tx2 = SALA21_MONITOR_X + (SALA21_MONITOR_W * 0.5f);
        al_draw_filled_rectangle(TERMINAL_CENTRAL_TELA_X1, TERMINAL_CENTRAL_TELA_Y1,
                                 TERMINAL_CENTRAL_TELA_X2, TERMINAL_CENTRAL_TELA_Y2, al_map_rgb(10, 18, 20));
        al_draw_rectangle(TERMINAL_CENTRAL_TELA_X1, TERMINAL_CENTRAL_TELA_Y1,
                          TERMINAL_CENTRAL_TELA_X2, TERMINAL_CENTRAL_TELA_Y2, al_map_rgb(60, 170, 180), 1.0f);

        float ind_cx = SALA21_MONITOR_X + SALA21_MONITOR_INDICADOR_CX_OFF;
        float ind_cy = ty1 + SALA21_MONITOR_INDICADOR_CY_OFF;
        bool pisca = (((int)(al_get_time() * 3.5)) % 2) == 0;
        ALLEGRO_COLOR cor_pisca = protocolo_cancelado ? al_map_rgb(60, 255, 90) : al_map_rgb(255, 70, 70);
        ALLEGRO_COLOR cor_pisca_b = protocolo_cancelado ? al_map_rgb(30, 130, 50) : al_map_rgb(110, 25, 25);
        float ig = SALA21_MONITOR_INDICADOR_GLOW;
        float ih = SALA21_MONITOR_INDICADOR_MEIA;
        if (pisca) {
            al_draw_filled_rectangle(ind_cx - ig, ind_cy - ig, ind_cx + ig, ind_cy + ig, al_map_rgba(255, 255, 255, 30));
            al_draw_filled_rectangle(ind_cx - ih, ind_cy - ih, ind_cx + ih, ind_cy + ih, cor_pisca);
        } else {
            al_draw_filled_rectangle(ind_cx - ih, ind_cy - ih, ind_cx + ih, ind_cy + ih, cor_pisca_b);
        }

        if (fonte && fabsf(faxineiro->x - TERMINAL_CENTRAL_X) <= TERMINAL_CENTRAL_RAIO_PROMPT && !terminal_central_aberto) {
            al_draw_text(fonte, al_map_rgb(255, 255, 255), SALA21_MONITOR_X, ty1 - SALA21_MONITOR_PROMPT_Y_OFF, ALLEGRO_ALIGN_CENTRE, "[E]");
        }
        (void)tx1; (void)tx2;

        (void)maquina_refri_ativa; (void)maquina_refri_lancada; (void)maquina_refri_resolvida;
        (void)alavanca_angulo; (void)maquina_refri_x; (void)maquina_refri_y; (void)maquina_refri_angulo;
    }

    /* --- SALA 19 (Area Comum): Alavanca + Maquina de Refrigerante (Refratario_Blindado) --- */
    if (sala_atual == SALA19_SALA_ID) {
        float pivo_x = SALA19_ALAVANCA_PIVO_X;
        float pivo_y = SALA19_ALAVANCA_PIVO_Y;
        float comp = SALA19_ALAVANCA_COMPRIMENTO;
        float esp = SALA19_ALAVANCA_ESPESSURA;
        float ang = alavanca_angulo;

        /* plataforma-alavanca: metade superior da textura (8px de 16px), rotacionada no pivô */
        if (sprites && sprites->sprite_chao) {
            int sw = al_get_bitmap_width(sprites->sprite_chao);
            int sh = al_get_bitmap_height(sprites->sprite_chao);
            int src_h = sh / 2;
            if (src_h < 1) src_h = sh;
            al_draw_tinted_scaled_rotated_bitmap_region(sprites->sprite_chao,
                                                        0, 0, (float)sw, (float)src_h,
                                                        al_map_rgb(255, 255, 255),
                                                        sw * 0.5f, src_h * 0.5f,
                                                        pivo_x, pivo_y,
                                                        comp / (float)sw, esp / (float)src_h,
                                                        ang, 0);
        } else {
            float meia = comp * 0.5f;
            float x1 = pivo_x - cosf(ang) * meia;
            float y1 = pivo_y - sinf(ang) * meia;
            float x2 = pivo_x + cosf(ang) * meia;
            float y2 = pivo_y + sinf(ang) * meia;
            al_draw_line(x1, y1, x2, y2, al_map_rgb(150, 150, 160), esp);
        }
        /* pivô da alavanca invisível (apoio removido visualmente) */

        if (maquina_refri_ativa) {
            float mx = maquina_refri_x;
            float my = maquina_refri_y;
            float ang_maquina = maquina_refri_lancada ? maquina_refri_angulo : ang;
            if (!maquina_refri_lancada) {
                /* repouso no lado oposto ao trigger/ponta alta (máquina não ativa alavanca) */
                float meia = comp * 0.5f;
                float sinal_maquina = -SALA19_ALAVANCA_PONTA_TRIGGER_SINAL;
                float base_x = pivo_x + cosf(ang) * (meia - MAQUINA_REFRI_W * 0.5f) * sinal_maquina;
                float base_y = pivo_y + sinf(ang) * (meia - MAQUINA_REFRI_W * 0.5f) * sinal_maquina;
                mx = base_x - (MAQUINA_REFRI_W * 0.5f);
                my = base_y - MAQUINA_REFRI_H;
            }
            if (sprites && sprites->sprite_maquina) {
                int mw = al_get_bitmap_width(sprites->sprite_maquina);
                int mh = al_get_bitmap_height(sprites->sprite_maquina);
                float cx = mx + MAQUINA_REFRI_W * 0.5f;
                float cy = my + MAQUINA_REFRI_H * 0.5f;
                al_draw_scaled_rotated_bitmap(sprites->sprite_maquina, mw * 0.5f, mh * 0.5f,
                                              cx, cy, MAQUINA_REFRI_W / (float)mw, MAQUINA_REFRI_H / (float)mh,
                                              ang_maquina, 0);
            } else {
                float cx = mx + MAQUINA_REFRI_W * 0.5f;
                float cy = my + MAQUINA_REFRI_H * 0.5f;
                ALLEGRO_TRANSFORM prev, t;
                al_copy_transform(&prev, al_get_current_transform());
                al_identity_transform(&t);
                al_translate_transform(&t, -cx, -cy);
                al_rotate_transform(&t, ang_maquina);
                al_translate_transform(&t, cx, cy);
                al_compose_transform(&t, &prev);
                al_use_transform(&t);
                al_draw_filled_rectangle(mx, my, mx + MAQUINA_REFRI_W, my + MAQUINA_REFRI_H, al_map_rgb(180, 40, 55));
                al_draw_rectangle(mx, my, mx + MAQUINA_REFRI_W, my + MAQUINA_REFRI_H, al_map_rgb(230, 220, 220), 1.0f);
                al_draw_filled_rectangle(mx + 3.0f, my + 4.0f, mx + MAQUINA_REFRI_W - 3.0f, my + 10.0f, al_map_rgb(120, 210, 255));
                al_use_transform(&prev);
            }
        }
    }

    // --- SALA 11: Choque Elétrico (choque.png piscando enquanto ativo; desligado após condutor fechar circuito) ---
    if (sala_atual == ELETRICA_SALA_ID) {
        if (ELETRICA_CHOQUE_SEMPRE_ATIVO || !puzzle_eletrica_resolvido) {
            double t_choque = al_get_time() * (double)ELETRICA_CHOQUE_PISCA_VELOCIDADE_HZ;
            int ciclo_choque = (int)t_choque;
            float fase_ciclo = (float)(t_choque - (double)ciclo_choque);
            bool visivel_no_ciclo = (fase_ciclo <= ELETRICA_CHOQUE_PISCA_DUTY_CYCLE);

            float alpha_choque = 0.0f;
            if (ELETRICA_CHOQUE_PISCA_SUAVE) {
                float onda = 0.5f + 0.5f * sinf((float)(t_choque * 2.0 * ALLEGRO_PI));
                alpha_choque = ELETRICA_CHOQUE_PISCA_ALPHA_MIN +
                               onda * (ELETRICA_CHOQUE_PISCA_ALPHA_MAX - ELETRICA_CHOQUE_PISCA_ALPHA_MIN);
                if (!visivel_no_ciclo) {
                    alpha_choque *= 0.35f;
                }
            } else {
                alpha_choque = visivel_no_ciclo ? ELETRICA_CHOQUE_PISCA_ALPHA_MAX : ELETRICA_CHOQUE_PISCA_ALPHA_MIN;
            }

            ALLEGRO_BITMAP *spr_choque = sprites->sprite_choque;
            if (ELETRICA_CHOQUE_ALTERNAR_FRAMES && sprites->sprite_choque2 != NULL && (ciclo_choque % 2 == 1)) {
                spr_choque = sprites->sprite_choque2;
            }
            if (spr_choque == NULL) {
                spr_choque = sprites->sprite_choque2;
            }

            if (spr_choque != NULL) {
                if (alpha_choque > 0.01f) {
                    float sw = (float)al_get_bitmap_width(spr_choque);
                    float sh = (float)al_get_bitmap_height(spr_choque);
                    float dw = ELETRICA_CHOQUE_SPRITE_USAR_HITBOX
                        ? (ELETRICA_CHOQUE_W * ELETRICA_CHOQUE_SPRITE_ESCALA * ELETRICA_CHOQUE_SPRITE_ESCALA_X)
                        : (sw * ELETRICA_CHOQUE_SPRITE_ESCALA * ELETRICA_CHOQUE_SPRITE_ESCALA_X);
                    float dh = ELETRICA_CHOQUE_H * ELETRICA_CHOQUE_SPRITE_ESCALA_Y;
                    float dx = ELETRICA_CHOQUE_X - (dw * 0.5f) + ELETRICA_CHOQUE_SPRITE_OFFSET_X;
                    float dy = ELETRICA_CHOQUE_BASE_Y - dh + ELETRICA_CHOQUE_SPRITE_OFFSET_Y;
                    ALLEGRO_COLOR tint_choque = al_map_rgba_f(alpha_choque, alpha_choque, alpha_choque, alpha_choque);
                    al_draw_tinted_scaled_bitmap(spr_choque, tint_choque, 0.0f, 0.0f, sw, sh, dx, dy, dw, dh, 0);
                }
            } else if (alpha_choque > 0.05f) {
                // Fallback seguro caso o sprite de choque não esteja presente em disco
                float chq_cx = ELETRICA_CHOQUE_X + ELETRICA_CHOQUE_SPRITE_OFFSET_X;
                float y_base = ELETRICA_CHOQUE_BASE_Y + ELETRICA_CHOQUE_SPRITE_OFFSET_Y;
                float y_topo = ELETRICA_CHOQUE_TOPO_Y + ELETRICA_CHOQUE_SPRITE_OFFSET_Y;
                float y_m1 = y_base - (ELETRICA_CHOQUE_H * 0.33f);
                float y_m2 = y_base - (ELETRICA_CHOQUE_H * 0.66f);
                float zig = (ciclo_choque % 2 == 0) ? -3.0f : 3.0f;
                ALLEGRO_COLOR cor_fb = (ciclo_choque % 2 == 0)
                    ? al_map_rgba_f(0.35f * alpha_choque, 0.90f * alpha_choque, 1.0f * alpha_choque, alpha_choque)
                    : al_map_rgba_f(1.0f * alpha_choque, 0.92f * alpha_choque, 0.25f * alpha_choque, alpha_choque);
                al_draw_line(chq_cx, y_base, chq_cx + zig, y_m1, cor_fb, 1.5f);
                al_draw_line(chq_cx + zig, y_m1, chq_cx - zig, y_m2, cor_fb, 1.5f);
                al_draw_line(chq_cx - zig, y_m2, chq_cx, y_topo, cor_fb, 1.5f);
            }
        }
    }

    bool eh_inimigo_laboratorio = (sala_atual == LAB_LIQUIDO_SALA_ID || sala_atual == LAB_GASOSO_SALA_ID);
    unsigned char alpha_lab = eh_inimigo_laboratorio ? (unsigned char)LAB_INIMIGO_ALPHA : (unsigned char)255;
    float fator_alpha_lab = (float)alpha_lab / 255.0f;

    if (sala_atual == anomalia->sala_origem && anomalia->ativo) {
        DadosElemento elem_anom = tabela_periodica[anomalia->numero_atomico];
        ALLEGRO_COLOR cor_elem = al_map_rgb(elem_anom.cor_r, elem_anom.cor_g, elem_anom.cor_b);
        bool eh_capsula_decaimento = (anomalia->tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO ||
                                      elem_anom.tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO);
        bool eh_boss_zero = (anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO ||
                             elem_anom.tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO);

        ALLEGRO_BITMAP *sprite_galio = ((!anomalia->morto || anomalia->timer_eletrificado > 0.0f) && anomalia->frame_animacao == 1)
            ? anomalia->sprites_bre[anomalia->frame_atual]
            : anomalia->sprites_normal[anomalia->frame_atual];
        bool usar_sprite_gasoso = (elem_anom.tipo_grupo_gameplay == GRUPO_GP_GAS) ||
                                  (anomalia->estado_atual == GASOSO);
        float pf_anom = elem_anom.ponto_fusao;
        float pe_anom = elem_anom.ponto_ebulicao;
        bool faixa_derretida_termica = (elem_anom.tipo_grupo_gameplay != GRUPO_GP_METAL_TERMO_FASE1) &&
                                       (pf_anom > 20.0f && pf_anom < TEMP_INDETERMINADA_CSV) &&
                                       (pe_anom > 20.0f && pe_anom < TEMP_INDETERMINADA_CSV) &&
                                       (anomalia->temperatura >= pf_anom && anomalia->temperatura < pe_anom);
        if (usar_sprite_gasoso && sprites) {
            ALLEGRO_BITMAP *spr_gas = (anomalia->frame_animacao == 1 && sprites->sprite_gasoso_bre)
                ? sprites->sprite_gasoso_bre : sprites->sprite_gasoso_normal;
            if (spr_gas) sprite_galio = spr_gas;
        } else if (faixa_derretida_termica && sprites &&
                   sprites->sprite_golem_termossensivel_5 && sprites->sprite_golem_termossensivel_5_bre) {
            sprite_galio = (anomalia->frame_animacao == 1)
                ? sprites->sprite_golem_termossensivel_5_bre
                : sprites->sprite_golem_termossensivel_5;
        } else if (sprites && elem_anom.tipo_grupo_gameplay == GRUPO_GP_RADIOATIVO_FISSIL) {
            ALLEGRO_BITMAP *spr_fissil = (anomalia->frame_animacao == 1 && sprites->sprite_radioativo_fissil_bre)
                ? sprites->sprite_radioativo_fissil_bre : sprites->sprite_radioativo_fissil;
            if (spr_fissil) sprite_galio = spr_fissil;
        } else if (sprites && elem_anom.tipo_grupo_gameplay == GRUPO_GP_ESTRUTURAL_CONDUTOR) {
            ALLEGRO_BITMAP *spr_condutor = (anomalia->frame_animacao == 1 && sprites->sprite_estrutural_condutor_bre)
                ? sprites->sprite_estrutural_condutor_bre : sprites->sprite_estrutural_condutor;
            if (spr_condutor) sprite_galio = spr_condutor;
        } else if (sprites && elem_anom.tipo_grupo_gameplay == GRUPO_GP_MAGNETICO) {
            ALLEGRO_BITMAP *spr_magnetico = (anomalia->frame_animacao == 1 && sprites->sprite_magnetico_bre)
                ? sprites->sprite_magnetico_bre : sprites->sprite_magnetico;
            if (spr_magnetico) sprite_galio = spr_magnetico;
        } else if (sprites && elem_anom.tipo_grupo_gameplay == GRUPO_GP_METAL_BAIXA_FUSAO) {
            ALLEGRO_BITMAP *spr_metal_baixa = (anomalia->frame_animacao == 1 && sprites->sprite_metal_baixa_fusao_bre)
                ? sprites->sprite_metal_baixa_fusao_bre : sprites->sprite_metal_baixa_fusao;
            if (spr_metal_baixa) sprite_galio = spr_metal_baixa;
        } else if (sprites && elem_anom.tipo_grupo_gameplay == GRUPO_GP_REATIVO_AGUA) {
            ALLEGRO_BITMAP *spr_reativo = (anomalia->frame_animacao == 1 && sprites->sprite_reativo_agua_bre)
                ? sprites->sprite_reativo_agua_bre : sprites->sprite_reativo_agua;
            if (spr_reativo) sprite_galio = spr_reativo;
        } else if (sprites && elem_anom.tipo_grupo_gameplay == GRUPO_GP_REFRATARIO_BLINDADO &&
                   !faixa_derretida_termica) {
            ALLEGRO_BITMAP *spr_refratario = (anomalia->frame_animacao == 1 && sprites->sprite_refratario_blindado_bre)
                ? sprites->sprite_refratario_blindado_bre : sprites->sprite_refratario_blindado;
            if (spr_refratario) sprite_galio = spr_refratario;
        }
        float aura_x = anomalia->x;
        float aura_y = anomalia->y;
        if (eh_boss_zero) {
            ALLEGRO_BITMAP *spr_boss_aura = selecionar_sprite_boss_zero(sprites,
                                                                         boss_zero_deve_usar_bre(anomalia));
            if (spr_boss_aura) sprite_galio = spr_boss_aura;
            float tremor_aura_x = 0.0f;
            float tremor_aura_y = 0.0f;
            float flutuacao_aura = 0.0f;
            obter_deslocamento_visual_boss_zero(anomalia, &tremor_aura_x, &tremor_aura_y,
                                                &flutuacao_aura);
            aura_x += tremor_aura_x;
            aura_y += tremor_aura_y + flutuacao_aura;
        }
        int flag_galio_flip = (anomalia->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_HORIZONTAL : 0;
        if (elem_anom.tipo_grupo_gameplay == GRUPO_GP_MAGNETICO && !anomalia->ima_normalizado) {
            flag_galio_flip |= ALLEGRO_FLIP_VERTICAL;
        }

        // Aura de Radiação (Sprite ampliada desenhada por trás do corpo com blending aditivo)
        if (elem_anom.radioativo || eh_capsula_decaimento) {
            EstadoDesenho estado;
            salvar_estado_desenho(&estado);
            usar_blender_aditivo();

            float fator_rad_boss = (eh_boss_zero && anomalia->boss_fase == 2)
                ? BOSS_ZERO_FASE2_RAD_FATOR : 1.0f;
            float alfa_base = eh_boss_zero ? BOSS_ZERO_AURA_ALFA : 0.18f;
            float alpha_aura_rad = alfa_base * fator_alpha_lab * fator_rad_boss;
            if (alpha_aura_rad > 0.6f) alpha_aura_rad = 0.6f;
            ALLEGRO_COLOR cor_aura_rad = al_map_rgba_f(0.1f, 1.0f, 0.2f, alpha_aura_rad);
            float escala_rad = eh_boss_zero ? BOSS_ZERO_AURA_SPRITE_FATOR : 1.18f;

            if (eh_capsula_decaimento) {
                ALLEGRO_BITMAP *spr_cap = (sprites && sprites->sprite_capsula_nuclear)
                    ? sprites->sprite_capsula_nuclear
                    : g_sprite_capsula_nuclear;
                float escala_rad_cap = 1.4f;
                if (spr_cap != NULL) {
                    float sw = (float)al_get_bitmap_width(spr_cap);
                    float sh = (float)al_get_bitmap_height(spr_cap);
                    float dw = sw * escala_rad_cap;
                    float dh = sh * escala_rad_cap;
                    float dx = anomalia->x - (dw * 0.5f);
                    float dy = anomalia->y - (dh * 0.5f);
                    al_draw_filled_rectangle(dx + (1.0f * escala_rad_cap), dy + (1.0f * escala_rad_cap),
                                             dx + dw - (1.0f * escala_rad_cap), dy + dh - (1.0f * escala_rad_cap),
                                             cor_aura_rad);
                    al_draw_tinted_scaled_bitmap(spr_cap, cor_aura_rad,
                                                 0.0f, 0.0f, sw, sh,
                                                 dx, dy, dw, dh, 0);
                } else {
                    float dw = anomalia->w * escala_rad_cap;
                    float dh = anomalia->h * escala_rad_cap;
                    al_draw_filled_rectangle(anomalia->x - (dw * 0.5f), anomalia->y - (dh * 0.5f),
                                             anomalia->x + (dw * 0.5f), anomalia->y + (dh * 0.5f),
                                             cor_aura_rad);
                }
            } else if (sprite_galio != NULL) {
                float sw = (float)al_get_bitmap_width(sprite_galio);
                float sh = (float)al_get_bitmap_height(sprite_galio);
                float dw = sw * escala_rad;
                float dh = sh * escala_rad;
                float dx = aura_x - (dw / 2.0f);
                float dy = aura_y - (dh / 2.0f);
                al_draw_tinted_scaled_bitmap(sprite_galio, cor_aura_rad,
                                             0.0f, 0.0f, sw, sh,
                                             dx, dy, dw, dh, flag_galio_flip);
            } else if (!eh_boss_zero) {
                float dw = anomalia->w * escala_rad;
                float dh = anomalia->h * escala_rad;
                al_draw_filled_rectangle(aura_x - (dw / 2.0f), aura_y - (dh / 2.0f),
                                         aura_x + (dw / 2.0f), aura_y + (dh / 2.0f),
                                         cor_aura_rad);
            }

            restaurar_estado_desenho(&estado);
        }

        // Efeito visual de choque simultâneo ao aquecimento térmico durante os 3.0s de eletrocussão
        if (anomalia->timer_eletrificado > 0.0f) {
            bool alterna_choque = (((int)(al_get_time() * 24.0)) % 2) == 0;
            ALLEGRO_COLOR cor_choque_ext = alterna_choque
                ? al_map_rgba_f(0.15f, 0.75f, 1.0f, 0.85f)
                : al_map_rgba_f(1.0f, 0.92f, 0.15f, 0.85f);
            ALLEGRO_COLOR cor_choque_add = alterna_choque
                ? al_map_rgba_f(0.20f, 0.80f, 1.0f, 0.35f)
                : al_map_rgba_f(1.0f, 0.95f, 0.25f, 0.35f);
            float escala_choque = 1.15f;

            if (sprite_galio != NULL) {
                float sw = (float)al_get_bitmap_width(sprite_galio);
                float sh = (float)al_get_bitmap_height(sprite_galio);
                float dw = sw * escala_choque;
                float dh = sh * escala_choque;
                float dx = anomalia->x - (dw / 2.0f);
                float dy = anomalia->y - (dh / 2.0f);

                al_draw_tinted_scaled_bitmap(sprite_galio, cor_choque_ext,
                                             0.0f, 0.0f, sw, sh,
                                             dx, dy, dw, dh, flag_galio_flip);

                EstadoDesenho estado;
                salvar_estado_desenho(&estado);
                usar_blender_aditivo();
                al_draw_tinted_scaled_bitmap(sprite_galio, cor_choque_add,
                                             0.0f, 0.0f, sw, sh,
                                             dx, dy, dw, dh, flag_galio_flip);
                restaurar_estado_desenho(&estado);
            } else {
                float dw = anomalia->w * escala_choque;
                float dh = anomalia->h * escala_choque;
                al_draw_filled_rectangle(anomalia->x - (dw / 2.0f), anomalia->y - (dh / 2.0f),
                                         anomalia->x + (dw / 2.0f), anomalia->y + (dh / 2.0f),
                                         cor_choque_ext);
            }
        }

        if (anomalia->tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO ||
            elem_anom.tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) {
            float frac_vida = (anomalia->hp_max > 0.0f) ? (anomalia->hp / anomalia->hp_max) : 1.0f;
            desenhar_pote_radioativo_instavel(anomalia->x, anomalia->y + anomalia->h / 2.0f, 1.0f,
                                              &elem_anom, frac_vida, anomalia->morto);
        } else if (eh_boss_zero) {
            desenhar_boss_elemento_zero(anomalia, cor_elem, sprites);
        } else {
            desenhar_sprite_quente(sprite_galio, anomalia->x, anomalia->y, anomalia->w, anomalia->h,
                                   flag_galio_flip, anomalia->temperatura, anomalia->frame_atual, cor_elem, alpha_lab);
            desenhar_olhos_inimigo(anomalia, cor_elem, alpha_lab);
        }

        bool exibir_alerta_inimigo = !anomalia->morto &&
                                     (anomalia->timer_alerta > 0.0f || modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN);
        if (exibir_alerta_inimigo && fonte) {
            float alerta_x = anomalia->x;
            float alerta_y = (anomalia->y - (anomalia->h * 0.5f)) - 11.0f;
            al_draw_text(fonte, al_map_rgb(20, 18, 8), alerta_x + 1.0f, alerta_y + 1.0f, ALLEGRO_ALIGN_CENTRE, "!");
            al_draw_text(fonte, al_map_rgb(255, 230, 0), alerta_x, alerta_y, ALLEGRO_ALIGN_CENTRE, "!");
        }
    }

    if (anomalia && sala_atual == anomalia->sala_origem &&
        anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO && !anomalia->ativo) {
        desenhar_fragmentos_boss_zero(anomalia, sprites, 0.0f, 0.0f, 0.0f);
    }

    float hover_y = obter_hover_itens_no_chao();

    if (arma_mop && arma_mop->no_chao && arma_mop->sala_origem == sala_atual) {
        float largura_aura_mop = arma_mop->sprite ? (float)al_get_bitmap_width(arma_mop->sprite) : 4.0f;
        desenhar_aura_item_largura(sprites->sprite_aura_equipavel, arma_mop->x, arma_mop->y, largura_aura_mop);
        float topo_mop = arma_mop->y - 28.0f + hover_y;
        if (arma_mop->sprite != NULL) {
            float larg_mop = al_get_bitmap_width(arma_mop->sprite);
            float alt_mop = al_get_bitmap_height(arma_mop->sprite);
            topo_mop = arma_mop->y - alt_mop + hover_y;
            al_draw_bitmap(arma_mop->sprite, arma_mop->x - (larg_mop / 2.0f), topo_mop, 0);
        } else {
            al_draw_filled_rectangle(arma_mop->x - 2.0f, topo_mop, arma_mop->x + 2.0f, arma_mop->y + hover_y, al_map_rgb(180, 180, 180));
        }
        if (fonte && !faxineiro->possui_mop) {
            float dx_item = faxineiro->x - arma_mop->x;
            float dy_item = faxineiro->y - arma_mop->y;
            if ((dx_item * dx_item) + (dy_item * dy_item) <= (arma_mop->raio_interacao * arma_mop->raio_interacao)) {
                al_draw_text(fonte, al_map_rgb(255, 255, 255), arma_mop->x, topo_mop - 10.0f, ALLEGRO_ALIGN_CENTRE, "[E]");
            }
        }
    }

    if (arma_soprador && arma_soprador->no_chao && arma_soprador->sala_origem == sala_atual) {
        ALLEGRO_BITMAP *spr_sop = arma_soprador->sprite ? arma_soprador->sprite : sprites->sprite_soprador;
        float largura_aura_sop = spr_sop ? (float)al_get_bitmap_width(spr_sop) : 16.0f;
        desenhar_aura_item_largura(sprites->sprite_aura_equipavel, arma_soprador->x, arma_soprador->y, largura_aura_sop);
        float topo_sop = arma_soprador->y - 8.0f + hover_y;
        if (spr_sop != NULL) {
            float x_desenho = arma_soprador->x - (al_get_bitmap_width(spr_sop) / 2.0f);
            float y_desenho = arma_soprador->y - al_get_bitmap_height(spr_sop) + 2.0f + hover_y;
            topo_sop = y_desenho;
            al_draw_bitmap(spr_sop, x_desenho, y_desenho, 0);
        } else {
            al_draw_filled_rectangle(arma_soprador->x - 7.0f, arma_soprador->y - 8.0f + hover_y, arma_soprador->x + 5.0f, arma_soprador->y - 2.0f + hover_y, al_map_rgb(220, 100, 20));
            al_draw_filled_rectangle(arma_soprador->x + 5.0f, arma_soprador->y - 7.0f + hover_y, arma_soprador->x + 9.0f, arma_soprador->y - 3.0f + hover_y, al_map_rgb(180, 180, 180));
            al_draw_filled_rectangle(arma_soprador->x - 5.0f, arma_soprador->y - 2.0f + hover_y, arma_soprador->x - 2.0f, arma_soprador->y + hover_y, al_map_rgb(50, 50, 50));
            al_draw_rectangle(arma_soprador->x - 7.0f, arma_soprador->y - 8.0f + hover_y, arma_soprador->x + 5.0f, arma_soprador->y - 2.0f + hover_y, al_map_rgb(40, 40, 40), 1.0f);
        }
        if (fonte && !faxineiro->possui_soprador) {
            float dx_sop = faxineiro->x - arma_soprador->x;
            float dy_sop = faxineiro->y - arma_soprador->y;
            if ((dx_sop * dx_sop) + (dy_sop * dy_sop) <= (arma_soprador->raio_interacao * arma_soprador->raio_interacao)) {
                al_draw_text(fonte, al_map_rgb(255, 255, 255), arma_soprador->x, topo_sop - 10.0f, ALLEGRO_ALIGN_CENTRE, "[E]");
            }
        }
    }

    if (arma_ima && arma_ima->no_chao && arma_ima->sala_origem == sala_atual) {
        ALLEGRO_BITMAP *spr_ima = arma_ima->sprite ? arma_ima->sprite : sprites->sprite_ima;
        float largura_aura_ima = spr_ima ? (float)al_get_bitmap_width(spr_ima) : 10.0f;
        desenhar_aura_item_largura(sprites->sprite_aura_equipavel, arma_ima->x, arma_ima->y, largura_aura_ima);
        float topo_ima = arma_ima->y - 10.0f + hover_y;
        if (spr_ima != NULL) {
            float x_desenho = arma_ima->x - (al_get_bitmap_width(spr_ima) / 2.0f);
            float y_desenho = arma_ima->y - al_get_bitmap_height(spr_ima) + hover_y;
            topo_ima = y_desenho;
            al_draw_bitmap(spr_ima, x_desenho, y_desenho, 0);
        } else {
            // Fallback visual do Ímã em formato de ferradura U (cinza com pontas vermelha e azul)
            float ix = arma_ima->x;
            float iy = arma_ima->y + hover_y;
            al_draw_filled_rectangle(ix - 5.0f, iy - 10.0f, ix - 2.0f, iy, al_map_rgb(160, 165, 175));
            al_draw_filled_rectangle(ix + 2.0f, iy - 10.0f, ix + 5.0f, iy, al_map_rgb(160, 165, 175));
            al_draw_filled_rectangle(ix - 5.0f, iy - 3.0f, ix + 5.0f, iy, al_map_rgb(130, 135, 145));
            al_draw_filled_rectangle(ix - 5.0f, iy - 10.0f, ix - 2.0f, iy - 7.0f, al_map_rgb(230, 50, 50));
            al_draw_filled_rectangle(ix + 2.0f, iy - 10.0f, ix + 5.0f, iy - 7.0f, al_map_rgb(50, 130, 240));
        }
        if (fonte && !faxineiro->possui_ima) {
            float dx_ima = faxineiro->x - arma_ima->x;
            float dy_ima = faxineiro->y - arma_ima->y;
            if ((dx_ima * dx_ima) + (dy_ima * dy_ima) <= (arma_ima->raio_interacao * arma_ima->raio_interacao)) {
                al_draw_text(fonte, al_map_rgb(255, 255, 255), arma_ima->x, topo_ima - 10.0f, ALLEGRO_ALIGN_CENTRE, "[E]");
            }
        }
    }

    if (refis_agua) {
        for (int i = 0; i < total_refis; i++) {
            Coletavel *refil_agua = &refis_agua[i];
            if (refil_agua->ativo && refil_agua->sala == sala_atual) {
                desenhar_aura_item(sprites->sprite_aura_refil, refil_agua->x + refil_agua->w / 2.0f, refil_agua->y + refil_agua->h);
                if (sprites->sprite_refil != NULL) {
                    float x_desenho = refil_agua->x + (refil_agua->w / 2.0f) - (al_get_bitmap_width(sprites->sprite_refil) / 2.0f);
                    float y_desenho = refil_agua->y + refil_agua->h - al_get_bitmap_height(sprites->sprite_refil) + hover_y;
                    al_draw_bitmap(sprites->sprite_refil, x_desenho, y_desenho, 0);
                } else {
                    al_draw_filled_rectangle(refil_agua->x, refil_agua->y + hover_y, refil_agua->x + refil_agua->w, refil_agua->y + refil_agua->h + hover_y, al_map_rgb(60, 160, 255));
                    al_draw_rectangle(refil_agua->x, refil_agua->y + hover_y, refil_agua->x + refil_agua->w, refil_agua->y + refil_agua->h + hover_y, al_map_rgb(255, 255, 255), 1.0f);
                }
            }
        }
    }

    if (baterias) {
        for (int i = 0; i < total_baterias; i++) {
            Coletavel *bateria = &baterias[i];
            if (bateria->ativo && bateria->sala == sala_atual) {
                desenhar_aura_item(sprites->sprite_aura_bateria, bateria->x + bateria->w / 2.0f, bateria->y + bateria->h);
                if (sprites->sprite_bateria != NULL) {
                    float x_desenho = bateria->x + (bateria->w / 2.0f) - (al_get_bitmap_width(sprites->sprite_bateria) / 2.0f);
                    float y_desenho = bateria->y + bateria->h - al_get_bitmap_height(sprites->sprite_bateria) + hover_y;
                    al_draw_bitmap(sprites->sprite_bateria, x_desenho, y_desenho, 0);
                } else {
                    al_draw_filled_rectangle(bateria->x, bateria->y + hover_y, bateria->x + bateria->w, bateria->y + bateria->h + hover_y, al_map_rgb(255, 220, 50));
                    al_draw_rectangle(bateria->x, bateria->y + hover_y, bateria->x + bateria->w, bateria->y + bateria->h + hover_y, al_map_rgb(255, 255, 255), 1.0f);
                }
            }
        }
    }

    if (kit_medico) {
        for (int i = 0; i < TOTAL_KITS_MEDICOS_MAPA; i++) {
            Coletavel *kit = &kit_medico[i];
            if (kit->ativo && kit->sala == sala_atual) {
                desenhar_aura_item(sprites->sprite_aura_medkit, kit->x + kit->w / 2.0f, kit->y + kit->h);
                if (sprites->sprite_medkit != NULL) {
                    float x_desenho = kit->x + (kit->w / 2.0f) - (al_get_bitmap_width(sprites->sprite_medkit) / 2.0f);
                    float y_desenho = kit->y + kit->h - al_get_bitmap_height(sprites->sprite_medkit) + hover_y;
                    al_draw_bitmap(sprites->sprite_medkit, x_desenho, y_desenho, 0);
                } else {
                    al_draw_filled_rectangle(kit->x, kit->y + hover_y, kit->x + kit->w, kit->y + kit->h + hover_y, al_map_rgb(240, 240, 240));
                    al_draw_rectangle(kit->x, kit->y + hover_y, kit->x + kit->w, kit->y + kit->h + hover_y, al_map_rgb(60, 60, 60), 1.0f);
                    float cx = kit->x + kit->w / 2.0f;
                    float cy = kit->y + kit->h / 2.0f + hover_y;
                    al_draw_filled_rectangle(cx - 1.0f, cy - 4.0f, cx + 1.0f, cy + 4.0f, al_map_rgb(220, 30, 30));
                    al_draw_filled_rectangle(cx - 4.0f, cy - 1.0f, cx + 4.0f, cy + 1.0f, al_map_rgb(220, 30, 30));
                }
            }
        }
    }

    (void)item_scanner;

    if (pilula_antirad && pilula_antirad->ativo && pilula_antirad->sala == sala_atual) {
        desenhar_aura_item(sprites->sprite_aura_antirad, pilula_antirad->x + pilula_antirad->w / 2.0f, pilula_antirad->y + pilula_antirad->h);
        if (sprites->sprite_anti_radiacao != NULL) {
            float x_desenho = pilula_antirad->x + (pilula_antirad->w / 2.0f) - (al_get_bitmap_width(sprites->sprite_anti_radiacao) / 2.0f);
            float y_desenho = pilula_antirad->y + pilula_antirad->h - al_get_bitmap_height(sprites->sprite_anti_radiacao) + hover_y;
            al_draw_bitmap(sprites->sprite_anti_radiacao, x_desenho, y_desenho, 0);
        } else {
            // Fallback em formato de pílula / frasco de anti-radiação
            float px = pilula_antirad->x;
            float py = pilula_antirad->y + hover_y;
            float pw = pilula_antirad->w;
            float ph = pilula_antirad->h;
            al_draw_filled_rectangle(px, py, px + pw * 0.5f, py + ph, al_map_rgb(40, 210, 70));
            al_draw_filled_rectangle(px + pw * 0.5f, py, px + pw, py + ph, al_map_rgb(240, 240, 240));
            al_draw_rectangle(px, py, px + pw, py + ph, al_map_rgb(20, 80, 30), 1.0f);
        }
    }

    for (int i = 0; i < max_proj; i++) {
        if (projeteis[i].ativo) {
            if (projeteis[i].tipo == PROJETIL_AGUA) {
                // Jato de água procedural: retângulo de 6x2 pixels azul claro translúcido
                al_draw_filled_rectangle(
                    projeteis[i].x - 3.0f, projeteis[i].y - 1.0f,
                    projeteis[i].x + 3.0f, projeteis[i].y + 1.0f,
                    al_map_rgba(0, 150, 255, 200)
                );
            } else {
                al_draw_filled_circle(projeteis[i].x, projeteis[i].y, 2, al_map_rgb(100, 200, 255));
            }
        }
    }

    if (!ocultar_jogador) {
    int tipo_frame_desenhar = FRAME_IDLE;
    bool tem_sprites = (faxineiro->sprites[FRAME_IDLE] != NULL);
    if (faxineiro->esta_andando) {
        int sequencia_andar[] = {FRAME_WALK1, FRAME_IDLE, FRAME_WALK2, FRAME_IDLE};
        tipo_frame_desenhar = sequencia_andar[faxineiro->frame_atual];
    } else {
        int sequencia_parado[] = {FRAME_IDLE, FRAME_BRE};
        tipo_frame_desenhar = sequencia_parado[faxineiro->frame_atual];
    }

    int flag_espelhamento = (faxineiro->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_HORIZONTAL : 0;

    // Arma NÃO equipada: desenhada nas costas em posição vertical (atrás do corpo)
    // Deslocada para CIMA em 50% da altura do sprite/placeholder da arma
    if (faxineiro->alpha_spawn > 0.001f) {
    float costas_x = (faxineiro->direcao_atual == DIR_DIREITA) ? (faxineiro->x - 5.0f) : (faxineiro->x + 5.0f);
    float costas_y = faxineiro->y - (faxineiro->body_h / 4.0f);
    if (tipo_frame_desenhar == FRAME_BRE) {
        costas_y += 1.0f;
    }

    if (faxineiro->arma_equipada == ARMA_MOP && faxineiro->possui_soprador) {
        // Soprador Térmico nas costas (isolado: bocal sempre apontando para cima)
        ALLEGRO_BITMAP *spr_sop = (arma_soprador && arma_soprador->sprite) ? arma_soprador->sprite : sprites->sprite_soprador;
        if (spr_sop != NULL) {
            float larg_sop = al_get_bitmap_width(spr_sop);
            float alt_sop = al_get_bitmap_height(spr_sop);
            float sop_y = costas_y - (larg_sop * 0.5f);
            float angulo_sop_costas = -ALLEGRO_PI / 2.0f;
            int flag_sop_costas = (faxineiro->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_VERTICAL : 0;
            al_draw_rotated_bitmap(spr_sop, larg_sop / 2.0f, alt_sop / 2.0f, costas_x, sop_y, angulo_sop_costas, flag_sop_costas);
        } else {
            float sop_y = costas_y - 8.0f;
            al_draw_filled_rectangle(costas_x - 3.0f, sop_y - 8.0f, costas_x + 3.0f, sop_y + 8.0f, al_map_rgb(220, 100, 20));
            al_draw_filled_rectangle(costas_x - 2.0f, sop_y - 12.0f, costas_x + 2.0f, sop_y - 8.0f, al_map_rgb(170, 170, 170));
            al_draw_rectangle(costas_x - 3.0f, sop_y - 8.0f, costas_x + 3.0f, sop_y + 8.0f, al_map_rgb(40, 40, 40), 1.0f);
        }
    } else if (faxineiro->arma_equipada != ARMA_MOP && faxineiro->possui_mop) {
        // Mop nas costas (vertical, deslocado 50% para cima)
        if (arma_mop && arma_mop->sprite != NULL) {
            float larg_mop = al_get_bitmap_width(arma_mop->sprite);
            float alt_mop = al_get_bitmap_height(arma_mop->sprite);
            float mop_y = costas_y - (alt_mop * 0.5f);
            int flag_mop_costas = (faxineiro->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_HORIZONTAL : 0;
            al_draw_bitmap(arma_mop->sprite, costas_x - (larg_mop / 2.0f), mop_y - (alt_mop / 2.0f), flag_mop_costas);
        } else {
            float alt_mop = 28.0f;
            float mop_y = costas_y - (alt_mop * 0.5f);
            al_draw_filled_rectangle(costas_x - 2.0f, mop_y - 14.0f, costas_x + 2.0f, mop_y + 14.0f, al_map_rgb(180, 180, 180));
        }
    }

    if (faxineiro->arma_equipada != ARMA_IMA && faxineiro->possui_ima) {
        ALLEGRO_BITMAP *spr_ima = (arma_ima && arma_ima->sprite) ? arma_ima->sprite : sprites->sprite_ima;
        if (spr_ima != NULL) {
            float larg_ima = al_get_bitmap_width(spr_ima);
            float alt_ima = al_get_bitmap_height(spr_ima);
            float ima_y = costas_y - (larg_ima * 0.5f);
            float angulo_ima_costas = -ALLEGRO_PI / 2.0f;
            int flag_ima_costas = (faxineiro->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_VERTICAL : 0;
            al_draw_rotated_bitmap(spr_ima, larg_ima / 2.0f, alt_ima / 2.0f, costas_x, ima_y, angulo_ima_costas, flag_ima_costas);
        } else {
            float ima_y = costas_y - 4.0f;
            al_draw_filled_rectangle(costas_x - 4.0f, ima_y - 6.0f, costas_x - 1.5f, ima_y + 2.0f, al_map_rgb(160, 165, 175));
            al_draw_filled_rectangle(costas_x + 1.5f, ima_y - 6.0f, costas_x + 4.0f, ima_y + 2.0f, al_map_rgb(160, 165, 175));
            al_draw_filled_rectangle(costas_x - 4.0f, ima_y - 1.0f, costas_x + 4.0f, ima_y + 2.0f, al_map_rgb(130, 135, 145));
            al_draw_filled_rectangle(costas_x - 4.0f, ima_y - 6.0f, costas_x - 1.5f, ima_y - 4.0f, al_map_rgb(230, 50, 50));
            al_draw_filled_rectangle(costas_x + 1.5f, ima_y - 6.0f, costas_x + 4.0f, ima_y - 4.0f, al_map_rgb(50, 130, 240));
        }
    }
    }

    bool visivel_dano = faxineiro->morreu || (faxineiro->timer_dano <= 0) || (((faxineiro->timer_dano / 5) % 2) == 0);
    float a_spawn = faxineiro->alpha_spawn;
    if (a_spawn < 0.0f) a_spawn = 0.0f;
    if (a_spawn > 1.0f) a_spawn = 1.0f;
    ALLEGRO_COLOR tint_spawn = al_map_rgba_f(1.0f, 1.0f, 1.0f, a_spawn);

    if (visivel_dano && a_spawn > 0.001f) {
        if (tem_sprites) {
            ALLEGRO_BITMAP *sprite_final = faxineiro->sprites[tipo_frame_desenhar];
            if (sprite_final != NULL) {
                float larg_img = al_get_bitmap_width(sprite_final);
                float alt_img = al_get_bitmap_height(sprite_final);
                if (faxineiro->morreu) {
                    float chao_y = faxineiro->y + (faxineiro->h / 2.0f);
                    float angulo_morte = (faxineiro->direcao_atual == DIR_DIREITA) ? (-ALLEGRO_PI / 2.0f) : (ALLEGRO_PI / 2.0f);
                    al_draw_tinted_rotated_bitmap(sprite_final, tint_spawn, larg_img / 2.0f, alt_img / 2.0f,
                                                  faxineiro->x, chao_y - (faxineiro->body_w / 2.0f),
                                                  angulo_morte, flag_espelhamento);
                } else {
                    float draw_x = faxineiro->x - (larg_img / 2.0f);
                    float draw_y = (faxineiro->y + faxineiro->h / 2.0f) - alt_img;
                    al_draw_tinted_bitmap(sprite_final, tint_spawn, draw_x, draw_y, flag_espelhamento);
                }
            }
        } else {
            float chao_y = faxineiro->y + (faxineiro->h / 2.0f);
            unsigned char alpha_fb = (unsigned char)(a_spawn * 255.0f);
            if (faxineiro->morreu) {
                al_draw_filled_rectangle(faxineiro->x - faxineiro->body_h / 2.0f, chao_y - faxineiro->body_w,
                                         faxineiro->x + faxineiro->body_h / 2.0f, chao_y, al_map_rgba(100, 150, 255, alpha_fb));
            } else {
                al_draw_filled_rectangle(faxineiro->x - faxineiro->body_w / 2.0f, chao_y - faxineiro->body_h,
                                         faxineiro->x + faxineiro->body_w / 2.0f, chao_y, al_map_rgba(100, 150, 255, alpha_fb));
            }
        }
    }

    // Arma EQUIPADA: desenhada na mão do personagem (independentemente de possuir o Mop ou não)
    float mao_y = faxineiro->y - (faxineiro->body_h / 2.0) + 4;
    if (tipo_frame_desenhar == FRAME_BRE) mao_y += 1; else if (tipo_frame_desenhar == FRAME_WALK1) mao_y -= 2;

    float offset_arma_x = (faxineiro->direcao_atual == DIR_DIREITA) ? 7.0f : -7.0f;

    if (faxineiro->arma_equipada == ARMA_MOP && faxineiro->possui_mop) {
        float mao_x = ((faxineiro->direcao_atual == DIR_DIREITA) ? (faxineiro->x - 6.0f) : (faxineiro->x + 6.0f)) + offset_arma_x;
        if (arma_mop && arma_mop->sprite != NULL) {
            float larg_mop = al_get_bitmap_width(arma_mop->sprite);
            float alt_mop = al_get_bitmap_height(arma_mop->sprite);
            float angulo_rotacao = (faxineiro->direcao_atual == DIR_DIREITA) ? (-ALLEGRO_PI / 2.0) : (ALLEGRO_PI / 2.0);
            al_draw_rotated_bitmap(arma_mop->sprite, larg_mop / 2.0, alt_mop / 2.0, mao_x, mao_y, angulo_rotacao, flag_espelhamento);
        } else {
            al_draw_filled_rectangle(mao_x - 14.0f, mao_y - 2.0f, mao_x + 14.0f, mao_y + 2.0f, al_map_rgb(180, 180, 180));
        }
    } else if (faxineiro->arma_equipada == ARMA_SOPRADOR && faxineiro->possui_soprador) {
        ALLEGRO_BITMAP *spr_sop = (arma_soprador && arma_soprador->sprite) ? arma_soprador->sprite : sprites->sprite_soprador;
        if (spr_sop != NULL) {
            float mao_x = ((faxineiro->direcao_atual == DIR_DIREITA) ? (faxineiro->x - 6.0f) : (faxineiro->x + 6.0f)) + offset_arma_x;
            float larg_sop = al_get_bitmap_width(spr_sop);
            float alt_sop = al_get_bitmap_height(spr_sop);
            int flag_sop = (faxineiro->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_HORIZONTAL : 0;
            al_draw_bitmap(spr_sop, mao_x - (larg_sop / 2.0f), mao_y - (alt_sop / 2.0f), flag_sop);
        } else {
            float hand_x = ((faxineiro->direcao_atual == DIR_DIREITA) ? (faxineiro->x + 6.0f) : (faxineiro->x - 6.0f)) + offset_arma_x;
            if (faxineiro->direcao_atual == DIR_DIREITA) {
                al_draw_filled_rectangle(hand_x - 2.0f, mao_y - 3.0f, hand_x + 10.0f, mao_y + 3.0f, al_map_rgb(220, 100, 20));
                al_draw_filled_rectangle(hand_x + 10.0f, mao_y - 2.0f, hand_x + 14.0f, mao_y + 2.0f, al_map_rgb(180, 180, 180));
                al_draw_filled_rectangle(hand_x, mao_y + 3.0f, hand_x + 3.0f, mao_y + 7.0f, al_map_rgb(50, 50, 50));
                al_draw_rectangle(hand_x - 2.0f, mao_y - 3.0f, hand_x + 10.0f, mao_y + 3.0f, al_map_rgb(40, 40, 40), 1.0f);
            } else {
                al_draw_filled_rectangle(hand_x - 10.0f, mao_y - 3.0f, hand_x + 2.0f, mao_y + 3.0f, al_map_rgb(220, 100, 20));
                al_draw_filled_rectangle(hand_x - 14.0f, mao_y - 2.0f, hand_x - 10.0f, mao_y + 2.0f, al_map_rgb(180, 180, 180));
                al_draw_filled_rectangle(hand_x - 3.0f, mao_y + 3.0f, hand_x, mao_y + 7.0f, al_map_rgb(50, 50, 50));
                al_draw_rectangle(hand_x - 10.0f, mao_y - 3.0f, hand_x + 2.0f, mao_y + 3.0f, al_map_rgb(40, 40, 40), 1.0f);
            }
        }
        (void)soprador;
    } else if (faxineiro->arma_equipada == ARMA_IMA && faxineiro->possui_ima) {
        ALLEGRO_BITMAP *spr_ima = (arma_ima && arma_ima->sprite) ? arma_ima->sprite : sprites->sprite_ima;
        float dir_ima = (faxineiro->direcao_atual == DIR_DIREITA) ? 1.0f : -1.0f;
        float deslocamento_frente_ima = dir_ima * IMA_SPRITE_OFFSET_X;
        float hand_x = ((faxineiro->direcao_atual == DIR_DIREITA) ? (faxineiro->x + 3.0f) : (faxineiro->x - 3.0f)) + offset_arma_x + deslocamento_frente_ima;
        float bocal_x = hand_x + (dir_ima * 8.0f);

        if (spr_ima != NULL) {
            float mao_x = ((faxineiro->direcao_atual == DIR_DIREITA) ? (faxineiro->x - 5.0f) : (faxineiro->x + 5.0f)) + offset_arma_x + deslocamento_frente_ima;
            float larg_ima = al_get_bitmap_width(spr_ima);
            float alt_ima = al_get_bitmap_height(spr_ima);
            int flag_ima = (faxineiro->direcao_atual == DIR_ESQUERDA) ? ALLEGRO_FLIP_HORIZONTAL : 0;
            al_draw_bitmap(spr_ima, mao_x - (larg_ima / 2.0f), mao_y - (alt_ima / 2.0f), flag_ima);
            bocal_x = mao_x + (dir_ima * ((larg_ima * 0.5f) + 1.0f));
        } else {
            if (faxineiro->direcao_atual == DIR_DIREITA) {
                al_draw_filled_rectangle(hand_x - 2.0f, mao_y - 4.0f, hand_x + 1.0f, mao_y + 4.0f, al_map_rgb(130, 135, 145));
                al_draw_filled_rectangle(hand_x + 1.0f, mao_y - 4.0f, hand_x + 8.0f, mao_y - 1.5f, al_map_rgb(160, 165, 175));
                al_draw_filled_rectangle(hand_x + 1.0f, mao_y + 1.5f, hand_x + 8.0f, mao_y + 4.0f, al_map_rgb(160, 165, 175));
                al_draw_filled_rectangle(hand_x + 5.5f, mao_y - 4.0f, hand_x + 8.0f, mao_y - 1.5f, al_map_rgb(230, 50, 50));
                al_draw_filled_rectangle(hand_x + 5.5f, mao_y + 1.5f, hand_x + 8.0f, mao_y + 4.0f, al_map_rgb(50, 130, 240));
            } else {
                al_draw_filled_rectangle(hand_x - 1.0f, mao_y - 4.0f, hand_x + 2.0f, mao_y + 4.0f, al_map_rgb(130, 135, 145));
                al_draw_filled_rectangle(hand_x - 8.0f, mao_y - 4.0f, hand_x - 1.0f, mao_y - 1.5f, al_map_rgb(160, 165, 175));
                al_draw_filled_rectangle(hand_x - 8.0f, mao_y + 1.5f, hand_x - 1.0f, mao_y + 4.0f, al_map_rgb(160, 165, 175));
                al_draw_filled_rectangle(hand_x - 8.0f, mao_y - 4.0f, hand_x - 5.5f, mao_y - 1.5f, al_map_rgb(230, 50, 50));
                al_draw_filled_rectangle(hand_x - 8.0f, mao_y + 1.5f, hand_x - 5.5f, mao_y + 4.0f, al_map_rgb(50, 130, 240));
            }
        }

        if (faxineiro->ima_ativo) {
            float t_mag = (float)al_get_time();
            // Cone/feixe translúcido em tons de cinza/prata com baixa opacidade simulando distorção no ar
            float alcance_cone = 34.0f;
            float ponta_x = bocal_x + (dir_ima * alcance_cone);
            al_draw_filled_triangle(bocal_x, mao_y,
                                    ponta_x, mao_y - 11.0f,
                                    ponta_x, mao_y + 11.0f,
                                    al_map_rgba(185, 192, 202, 22));
            al_draw_filled_triangle(bocal_x, mao_y,
                                    bocal_x + (dir_ima * 22.0f), mao_y - 7.0f,
                                    bocal_x + (dir_ima * 22.0f), mao_y + 7.0f,
                                    al_map_rgba(215, 220, 228, 28));

            // Arcos/ondas magnéticas convergindo em direção ao ímã (cinza claro/prata translúcido)
            for (int w = 0; w < IMA_CAMPO_LINHAS; w++) {
                float fase = fmodf((t_mag * 2.4f) + ((float)w * 0.333f), 1.0f);
                float progresso_onda = 1.0f - fase; // converge de longe para perto do bocal
                float dist_onda = 4.0f + (progresso_onda * 28.0f);
                float meia_alt = 4.0f + (progresso_onda * 7.5f);
                float curvatura = dir_ima * (2.5f + progresso_onda * 2.5f);
                float wx = bocal_x + (dir_ima * dist_onda);
                float env_alpha = sinf(progresso_onda * (float)ALLEGRO_PI);
                unsigned char alpha_onda = clamp_canal_rgb(25.0f + (55.0f * env_alpha));
                ALLEGRO_COLOR cor_onda = al_map_rgba(205, 210, 218, alpha_onda);
                ALLEGRO_COLOR cor_halo = al_map_rgba(160, 166, 176, (unsigned char)(alpha_onda / 2));

                al_draw_line(wx - curvatura, mao_y - meia_alt, wx, mao_y, cor_onda, 1.0f);
                al_draw_line(wx, mao_y, wx - curvatura, mao_y + meia_alt, cor_onda, 1.0f);
                al_draw_line(wx - curvatura - dir_ima, mao_y - (meia_alt * 0.75f),
                             wx - dir_ima, mao_y + (meia_alt * 0.75f), cor_halo, 1.0f);
            }

            for (int l = 0; l < IMA_CAMPO_LINHAS; l++) {
                float fase_linha = fmodf((t_mag * 1.6f) + ((float)l * 0.37f), 1.0f);
                float alcance_linha = 12.0f + (fase_linha * 26.0f);
                float altura_linha = 4.0f + ((float)l * 4.0f);
                unsigned char alpha_linha = (unsigned char)(IMA_CAMPO_ALPHA_BASE + (IMA_CAMPO_ALPHA_OSC * (1.0f - fase_linha)));
                ALLEGRO_COLOR cor_linha = al_map_rgba(190, 198, 210, alpha_linha);
                al_draw_line(bocal_x + (dir_ima * 6.0f), mao_y - altura_linha,
                             bocal_x + (dir_ima * alcance_linha), mao_y - altura_linha - 1.0f, cor_linha, 1.0f);
                al_draw_line(bocal_x + (dir_ima * 6.0f), mao_y + altura_linha,
                             bocal_x + (dir_ima * alcance_linha), mao_y + altura_linha + 1.0f, cor_linha, 1.0f);
            }
        }
    }
    }

    desenhar_particulas(particulas, max_particulas);

    if (sala_atual == BANHEIROS_SALA_ID) {
        if (sprites->sprite_prop3) {
            float pw = (float)al_get_bitmap_width(sprites->sprite_prop3);
            float ph = (float)al_get_bitmap_height(sprites->sprite_prop3);
            float novo_w = BANHEIROS_PROP3_USAR_TAMANHO_FIXO ? (BANHEIROS_PROP3_W * BANHEIROS_PROP3_ESCALA) : (pw * BANHEIROS_PROP3_ESCALA);
            float novo_h = BANHEIROS_PROP3_USAR_TAMANHO_FIXO ? (BANHEIROS_PROP3_H * BANHEIROS_PROP3_ESCALA) : (ph * BANHEIROS_PROP3_ESCALA);
            al_draw_scaled_bitmap(sprites->sprite_prop3, 0.0f, 0.0f, pw, ph, BANHEIROS_PROP3_X, BANHEIROS_PROP3_Y, novo_w, novo_h, 0);
        } else {
            float dw = BANHEIROS_PROP3_W * BANHEIROS_PROP3_ESCALA;
            float dh = BANHEIROS_PROP3_H * BANHEIROS_PROP3_ESCALA;
            al_draw_filled_rectangle(BANHEIROS_PROP3_X, BANHEIROS_PROP3_Y, BANHEIROS_PROP3_X + dw, BANHEIROS_PROP3_Y + dh, al_map_rgb(90, 90, 100));
        }
    }

    if (sala_atual == 1 && prop_na_frente) {
        if (sprites->sprite_prop1) {
            float pw = al_get_bitmap_width(sprites->sprite_prop1);
            float ph = al_get_bitmap_height(sprites->sprite_prop1);
            float novo_w = 73.0;
            float novo_h = 42.0;
            al_draw_scaled_bitmap(sprites->sprite_prop1, 0, 0, pw, ph, 322.0, 161.0, novo_w, novo_h, 0);
        }
    }
    if (sala_atual == ELETRICA_SALA_ID && ELETRICA_PROP2_NA_FRENTE) {
        if (sprites->sprite_prop2) {
            float pw = (float)al_get_bitmap_width(sprites->sprite_prop2);
            float ph = (float)al_get_bitmap_height(sprites->sprite_prop2);
            float novo_w = ELETRICA_PROP2_USAR_TAMANHO_FIXO ? (ELETRICA_PROP2_W * ELETRICA_PROP2_ESCALA) : (pw * ELETRICA_PROP2_ESCALA);
            float novo_h = ELETRICA_PROP2_USAR_TAMANHO_FIXO ? (ELETRICA_PROP2_H * ELETRICA_PROP2_ESCALA) : (ph * ELETRICA_PROP2_ESCALA);
            al_draw_scaled_bitmap(sprites->sprite_prop2, 0.0f, 0.0f, pw, ph, ELETRICA_PROP2_X, ELETRICA_PROP2_Y, novo_w, novo_h, 0);
        } else if (ELETRICA_PROP2_MOSTRAR_FALLBACK) {
            float dw = ELETRICA_PROP2_W * ELETRICA_PROP2_ESCALA;
            float dh = ELETRICA_PROP2_H * ELETRICA_PROP2_ESCALA;
            float px1 = ELETRICA_PROP2_X;
            float py1 = ELETRICA_PROP2_Y;
            float px2 = px1 + dw;
            float py2 = py1 + dh;
            al_draw_filled_rectangle(px1, py1 + 6.0f, px2, py2, al_map_rgb(42, 48, 58));
            al_draw_rectangle(px1, py1 + 6.0f, px2, py2, al_map_rgb(95, 110, 130), 1.0f);
            al_draw_filled_rectangle(px1 + 4.0f, py1 + 10.0f, px1 + 22.0f, py2 - 4.0f, al_map_rgb(30, 35, 44));
            al_draw_filled_rectangle(px2 - 22.0f, py1 + 10.0f, px2 - 4.0f, py2 - 4.0f, al_map_rgb(30, 35, 44));
            al_draw_line(px1 + 2.0f, py1 + 8.0f, px2 - 2.0f, py1 + 8.0f, al_map_rgb(220, 175, 45), 1.0f);
        }
    }

    for (int t = 0; t < max_textos; t++) {
        if (!textos[t].ativo) continue;
        unsigned char opacidade = (unsigned char)textos[t].alpha;
        unsigned char cr, cg, cb;
        al_unmap_rgb(textos[t].cor, &cr, &cg, &cb);
        al_draw_text(fonte, al_map_rgba(cr, cg, cb, opacidade), textos[t].x, textos[t].y, ALLEGRO_ALIGN_CENTRE, textos[t].texto);
    }

    if (mostrar_hitbox && estado_fade == 0) {
        al_draw_rectangle(faxineiro->x - faxineiro->w / 2, faxineiro->y - faxineiro->h / 2, faxineiro->x + faxineiro->w / 2, faxineiro->y + faxineiro->h / 2, al_map_rgb(0, 255, 0), 1.0);
        float body_top = (faxineiro->y + faxineiro->h / 2) - faxineiro->body_h;
        al_draw_rectangle(faxineiro->x - faxineiro->body_w / 2, body_top, faxineiro->x + faxineiro->body_w / 2, faxineiro->y + faxineiro->h / 2, al_map_rgb(0, 255, 255), 1.0);

        if (refis_agua) {
            for (int i = 0; i < total_refis; i++) {
                Coletavel *refil_agua = &refis_agua[i];
                if (refil_agua->ativo && refil_agua->sala == sala_atual) {
                    al_draw_rectangle(refil_agua->x, refil_agua->y, refil_agua->x + refil_agua->w, refil_agua->y + refil_agua->h, al_map_rgb(60, 160, 255), 1.0f);
                    al_draw_text(fonte, al_map_rgb(100, 200, 255), refil_agua->x + refil_agua->w / 2.0f, refil_agua->y - 10, ALLEGRO_ALIGN_CENTRE, "Refil Agua");
                }
            }
        }
        if (baterias) {
            for (int i = 0; i < total_baterias; i++) {
                Coletavel *bateria = &baterias[i];
                if (bateria->ativo && bateria->sala == sala_atual) {
                    al_draw_rectangle(bateria->x, bateria->y, bateria->x + bateria->w, bateria->y + bateria->h, al_map_rgb(255, 220, 50), 1.0f);
                    al_draw_text(fonte, al_map_rgb(255, 220, 50), bateria->x + bateria->w / 2.0f, bateria->y - 10, ALLEGRO_ALIGN_CENTRE, "Bateria");
                }
            }
        }
        if (kit_medico) {
            for (int i = 0; i < TOTAL_KITS_MEDICOS_MAPA; i++) {
                Coletavel *kit = &kit_medico[i];
                if (kit->ativo && kit->sala == sala_atual) {
                    al_draw_rectangle(kit->x, kit->y, kit->x + kit->w, kit->y + kit->h, al_map_rgb(255, 100, 100), 1.0f);
                    al_draw_text(fonte, al_map_rgb(255, 100, 100), kit->x + kit->w / 2.0f, kit->y - 10, ALLEGRO_ALIGN_CENTRE, "Kit Medico");
                }
            }
        }
        if (pilula_antirad && pilula_antirad->ativo && pilula_antirad->sala == sala_atual) {
            al_draw_rectangle(pilula_antirad->x, pilula_antirad->y, pilula_antirad->x + pilula_antirad->w, pilula_antirad->y + pilula_antirad->h, al_map_rgb(50, 230, 80), 1.0f);
            al_draw_text(fonte, al_map_rgb(50, 230, 80), pilula_antirad->x + pilula_antirad->w / 2.0f, pilula_antirad->y - 10, ALLEGRO_ALIGN_CENTRE, "Anti-Rad");
        }
        if (arma_soprador && arma_soprador->no_chao && arma_soprador->sala_origem == sala_atual) {
            al_draw_rectangle(arma_soprador->x - 7.0f, arma_soprador->y - 8.0f, arma_soprador->x + 9.0f, arma_soprador->y, al_map_rgb(255, 150, 50), 1.0f);
            al_draw_text(fonte, al_map_rgb(255, 150, 50), arma_soprador->x + 1.0f, arma_soprador->y - 18, ALLEGRO_ALIGN_CENTRE, "Soprador");
        }
        if (arma_ima && arma_ima->no_chao && arma_ima->sala_origem == sala_atual) {
            al_draw_rectangle(arma_ima->x - 6.0f, arma_ima->y - 10.0f, arma_ima->x + 6.0f, arma_ima->y, al_map_rgb(100, 200, 255), 1.0f);
            al_draw_text(fonte, al_map_rgb(100, 200, 255), arma_ima->x, arma_ima->y - 18, ALLEGRO_ALIGN_CENTRE, "ima");
        }

        for (int e = 0; e < total_escadas; e++) {
            if (escadas[e].sala != sala_atual) continue;
            Escada esc = escadas[e];
            al_draw_rectangle(esc.x, esc.y, esc.x + esc.w, esc.y + esc.h, al_map_rgb(100, 255, 180), 1.0);
        }

        if (sala_atual == 10) {
            float parede_x = ESTUFA_PAREDE_INVISIVEL_X;
            al_draw_filled_rectangle(parede_x - 2.0f, 0.0f, parede_x + 2.0f, 254.0f, al_map_rgba(255, 60, 120, 90));
            al_draw_rectangle(parede_x - 2.0f, 0.0f, parede_x + 2.0f, 254.0f, al_map_rgb(255, 80, 140), 1.0f);
            al_draw_line(parede_x, 0.0f, parede_x, 254.0f, al_map_rgb(255, 220, 235), 1.0f);
            al_draw_textf(fonte, al_map_rgb(255, 110, 160), parede_x + 5.0f, 118.0f, ALLEGRO_ALIGN_LEFT,
                          "Parede %.0f%% (X=%.0f)", ESTUFA_PAREDE_INVISIVEL_PCT * 100.0f, parede_x);
            al_draw_filled_rectangle(ESTUFA_POCA_X, ESTUFA_POCA_Y,
                                     ESTUFA_POCA_X + ESTUFA_POCA_W, ESTUFA_POCA_Y + ESTUFA_POCA_H,
                                     al_map_rgba_f(0.20f, 0.55f, 1.0f, 0.30f));
            al_draw_rectangle(ESTUFA_POCA_X, ESTUFA_POCA_Y,
                              ESTUFA_POCA_X + ESTUFA_POCA_W, ESTUFA_POCA_Y + ESTUFA_POCA_H,
                              al_map_rgb(70, 175, 255), 1.0f);
            al_draw_textf(fonte, al_map_rgb(90, 195, 255),
                          ESTUFA_POCA_X + (ESTUFA_POCA_W * 0.5f), ESTUFA_POCA_Y - 11.0f,
                          ALLEGRO_ALIGN_CENTRE, "Poca Molhada (Reativo_Agua) %.1fs",
                          ESTUFA_POCA_INTERVALO_EXPLOSAO_SEG);
        }
        if (sala_atual == ELETRICA_SALA_ID) {
            ALLEGRO_COLOR cor_dbg_chq = (ELETRICA_CHOQUE_SEMPRE_ATIVO || !puzzle_eletrica_resolvido)
                ? al_map_rgb(255, 240, 60)
                : al_map_rgb(80, 220, 120);
            al_draw_rectangle(ELETRICA_CHOQUE_X1, ELETRICA_CHOQUE_TOPO_Y,
                              ELETRICA_CHOQUE_X2, ELETRICA_CHOQUE_BASE_Y, cor_dbg_chq, 1.0f);
            al_draw_text(fonte, cor_dbg_chq, ELETRICA_CHOQUE_X,
                         ELETRICA_CHOQUE_TOPO_Y - 10.0f, ALLEGRO_ALIGN_CENTRE,
                         (ELETRICA_CHOQUE_SEMPRE_ATIVO || !puzzle_eletrica_resolvido) ? "Choque Ativo" : "Choque OFF");
            al_draw_rectangle(ELETRICA_PROP2_X, ELETRICA_PROP2_Y,
                              ELETRICA_PROP2_X + (ELETRICA_PROP2_W * ELETRICA_PROP2_ESCALA),
                              ELETRICA_PROP2_Y + (ELETRICA_PROP2_H * ELETRICA_PROP2_ESCALA),
                              al_map_rgb(180, 140, 255), 1.0f);
            al_draw_text(fonte, al_map_rgb(180, 140, 255),
                         ELETRICA_PROP2_X + (ELETRICA_PROP2_W * ELETRICA_PROP2_ESCALA * 0.5f),
                         ELETRICA_PROP2_Y - 10.0f, ALLEGRO_ALIGN_CENTRE, "prop2");
        }
        if (sala_atual == LAB_LIQUIDO_SALA_ID) {
            al_draw_filled_rectangle(LAB_LIQUIDO_CAIXA_X1, LAB_LIQUIDO_CAIXA_Y1,
                                     LAB_LIQUIDO_CAIXA_X2, LAB_LIQUIDO_CAIXA_Y2,
                                     al_map_rgba_f(0.25f, 0.75f, 1.0f, 0.16f));
            al_draw_rectangle(LAB_LIQUIDO_CAIXA_X1, LAB_LIQUIDO_CAIXA_Y1,
                              LAB_LIQUIDO_CAIXA_X2, LAB_LIQUIDO_CAIXA_Y2,
                              al_map_rgb(80, 220, 255), 1.0f);
            al_draw_textf(fonte, al_map_rgb(80, 220, 255),
                          (LAB_LIQUIDO_CAIXA_X1 + LAB_LIQUIDO_CAIXA_X2) * 0.5f, LAB_LIQUIDO_CAIXA_Y1 - 10.0f,
                          ALLEGRO_ALIGN_CENTRE, "Caixa Liquidos [%d]", sala_atual);
        }
        if (sala_atual == LAB_GASOSO_SALA_ID) {
            al_draw_filled_rectangle(LAB_GASOSO_CAIXA_X1, LAB_GASOSO_CAIXA_Y1,
                                     LAB_GASOSO_CAIXA_X2, LAB_GASOSO_CAIXA_Y2,
                                     al_map_rgba_f(0.25f, 0.75f, 1.0f, 0.16f));
            al_draw_rectangle(LAB_GASOSO_CAIXA_X1, LAB_GASOSO_CAIXA_Y1,
                              LAB_GASOSO_CAIXA_X2, LAB_GASOSO_CAIXA_Y2,
                              al_map_rgb(80, 220, 255), 1.0f);
            al_draw_textf(fonte, al_map_rgb(80, 220, 255),
                          (LAB_GASOSO_CAIXA_X1 + LAB_GASOSO_CAIXA_X2) * 0.5f, LAB_GASOSO_CAIXA_Y1 - 10.0f,
                          ALLEGRO_ALIGN_CENTRE, "Caixa Gasosos [%d]", sala_atual);
        }

        for (int p = 0; p < total_portas; p++) {
            if (portas[p].sala_origem != sala_atual) continue;
            Porta porta = portas[p];
            ALLEGRO_COLOR cor_hit_porta = (porta.tipo == 2) ? al_map_rgb(255, 100, 255) : al_map_rgb(255, 200, 0);
            al_draw_rectangle(porta.x, porta.y, porta.x + porta.w, porta.y + porta.h, cor_hit_porta, 1.0);
            float tx = porta.x + porta.w / 2.0;
            int align = ALLEGRO_ALIGN_CENTRE;
            if (porta.x < 60) { tx = porta.x + 2; align = ALLEGRO_ALIGN_LEFT; }
            else if (porta.x + porta.w > largura_camera - 60) { tx = porta.x + porta.w - 2; align = ALLEGRO_ALIGN_RIGHT; }
            float ty = (porta.y > 14) ? (porta.y - 12) : (porta.y + porta.h + 2);
            if (porta.tipo == 2) {
                const char *acao = (porta.y < ALTURA_MAPA / 2.0) ? "Subir" : "Descer";
                al_draw_textf(fonte, al_map_rgb(255, 150, 255), porta.x + porta.w + 4, (porta.y < ALTURA_MAPA / 2.0) ? (porta.y + 4) : (porta.y - 10), ALLEGRO_ALIGN_LEFT, "%s [%d]", acao, porta.destino_sala);
            } else if (sala_atual >= 26 && sala_atual <= 30) {
                al_draw_textf(fonte, al_map_rgb(255, 220, 100), tx, ty, align, "Voltar ao Hall [%d]", porta.destino_sala);
            } else {
                al_draw_textf(fonte, al_map_rgb(255, 220, 100), tx, ty, align, "[%d]", porta.destino_sala);
            }
            if (porta.jogador_perto) {
                // Deslocado para Y=84 para não sobrepor o HUD
                al_draw_textf(fonte, al_map_rgb(255, 220, 100), 10, 84, ALLEGRO_ALIGN_LEFT, "Porta -> Sala %d: %s", porta.destino_sala, obter_nome_sala(porta.destino_sala));
            }
        }

        al_draw_text(fonte, al_map_rgb(255, 255, 0), largura_camera / 2.0, 10, ALLEGRO_ALIGN_CENTRE, "DEBUG MODE");
        // Deslocado para Y=72 para não sobrepor o HUD de status
        al_draw_textf(fonte, al_map_rgb(0, 255, 100), 10, 72, ALLEGRO_ALIGN_LEFT, "Sala %d: %s", sala_atual, obter_nome_sala(sala_atual));
        al_draw_textf(fonte, al_map_rgb(0, 255, 255), largura_camera - 10, 10, ALLEGRO_ALIGN_RIGHT, "Ambiente: %.1f C", TEMP_ESTACAO);
        al_draw_textf(fonte, al_map_rgb(255, 150, 150), faxineiro->x, faxineiro->y - faxineiro->h / 2 - 15, ALLEGRO_ALIGN_CENTRE, "%.1f C", TEMP_JOGADOR);

    bool pular_desenho_anomalia = (sala_atual == BANHEIROS_SALA_ID && anomalia && anomalia->ativo &&
                                   anomalia->sala_origem == BANHEIROS_SALA_ID && anomalia->estado_atual == LIQUIDO);
    if (sala_atual == anomalia->sala_origem && anomalia->ativo && !pular_desenho_anomalia) {
            al_draw_textf(fonte, al_map_rgb(255, 150, 150), anomalia->x, anomalia->y - anomalia->h / 2 - 15, ALLEGRO_ALIGN_CENTRE, "%.1f C (HP: %.0f)", anomalia->temperatura, anomalia->hp);
        }
    }

    // Transformação para UI em coordenadas de tela fixas (480x270)
    ALLEGRO_TRANSFORM camera_ui;
    al_identity_transform(&camera_ui);
    al_scale_transform(&camera_ui, (float)LARGURA_JANELA / LARGURA_MAPA, (float)ALTURA_JANELA / ALTURA_MAPA);
    al_use_transform(&camera_ui);

    // --- HUD Superior Esquerdo (Pixel Art + Preenchimentos Dinâmicos por Código) ---
    desenhar_hud_jogador(faxineiro, sprites);

    if (anomalia && anomalia->ativo && !anomalia->morto && sala_atual == anomalia->sala_origem &&
        anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO) {
        float barra_x1 = 145.0f;
        float barra_x2 = 335.0f;
        float barra_y1 = 8.0f;
        float barra_y2 = 16.0f;
        float fracao_vida = (anomalia->hp_max > 0.0f) ? (anomalia->hp / anomalia->hp_max) : 0.0f;
        if (fracao_vida < 0.0f) fracao_vida = 0.0f;
        if (fracao_vida > 1.0f) fracao_vida = 1.0f;

        al_draw_filled_rectangle(barra_x1, barra_y1, barra_x2, barra_y2, al_map_rgb(24, 10, 24));
        al_draw_filled_rectangle(barra_x1 + 1.0f, barra_y1 + 1.0f,
                                 barra_x1 + 1.0f + ((barra_x2 - barra_x1 - 2.0f) * fracao_vida),
                                 barra_y2 - 1.0f, anomalia->boss_fase == 2
                                 ? al_map_rgb(255, 120, 40) : al_map_rgb(200, 55, 90));
        al_draw_rectangle(barra_x1, barra_y1, barra_x2, barra_y2, al_map_rgb(235, 200, 255), 1.0f);
        if (fonte) {
            char nome_boss[64];
            if (anomalia->boss_fase == 2) {
                snprintf(nome_boss, sizeof(nome_boss), "%s - %.0f°C", FALA_BOSS_ZERO_NOME,
                         anomalia->temperatura);
            } else {
                snprintf(nome_boss, sizeof(nome_boss), "%s", FALA_BOSS_ZERO_NOME);
            }
            al_draw_text(fonte, al_map_rgb(235, 210, 255), LARGURA_MAPA * 0.5f, 18.0f,
                         ALLEGRO_ALIGN_CENTRE, nome_boss);
        }
    }

    if (anomalia && sala_atual == anomalia->sala_origem &&
        anomalia->tipo_grupo_gameplay == GRUPO_GP_BOSS_ZERO &&
        anomalia->boss_vitoria_timer > 0.0f && fonte) {
        float intensidade = anomalia->boss_vitoria_timer / BOSS_ZERO_AVISO_SEG;
        if (intensidade < 0.0f) intensidade = 0.0f;
        if (intensidade > 1.0f) intensidade = 1.0f;
        unsigned char alpha = (unsigned char)(255.0f * intensidade);
        al_draw_filled_rectangle(120.0f, 34.0f, 360.0f, 54.0f, al_map_rgba(6, 28, 12, alpha / 2));
        al_draw_text(fonte, al_map_rgba(70, 255, 110, alpha), LARGURA_MAPA * 0.5f, 36.0f,
                     ALLEGRO_ALIGN_CENTRE, FALA_BOSS_ZERO_NEUTRALIZADO);
    }

    // --- Visor / Scanner Químico (Canto Superior Direito) ---
    desenhar_visor_scanner(modo_scanner, tempo_scan, elemento_foco_id, elemento_descoberto, anomalia, fonte, sprites);

    // --- Sistema de Contexto: Balão de Fala do Faxineiro e Prompts com Zoom Tutorial ---
    if (modo_contexto == CONTEXTO_FALA_FAXINEIRO) {
        desenhar_caixa_fala_faxineiro(sala_atual, texto_fala_faxineiro, faxineiro, anomalia,
                                      cam_x, cam_y, view_w, view_h, fonte);
    } else if (modo_contexto == CONTEXTO_SALA1_ZOOM_SCAN && anomalia && anomalia->ativo && modo_scanner != SCANNER_ESCANEANDO) {
        desenhar_prompt_zoom_contextual(FALA_PROMPT_ZOOM_SCAN, anomalia->x, (anomalia->y - (anomalia->h * 0.5f)) - 12.0f,
                                        cam_x, cam_y, view_w, view_h, fonte);
    } else if (modo_contexto == CONTEXTO_IMA_ZOOM && faxineiro) {
        float player_top_w = (faxineiro->y + (faxineiro->h * 0.5f)) - faxineiro->body_h;
        desenhar_prompt_zoom_contextual(FALA_PROMPT_ZOOM_IMA, faxineiro->x, player_top_w,
                                        cam_x, cam_y, view_w, view_h, fonte);
    }

    // --- Modal do Terminal de Emergência da Sala 9 ---
    if (terminal_sala9_aberto && sala_atual == 9 && fonte) {
        float px1 = 56.0f, py1 = 92.0f, px2 = 424.0f, py2 = 178.0f;
        al_draw_filled_rectangle(px1, py1, px2, py2, al_map_rgba(14, 10, 14, 235));
        al_draw_rectangle(px1, py1, px2, py2, al_map_rgb(220, 45, 45), 1.5f);
        al_draw_rectangle(px1 + 3.0f, py1 + 3.0f, px2 - 3.0f, py2 - 3.0f, al_map_rgba(140, 30, 30, 180), 1.0f);

        al_draw_text(fonte, al_map_rgb(255, 70, 70), LARGURA_MAPA / 2.0f, py1 + 22.0f,
                     ALLEGRO_ALIGN_CENTRE, FALA_TERMINAL_SALA9_TITULO);
        al_draw_text(fonte, al_map_rgb(235, 220, 220), LARGURA_MAPA / 2.0f, py1 + 46.0f,
                     ALLEGRO_ALIGN_CENTRE, FALA_TERMINAL_SALA9_MSG);
    }

    // --- Modal do Terminal da Central (Sala 21) - 2/3 chat + 1/3 SecurityAI ---
    if (terminal_central_aberto && sala_atual == CENTRAL_SALA_ID && fonte) {
        float px1 = TERMINAL_CENTRAL_MODAL_X1, py1 = TERMINAL_CENTRAL_MODAL_Y1;
        float px2 = TERMINAL_CENTRAL_MODAL_X2, py2 = TERMINAL_CENTRAL_MODAL_Y2 + 12.0f;
        float split_x = TERMINAL_CENTRAL_SPLIT_X;
        float pad = 6.0f;
        float chat_x1 = px1 + pad, chat_x2 = split_x - pad - TERMINAL_CENTRAL_SCROLLBAR_W - 4.0f;
        float ia_x1 = split_x + pad, ia_x2 = px2 - pad;
        float chat_w = chat_x2 - chat_x1;
        float ia_w = ia_x2 - ia_x1;
        float fs = TERMINAL_CENTRAL_FONTE_ESCALA;
        float lh = 10.0f * fs + 2.0f;

        al_draw_filled_rectangle(px1, py1, px2, py2, al_map_rgba(8, 14, 18, 242));
        al_draw_rectangle(px1, py1, px2, py2, al_map_rgb(70, 190, 200), 1.5f);
        al_draw_line(split_x, py1 + 20.0f, split_x, py2 - 18.0f, al_map_rgba(70, 190, 200, 140), 1.0f);

        ALLEGRO_TRANSFORM old_t, t;
        al_copy_transform(&old_t, al_get_current_transform());
        al_copy_transform(&t, &old_t);
        al_scale_transform(&t, fs, fs);

        al_use_transform(&t);
        al_draw_text(fonte, al_map_rgb(120, 240, 255), (px1 + (split_x - px1) * 0.5f) / fs, (py1 + 6.0f) / fs,
                     ALLEGRO_ALIGN_CENTRE, FALA_TERMINAL_CENTRAL_TITULO);
        al_draw_text(fonte, al_map_rgb(255, 160, 80), (split_x + (px2 - split_x) * 0.5f) / fs, (py1 + 6.0f) / fs,
                     ALLEGRO_ALIGN_CENTRE, FALA_TERMINAL_SECURITYAI_TITULO);
        al_use_transform(&old_t);
        al_draw_line(px1 + 6.0f, py1 + 18.0f, px2 - 6.0f, py1 + 18.0f, al_map_rgba(70, 190, 200, 140), 1.0f);

        /* Chat principal (2/3) com histórico e scroll */
        float chat_top = py1 + 22.0f;
        float chat_bottom = TERMINAL_CENTRAL_INPUT_Y1 - 6.0f;
        int max_vis = (int)((chat_bottom - chat_top) / lh);
        if (max_vis < 1) max_vis = 1;

        typedef struct { char txt[128]; unsigned char tipo; } LinhaChat;
        LinhaChat linhas_vis[256];
        int total_linhas = 0;
        char linhas_c[8][96];
        const char *msgs[4] = { FALA_TERMINAL_CENTRAL_L1, FALA_TERMINAL_CENTRAL_L2,
                                FALA_TERMINAL_CENTRAL_L3, FALA_TERMINAL_CENTRAL_L4 };
        for (int m = 0; m < 4; m++) {
            unsigned char tipo_msg = 1;
            if (strncmp(msgs[m], "neuron:", 7) == 0 ||
                strncmp(msgs[m], "Neuron:", 7) == 0 ||
                strncmp(msgs[m], "NEURON:", 7) == 0) {
                tipo_msg = 0;
            }
            int nl = quebrar_texto_balao_fala(fonte, msgs[m], fs, chat_w, linhas_c, 8);
            for (int i = 0; i < nl && total_linhas < 256; i++) {
                strncpy(linhas_vis[total_linhas].txt, linhas_c[i], 127);
                linhas_vis[total_linhas].txt[127] = '\0';
                linhas_vis[total_linhas].tipo = tipo_msg;
                total_linhas++;
            }
        }
        for (int h = 0; h < terminal_central_historico_total; h++) {
            int nl = quebrar_texto_balao_fala(fonte, terminal_central_historico[h], fs, chat_w, linhas_c, 8);
            unsigned char tipo = terminal_central_historico_tipo ? terminal_central_historico_tipo[h] : 1;
            for (int i = 0; i < nl && total_linhas < 256; i++) {
                strncpy(linhas_vis[total_linhas].txt, linhas_c[i], 127);
                linhas_vis[total_linhas].txt[127] = '\0';
                linhas_vis[total_linhas].tipo = tipo;
                total_linhas++;
            }
        }

        int scroll = terminal_central_scroll;
        int max_scroll = total_linhas - max_vis;
        if (max_scroll < 0) max_scroll = 0;
        if (scroll > max_scroll) scroll = max_scroll;
        if (scroll < 0) scroll = 0;

        al_use_transform(&t);
        for (int i = 0; i < max_vis && (scroll + i) < total_linhas; i++) {
            LinhaChat *lc = &linhas_vis[scroll + i];
            ALLEGRO_COLOR cor = (lc->tipo == 0) ? al_map_rgb(90, 255, 120) : al_map_rgb(255, 255, 255);
            al_draw_text(fonte, cor, chat_x1 / fs, (chat_top + i * lh) / fs, ALLEGRO_ALIGN_LEFT, lc->txt);
        }
        al_use_transform(&old_t);

        /* Scrollbar */
        float sb_x1 = split_x - pad - TERMINAL_CENTRAL_SCROLLBAR_W;
        float sb_x2 = split_x - pad;
        al_draw_filled_rectangle(sb_x1, chat_top, sb_x2, chat_bottom, al_map_rgba(30, 45, 50, 180));
        if (max_scroll > 0) {
            float thumb_h = (chat_bottom - chat_top) * ((float)max_vis / (float)total_linhas);
            if (thumb_h < 12.0f) thumb_h = 12.0f;
            float track = (chat_bottom - chat_top) - thumb_h;
            float thumb_y = chat_top + track * ((float)scroll / (float)max_scroll);
            al_draw_filled_rectangle(sb_x1 + 1.0f, thumb_y, sb_x2 - 1.0f, thumb_y + thumb_h, al_map_rgb(120, 210, 220));
        }

        /* Campo de texto */
        al_draw_filled_rectangle(TERMINAL_CENTRAL_INPUT_X1, TERMINAL_CENTRAL_INPUT_Y1,
                                 TERMINAL_CENTRAL_INPUT_X2, TERMINAL_CENTRAL_INPUT_Y2, al_map_rgba(20, 35, 40, 220));
        al_draw_rectangle(TERMINAL_CENTRAL_INPUT_X1, TERMINAL_CENTRAL_INPUT_Y1,
                          TERMINAL_CENTRAL_INPUT_X2, TERMINAL_CENTRAL_INPUT_Y2, al_map_rgb(90, 180, 190), 1.0f);
        const char *input_txt = (terminal_central_input && terminal_central_input[0]) ? terminal_central_input : FALA_TERMINAL_CENTRAL_INPUT_HINT;
        ALLEGRO_COLOR input_cor = (terminal_central_input && terminal_central_input[0]) ? al_map_rgb(235, 245, 245) : al_map_rgb(130, 150, 150);
        char input_draw[64];
        strncpy(input_draw, input_txt, sizeof(input_draw) - 1); input_draw[sizeof(input_draw) - 1] = '\0';
        while ((int)strlen(input_draw) > 0 && al_get_text_width(fonte, input_draw) * fs > (TERMINAL_CENTRAL_INPUT_X2 - TERMINAL_CENTRAL_INPUT_X1 - 10.0f)) {
            memmove(input_draw, input_draw + 1, strlen(input_draw));
        }
        al_use_transform(&t);
        al_draw_text(fonte, input_cor, (TERMINAL_CENTRAL_INPUT_X1 + 4.0f) / fs, (TERMINAL_CENTRAL_INPUT_Y1 + 4.0f) / fs, ALLEGRO_ALIGN_LEFT, input_draw);
        al_use_transform(&old_t);

        /* Painel SecurityAI (1/3) */
        float y_ia = py1 + 24.0f;
        float ia_bottom = TERMINAL_CENTRAL_BTN_Y1 - 6.0f;
        const char *ia_msgs[2] = { FALA_TERMINAL_SECURITYAI_STATUS, FALA_TERMINAL_SECURITYAI_AGUARDO };
        for (int m = 0; m < 2 && y_ia < ia_bottom; m++) {
            int nl = quebrar_texto_balao_fala(fonte, ia_msgs[m], fs, ia_w, linhas_c, 8);
            for (int i = 0; i < nl && y_ia < ia_bottom; i++) {
                al_use_transform(&t);
                al_draw_text(fonte, al_map_rgb(255, 180, 140), ia_x1 / fs, y_ia / fs, ALLEGRO_ALIGN_LEFT, linhas_c[i]);
                al_use_transform(&old_t);
                y_ia += lh;
            }
            y_ia += 2.0f;
        }

        float bx1 = TERMINAL_CENTRAL_BTN_X1, by1 = TERMINAL_CENTRAL_BTN_Y1;
        float bx2 = TERMINAL_CENTRAL_BTN_X2, by2 = TERMINAL_CENTRAL_BTN_Y2;
        ALLEGRO_COLOR btn_bg = protocolo_cancelado ? al_map_rgb(30, 120, 45) : al_map_rgb(70, 35, 35);
        ALLEGRO_COLOR btn_bd = protocolo_cancelado ? al_map_rgb(90, 255, 110) : al_map_rgb(180, 70, 70);
        ALLEGRO_COLOR btn_tx = protocolo_cancelado ? al_map_rgb(220, 255, 225) : al_map_rgb(255, 190, 190);
        al_draw_filled_rectangle(bx1, by1, bx2, by2, btn_bg);
        al_draw_rectangle(bx1, by1, bx2, by2, btn_bd, 1.5f);
        char btn_label[64];
        strncpy(btn_label, FALA_TERMINAL_CENTRAL_BTN, sizeof(btn_label)-1); btn_label[sizeof(btn_label)-1]='\0';
        while ((int)strlen(btn_label) > 0 && al_get_text_width(fonte, btn_label) * fs > (bx2-bx1-10.0f)) btn_label[strlen(btn_label)-1]='\0';
        al_use_transform(&t);
        al_draw_text(fonte, btn_tx, ((bx1 + bx2) * 0.5f) / fs, (by1 + 4.0f) / fs, ALLEGRO_ALIGN_CENTRE, btn_label);
        al_use_transform(&old_t);

        float neg_alpha = 1.0f;
        if (terminal_central_negado_timer >= 3.0f) {
            neg_alpha = 1.0f - (terminal_central_negado_timer - 3.0f) / 1.0f;
            if (neg_alpha < 0.0f) neg_alpha = 0.0f;
        }
        if (terminal_central_negado_timer < 0.0f) neg_alpha = 0.0f;
        float neg_fs = fs * 0.85f;
        float neg_lh = 10.0f * neg_fs + 2.0f;
        float y_neg = by1 - neg_lh - 2.0f;
        if (protocolo_cancelado) {
            int nl = quebrar_texto_balao_fala(fonte, FALA_TERMINAL_CENTRAL_LIBERADO, fs, ia_w, linhas_c, 8);
            for (int i = 0; i < nl && y_neg > py1 + 60.0f; i++) {
                al_use_transform(&t);
                al_draw_text(fonte, al_map_rgb(120, 255, 140), ia_x1 / fs, y_neg / fs, ALLEGRO_ALIGN_LEFT, linhas_c[i]);
                al_use_transform(&old_t);
                y_neg -= lh;
            }
        } else if (tentativas_cancelar_negado > 0 && neg_alpha > 0.001f) {
            ALLEGRO_TRANSFORM tneg;
            al_copy_transform(&tneg, &old_t);
            al_scale_transform(&tneg, neg_fs, neg_fs);
            int nl = quebrar_texto_balao_fala(fonte, FALA_TERMINAL_CENTRAL_NEGADO, neg_fs, ia_w, linhas_c, 8);
            int total_neg_linhas = nl * tentativas_cancelar_negado + (tentativas_cancelar_negado - 1);
            float y_neg_start = by1 - 4.0f - total_neg_linhas * neg_lh;
            if (y_neg_start < py1 + 62.0f) y_neg_start = py1 + 62.0f;
            y_neg = y_neg_start;
            for (int tcount = 0; tcount < tentativas_cancelar_negado && y_neg < by1 - 2.0f; tcount++) {
                unsigned char a = (unsigned char)(neg_alpha * (255 - tcount * 55));
                for (int i = 0; i < nl && y_neg < by1 - 2.0f; i++) {
                    al_use_transform(&tneg);
                    al_draw_text(fonte, al_map_rgba(255, 90, 90, a), ia_x1 / neg_fs, y_neg / neg_fs, ALLEGRO_ALIGN_LEFT, linhas_c[i]);
                    al_use_transform(&old_t);
                    y_neg += neg_lh;
                }
                y_neg += 2.0f;
            }
        }

        al_use_transform(&t);
        al_draw_text(fonte, al_map_rgb(165, 195, 185), ((px1 + px2) * 0.5f) / fs, (py2 - 12.0f) / fs,
                     ALLEGRO_ALIGN_CENTRE, FALA_TERMINAL_CENTRAL_SAIR);
        al_use_transform(&old_t);
    }
    // --- Modal de Leitura do Tablet Caído no Depósito Químico (Sala 4) ---
    if (tablet_deposito_aberto && sala_atual == DEPOSITO_SALA_ID && fonte) {
        float px1 = 44.0f, py1 = 68.0f, px2 = 436.0f, py2 = 198.0f;
        al_draw_filled_rectangle(px1, py1, px2, py2, al_map_rgba(10, 18, 22, 240));
        al_draw_rectangle(px1, py1, px2, py2, al_map_rgb(235, 200, 45), 1.5f);
        al_draw_rectangle(px1 + 3.0f, py1 + 3.0f, px2 - 3.0f, py2 - 3.0f, al_map_rgba(140, 115, 25, 180), 1.0f);

        al_draw_text(fonte, al_map_rgb(255, 220, 65), LARGURA_MAPA / 2.0f, py1 + 14.0f,
                     ALLEGRO_ALIGN_CENTRE, FALA_TABLET_DEPOSITO_TITULO);
        al_draw_line(px1 + 14.0f, py1 + 28.0f, px2 - 14.0f, py1 + 28.0f, al_map_rgba(235, 200, 45, 120), 1.0f);

        char linhas_tab[8][96];
        int n_linhas = quebrar_texto_balao_fala(fonte, FALA_TABLET_DEPOSITO_MSG, 1.0f,
                                                (px2 - px1) - 28.0f, linhas_tab, 8);
        float y_texto = py1 + 38.0f;
        for (int i = 0; i < n_linhas; i++) {
            al_draw_text(fonte, al_map_rgb(225, 238, 240), LARGURA_MAPA / 2.0f, y_texto + (float)i * 14.0f,
                         ALLEGRO_ALIGN_CENTRE, linhas_tab[i]);
        }

        al_draw_text(fonte, al_map_rgb(165, 195, 185), LARGURA_MAPA / 2.0f, py2 - 16.0f,
                     ALLEGRO_ALIGN_CENTRE, "[E / ESC] FECHAR");
    }

    // --- Modal do Mapa da Estação no HUD (mapa.png com fallback seguro) ---
    if (mapa_estacao_aberto && eh_hub) {
        al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA, al_map_rgba(0, 0, 0, 150));
        if (sprites->sprite_mapa != NULL) {
            float sw = (float)al_get_bitmap_width(sprites->sprite_mapa);
            float sh = (float)al_get_bitmap_height(sprites->sprite_mapa);
            float max_w = (float)LARGURA_MAPA - 32.0f;
            float max_h = (float)ALTURA_MAPA - 24.0f;
            float escala = 1.0f;
            if (sw > max_w || sh > max_h) {
                float esc_w = max_w / sw;
                float esc_h = max_h / sh;
                escala = (esc_w < esc_h) ? esc_w : esc_h;
            }
            float dw = sw * escala;
            float dh = sh * escala;
            float dx = ((float)LARGURA_MAPA - dw) * 0.5f;
            float dy = ((float)ALTURA_MAPA - dh) * 0.5f;
            al_draw_scaled_bitmap(sprites->sprite_mapa, 0.0f, 0.0f, sw, sh, dx, dy, dw, dh, 0);
        } else {
            float px1 = 76.0f, py1 = 36.0f, px2 = 404.0f, py2 = 234.0f;
            al_draw_filled_rectangle(px1, py1, px2, py2, al_map_rgba(12, 20, 28, 240));
            al_draw_rectangle(px1, py1, px2, py2, al_map_rgb(85, 190, 235), 1.5f);
            al_draw_rectangle(px1 + 3.0f, py1 + 3.0f, px2 - 3.0f, py2 - 3.0f, al_map_rgba(45, 110, 145, 180), 1.0f);

            int andar_atual = obter_andar_hub(sala_atual);
            for (int a = 1; a <= 5; a++) {
                float ry1 = py1 + 34.0f + ((float)(a - 1) * 23.0f);
                float ry2 = ry1 + 17.0f;
                bool eh_atual = (a == andar_atual);
                ALLEGRO_COLOR cor_box = eh_atual ? al_map_rgb(35, 95, 130) : al_map_rgb(20, 34, 46);
                ALLEGRO_COLOR cor_borda_box = eh_atual ? al_map_rgb(130, 230, 255) : al_map_rgb(60, 105, 135);
                al_draw_filled_rectangle(px1 + 26.0f, ry1, px2 - 26.0f, ry2, cor_box);
                al_draw_rectangle(px1 + 26.0f, ry1, px2 - 26.0f, ry2, cor_borda_box, 1.0f);
                if (fonte) {
                    al_draw_textf(fonte, eh_atual ? al_map_rgb(255, 255, 255) : al_map_rgb(170, 200, 215),
                                  LARGURA_MAPA / 2.0f, ry1 + 5.0f, ALLEGRO_ALIGN_CENTRE,
                                  eh_atual ? "ANDAR %02d [ATUAL]" : "ANDAR %02d", a);
                }
            }

            if (fonte) {
                al_draw_text(fonte, al_map_rgb(130, 230, 255), LARGURA_MAPA / 2.0f, py1 + 14.0f,
                             ALLEGRO_ALIGN_CENTRE, "MAPA DA ESTACAO - ACHERON-9");
                al_draw_text(fonte, al_map_rgb(180, 205, 220), LARGURA_MAPA / 2.0f, py2 - 16.0f,
                             ALLEGRO_ALIGN_CENTRE, "[E / ESC] FECHAR");
            }
        }
    }

    // Fade entre salas (cobre a tela inteira em camera_ui)
    if (estado_fade > 0) al_draw_filled_rectangle(0, 0, LARGURA_MAPA, ALTURA_MAPA, al_map_rgba(0, 0, 0, alpha_fade));

    // Overlay de Game Over ("VOCÊ MORREU")
    if (faxineiro->morreu) {
        float a_clamped = alpha_game_over;
        if (a_clamped < 0.0f) a_clamped = 0.0f;
        if (a_clamped > 255.0f) a_clamped = 255.0f;
        unsigned char alpha_bg = (unsigned char)a_clamped;

        al_draw_filled_rectangle(0, 0, LARGURA_MAPA, ALTURA_MAPA, al_map_rgba(0, 0, 0, alpha_bg));

        // Texto "VOCÊ MORREU" centralizado em destaque (escala 2.0x)
        ALLEGRO_TRANSFORM trans_ant = *al_get_current_transform();
        ALLEGRO_TRANSFORM trans_titulo;
        al_build_transform(&trans_titulo, LARGURA_MAPA / 2.0f, 85.0f, 2.0f, 2.0f, 0.0f);
        al_compose_transform(&trans_titulo, &trans_ant);
        al_use_transform(&trans_titulo);
        al_draw_text(fonte, al_map_rgba(220, 40, 40, alpha_bg), 0.0f, 0.0f, ALLEGRO_ALIGN_CENTRE, "VOCÊ MORREU");
        al_use_transform(&trans_ant);

        const char *botoes_morte[2] = { "Novo Jogo", "Menu Principal" };
        for (int i = 0; i < 2; i++) {
            float btn_y1 = 140.0f + (i * 32.0f);
            float btn_y2 = btn_y1 + 22.0f;
            ALLEGRO_COLOR cor_btn = (opcao_game_over == i)
                ? al_map_rgba(100, 255, 100, alpha_bg)
                : al_map_rgba(200, 200, 200, alpha_bg);
            al_draw_rectangle(160.0f, btn_y1, 320.0f, btn_y2, cor_btn, 1.5f);
            al_draw_text(fonte, cor_btn, LARGURA_MAPA / 2.0f, btn_y1 + 7.0f, ALLEGRO_ALIGN_CENTRE, botoes_morte[i]);
        }
    }
}

void desenhar_ui(int estado_jogo, int opcao_menu, int opcao_confirma, int opcao_pause,
                 int opcao_config, int slot_sendo_remapeado, Controles *controles,
                 const char *nome_jogador, ALLEGRO_FONT *fonte) {

    if (estado_jogo == ESTADO_MENU_PRINCIPAL) {
        bool save_existe = false; FILE *f_chk = fopen(caminho_arquivo_save(), "r"); if (f_chk) { save_existe = true; fclose(f_chk); }
        const char *itens[] = {"Novo Jogo", "Continuar", "Tabela Periódica", "Recorde", "Configuracao"};
        for (int i = 0; i < 5; i++) {
            ALLEGRO_COLOR cor;
            if (i == 1 && !save_existe) cor = al_map_rgb(80, 80, 80);
            else cor = (i == opcao_menu) ? al_map_rgb(100, 255, 100) : al_map_rgb(200, 200, 200);
            al_draw_text(fonte, cor, LARGURA_MAPA / 2, 90 + (i * 25), ALLEGRO_ALIGN_CENTRE, itens[i]);
        }
    }
    else if (estado_jogo == ESTADO_CONFIRMAR_NOVO_JOGO) {
        al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2, 80, ALLEGRO_ALIGN_CENTRE, "O progresso salvo sera apagado,");
        al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2, 100, ALLEGRO_ALIGN_CENTRE, "deseja iniciar um novo jogo?");
        ALLEGRO_COLOR cor_sim = (opcao_confirma == 0) ? al_map_rgb(100, 255, 100) : al_map_rgb(200, 200, 200);
        al_draw_rectangle(160, 150, 220, 175, cor_sim, 1.5); al_draw_text(fonte, cor_sim, 190, 157, ALLEGRO_ALIGN_CENTRE, "SIM");
        ALLEGRO_COLOR cor_nao = (opcao_confirma == 1) ? al_map_rgb(255, 100, 100) : al_map_rgb(200, 200, 200);
        al_draw_rectangle(260, 150, 320, 175, cor_nao, 1.5); al_draw_text(fonte, cor_nao, 290, 157, ALLEGRO_ALIGN_CENTRE, "NAO");
    }
    else if (estado_jogo == ESTADO_DIGITAR_NOME) {
        al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2, 90, ALLEGRO_ALIGN_CENTRE, "DIGITE SEU NOME:");
        al_draw_text(fonte, al_map_rgb(100, 255, 100), LARGURA_MAPA / 2, 120, ALLEGRO_ALIGN_CENTRE, nome_jogador);
        al_draw_text(fonte, al_map_rgb(150, 150, 150), LARGURA_MAPA / 2, 160, ALLEGRO_ALIGN_CENTRE, "Pressione ENTER para confirmar");
    }
    else if (estado_jogo == ESTADO_RECORDES) {
        al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2, 50, ALLEGRO_ALIGN_CENTRE, "TEMPO MAIS RAPIDO AO ZERAR");
        al_draw_text(fonte, al_map_rgb(150, 150, 150), LARGURA_MAPA / 2, 110, ALLEGRO_ALIGN_CENTRE, "[ Nenhum recorde registrado ainda ]");
        al_draw_text(fonte, al_map_rgb(200, 200, 200), LARGURA_MAPA / 2, 180, ALLEGRO_ALIGN_CENTRE, "Clique ou ENTER para voltar");
    }
    else if (estado_jogo == ESTADO_CONFIGURACOES) {
        al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2, 20, ALLEGRO_ALIGN_CENTRE, "CONFIGURACAO DE CONTROLES");
        const char *nomes_slots[TOTAL_SLOTS] = { "Pular", "Esquerda", "Direita", "Atirar", "Pegar", "Soltar", "Entrar" };
        int teclas[TOTAL_SLOTS] = { controles->tecla_pular, controles->tecla_esquerda, controles->tecla_direita, controles->tecla_atirar, controles->tecla_pegar, controles->tecla_soltar, controles->tecla_entrar };
        for (int i = 0; i < TOTAL_SLOTS; i++) {
            char linha[64]; const char *nome_tecla = al_keycode_to_name(teclas[i]);
            sprintf(linha, "%s: [%s]", nomes_slots[i], nome_tecla ? nome_tecla : "DESCONHECIDA");
            ALLEGRO_COLOR cor = (i == opcao_config) ? al_map_rgb(100, 255, 100) : al_map_rgb(200, 200, 200);
            if (slot_sendo_remapeado == i) { sprintf(linha, "%s: [ Pressione Nova Tecla ]", nomes_slots[i]); cor = al_map_rgb(255, 255, 0); }
            al_draw_text(fonte, cor, LARGURA_MAPA / 2, 50 + (i * 22), ALLEGRO_ALIGN_CENTRE, linha);
        }
        ALLEGRO_COLOR cor_padrao = (opcao_config == TOTAL_SLOTS) ? al_map_rgb(100, 255, 100) : al_map_rgb(200, 200, 200);
        al_draw_text(fonte, cor_padrao, LARGURA_MAPA / 2, 50 + (TOTAL_SLOTS * 22) + 10, ALLEGRO_ALIGN_CENTRE, "Configuracao Padrao");
        ALLEGRO_COLOR cor_voltar = (opcao_config == TOTAL_SLOTS + 1) ? al_map_rgb(100, 255, 100) : al_map_rgb(200, 200, 200);
        al_draw_text(fonte, cor_voltar, LARGURA_MAPA / 2, 50 + (TOTAL_SLOTS * 22) + 32, ALLEGRO_ALIGN_CENTRE, "Voltar ao Menu");
    }
    else if (estado_jogo == ESTADO_PAUSADO) {
        al_draw_filled_rectangle(0, 0, LARGURA_MAPA, ALTURA_MAPA, al_map_rgba(0, 0, 0, 180));
        al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2, 70, ALLEGRO_ALIGN_CENTRE, "JOGO PAUSADO");

        const char *itens_pause[] = {"Continuar", "Menu Principal", "Sair do Jogo"};
        for (int i = 0; i < 3; i++) {
            ALLEGRO_COLOR cor = (i == opcao_pause) ? al_map_rgb(100, 255, 100) : al_map_rgb(200, 200, 200);
            al_draw_text(fonte, cor, LARGURA_MAPA / 2, 110 + (i * 25), ALLEGRO_ALIGN_CENTRE, itens_pause[i]);
        }
        al_draw_text(fonte, al_map_rgb(255, 100, 100), LARGURA_MAPA / 2, 195, ALLEGRO_ALIGN_CENTRE, "Aviso: Qualquer progresso nao salvo sera perdido!");
    }
}

void desenhar_cutscene_abertura(int etapa_cutscene, float timer_etapa, float timer_skip,
                                ALLEGRO_BITMAP *bg_estacao, ALLEGRO_BITMAP *bg_estacao2,
                                ALLEGRO_FONT *fonte) {
    // --- ETAPA 1: Pausa inicial (3.0s), zoom progressivo em estacao.png / estacao2.png com rotação gradual e fade para tela preta ---
    if (etapa_cutscene == CUTSCENE_ETAPA_ZOOM_ESTACAO || etapa_cutscene == CUTSCENE_ETAPA_FADE_PRETO) {
        float progresso = 1.0f;
        if (etapa_cutscene == CUTSCENE_ETAPA_ZOOM_ESTACAO) {
            if (timer_etapa <= CUTSCENE_TEMPO_ESPERA_ZOOM) {
                progresso = 0.0f;
            } else {
                float tempo_zoom = timer_etapa - CUTSCENE_TEMPO_ESPERA_ZOOM;
                progresso = (CUTSCENE_TEMPO_ZOOM > 0.001f) ? (tempo_zoom / CUTSCENE_TEMPO_ZOOM) : 1.0f;
                if (progresso < 0.0f) progresso = 0.0f;
                if (progresso > 1.0f) progresso = 1.0f;
            }
        }

        // Interpolação suave (smoothstep) do progresso t (0.0f a 1.0f)
        float t_suave = progresso * progresso * (3.0f - 2.0f * progresso);

        // Rotação gradual sincronizada com o zoom: começa em 0° e chega em +45° (+ALLEGRO_PI / 4.0f) no fim do zoom
        float angulo_inicial = ESTACAO_ANGULO_INICIAL_RAD;
        float angulo_final   = ESTACAO_ANGULO_FINAL_RAD;
        float angulo_atual   = angulo_inicial + (angulo_final - angulo_inicial) * t_suave;

        ALLEGRO_BITMAP *bmp_ref = (bg_estacao != NULL) ? bg_estacao : bg_estacao2;
        float sw = (bmp_ref != NULL) ? (float)al_get_bitmap_width(bmp_ref) : (float)LARGURA_MAPA;
        float sh = (bmp_ref != NULL) ? (float)al_get_bitmap_height(bmp_ref) : (float)ALTURA_MAPA;
        if (sw < 1.0f) sw = (float)LARGURA_MAPA;
        if (sh < 1.0f) sh = (float)ALTURA_MAPA;

        // Escala base que ajusta a imagem original para cobrir a resolução de referência 480x270
        float esc_base_x = (float)LARGURA_MAPA / sw;
        float esc_base_y = (float)ALTURA_MAPA / sh;
        float escala_base = (esc_base_x > esc_base_y) ? esc_base_x : esc_base_y;

        // Alvo do zoom na imagem (suporta coordenadas normalizadas 0.0f..1.0f ou em pixels caso > 1.0f)
        float foco_norm_x = (ESTACAO_ZOOM_FOCO_X > 1.0f) ? (ESTACAO_ZOOM_FOCO_X / sw) : ESTACAO_ZOOM_FOCO_X;
        float foco_norm_y = (ESTACAO_ZOOM_FOCO_Y > 1.0f) ? (ESTACAO_ZOOM_FOCO_Y / sh) : ESTACAO_ZOOM_FOCO_Y;

        // Converte o offset fino pós-rotação (alinhado aos eixos da tela no ângulo final) para pixels da imagem
        float cos_fim = cosf(angulo_final);
        float sin_fim = sinf(angulo_final);
        float off_img_base_x =  (ESTACAO_ZOOM_OFFSET_X * cos_fim) + (ESTACAO_ZOOM_OFFSET_Y * sin_fim);
        float off_img_base_y = -(ESTACAO_ZOOM_OFFSET_X * sin_fim) + (ESTACAO_ZOOM_OFFSET_Y * cos_fim);

        float alvo_src_x = (foco_norm_x * sw) + (off_img_base_x / escala_base);
        float alvo_src_y = (foco_norm_y * sh) + (off_img_base_y / escala_base);

        // Interpola o pivô da câmera em trajetória reta e previsível do centro da imagem até o ponto focal final
        float cx_src = (sw * 0.5f) + (alvo_src_x - (sw * 0.5f)) * t_suave;
        float cy_src = (sh * 0.5f) + (alvo_src_y - (sh * 0.5f)) * t_suave;

        // Calcula a escala mínima necessária no instante t para cobrir toda a tela 480x270 sem bordas vazias
        float larg_base = sw * escala_base;
        float alt_base  = sh * escala_base;
        float px_base   = cx_src * escala_base;
        float py_base   = cy_src * escala_base;
        float margem_x  = (px_base < (larg_base - px_base)) ? px_base : (larg_base - px_base);
        float margem_y  = (py_base < (alt_base - py_base))  ? py_base : (alt_base - py_base);
        if (margem_x < 1.0f) margem_x = 1.0f;
        if (margem_y < 1.0f) margem_y = 1.0f;

        float cos_a = fabsf(cosf(angulo_atual));
        float sin_a = fabsf(sinf(angulo_atual));
        float req_x = ((float)LARGURA_MAPA * 0.5f) * cos_a + ((float)ALTURA_MAPA * 0.5f) * sin_a;
        float req_y = ((float)LARGURA_MAPA * 0.5f) * sin_a + ((float)ALTURA_MAPA * 0.5f) * cos_a;
        float zoom_min_x = req_x / margem_x;
        float zoom_min_y = req_y / margem_y;
        float zoom_min_cobertura = (zoom_min_x > zoom_min_y) ? zoom_min_x : zoom_min_y;

        // Se ESTACAO_ZOOM_INICIAL <= 0.0f, usa a escala base (1.0f = sem zoom adicional na pausa inicial)
        float zoom_ini = (ESTACAO_ZOOM_INICIAL <= 0.0f) ? 1.0f : ESTACAO_ZOOM_INICIAL;
        float zoom_fim = (ESTACAO_ZOOM_FINAL < zoom_ini) ? zoom_ini : ESTACAO_ZOOM_FINAL;
        float zoom_atual = zoom_ini + (zoom_fim - zoom_ini) * t_suave;
        if ((t_suave > 0.0f || fabsf(angulo_atual) > 0.0001f) && zoom_atual < zoom_min_cobertura) {
            zoom_atual = zoom_min_cobertura;
        }

        al_draw_filled_rectangle(0.0f, 0.0f, (float)LARGURA_MAPA, (float)ALTURA_MAPA, al_map_rgb(6, 10, 18));

        // Alternância com fade-in / fade-out suave entre estacao.png e estacao2.png ao longo de toda a etapa
        float alpha_estacao2 = 0.0f;
        if (bg_estacao != NULL && bg_estacao2 != NULL && CUTSCENE_TEMPO_TROCA_ESTACAO > 0.001f) {
            float tempo_ciclo_estacao = timer_etapa;
            if (etapa_cutscene == CUTSCENE_ETAPA_FADE_PRETO) {
                tempo_ciclo_estacao += (CUTSCENE_TEMPO_ESPERA_ZOOM + CUTSCENE_TEMPO_ZOOM);
            }
            if (tempo_ciclo_estacao < 0.0f) {
                tempo_ciclo_estacao = 0.0f;
            }

            float duracao_troca = CUTSCENE_TEMPO_TROCA_ESTACAO;
            float duracao_fade = CUTSCENE_TEMPO_FADE_ESTACAO;
            if (duracao_fade < 0.0f) duracao_fade = 0.0f;
            if (duracao_fade > duracao_troca) duracao_fade = duracao_troca;

            float periodo_completo = duracao_troca * 2.0f;
            float t_ciclo = fmodf(tempo_ciclo_estacao, periodo_completo);
            bool segunda_metade = (t_ciclo >= duracao_troca);
            float t_metade = segunda_metade ? (t_ciclo - duracao_troca) : t_ciclo;
            float tempo_espera_troca = duracao_troca - duracao_fade;

            float mix = 0.0f;
            if (t_metade > tempo_espera_troca) {
                if (duracao_fade > 0.0001f) {
                    float p_fade_est = (t_metade - tempo_espera_troca) / duracao_fade;
                    if (p_fade_est < 0.0f) p_fade_est = 0.0f;
                    if (p_fade_est > 1.0f) p_fade_est = 1.0f;
                    mix = p_fade_est * p_fade_est * (3.0f - 2.0f * p_fade_est);
                } else {
                    mix = 1.0f;
                }
            }

            alpha_estacao2 = segunda_metade ? (1.0f - mix) : mix;
        }

        if (bmp_ref != NULL) {
            float escala_bitmap = escala_base * zoom_atual;

            // Desenha sempre estacao.png como base fixa com opacidade total (alpha = 1.0f)
            al_draw_scaled_rotated_bitmap(bmp_ref,
                                          cx_src, cy_src,
                                          (float)LARGURA_MAPA * 0.5f, (float)ALTURA_MAPA * 0.5f,
                                          escala_bitmap, escala_bitmap,
                                          angulo_atual, 0);

            // Sobrepõe estacao2.png com a mesma transformação exata, variando apenas seu alpha (0.0f -> 1.0f -> 0.0f)
            if (bg_estacao != NULL && bg_estacao2 != NULL && alpha_estacao2 > 0.001f) {
                float sw2 = (float)al_get_bitmap_width(bg_estacao2);
                float sh2 = (float)al_get_bitmap_height(bg_estacao2);
                if (sw2 < 1.0f) sw2 = sw;
                if (sh2 < 1.0f) sh2 = sh;
                float esc2_x = (float)LARGURA_MAPA / sw2;
                float esc2_y = (float)ALTURA_MAPA / sh2;
                float escala_base2 = (esc2_x > esc2_y) ? esc2_x : esc2_y;
                float escala_bitmap2 = escala_base2 * zoom_atual;
                float cx_src2 = (cx_src / sw) * sw2;
                float cy_src2 = (cy_src / sh) * sh2;

                int op_ant, src_ant, dst_ant;
                al_get_blender(&op_ant, &src_ant, &dst_ant);
                al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);

                ALLEGRO_COLOR tint_estacao2 = al_map_rgba_f(1.0f, 1.0f, 1.0f, alpha_estacao2);
                al_draw_tinted_scaled_rotated_bitmap(bg_estacao2,
                                                     tint_estacao2,
                                                     cx_src2, cy_src2,
                                                     (float)LARGURA_MAPA * 0.5f, (float)ALTURA_MAPA * 0.5f,
                                                     escala_bitmap2, escala_bitmap2,
                                                     angulo_atual, 0);

                al_set_blender(op_ant, src_ant, dst_ant);
            }
        } else {
            // Fallback seguro caso estacao.png não exista (também gira gradualmente com o zoom)
            ALLEGRO_TRANSFORM trans_ant = *al_get_current_transform();
            ALLEGRO_TRANSFORM trans_est;
            al_identity_transform(&trans_est);
            al_translate_transform(&trans_est, -cx_src, -cy_src);
            al_scale_transform(&trans_est, zoom_atual, zoom_atual);
            al_rotate_transform(&trans_est, angulo_atual);
            al_translate_transform(&trans_est, (float)LARGURA_MAPA * 0.5f, (float)ALTURA_MAPA * 0.5f);
            al_compose_transform(&trans_est, &trans_ant);
            al_use_transform(&trans_est);

            al_draw_filled_rectangle(110.0f, 55.0f, 370.0f, 215.0f, al_map_rgb(42, 48, 58));
            al_draw_rectangle(110.0f, 55.0f, 370.0f, 215.0f, al_map_rgb(95, 115, 135), 1.5f);
            al_draw_filled_rectangle(alvo_src_x - 18.0f, alvo_src_y - 12.0f,
                                     alvo_src_x + 18.0f, alvo_src_y + 12.0f, al_map_rgb(20, 32, 44));
            al_draw_rectangle(alvo_src_x - 18.0f, alvo_src_y - 12.0f,
                              alvo_src_x + 18.0f, alvo_src_y + 12.0f, al_map_rgb(120, 210, 240), 1.0f);

            al_use_transform(&trans_ant);
        }

        // Cometa rápido em pixel-art (1x1 px + cauda com fade) durante a janela configurada na espera inicial
        if (etapa_cutscene == CUTSCENE_ETAPA_ZOOM_ESTACAO &&
            CUTSCENE_COMETA_DURACAO_SEG > 0.0001f &&
            timer_etapa >= CUTSCENE_COMETA_INICIO_SEG &&
            timer_etapa <= (CUTSCENE_COMETA_INICIO_SEG + CUTSCENE_COMETA_DURACAO_SEG)) {
            float u = (timer_etapa - CUTSCENE_COMETA_INICIO_SEG) / CUTSCENE_COMETA_DURACAO_SEG;
            if (u < 0.0f) u = 0.0f;
            if (u > 1.0f) u = 1.0f;

            float x0 = (float)LARGURA_MAPA * 0.5f;
            float y0 = 0.0f;
            float x1 = (float)LARGURA_MAPA;
            float y1 = (float)ALTURA_MAPA * 0.5f;

            float dx = x1 - x0;
            float dy = y1 - y0;
            float cometa_x = x0 + dx * u;
            float cometa_y = y0 + dy * u;

            float max_delta = (fabsf(dx) > fabsf(dy)) ? fabsf(dx) : fabsf(dy);
            float passo_x = (max_delta > 0.0001f) ? (dx / max_delta) : 0.0f;
            float passo_y = (max_delta > 0.0001f) ? (dy / max_delta) : 0.0f;

            int op_ant, src_ant, dst_ant;
            al_get_blender(&op_ant, &src_ant, &dst_ant);
            al_set_blender(ALLEGRO_ADD, ALLEGRO_ALPHA, ALLEGRO_INVERSE_ALPHA);

            int cabeca_px = (int)floorf(cometa_x);
            int cabeca_py = (int)floorf(cometa_y);
            if (cabeca_px >= 0 && cabeca_px < LARGURA_MAPA && cabeca_py >= 0 && cabeca_py < ALTURA_MAPA) {
                al_draw_filled_rectangle((float)cabeca_px, (float)cabeca_py,
                                         (float)(cabeca_px + 1), (float)(cabeca_py + 1),
                                         al_map_rgba(CUTSCENE_COMETA_COR_R,
                                                     CUTSCENE_COMETA_COR_G,
                                                     CUTSCENE_COMETA_COR_B,
                                                     255));
            }

            int ultimo_px = cabeca_px;
            int ultimo_py = cabeca_py;
            for (int i = 1; i <= CUTSCENE_COMETA_CAUDA_PX; i++) {
                float tx = cometa_x - passo_x * (float)i;
                float ty = cometa_y - passo_y * (float)i;
                if (tx < x0 || ty < y0) {
                    break;
                }
                int px = (int)floorf(tx);
                int py = (int)floorf(ty);
                if (px == ultimo_px && py == ultimo_py) {
                    continue;
                }
                ultimo_px = px;
                ultimo_py = py;

                if (px >= 0 && px < LARGURA_MAPA && py >= 0 && py < ALTURA_MAPA) {
                    float fator_alpha = 1.0f - ((float)i / (float)(CUTSCENE_COMETA_CAUDA_PX + 1));
                    if (fator_alpha < 0.0f) fator_alpha = 0.0f;
                    unsigned char alpha_cauda = (unsigned char)(255.0f * fator_alpha);
                    al_draw_filled_rectangle((float)px, (float)py,
                                             (float)(px + 1), (float)(py + 1),
                                             al_map_rgba(CUTSCENE_COMETA_COR_R,
                                                         CUTSCENE_COMETA_COR_G,
                                                         CUTSCENE_COMETA_COR_B,
                                                         alpha_cauda));
                }
            }

            al_set_blender(op_ant, src_ant, dst_ant);
        }

        if (etapa_cutscene == CUTSCENE_ETAPA_FADE_PRETO) {
            float p_fade = (CUTSCENE_TEMPO_FADE_PRETO > 0.001f) ? (timer_etapa / CUTSCENE_TEMPO_FADE_PRETO) : 1.0f;
            if (p_fade < 0.0f) p_fade = 0.0f;
            if (p_fade > 1.0f) p_fade = 1.0f;
            unsigned char alpha_preto = (unsigned char)(p_fade * 255.0f);
            al_draw_filled_rectangle(0.0f, 0.0f, (float)LARGURA_MAPA, (float)ALTURA_MAPA,
                                     al_map_rgba(0, 0, 0, alpha_preto));
        }
    }
    // --- ETAPA 2: Tela preta com terminal centralizado (efeito typewriter), cursor piscando e alerta vermelho ---
    else {
        al_draw_filled_rectangle(0.0f, 0.0f, (float)LARGURA_MAPA, (float)ALTURA_MAPA, al_map_rgb(0, 0, 0));

        if (fonte) {
            const char *linha1 = CUTSCENE_NOME_ESTACAO;
            const char *linha2 = CUTSCENE_DATA_HORA;
            int len1 = (int)strlen(linha1);
            int len2 = (int)strlen(linha2);

            int chars1 = len1;
            int chars2 = len2;
            bool digitando_linha1 = false;

            if (etapa_cutscene == CUTSCENE_ETAPA_TERMINAL_DIGITANDO) {
                float tempo_l1 = (float)len1 * CUTSCENE_TEMPO_POR_CHAR;
                if (timer_etapa < tempo_l1) {
                    chars1 = (CUTSCENE_TEMPO_POR_CHAR > 0.0001f) ? (int)(timer_etapa / CUTSCENE_TEMPO_POR_CHAR) : len1;
                    if (chars1 < 0) chars1 = 0;
                    if (chars1 > len1) chars1 = len1;
                    chars2 = 0;
                    digitando_linha1 = true;
                } else if (timer_etapa < tempo_l1 + CUTSCENE_PAUSA_ENTRE_LINHAS) {
                    chars1 = len1;
                    chars2 = 0;
                    digitando_linha1 = true;
                } else {
                    chars1 = len1;
                    float t_l2 = timer_etapa - (tempo_l1 + CUTSCENE_PAUSA_ENTRE_LINHAS);
                    chars2 = (CUTSCENE_TEMPO_POR_CHAR > 0.0001f) ? (int)(t_l2 / CUTSCENE_TEMPO_POR_CHAR) : len2;
                    if (chars2 < 0) chars2 = 0;
                    if (chars2 > len2) chars2 = len2;
                    digitando_linha1 = false;
                }
            }

            char buf1[128];
            char buf2[128];
            if (chars1 > (int)sizeof(buf1) - 1) chars1 = (int)sizeof(buf1) - 1;
            if (chars2 > (int)sizeof(buf2) - 1) chars2 = (int)sizeof(buf2) - 1;
            memcpy(buf1, linha1, (size_t)chars1);
            buf1[chars1] = '\0';
            memcpy(buf2, linha2, (size_t)chars2);
            buf2[chars2] = '\0';

            float larg_total_1 = (float)al_get_text_width(fonte, linha1);
            float larg_total_2 = (float)al_get_text_width(fonte, linha2);
            float x1_inicio = ((float)LARGURA_MAPA - larg_total_1) * 0.5f;
            float x2_inicio = ((float)LARGURA_MAPA - larg_total_2) * 0.5f;
            float y1 = 104.0f;
            float y2 = 124.0f;

            ALLEGRO_COLOR cor_terminal = al_map_rgb(120, 255, 145);
            al_draw_text(fonte, cor_terminal, x1_inicio, y1, ALLEGRO_ALIGN_LEFT, buf1);
            if (!digitando_linha1) {
                al_draw_text(fonte, cor_terminal, x2_inicio, y2, ALLEGRO_ALIGN_LEFT, buf2);
            }

            bool cursor_visivel = true;
            if (etapa_cutscene != CUTSCENE_ETAPA_TERMINAL_DIGITANDO) {
                cursor_visivel = ((((int)(al_get_time() * 2.6)) % 2) == 0);
            } else {
                cursor_visivel = ((((int)(al_get_time() * 6.0)) % 2) == 0) || (chars2 < len2 && chars1 < len1);
            }

            if (cursor_visivel) {
                float cx_cursor;
                float cy_cursor;
                if (digitando_linha1) {
                    cx_cursor = x1_inicio + (float)al_get_text_width(fonte, buf1) + 2.0f;
                    cy_cursor = y1;
                } else {
                    cx_cursor = x2_inicio + (float)al_get_text_width(fonte, buf2) + 2.0f;
                    cy_cursor = y2;
                }
                al_draw_filled_rectangle(cx_cursor, cy_cursor - 1.0f, cx_cursor + 5.0f, cy_cursor + 8.0f, cor_terminal);
            }

            if (etapa_cutscene == CUTSCENE_ETAPA_TERMINAL_ALERTA) {
                float y_alerta = 156.0f;
                al_draw_text(fonte, al_map_rgb(255, 45, 45), (float)LARGURA_MAPA * 0.5f, y_alerta,
                             ALLEGRO_ALIGN_CENTRE, CUTSCENE_TEXTO_ALERTA);
            }
        }
    }

    // --- ETAPA 3: Texto "[Segure Esc para pular]" no canto inferior direito + Barra de Progresso (2.0s) ---
    if (fonte) {
        float margem_dir = 10.0f;
        float x_dir = (float)LARGURA_MAPA - margem_dir;
        float y_txt = (float)ALTURA_MAPA - 22.0f;
        float larg_txt = (float)al_get_text_width(fonte, CUTSCENE_TEXTO_SKIP);

        al_draw_text(fonte, al_map_rgba(210, 215, 220, 215), x_dir, y_txt, ALLEGRO_ALIGN_RIGHT, CUTSCENE_TEXTO_SKIP);

        if (timer_skip > 0.0f) {
            float frac_skip = (CUTSCENE_TEMPO_SKIP_ESC > 0.001f) ? (timer_skip / CUTSCENE_TEMPO_SKIP_ESC) : 1.0f;
            if (frac_skip < 0.0f) frac_skip = 0.0f;
            if (frac_skip > 1.0f) frac_skip = 1.0f;

            float bar_w = (larg_txt > 60.0f) ? larg_txt : 120.0f;
            float bar_h = 5.0f;
            float bar_x1 = x_dir - bar_w;
            float bar_y1 = y_txt + 10.0f;
            float bar_x2 = x_dir;
            float bar_y2 = bar_y1 + bar_h;

            al_draw_filled_rectangle(bar_x1, bar_y1, bar_x2, bar_y2, al_map_rgba(30, 35, 42, 220));
            al_draw_filled_rectangle(bar_x1, bar_y1, bar_x1 + (bar_w * frac_skip), bar_y2, al_map_rgb(100, 255, 130));
            al_draw_rectangle(bar_x1, bar_y1, bar_x2, bar_y2, al_map_rgba(190, 205, 215, 230), 1.0f);
        }
    }
}

void obter_coordenadas_tabela(int z, int *gx, int *gy) {
    if (!gx || !gy) return;
    if (z == 0) {
        *gx = 8; *gy = 0; // Neutrônio (Elemento 0) no topo centro fora do bloco principal
    } else if (z == 1) {
        *gx = 0; *gy = 0; // H
    } else if (z == 2) {
        *gx = 17; *gy = 0; // He
    } else if (z >= 3 && z <= 4) {
        *gx = z - 3; *gy = 1; // Li, Be
    } else if (z >= 5 && z <= 10) {
        *gx = z + 7; *gy = 1; // B .. Ne
    } else if (z >= 11 && z <= 12) {
        *gx = z - 11; *gy = 2; // Na, Mg
    } else if (z >= 13 && z <= 18) {
        *gx = z - 1; *gy = 2; // Al .. Ar
    } else if (z >= 19 && z <= 36) {
        *gx = z - 19; *gy = 3; // K .. Kr
    } else if (z >= 37 && z <= 54) {
        *gx = z - 37; *gy = 4; // Rb .. Xe
    } else if (z >= 55 && z <= 56) {
        *gx = z - 55; *gy = 5; // Cs, Ba
    } else if (z >= 57 && z <= 71) {
        *gx = z - 55; *gy = 7; // Lantanídeos (La .. Lu) na linha 7 separados
    } else if (z >= 72 && z <= 86) {
        *gx = z - 69; *gy = 5; // Hf .. Rn
    } else if (z >= 87 && z <= 88) {
        *gx = z - 87; *gy = 6; // Fr, Ra
    } else if (z >= 89 && z <= 103) {
        *gx = z - 87; *gy = 8; // Actinídeos (Ac .. Lr) na linha 8 separados
    } else if (z >= 104 && z <= 118) {
        *gx = z - 101; *gy = 6; // Rf .. Og
    } else {
        *gx = -1; *gy = -1;
    }
}

static void obter_retangulo_celula_tabela(int z, float *rx, float *ry, float *rw, float *rh) {
    int gx = -1, gy = -1;
    obter_coordenadas_tabela(z, &gx, &gy);
    if (gx < 0 || gy < 0) {
        *rx = -100.0f; *ry = -100.0f; *rw = 0.0f; *rh = 0.0f;
        return;
    }
    const float grid_x0 = 8.0f;
    const float grid_y0 = 36.0f;
    const float cell_w = 15.0f;
    const float cell_h = 16.0f;
    const float step_x = 16.0f;
    const float step_y = 18.0f;

    *rx = grid_x0 + ((float)gx * step_x);
    *ry = grid_y0 + ((float)gy * step_y) + ((gy >= 7) ? 6.0f : 0.0f);
    if (z == 0) {
        *ry -= 3.0f;
    }
    *rw = cell_w;
    *rh = cell_h;
}

int tabela_periodica_primeiro_descoberto(const bool *elemento_descoberto) {
    if (elemento_descoberto) {
        for (int z = 0; z <= MAX_ELEMENTOS; z++) {
            if (elemento_descoberto[z]) return z;
        }
    }
    return 1; // Padrão: Hidrogênio (Z=1) caso nenhum tenha sido descoberto ainda
}

int tabela_periodica_obter_elemento_clicado(float mouse_x, float mouse_y) {
    for (int z = 0; z <= MAX_ELEMENTOS; z++) {
        float rx, ry, rw, rh;
        obter_retangulo_celula_tabela(z, &rx, &ry, &rw, &rh);
        if (mouse_x >= rx && mouse_x <= rx + rw && mouse_y >= ry && mouse_y <= ry + rh) {
            return z;
        }
    }
    return -1;
}

bool tabela_periodica_clique_voltar(float mouse_x, float mouse_y) {
    return (mouse_x >= 8.0f && mouse_x <= 112.0f && mouse_y >= 240.0f && mouse_y <= 260.0f);
}

bool tabela_periodica_clique_reset(float mouse_x, float mouse_y, bool mostrar_botao_reset) {
    if (!mostrar_botao_reset) return false;
    return (mouse_x >= 8.0f && mouse_x <= 148.0f && mouse_y >= 214.0f && mouse_y <= 234.0f);
}

int tabela_periodica_navegar(int z_atual, int dx, int dy) {
    if (z_atual < 0 || z_atual > MAX_ELEMENTOS) z_atual = 1;
    int grid[9][18];
    for (int r = 0; r < 9; r++) {
        for (int c = 0; c < 18; c++) {
            grid[r][c] = -1;
        }
    }
    for (int z = 0; z <= MAX_ELEMENTOS; z++) {
        int gx = -1, gy = -1;
        obter_coordenadas_tabela(z, &gx, &gy);
        if (gx >= 0 && gx < 18 && gy >= 0 && gy < 9) {
            grid[gy][gx] = z;
        }
    }

    int cur_gx = 0, cur_gy = 0;
    obter_coordenadas_tabela(z_atual, &cur_gx, &cur_gy);

    if (dx != 0) {
        for (int step = 1; step <= 18; step++) {
            int nx = (cur_gx + dx * step + 18) % 18;
            if (grid[cur_gy][nx] != -1) {
                return grid[cur_gy][nx];
            }
        }
    }

    if (dy != 0) {
        // Primeiro tenta encontrar um elemento na mesma coluna (pulando espaços vazios verticais)
        for (int step = 1; step <= 9; step++) {
            int ny = (cur_gy + dy * step + 9) % 9;
            if (grid[ny][cur_gx] != -1) {
                return grid[ny][cur_gx];
            }
        }
        // Caso a coluna não possua outros elementos, escolhe o mais próximo na próxima linha válida
        for (int step = 1; step < 9; step++) {
            int ny = (cur_gy + dy * step + 9) % 9;
            int melhor_z = -1;
            int menor_dist = 999;
            for (int c = 0; c < 18; c++) {
                if (grid[ny][c] != -1) {
                    int dist = abs(c - cur_gx);
                    if (dist < menor_dist) {
                        menor_dist = dist;
                        melhor_z = grid[ny][c];
                    }
                }
            }
            if (melhor_z != -1) {
                return melhor_z;
            }
        }
    }

    return z_atual;
}

static int calcular_estagio_viscosidade_20c(float temp, float ponto_fusao, int grupo_gameplay) {
    if (grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO || ponto_fusao >= TEMP_INDETERMINADA_CSV) {
        return 0;
    }
    if (grupo_gameplay == GRUPO_GP_GAS || grupo_gameplay == GRUPO_GP_LIQUIDO || ponto_fusao <= 20.0f) {
        return (temp >= ponto_fusao) ? 4 : 0;
    }
    if (temp >= ponto_fusao) return 4;
    float janela = (ponto_fusao - 20.0f) * 0.25f;
    if (janela > 40.0f) janela = 40.0f;
    float inicio_fusao = ponto_fusao - janela;
    if (temp < inicio_fusao || janela <= 0.0001f) return 0;
    float progresso = (temp - inicio_fusao) / janela;
    if (progresso < 0.33f) return 1;
    if (progresso < 0.66f) return 2;
    return 3;
}

void desenhar_menu_tabela_periodica(int elemento_selecionado, int frame_anim,
                                    const bool *descoberto_global,
                                    const char descobridor_global[MAX_ELEMENTOS + 1][32],
                                    const bool *novo_na_tabela,
                                    bool mostrar_botao_reset,
                                    const Inimigo *anomalia,
                                    ALLEGRO_FONT *fonte,
                                    const GameSprites *sprites) {
    if (!fonte) return;
    if (elemento_selecionado < 0 || elemento_selecionado > MAX_ELEMENTOS) {
        elemento_selecionado = 1;
    }

    if (frame_anim == 0) {
        int dbg_global = 0;
        int dbg_novo = 0;
        for (int i = 1; i <= MAX_ELEMENTOS; i++) {
            if (descoberto_global && descoberto_global[i]) dbg_global++;
            if (novo_na_tabela && novo_na_tabela[i]) dbg_novo++;
        }
        printf("[SCAN-DBG] DESENHAR TABELA: global=%d novo=%d sel=%d\n",
               dbg_global, dbg_novo, elemento_selecionado);
    }

    ALLEGRO_TRANSFORM trans_ui = *al_get_current_transform();
    ALLEGRO_TRANSFORM trans_texto;
    al_identity_transform(&trans_texto);
    al_scale_transform(&trans_texto, 0.5f, 0.5f);
    al_compose_transform(&trans_texto, &trans_ui);

    // Fundo da tela da Tabela Periódica
    al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA, al_map_rgb(16, 20, 24));

    // Cabeçalho superior
    al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, 24.0f, al_map_rgb(24, 34, 42));
    al_draw_line(0.0f, 24.0f, LARGURA_MAPA, 24.0f, al_map_rgb(70, 180, 120), 1.0f);
    al_draw_text(fonte, al_map_rgb(110, 255, 160), 10.0f, 8.0f, ALLEGRO_ALIGN_LEFT, "TABELA PERIODICA - BANCO QUIMICO ACHERON-9");

    int total_desc = 0;
    if (descoberto_global) {
        for (int z = 0; z <= MAX_ELEMENTOS; z++) {
            if (descoberto_global[z]) total_desc++;
        }
    }
    al_use_transform(&trans_texto);
    al_draw_textf(fonte, al_map_rgb(180, 230, 200), (LARGURA_MAPA - 10.0f) * 2.0f, 18.0f, ALLEGRO_ALIGN_RIGHT,
                  "CATALOGADOS: %d / %d", total_desc, MAX_ELEMENTOS + 1);
    al_use_transform(&trans_ui);

    // --- 1. GRID DA TABELA PERIÓDICA (Esquerda da Tela: 18 colunas x 9 linhas) ---
    // Passo 1: Desenha todas as células do grid (fundos, bordas e símbolos)
    for (int z = 0; z <= MAX_ELEMENTOS; z++) {
        float rx, ry, rw, rh;
        obter_retangulo_celula_tabela(z, &rx, &ry, &rw, &rh);
        bool descoberto = (descoberto_global && descoberto_global[z]);
        DadosElemento el = tabela_periodica[z];

        if (descoberto) {
            ALLEGRO_COLOR cor_bloco = al_map_rgb(el.cor_r, el.cor_g, el.cor_b);
            al_draw_filled_rectangle(rx, ry, rx + rw, ry + rh, cor_bloco);
            al_draw_rectangle(rx, ry, rx + rw, ry + rh, al_map_rgb(25, 30, 35), 1.0f);

            int lum = (el.cor_r * 299 + el.cor_g * 587 + el.cor_b * 114) / 1000;
            ALLEGRO_COLOR cor_simbolo = (lum > 140) ? al_map_rgb(15, 18, 22) : al_map_rgb(245, 250, 255);
            al_use_transform(&trans_texto);
            al_draw_textf(fonte, cor_simbolo, (rx + 1.5f) * 2.0f, (ry + 1.5f) * 2.0f, ALLEGRO_ALIGN_LEFT, "%d", z);
            al_draw_text(fonte, cor_simbolo, (rx + (rw * 0.5f)) * 2.0f, (ry + 7.5f) * 2.0f,
                         ALLEGRO_ALIGN_CENTRE, el.simbolo);
            al_use_transform(&trans_ui);
        } else {
            al_draw_filled_rectangle(rx, ry, rx + rw, ry + rh, al_map_rgb(42, 46, 52));
            al_draw_rectangle(rx, ry, rx + rw, ry + rh, al_map_rgb(78, 84, 94), 1.0f);

            al_use_transform(&trans_texto);
            al_draw_text(fonte, al_map_rgb(160, 170, 180), (rx + (rw * 0.5f)) * 2.0f, (ry + 5.5f) * 2.0f, ALLEGRO_ALIGN_CENTRE, "?");
            al_use_transform(&trans_ui);
        }
    }

    // Passo 2: Destaque amarelo da célula selecionada desenhado após todas as células (evita sobreposição)
    if (elemento_selecionado >= 0 && elemento_selecionado <= MAX_ELEMENTOS) {
        float sel_rx, sel_ry, sel_rw, sel_rh;
        obter_retangulo_celula_tabela(elemento_selecionado, &sel_rx, &sel_ry, &sel_rw, &sel_rh);
        al_draw_rectangle(sel_rx - 1.0f, sel_ry - 1.0f, sel_rx + sel_rw + 1.0f, sel_ry + sel_rh + 1.0f, al_map_rgb(255, 235, 60), 1.5f);
    }

    // Passo 3: Tag animada "NOVO" pulsando e rotacionada na diagonal superior direita
    if (novo_na_tabela) {
        float tempo = (float)al_get_time();
        float pulse = 0.35f + 0.05f * sinf(tempo * 6.0f);

        for (int z = 0; z <= MAX_ELEMENTOS; z++) {
            if (!novo_na_tabela[z]) continue;

            float rx, ry, rw, rh;
            obter_retangulo_celula_tabela(z, &rx, &ry, &rw, &rh);

            ALLEGRO_TRANSFORM t_novo;
            al_identity_transform(&t_novo);
            al_scale_transform(&t_novo, pulse, pulse);
            al_rotate_transform(&t_novo, 0.65f);
            al_translate_transform(&t_novo, rx + rw - 3.5f, ry + 3.5f);
            al_compose_transform(&t_novo, &trans_ui);
            al_use_transform(&t_novo);

            al_draw_filled_rectangle(-12.0f, -4.5f, 12.0f, 4.5f, al_map_rgba(10, 35, 20, 230));
            al_draw_rectangle(-12.0f, -4.5f, 12.0f, 4.5f, al_map_rgb(50, 220, 100), 1.0f);
            al_draw_text(fonte, al_map_rgb(50, 220, 100), 0.0f, -4.0f, ALLEGRO_ALIGN_CENTRE, "NOVO");
        }
        al_use_transform(&trans_ui);
    }

    // Botão Secreto de Reset do Banco Químico (revelado via F3 + B)
    if (mostrar_botao_reset) {
        al_draw_filled_rectangle(8.0f, 214.0f, 148.0f, 234.0f, al_map_rgb(55, 20, 20));
        al_draw_rectangle(8.0f, 214.0f, 148.0f, 234.0f, al_map_rgb(240, 70, 70), 1.0f);
        al_use_transform(&trans_texto);
        al_draw_text(fonte, al_map_rgb(255, 130, 130), 78.0f * 2.0f, 221.5f * 2.0f, ALLEGRO_ALIGN_CENTRE, "[RESETAR BANCO QUIMICO]");
        al_use_transform(&trans_ui);
    }

    // Botão Voltar e Dica de Navegação
    al_draw_filled_rectangle(8.0f, 240.0f, 112.0f, 260.0f, al_map_rgb(35, 55, 45));
    al_draw_rectangle(8.0f, 240.0f, 112.0f, 260.0f, al_map_rgb(90, 220, 140), 1.0f);
    al_use_transform(&trans_texto);
    al_draw_text(fonte, al_map_rgb(140, 255, 180), 60.0f * 2.0f, 247.5f * 2.0f, ALLEGRO_ALIGN_CENTRE, "VOLTAR AO MENU [ESC]");
    al_draw_text(fonte, al_map_rgb(150, 175, 165), 120.0f * 2.0f, 247.5f * 2.0f, ALLEGRO_ALIGN_LEFT, "WASD / SETAS / MOUSE: Selecionar");
    al_use_transform(&trans_ui);

    // --- 2. PAINEL DE DETALHES (Direita da Tela) ---
    float px = 300.0f;
    float py = 30.0f;
    float pw = 172.0f;
    float ph = 232.0f;

    al_draw_filled_rounded_rectangle(px, py, px + pw, py + ph, 4.0f, 4.0f, al_map_rgb(22, 30, 36));
    al_draw_rounded_rectangle(px, py, px + pw, py + ph, 4.0f, 4.0f, al_map_rgb(75, 190, 130), 1.2f);

    DadosElemento sel = tabela_periodica[elemento_selecionado];
    bool sel_descoberto = (descoberto_global && descoberto_global[elemento_selecionado]);
    ALLEGRO_COLOR cor_elem = al_map_rgb(sel.cor_r, sel.cor_g, sel.cor_b);

    // Crachá do elemento selecionado no topo do painel
    float badge_x = px + 7.0f;
    float badge_y = py + 7.0f;
    float badge_s = 24.0f;

    if (sel_descoberto) {
        al_draw_filled_rectangle(badge_x, badge_y, badge_x + badge_s, badge_y + badge_s, cor_elem);
        al_draw_rectangle(badge_x, badge_y, badge_x + badge_s, badge_y + badge_s, al_map_rgb(240, 240, 240), 1.0f);

        int lum_sel = (sel.cor_r * 299 + sel.cor_g * 587 + sel.cor_b * 114) / 1000;
        ALLEGRO_COLOR cor_txt_badge = (lum_sel > 140) ? al_map_rgb(15, 18, 22) : al_map_rgb(245, 250, 255);
        al_use_transform(&trans_texto);
        al_draw_textf(fonte, cor_txt_badge, (badge_x + 2.0f) * 2.0f, (badge_y + 2.0f) * 2.0f, ALLEGRO_ALIGN_LEFT, "%d", sel.numero_atomico);
        al_use_transform(&trans_ui);
        al_draw_text(fonte, cor_txt_badge, badge_x + (badge_s * 0.5f), badge_y + 10.0f,
                     ALLEGRO_ALIGN_CENTRE, sel.simbolo);
        al_use_transform(&trans_texto);
        al_draw_textf(fonte, al_map_rgb(130, 255, 175), (badge_x + badge_s + 6.0f) * 2.0f, (badge_y + 4.0f) * 2.0f, ALLEGRO_ALIGN_LEFT,
                      "%s (%s)", sel.nome, sel.simbolo);
        al_draw_textf(fonte, al_map_rgb(190, 215, 205), (badge_x + badge_s + 6.0f) * 2.0f, (badge_y + 14.0f) * 2.0f, ALLEGRO_ALIGN_LEFT,
                      "No Atomico Z = %d | Per. %d", sel.numero_atomico, sel.periodo);
        al_use_transform(&trans_ui);
    } else {
        al_draw_filled_rectangle(badge_x, badge_y, badge_x + badge_s, badge_y + badge_s, al_map_rgb(42, 46, 52));
        al_draw_rectangle(badge_x, badge_y, badge_x + badge_s, badge_y + badge_s, al_map_rgb(78, 84, 94), 1.0f);

        ALLEGRO_COLOR cor_txt_badge = al_map_rgb(160, 170, 180);
        al_use_transform(&trans_texto);
        al_draw_textf(fonte, cor_txt_badge, (badge_x + 2.0f) * 2.0f, (badge_y + 2.0f) * 2.0f, ALLEGRO_ALIGN_LEFT, "%d", sel.numero_atomico);
        al_use_transform(&trans_ui);
        al_draw_text(fonte, cor_txt_badge, badge_x + (badge_s * 0.5f), badge_y + 10.0f, ALLEGRO_ALIGN_CENTRE, "?");

        al_use_transform(&trans_texto);
        al_draw_text(fonte, al_map_rgb(130, 255, 175), (badge_x + badge_s + 6.0f) * 2.0f, (badge_y + 4.0f) * 2.0f, ALLEGRO_ALIGN_LEFT,
                     "Desconhecido");
        al_draw_textf(fonte, al_map_rgb(190, 215, 205), (badge_x + badge_s + 6.0f) * 2.0f, (badge_y + 14.0f) * 2.0f, ALLEGRO_ALIGN_LEFT,
                      "No Atomico Z = %d", sel.numero_atomico);
        al_use_transform(&trans_ui);
    }

    // Câmara de Simulação do Golem
    float cam_x = px + 7.0f;
    float cam_y = py + 36.0f;
    float cam_w = pw - 14.0f;
    float cam_h = 62.0f;
    al_draw_filled_rectangle(cam_x, cam_y, cam_x + cam_w, cam_y + cam_h, al_map_rgb(14, 18, 22));
    al_draw_filled_rectangle(cam_x, cam_y + cam_h - 10.0f, cam_x + cam_w, cam_y + cam_h, al_map_rgb(36, 42, 48));
    al_draw_line(cam_x, cam_y + cam_h - 10.0f, cam_x + cam_w, cam_y + cam_h - 10.0f, al_map_rgb(70, 85, 95), 1.0f);
    al_draw_rectangle(cam_x, cam_y, cam_x + cam_w, cam_y + cam_h, al_map_rgb(55, 130, 95), 1.0f);

    if (sel_descoberto) {
        float temp_sim = 20.0f;
        int estagio_20c = calcular_estagio_viscosidade_20c(temp_sim, sel.ponto_fusao, sel.tipo_grupo_gameplay);

        float golem_cx = cam_x + (cam_w * 0.5f);
        float golem_chao_y = cam_y + cam_h - 10.0f;
        float golem_x = golem_cx - 20.0f;
        float golem_y = golem_chao_y - 30.0f;

        if (sel.tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO) {
            if (sel.radioativo) {
                EstadoDesenho estado;
                salvar_estado_desenho(&estado);
                usar_blender_aditivo();
                ALLEGRO_COLOR cor_aura_rad = al_map_rgba_f(0.1f, 1.0f, 0.2f, 0.18f);
                float escala_rad = 1.35f;
                if (g_sprite_capsula_nuclear != NULL) {
                    float sw = (float)al_get_bitmap_width(g_sprite_capsula_nuclear);
                    float sh = (float)al_get_bitmap_height(g_sprite_capsula_nuclear);
                    float dw = sw * 1.6f * escala_rad;
                    float dh = sh * 1.6f * escala_rad;
                    float cy_cap = golem_chao_y - (sh * 1.6f * 0.5f);
                    float dx = golem_cx - (dw * 0.5f);
                    float dy = cy_cap - (dh * 0.5f);
                    al_draw_filled_rectangle(dx + 2.0f, dy + 2.0f, dx + dw - 2.0f, dy + dh - 2.0f, cor_aura_rad);
                    al_draw_tinted_scaled_bitmap(g_sprite_capsula_nuclear, cor_aura_rad,
                                                 0.0f, 0.0f, sw, sh,
                                                 dx, dy, dw, dh, 0);
                } else {
                    al_draw_filled_rectangle(golem_cx - 11.0f, golem_chao_y - 20.0f,
                                             golem_cx + 11.0f, golem_chao_y + 1.0f, cor_aura_rad);
                }
                restaurar_estado_desenho(&estado);
            }
            float frac_sim = 1.0f - (fmodf((float)al_get_time(), 10.0f) / 10.0f);
            desenhar_pote_radioativo_instavel(golem_cx, golem_chao_y, 1.6f, &sel, frac_sim, false);
        } else {
            ALLEGRO_BITMAP *spr_corpo = NULL;
            bool spr_corpo_boss = (elemento_selecionado == BOSS_ZERO_ELEMENTO_ID);
            if (spr_corpo_boss) {
                spr_corpo = selecionar_sprite_boss_zero(sprites, frame_anim == 1);
            } else if (sel.tipo_grupo_gameplay == GRUPO_GP_GAS && sprites && sprites->sprite_gasoso_normal) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_gasoso_bre)
                            ? sprites->sprite_gasoso_bre
                            : sprites->sprite_gasoso_normal;
            } else if (sel.tipo_grupo_gameplay != GRUPO_GP_METAL_TERMO_FASE1 &&
                       sel.ponto_fusao > 20.0f && sel.ponto_fusao < TEMP_INDETERMINADA_CSV &&
                       sel.ponto_ebulicao > 20.0f && sel.ponto_ebulicao < TEMP_INDETERMINADA_CSV &&
                       anomalia && anomalia->temperatura >= sel.ponto_fusao && anomalia->temperatura < sel.ponto_ebulicao &&
                       sprites && sprites->sprite_golem_termossensivel_5) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_golem_termossensivel_5_bre)
                            ? sprites->sprite_golem_termossensivel_5_bre
                            : sprites->sprite_golem_termossensivel_5;
            } else if (sprites && sel.tipo_grupo_gameplay == GRUPO_GP_RADIOATIVO_FISSIL &&
                       sprites->sprite_radioativo_fissil) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_radioativo_fissil_bre)
                            ? sprites->sprite_radioativo_fissil_bre
                            : sprites->sprite_radioativo_fissil;
            } else if (sprites && sel.tipo_grupo_gameplay == GRUPO_GP_ESTRUTURAL_CONDUTOR &&
                       sprites->sprite_estrutural_condutor) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_estrutural_condutor_bre)
                            ? sprites->sprite_estrutural_condutor_bre
                            : sprites->sprite_estrutural_condutor;
            } else if (sprites && sel.tipo_grupo_gameplay == GRUPO_GP_MAGNETICO &&
                       sprites->sprite_magnetico) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_magnetico_bre)
                            ? sprites->sprite_magnetico_bre
                            : sprites->sprite_magnetico;
            } else if (sprites && sel.tipo_grupo_gameplay == GRUPO_GP_METAL_BAIXA_FUSAO &&
                       sprites->sprite_metal_baixa_fusao) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_metal_baixa_fusao_bre)
                            ? sprites->sprite_metal_baixa_fusao_bre
                            : sprites->sprite_metal_baixa_fusao;
            } else if (sprites && sel.tipo_grupo_gameplay == GRUPO_GP_REATIVO_AGUA &&
                       sprites->sprite_reativo_agua) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_reativo_agua_bre)
                            ? sprites->sprite_reativo_agua_bre
                            : sprites->sprite_reativo_agua;
            } else if (sprites && sel.tipo_grupo_gameplay == GRUPO_GP_REFRATARIO_BLINDADO &&
                       sprites->sprite_refratario_blindado) {
                spr_corpo = (frame_anim == 1 && sprites->sprite_refratario_blindado_bre)
                            ? sprites->sprite_refratario_blindado_bre
                            : sprites->sprite_refratario_blindado;
            } else if (anomalia && anomalia->sprites_normal[estagio_20c] != NULL) {
                spr_corpo = (frame_anim == 1 && anomalia->sprites_bre[estagio_20c] != NULL)
                            ? anomalia->sprites_bre[estagio_20c]
                            : anomalia->sprites_normal[estagio_20c];
            }

            int flag_detalhe = 0; // Tabela Periodica: orientacao normal, sem flip vertical para Magnetico
            // Aura de Radiacao: sprite ampliada por tras do corpo com blending aditivo
            if (sel.radioativo) {
                EstadoDesenho estado;
                salvar_estado_desenho(&estado);
                usar_blender_aditivo();

                ALLEGRO_COLOR cor_aura_rad = al_map_rgba_f(0.1f, 1.0f, 0.2f, 0.18f);
                float escala_rad = 1.18f;

                if (spr_corpo_boss && spr_corpo != NULL) {
                    desenhar_sprite_boss_centralizada(spr_corpo,
                                                      golem_cx - 19.0f, golem_chao_y - 34.0f,
                                                      38.0f, 34.0f, cor_aura_rad);
                } else if (spr_corpo != NULL) {
                    float sw = (float)al_get_bitmap_width(spr_corpo);
                    float sh = (float)al_get_bitmap_height(spr_corpo);
                    float dw = sw * escala_rad;
                    float dh = sh * escala_rad;
                    float dx = golem_cx - (dw * 0.5f);
                    float dy = (golem_y + 15.0f) - (dh * 0.5f);
                    al_draw_tinted_scaled_bitmap(spr_corpo, cor_aura_rad,
                                                  0.0f, 0.0f, sw, sh,
                                                  dx, dy, dw, dh, flag_detalhe);
                } else {
                    float dw = 28.0f * escala_rad;
                    float dh = 24.0f * escala_rad;
                    al_draw_filled_rectangle(golem_cx - (dw * 0.5f), (golem_y + 15.0f) - (dh * 0.5f),
                                             golem_cx + (dw * 0.5f), (golem_y + 15.0f) + (dh * 0.5f),
                                             cor_aura_rad);
                }

                restaurar_estado_desenho(&estado);
            }

            if (spr_corpo_boss && spr_corpo != NULL) {
                desenhar_sprite_boss_centralizada(spr_corpo,
                                                  golem_cx - 16.0f, golem_chao_y - 32.0f,
                                                  32.0f, 30.0f, cor_elem);
                // Elemento 0 (boss) na Tabela Periodica: desenha olhos sobre o sprite
                {
                    float olho_off = 11.0f + ((frame_anim == 1) ? 1.0f : 0.0f);
                    float spr_h_b = 30.0f;
                    float oh_eye_b = (anomalia && anomalia->sprite_olho) ? (float)al_get_bitmap_height(anomalia->sprite_olho) : 3.0f;
                    float olho_y_b = golem_y + olho_off;
                    (void)spr_h_b; (void)oh_eye_b;
                    float olho1_x_b = golem_x + 17.0f;
                    float olho2_x_b = golem_x + 25.0f;
                    if (anomalia && anomalia->sprite_olho != NULL) {
                        al_draw_tinted_bitmap(anomalia->sprite_olho, cor_elem, olho1_x_b, olho_y_b, 0);
                        al_draw_tinted_bitmap(anomalia->sprite_olho, cor_elem, olho2_x_b, olho_y_b, 0);
                    } else {
                        al_draw_filled_rectangle(olho1_x_b, olho_y_b, olho1_x_b + 2.0f, olho_y_b + 3.0f, cor_elem);
                        al_draw_filled_rectangle(olho2_x_b, olho_y_b, olho2_x_b + 2.0f, olho_y_b + 3.0f, cor_elem);
                    }
                }
            } else if (spr_corpo != NULL) {
                al_draw_tinted_bitmap(spr_corpo, cor_elem, golem_x, golem_y, flag_detalhe);

                const float offsets_olho_y[5] = { 11.0f, 13.0f, 15.0f, 18.0f, 22.0f };
                float olho_off = offsets_olho_y[estagio_20c] + ((frame_anim == 1) ? 1.0f : 0.0f);
                float spr_h = (float)al_get_bitmap_height(spr_corpo);
                float oh_eye = (anomalia && anomalia->sprite_olho) ? (float)al_get_bitmap_height(anomalia->sprite_olho) : 3.0f;
                float olho_y = (flag_detalhe & ALLEGRO_FLIP_VERTICAL) ? (golem_y + spr_h - olho_off - oh_eye) : (golem_y + olho_off);
                float olho1_x = golem_x + 17.0f;
                float olho2_x = golem_x + 25.0f;

                if (!spr_corpo_boss && anomalia && anomalia->sprite_olho != NULL) {
                    al_draw_tinted_bitmap(anomalia->sprite_olho, cor_elem, olho1_x, olho_y, flag_detalhe);
                    al_draw_tinted_bitmap(anomalia->sprite_olho, cor_elem, olho2_x, olho_y, flag_detalhe);
                } else if (!spr_corpo_boss) {
                    al_draw_filled_rectangle(olho1_x, olho_y, olho1_x + 2.0f, olho_y + 3.0f, cor_elem);
                    al_draw_filled_rectangle(olho2_x, olho_y, olho2_x + 2.0f, olho_y + 3.0f, cor_elem);
                }
            } else {
                al_draw_filled_rectangle(golem_x + 6.0f, golem_y + 6.0f, golem_x + 34.0f, golem_y + 30.0f, cor_elem);
            }
        }
    }

    // Ficha de Propriedades do CSV
    float fx = (px + 8.0f) * 2.0f;
    float fy = (cam_y + cam_h + 8.0f) * 2.0f;
    float flh = 16.0f;

    ALLEGRO_COLOR cor_lbl = al_map_rgb(205, 235, 215);
    al_use_transform(&trans_texto);

    if (sel_descoberto) {
        al_draw_textf(fonte, cor_lbl, fx, fy + (0.0f * flh), 0, "Categoria:      %s", sel.categoria);
        al_draw_textf(fonte, cor_lbl, fx, fy + (1.0f * flh), 0, "Familia:        %s", sel.grupo_familia);

        if (sel.ponto_fusao >= TEMP_INDETERMINADA_CSV) {
            al_draw_text(fonte, cor_lbl, fx, fy + (2.0f * flh), 0, "P. Fusao:       Indeterminado");
        } else {
            al_draw_textf(fonte, cor_lbl, fx, fy + (2.0f * flh), 0, "P. Fusao:       %.1f C", sel.ponto_fusao);
        }

        if (sel.ponto_ebulicao >= TEMP_INDETERMINADA_CSV) {
            al_draw_text(fonte, cor_lbl, fx, fy + (3.0f * flh), 0, "P. Ebulicao:    Indeterminado");
        } else {
            al_draw_textf(fonte, cor_lbl, fx, fy + (3.0f * flh), 0, "P. Ebulicao:    %.1f C", sel.ponto_ebulicao);
        }

        al_draw_textf(fonte, cor_lbl, fx, fy + (4.0f * flh), 0, "Estavel Ar:     %s", sel.estavel_argonio);
        al_draw_textf(fonte, cor_lbl, fx, fy + (5.0f * flh), 0, "Reacao Agua:    %s", sel.reacao_agua);
        al_draw_textf(fonte, cor_lbl, fx, fy + (6.0f * flh), 0, "Radioativo:     %s", sel.radioativo ? "Sim" : "Nao");
        al_draw_textf(fonte, cor_lbl, fx, fy + (7.0f * flh), 0, "Magnetico:      %s", sel.magnetico ? "Sim" : "Nao");

        const char *nome_desc = (descobridor_global && descobridor_global[elemento_selecionado][0] != '\0')
                                ? descobridor_global[elemento_selecionado]
                                : "Desconhecido";
        al_draw_textf(fonte, cor_lbl, fx, fy + (8.0f * flh), 0, "Descoberto por: %s", nome_desc);
    } else {
        al_draw_text(fonte, cor_lbl, fx, fy + (0.0f * flh), 0, "Categoria:      Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (1.0f * flh), 0, "Familia:        Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (2.0f * flh), 0, "P. Fusao:       Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (3.0f * flh), 0, "P. Ebulicao:    Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (4.0f * flh), 0, "Estavel Ar:     Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (5.0f * flh), 0, "Reacao Agua:    Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (6.0f * flh), 0, "Radioativo:     Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (7.0f * flh), 0, "Magnetico:      Desconhecido");
        al_draw_text(fonte, cor_lbl, fx, fy + (8.0f * flh), 0, "Descoberto por: Desconhecido");
    }

    al_use_transform(&trans_ui);
}


static void desenhar_sprite_nave_aux(ALLEGRO_BITMAP *sprite_nave, float x, float y) {
    float x1 = x - (NAVE_LARGURA * 0.5f);
    float y1 = y - (NAVE_ALTURA * 0.5f);
    if (sprite_nave) {
        float sw = (float)al_get_bitmap_width(sprite_nave);
        float sh = (float)al_get_bitmap_height(sprite_nave);
        if (sw > 0.0f && sh > 0.0f) {
            al_draw_scaled_bitmap(sprite_nave, 0.0f, 0.0f, sw, sh,
                                  x1, y1, NAVE_LARGURA, NAVE_ALTURA, 0);
            return;
        }
    }
    al_draw_filled_rectangle(x1, y1, x1 + NAVE_LARGURA, y1 + NAVE_ALTURA, al_map_rgb(130, 150, 175));
    al_draw_rectangle(x1, y1, x1 + NAVE_LARGURA, y1 + NAVE_ALTURA, al_map_rgb(220, 235, 255), 1.5f);
}

void desenhar_nave_sala18(const GameSprites *sprites, float x, float y,
                          bool jogador_dentro, bool jogador_perto,
                          float negado_timer, ALLEGRO_FONT *fonte) {
    (void)negado_timer;
    ALLEGRO_BITMAP *sprite_nave = sprites ? sprites->sprite_nave : NULL;
    desenhar_sprite_nave_aux(sprite_nave, x, y);
    if (!fonte) return;

    float prompt_y = y - (NAVE_ALTURA * 0.5f) - 14.0f;
    if (jogador_dentro) {
        al_draw_text(fonte, al_map_rgb(200, 245, 255), x, prompt_y, ALLEGRO_ALIGN_CENTRE, FALA_NAVE_PROMPT_DENTRO);
    } else if (jogador_perto) {
        al_draw_text(fonte, al_map_rgb(255, 255, 255), x, prompt_y, ALLEGRO_ALIGN_CENTRE, FALA_NAVE_PROMPT_ENTRAR);
    }
}

void desenhar_cutscene_fuga(int etapa_fuga, float timer_etapa, float anim_tempo,
                            float nave_x, float nave_y,
                            ALLEGRO_BITMAP *bg_sala18,
                            ALLEGRO_BITMAP *bg_estacao, ALLEGRO_BITMAP *bg_estacao2,
                            ALLEGRO_BITMAP *sprite_nave, ALLEGRO_FONT *fonte) {
    (void)fonte;
    al_clear_to_color(al_map_rgb(0, 0, 0));

    if (etapa_fuga == FUGA_ETAPA_SAIDA_SALA || etapa_fuga == FUGA_ETAPA_FADE_OUT_SALA) {
        if (bg_sala18) {
            float bw = (float)al_get_bitmap_width(bg_sala18);
            float bh = (float)al_get_bitmap_height(bg_sala18);
            if (bw > 0.0f && bh > 0.0f) {
                al_draw_scaled_bitmap(bg_sala18, 0.0f, 0.0f, bw, bh,
                                      0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA, 0);
            }
        }
        desenhar_sprite_nave_aux(sprite_nave, nave_x, nave_y);
        if (etapa_fuga == FUGA_ETAPA_FADE_OUT_SALA && FUGA_TEMPO_FADE_OUT_SALA > 0.001f) {
            float p = timer_etapa / FUGA_TEMPO_FADE_OUT_SALA;
            if (p < 0.0f) p = 0.0f;
            if (p > 1.0f) p = 1.0f;
            al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA,
                                     al_map_rgba(0, 0, 0, (unsigned char)(p * 255.0f)));
        }
        return;
    }

    if (etapa_fuga == FUGA_ETAPA_ESTACAO_FADE_IN ||
        etapa_fuga == FUGA_ETAPA_ESTACAO ||
        etapa_fuga == FUGA_ETAPA_FADE_OUT_FINAL) {
        if (bg_estacao) {
            float sw = (float)al_get_bitmap_width(bg_estacao);
            float sh = (float)al_get_bitmap_height(bg_estacao);
            if (sw > 0.0f && sh > 0.0f) {
                al_draw_scaled_bitmap(bg_estacao, 0.0f, 0.0f, sw, sh,
                                      0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA, 0);
            }
        }
        if (bg_estacao2 && FUGA_TEMPO_ALTERNANCIA > 0.001f) {
            float ciclo = FUGA_TEMPO_ALTERNANCIA * 2.0f;
            float fase = fmodf(anim_tempo, ciclo);
            float alpha2 = (fase < FUGA_TEMPO_ALTERNANCIA)
                ? (fase / FUGA_TEMPO_ALTERNANCIA)
                : (1.0f - (fase - FUGA_TEMPO_ALTERNANCIA) / FUGA_TEMPO_ALTERNANCIA);
            if (alpha2 < 0.0f) alpha2 = 0.0f;
            if (alpha2 > 1.0f) alpha2 = 1.0f;
            float sw2 = (float)al_get_bitmap_width(bg_estacao2);
            float sh2 = (float)al_get_bitmap_height(bg_estacao2);
            if (sw2 > 0.0f && sh2 > 0.0f && alpha2 > 0.001f) {
                al_draw_tinted_scaled_bitmap(bg_estacao2, al_map_rgba_f(1.0f, 1.0f, 1.0f, alpha2),
                                             0.0f, 0.0f, sw2, sh2,
                                             0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA, 0);
            }
        }

        if (etapa_fuga == FUGA_ETAPA_ESTACAO_FADE_IN || etapa_fuga == FUGA_ETAPA_ESTACAO) {
            float w_fuga = NAVE_LARGURA * NAVE_FUGA_ESCALA;
            float h_fuga = NAVE_ALTURA * NAVE_FUGA_ESCALA;
            float x1 = nave_x - (w_fuga * 0.5f);
            float y1 = nave_y - (h_fuga * 0.5f);
            if (sprite_nave) {
                float sw = (float)al_get_bitmap_width(sprite_nave);
                float sh = (float)al_get_bitmap_height(sprite_nave);
                if (sw > 0.0f && sh > 0.0f) {
                    al_draw_scaled_bitmap(sprite_nave, 0.0f, 0.0f, sw, sh,
                                          x1, y1, w_fuga, h_fuga, 0);
                }
            } else {
                al_draw_filled_rectangle(x1, y1, x1 + w_fuga, y1 + h_fuga, al_map_rgb(130, 150, 175));
            }
        }

        if (etapa_fuga == FUGA_ETAPA_ESTACAO_FADE_IN && FUGA_TEMPO_ESTACAO_FADE_IN > 0.001f) {
            float p = 1.0f - (timer_etapa / FUGA_TEMPO_ESTACAO_FADE_IN);
            if (p < 0.0f) p = 0.0f;
            if (p > 1.0f) p = 1.0f;
            al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA,
                                     al_map_rgba(0, 0, 0, (unsigned char)(p * 255.0f)));
        } else if (etapa_fuga == FUGA_ETAPA_FADE_OUT_FINAL && FUGA_TEMPO_FADE_OUT_FINAL > 0.001f) {
            float p = timer_etapa / FUGA_TEMPO_FADE_OUT_FINAL;
            if (p < 0.0f) p = 0.0f;
            if (p > 1.0f) p = 1.0f;
            al_draw_filled_rectangle(0.0f, 0.0f, LARGURA_MAPA, ALTURA_MAPA,
                                     al_map_rgba(0, 0, 0, (unsigned char)(p * 255.0f)));
        }
    }
}

void desenhar_tela_vitoria(int opcao, float alpha, ALLEGRO_FONT *fonte) {
    float a_clamped = alpha;
    if (a_clamped < 0.0f) a_clamped = 0.0f;
    if (a_clamped > 255.0f) a_clamped = 255.0f;
    unsigned char alpha_bg = (unsigned char)a_clamped;

    al_clear_to_color(al_map_rgb(0, 0, 0));
    if (!fonte) return;

    ALLEGRO_TRANSFORM trans_ant = *al_get_current_transform();
    ALLEGRO_TRANSFORM trans_titulo;
    al_build_transform(&trans_titulo, LARGURA_MAPA / 2.0f, 85.0f, 2.0f, 2.0f, 0.0f);
    al_compose_transform(&trans_titulo, &trans_ant);
    al_use_transform(&trans_titulo);
    al_draw_text(fonte, al_map_rgba(80, 255, 110, alpha_bg), 0.0f, 0.0f, ALLEGRO_ALIGN_CENTRE, FALA_VITORIA_TITULO);
    al_use_transform(&trans_ant);

    const char *botoes_vitoria[2] = { "Novo Jogo", "Menu Principal" };
    for (int i = 0; i < 2; i++) {
        float btn_y1 = 140.0f + (i * 32.0f);
        float btn_y2 = btn_y1 + 22.0f;
        ALLEGRO_COLOR cor_btn = (opcao == i)
            ? al_map_rgba(100, 255, 100, alpha_bg)
            : al_map_rgba(200, 200, 200, alpha_bg);
        al_draw_rectangle(160.0f, btn_y1, 320.0f, btn_y2, cor_btn, 1.5f);
        al_draw_text(fonte, cor_btn, LARGURA_MAPA / 2.0f, btn_y1 + 7.0f, ALLEGRO_ALIGN_CENTRE, botoes_vitoria[i]);
    }
}

void desenhar_recordes_lista(const RecordeRun *recordes, int total, bool mostrar_reset, ALLEGRO_FONT *fonte) {
    if (!fonte) return;
    al_draw_text(fonte, al_map_rgb(255, 255, 255), LARGURA_MAPA / 2.0f, 36.0f, ALLEGRO_ALIGN_CENTRE, "TEMPO MAIS RAPIDO AO ZERAR");
    if (!recordes || total <= 0) {
        al_draw_text(fonte, al_map_rgb(150, 150, 150), LARGURA_MAPA / 2.0f, 110.0f, ALLEGRO_ALIGN_CENTRE, "[ Nenhum recorde registrado ainda ]");
    } else {
        int max_mostrar = (total > MAX_RECORDES) ? MAX_RECORDES : total;
        for (int i = 0; i < max_mostrar; i++) {
            float t = recordes[i].tempo;
            if (t < 0.0f) t = 0.0f;
            int total_cent = (int)(t * 100.0f + 0.5f);
            int cent = total_cent % 100;
            int seg_tot = total_cent / 100;
            int seg = seg_tot % 60;
            int min = (seg_tot / 60) % 60;
            int hrs = seg_tot / 3600;
            char linha[96];
            if (hrs > 0) {
                snprintf(linha, sizeof(linha), "#%d  %-16s  %02d:%02d:%02d.%02d",
                         i + 1, recordes[i].nome, hrs, min, seg, cent);
            } else {
                snprintf(linha, sizeof(linha), "#%d  %-16s  %02d:%02d.%02d",
                         i + 1, recordes[i].nome, min, seg, cent);
            }
            ALLEGRO_COLOR cor = (i == 0) ? al_map_rgb(100, 255, 100) : al_map_rgb(220, 220, 220);
            al_draw_text(fonte, cor, LARGURA_MAPA / 2.0f, 64.0f + (i * 15.0f), ALLEGRO_ALIGN_CENTRE, linha);
        }
    }
    if (mostrar_reset) {
        al_draw_rectangle(160.0f, 200.0f, 320.0f, 222.0f, al_map_rgb(255, 90, 90), 1.5f);
        al_draw_text(fonte, al_map_rgb(255, 90, 90), LARGURA_MAPA / 2.0f, 207.0f, ALLEGRO_ALIGN_CENTRE, "[Resetar Recordes]");
    }
    al_draw_text(fonte, al_map_rgb(200, 200, 200), LARGURA_MAPA / 2.0f, 232.0f, ALLEGRO_ALIGN_CENTRE, "Clique ou ENTER para voltar");
}

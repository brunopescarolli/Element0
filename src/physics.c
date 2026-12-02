#include "physics.h"

bool colisao_prop3_banheiro_ativo(float x, float y, float w, float h, int sala, bool entidade_liquida) {
    if (entidade_liquida || sala != BANHEIROS_SALA_ID) return false;
    float prop_x = BANHEIROS_PROP3_X + BANHEIROS_PROP3_HITBOX_OFFSET_X;
    float prop_y = BANHEIROS_PROP3_Y + BANHEIROS_PROP3_HITBOX_OFFSET_Y;
    float prop_w = BANHEIROS_PROP3_HITBOX_W;
    float prop_h = BANHEIROS_PROP3_HITBOX_H;
    float left = x - (w * 0.5f);
    float right = x + (w * 0.5f);
    float top = y - (h * 0.5f);
    float bottom = y + (h * 0.5f);
    return (right > prop_x) && (left < prop_x + prop_w) && (bottom > prop_y) && (top < prop_y + prop_h);
}

static bool colisao_prop3_banheiro(float x, float y, float w, float h, int sala, bool ignorar_liquido) {
    if (ignorar_liquido || sala != BANHEIROS_SALA_ID) return false;
    float prop_x = BANHEIROS_PROP3_X + BANHEIROS_PROP3_HITBOX_OFFSET_X;
    float prop_y = BANHEIROS_PROP3_Y + BANHEIROS_PROP3_HITBOX_OFFSET_Y;
    float prop_w = BANHEIROS_PROP3_HITBOX_W;
    float prop_h = BANHEIROS_PROP3_HITBOX_H;
    float left = x - (w * 0.5f);
    float right = x + (w * 0.5f);
    float top = y - (h * 0.5f);
    float bottom = y + (h * 0.5f);
    return (right > prop_x) && (left < prop_x + prop_w) && (bottom > prop_y) && (top < prop_y + prop_h);
}

bool check_aabb_center(float cx1, float cy1, float w1, float h1, float cx2, float cy2, float w2, float h2) {
    bool col_x = (cx1 + w1 / 2.0 > cx2 - w2 / 2.0) && (cx1 - w1 / 2.0 < cx2 + w2 / 2.0);
    bool col_y = (cy1 + h1 / 2.0 > cy2 - h2 / 2.0) && (cy1 - h1 / 2.0 < cy2 + h2 / 2.0);
    return col_x && col_y;
}

void resolve_platform_collisions(float x, float *y, float w, float h, float *vel_y, bool *no_chao,
                                 int sala, Plataforma *plataformas, int total_plat, bool descer_atravessavel,
                                 bool ignorar_prop3_banheiro) {
    float pe_atual = *y + (h * 0.5f);
    float pe_anterior = pe_atual - *vel_y;

    for (int p = 0; p < total_plat; p++) {
        if (plataformas[p].sala != sala) continue;
        Plataforma plat = plataformas[p];

        bool colide_x = (x + (w * 0.5f) > plat.x) && (x - (w * 0.5f) < plat.x + plat.w);
        if (!colide_x) continue;

        bool estava_nesta_plataforma = (*vel_y >= 0.0f) &&
                                       (fabsf(pe_anterior - plat.y) <= 1.5f);

        if (descer_atravessavel && plat.atravessavel && estava_nesta_plataforma) {
            continue;
        }

        bool cruzou_topo = (*vel_y >= 0.0f) &&
                       (pe_anterior <= plat.y + 0.5f) &&
                       (pe_atual >= plat.y);

        if (cruzou_topo) {
            *y = plat.y - (h * 0.5f);
            *vel_y = 0.0f;
            *no_chao = true;
            pe_atual = *y + (h * 0.5f);
        }
    }

    if (!ignorar_prop3_banheiro && colisao_prop3_banheiro(x, *y, w, h, sala, false)) {
        float prop_y = BANHEIROS_PROP3_Y + BANHEIROS_PROP3_HITBOX_OFFSET_Y;
        if (*vel_y >= 0.0f && pe_anterior <= prop_y + 2.0f) {
            *y = prop_y - (h * 0.5f);
            *vel_y = 0.0f;
            *no_chao = true;
        }
    }
}

void resolve_ladder_collisions(float x, float *y, float w, float h, float *vel_y, bool *no_chao,
                               float mov_x, int sala, Escada *escadas, int total_escadas, bool quer_descer) {
    for (int e = 0; e < total_escadas; e++) {
        if (escadas[e].sala != sala) continue;
        Escada esc = escadas[e];
        if (esc.direcao == 0) continue;

        bool colide_x = (x + w / 2.0 >= esc.x) && (x - w / 2.0 <= esc.x + esc.w);
        if (colide_x) {
            float calc_x = x;
            if (calc_x < esc.x) calc_x = esc.x;
            if (calc_x > esc.x + esc.w) calc_x = esc.x + esc.w;

            float progresso = (calc_x - esc.x) / esc.w;
            float chao_rampa_y = (esc.direcao == 1) ? (esc.y + esc.h - (progresso * esc.h)) : (esc.y + (progresso * esc.h));

            float pe_entidade = *y + h / 2.0;
            float pe_anterior = (*y - *vel_y) + h / 2.0;

            bool descendo_rampa = (esc.direcao == 1 && mov_x < 0) || (esc.direcao == -1 && mov_x > 0);
            bool no_topo = (pe_anterior <= esc.y + 8.0);

            if (no_topo && descendo_rampa && !quer_descer) {
                continue;
            }

            if (*vel_y >= 0 && pe_entidade >= chao_rampa_y - 15.0 && pe_anterior <= chao_rampa_y + 15.0) {
                *y = chao_rampa_y - h / 2.0;
                *vel_y = 0;
                *no_chao = true;
            }
        }
    }
}

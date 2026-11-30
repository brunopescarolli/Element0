#include "elementos.h"

DadosElemento tabela_periodica[MAX_ELEMENTOS + 1];
int aparicoes_elementos[MAX_ELEMENTOS + 1];

void carregar_controles_padrao(Controles *c) {
    c->tecla_pular = ALLEGRO_KEY_SPACE;
    c->tecla_esquerda = ALLEGRO_KEY_A;
    c->tecla_direita = ALLEGRO_KEY_D;
    c->tecla_atirar = ALLEGRO_KEY_F;
    c->tecla_pegar = ALLEGRO_KEY_E;
    c->tecla_soltar = ALLEGRO_KEY_Q;
    c->tecla_entrar = ALLEGRO_KEY_W;
}

#define SAVE_MAGIC 0x454C4D30u
#define SAVE_VERSION 4u

typedef struct {
    int numero_atomico;
    float hp;
    float temperatura;
    float x;
    float y;
    int sala_origem;
    bool morto;
    bool ativo;
    bool preso_topo_escada;
} InimigoSaveData;

typedef struct {
    unsigned int magic;
    unsigned int version;
    char nome_jogador[30];
    int sala_atual;
    float jogador_x;
    float jogador_y;
    int direcao_atual;

    bool possui_arma;
    bool possui_mop;
    bool possui_soprador;
    bool possui_ima;
    int arma_equipada;
    int arma_slot_1;
    int arma_slot_2;

    float barra_vida;
    float barra_radio;
    float barra_agua;
    float barra_bateria;
    int refil_agua_qtd;
    int bateria_qtd;

    bool mop_no_chao;
    int mop_sala;
    float mop_x;
    float mop_y;

    bool soprador_no_chao;
    int soprador_sala;
    float soprador_x;
    float soprador_y;

    bool ima_no_chao;
    int ima_sala;
    float ima_x;
    float ima_y;

    Coletavel refis_agua[TOTAL_REFIS_MAPA];
    Coletavel baterias[TOTAL_BATERIAS_MAPA];

    bool kit_medico_ativo;
    int kit_medico_sala;
    float kit_medico_x;
    float kit_medico_y;

    bool puzzle_eletrica_resolvido;

    InimigoSaveData anomalia;
    InimigoSaveData inimigo_eletrica;
    InimigoSaveData inimigo_escadaria5;
} SaveData;

static void serializar_inimigo(InimigoSaveData *dst, const Inimigo *src) {
    if (!dst || !src) return;
    dst->numero_atomico = src->numero_atomico;
    dst->hp = src->hp;
    dst->temperatura = src->temperatura;
    dst->x = src->x;
    dst->y = src->y;
    dst->sala_origem = src->sala_origem;
    dst->morto = src->morto;
    dst->ativo = src->ativo;
    dst->preso_topo_escada = src->preso_topo_escada;
}

static void desserializar_inimigo(Inimigo *dst, const InimigoSaveData *src) {
    if (!dst || !src) return;
    int z = src->numero_atomico;
    if (z < 0 || z > MAX_ELEMENTOS) return;
    DadosElemento elem = tabela_periodica[z];
    dst->numero_atomico = z;
    dst->tipo_reacao_agua = elem.tipo_reacao_agua;
    dst->explode_na_agua = elem.explode_na_agua;
    dst->tipo_grupo_gameplay = elem.tipo_grupo_gameplay;
    dst->hp = src->hp;
    dst->hp_max = (elem.pontos_de_vida_dureza > 0.0f) ? elem.pontos_de_vida_dureza : 80.0f;
    dst->temperatura = (src->temperatura >= 20.0f) ? src->temperatura : 20.0f;
    dst->x = src->x;
    dst->y = src->y;
    dst->vel_y = 0.0f;
    dst->vel_x_atual = 0.0f;
    dst->no_chao = !src->preso_topo_escada;
    dst->sala_origem = src->sala_origem;
    dst->alvo_x = 0.0f;
    dst->agua_atual = 0.0f;
    dst->recebendo_calor = false;
    dst->recebendo_calor_jogador = false;
    dst->recebendo_calor_soprador = false;
    dst->morto = src->morto;
    dst->ativo = src->ativo;
    dst->cor = al_map_rgb(elem.cor_r, elem.cor_g, elem.cor_b);
    dst->tempo_animacao = 0;
    dst->frame_animacao = 0;
    dst->direcao_atual = DIR_DIREITA;
    dst->timer_resfriamento = 0;
    dst->timer_agro = 0;
    dst->timer_patrulha = 0;
    dst->timer_eletrificado = 0.0f;
    dst->timer_cooldown_choque = 0.0f;
    dst->sendo_atraido_ima = false;
    dst->vel_x_arremesso = 0.0f;
    dst->preso_topo_escada = src->preso_topo_escada;

    float pf = elem.ponto_fusao;
    if (dst->tipo_grupo_gameplay == GRUPO_GP_INSTAVEL_DECAIMENTO || pf >= TEMP_INDETERMINADA) {
        dst->estado_atual = SOLIDO;
        dst->frame_atual = 0;
    } else if (dst->tipo_grupo_gameplay == GRUPO_GP_GAS || elem.estado_fisico_20C == GASOSO) {
        dst->estado_atual = GASOSO;
        dst->frame_atual = 4;
    } else if (dst->tipo_grupo_gameplay == GRUPO_GP_LIQUIDO || elem.estado_fisico_20C == LIQUIDO || pf <= 20.0f) {
        if (dst->temperatura >= pf) {
            dst->estado_atual = LIQUIDO;
            dst->frame_atual = 4;
        } else {
            dst->estado_atual = SOLIDO;
            dst->frame_atual = 0;
        }
    } else if (dst->temperatura >= pf) {
        dst->estado_atual = LIQUIDO;
        dst->frame_atual = 4;
    } else {
        dst->estado_atual = SOLIDO;
        float janela = (pf - 20.0f) * 0.25f;
        if (janela > 40.0f) janela = 40.0f;
        float inicio_fusao = pf - janela;

        if (dst->temperatura < inicio_fusao || janela <= 0.0001f) {
            dst->frame_atual = 0;
        } else {
            float progresso = (dst->temperatura - inicio_fusao) / janela;
            if (progresso < 0.0f) progresso = 0.0f;
            if (progresso > 1.0f) progresso = 1.0f;

            if (progresso < 0.33f) {
                dst->frame_atual = 1;
            } else if (progresso < 0.66f) {
                dst->frame_atual = 2;
            } else {
                dst->frame_atual = 3;
            }
        }
    }
}

void salvar_jogo(const char *nome, int sala, const Jogador *faxineiro,
                 const Item *arma_mop, const Item *arma_soprador, const Item *arma_ima,
                 const Coletavel *refis_agua, const Coletavel *baterias, const Coletavel *kit_medico,
                 const Inimigo *anomalia, const Inimigo *inimigo_eletrica, const Inimigo *inimigo_escadaria5,
                 bool puzzle_eletrica_resolvido) {
    FILE *f = fopen("save.dat", "wb");
    if (!f) return;

    SaveData dados;
    memset(&dados, 0, sizeof(SaveData));
    dados.magic = SAVE_MAGIC;
    dados.version = SAVE_VERSION;
    strncpy(dados.nome_jogador, nome ? nome : "", sizeof(dados.nome_jogador) - 1);
    dados.nome_jogador[sizeof(dados.nome_jogador) - 1] = '\0';
    dados.sala_atual = sala;
    dados.jogador_x = faxineiro->x;
    dados.jogador_y = faxineiro->y;
    dados.direcao_atual = faxineiro->direcao_atual;

    dados.possui_arma = faxineiro->possui_arma;
    dados.possui_mop = faxineiro->possui_mop;
    dados.possui_soprador = faxineiro->possui_soprador;
    dados.possui_ima = faxineiro->possui_ima;
    dados.arma_equipada = faxineiro->arma_equipada;
    dados.arma_slot_1 = faxineiro->arma_slot_1;
    dados.arma_slot_2 = faxineiro->arma_slot_2;

    dados.barra_vida = faxineiro->barra_vida;
    dados.barra_radio = faxineiro->barra_radio;
    dados.barra_agua = faxineiro->barra_agua;
    dados.barra_bateria = faxineiro->barra_bateria;
    dados.refil_agua_qtd = faxineiro->refil_agua_qtd;
    dados.bateria_qtd = faxineiro->bateria_qtd;

    dados.mop_no_chao = arma_mop->no_chao;
    dados.mop_sala = arma_mop->sala_origem;
    dados.mop_x = arma_mop->x;
    dados.mop_y = arma_mop->y;

    dados.soprador_no_chao = arma_soprador->no_chao;
    dados.soprador_sala = arma_soprador->sala_origem;
    dados.soprador_x = arma_soprador->x;
    dados.soprador_y = arma_soprador->y;

    if (arma_ima) {
        dados.ima_no_chao = arma_ima->no_chao;
        dados.ima_sala = arma_ima->sala_origem;
        dados.ima_x = arma_ima->x;
        dados.ima_y = arma_ima->y;
    }

    if (refis_agua) {
        memcpy(dados.refis_agua, refis_agua, sizeof(Coletavel) * TOTAL_REFIS_MAPA);
    }
    if (baterias) {
        memcpy(dados.baterias, baterias, sizeof(Coletavel) * TOTAL_BATERIAS_MAPA);
    }

    dados.kit_medico_ativo = kit_medico[0].ativo;
    dados.kit_medico_sala = kit_medico[0].sala;
    dados.kit_medico_x = kit_medico[0].x;
    dados.kit_medico_y = kit_medico[0].y;

    dados.puzzle_eletrica_resolvido = puzzle_eletrica_resolvido;

    serializar_inimigo(&dados.anomalia, anomalia);
    serializar_inimigo(&dados.inimigo_eletrica, inimigo_eletrica);
    serializar_inimigo(&dados.inimigo_escadaria5, inimigo_escadaria5);

    fwrite(&dados, sizeof(SaveData), 1, f);
    unsigned char flags_tutorial[2];
    flags_tutorial[0] = (faxineiro && faxineiro->tutorial_sala1_feito) ? 1u : 0u;
    flags_tutorial[1] = (faxineiro && faxineiro->tutorial_ima_feito) ? 1u : 0u;
    fwrite(flags_tutorial, sizeof(unsigned char), 2, f);
    unsigned char flag_medkit_banheiro = (kit_medico && TOTAL_KITS_MEDICOS_MAPA > 1 && kit_medico[1].ativo) ? 1u : 0u;
    fwrite(&flag_medkit_banheiro, sizeof(unsigned char), 1, f);
    fclose(f);
}

bool carregar_jogo(char *nome, int *sala, Jogador *faxineiro,
                   Item *arma_mop, Item *arma_soprador, Item *arma_ima,
                   Coletavel *refis_agua, Coletavel *baterias, Coletavel *kit_medico,
                   Inimigo *anomalia, Inimigo *inimigo_eletrica, Inimigo *inimigo_escadaria5,
                   bool *puzzle_eletrica_resolvido) {
    FILE *f = fopen("save.dat", "rb");
    if (!f) return false;

    SaveData dados;
    size_t lidos = fread(&dados, sizeof(SaveData), 1, f);
    if (lidos == 1 && dados.magic == SAVE_MAGIC && dados.version == SAVE_VERSION) {
        unsigned char flags_tutorial[2] = { 0u, 0u };
        size_t flags_lidos = fread(flags_tutorial, sizeof(unsigned char), 2, f);
        unsigned char flag_medkit_banheiro = 1u;
        size_t medkit_extra_lido = fread(&flag_medkit_banheiro, sizeof(unsigned char), 1, f);
        fclose(f);

        strncpy(nome, dados.nome_jogador, 29);
        nome[29] = '\0';
        *sala = (dados.sala_atual >= 0 && dados.sala_atual < MAX_SALAS) ? dados.sala_atual : 0;

        faxineiro->x = dados.jogador_x;
        faxineiro->y = dados.jogador_y;
        faxineiro->direcao_atual = (dados.direcao_atual == DIR_ESQUERDA) ? DIR_ESQUERDA : DIR_DIREITA;
        faxineiro->vel_y = 0.0f;
        faxineiro->no_chao = true;
        faxineiro->escalando = false;
        faxineiro->esta_andando = false;
        faxineiro->timer_dano = 0;
        faxineiro->timer_atravessar_plat = 0;
        faxineiro->morreu = false;
        faxineiro->alpha_spawn = 1.0f;
        if (flags_lidos == 2) {
            faxineiro->tutorial_sala1_feito = (flags_tutorial[0] != 0u);
            faxineiro->tutorial_ima_feito = (flags_tutorial[1] != 0u) || dados.possui_ima || (dados.arma_equipada == ARMA_IMA);
        } else {
            faxineiro->tutorial_sala1_feito = (*sala > 1);
            faxineiro->tutorial_ima_feito = dados.possui_ima || (dados.arma_equipada == ARMA_IMA);
        }

        faxineiro->possui_mop = dados.possui_mop;
        faxineiro->possui_soprador = dados.possui_soprador;
        faxineiro->possui_ima = dados.possui_ima;
        faxineiro->possui_scanner = true;
        faxineiro->ima_ativo = false;
        faxineiro->possui_arma = (dados.possui_mop || dados.possui_soprador || dados.possui_ima);
        faxineiro->arma_equipada = dados.arma_equipada;
        faxineiro->arma_slot_1 = dados.arma_slot_1;
        faxineiro->arma_slot_2 = dados.arma_slot_2;

        faxineiro->barra_vida = (dados.barra_vida > 0.0f) ? dados.barra_vida : 100.0f;
        faxineiro->barra_radio = (dados.barra_radio < 100.0f && dados.barra_radio >= 0.0f) ? dados.barra_radio : 0.0f;
        faxineiro->barra_agua = dados.barra_agua;
        faxineiro->barra_bateria = dados.barra_bateria;
        faxineiro->refil_agua_qtd = dados.refil_agua_qtd;
        faxineiro->bateria_qtd = dados.bateria_qtd;

        arma_mop->no_chao = dados.mop_no_chao;
        arma_mop->sala_origem = dados.mop_sala;
        arma_mop->x = dados.mop_x;
        arma_mop->y = dados.mop_y;
        arma_mop->vel_y = 0.0f;

        arma_soprador->no_chao = dados.soprador_no_chao;
        arma_soprador->sala_origem = dados.soprador_sala;
        arma_soprador->x = dados.soprador_x;
        arma_soprador->y = dados.soprador_y;
        arma_soprador->vel_y = 0.0f;

        if (arma_ima) {
            arma_ima->no_chao = dados.ima_no_chao;
            arma_ima->sala_origem = dados.ima_sala;
            arma_ima->x = dados.ima_x;
            arma_ima->y = dados.ima_y;
            arma_ima->vel_y = 0.0f;
            if (arma_ima->no_chao && arma_ima->sala_origem == ELETRICA_SALA_ID) {
                arma_ima->x = ELETRICA_IMA_X;
                arma_ima->y = ELETRICA_IMA_Y;
                arma_ima->raio_interacao = ELETRICA_IMA_RAIO_INTERACAO;
            }
        }

        if (refis_agua) {
            memcpy(refis_agua, dados.refis_agua, sizeof(Coletavel) * TOTAL_REFIS_MAPA);
            for (int i = 0; i < TOTAL_REFIS_MAPA; i++) refis_agua[i].cooldown_aviso = 0.0f;
            if (TOTAL_REFIS_MAPA >= 2 && refis_agua[0].sala == 10 && refis_agua[1].sala == 10) {
                refis_agua[0].x = ESTUFA_REFIL_1_X;
                refis_agua[0].y = ESTUFA_REFIL_Y;
                refis_agua[1].x = ESTUFA_REFIL_2_X;
                refis_agua[1].y = ESTUFA_REFIL_Y;
            }
        }
        if (sala && *sala == 10 && faxineiro) {
            float min_x_estufa = ESTUFA_PAREDE_INVISIVEL_X + (faxineiro->body_w / 2.0f);
            if (faxineiro->x < min_x_estufa) {
                faxineiro->x = min_x_estufa;
            }
        }
        if (baterias) {
            memcpy(baterias, dados.baterias, sizeof(Coletavel) * TOTAL_BATERIAS_MAPA);
            for (int i = 0; i < TOTAL_BATERIAS_MAPA; i++) baterias[i].cooldown_aviso = 0.0f;
            if (TOTAL_BATERIAS_MAPA >= 3 && baterias[1].sala == ELETRICA_SALA_ID && baterias[2].sala == ELETRICA_SALA_ID) {
                baterias[1].x = ELETRICA_BATERIA1_X;
                baterias[1].y = ELETRICA_BATERIA1_Y;
                baterias[1].w = ELETRICA_BATERIA_W;
                baterias[1].h = ELETRICA_BATERIA_H;
                baterias[2].x = ELETRICA_BATERIA2_X;
                baterias[2].y = ELETRICA_BATERIA2_Y;
                baterias[2].w = ELETRICA_BATERIA_W;
                baterias[2].h = ELETRICA_BATERIA_H;
            }
        }

        kit_medico[0].ativo = dados.kit_medico_ativo;
        kit_medico[0].sala = dados.kit_medico_sala;
        kit_medico[0].x = dados.kit_medico_x;
        kit_medico[0].y = dados.kit_medico_y;
        if (TOTAL_KITS_MEDICOS_MAPA > 1) {
            kit_medico[1].x = BANHEIROS_MEDKIT_X;
            kit_medico[1].y = BANHEIROS_MEDKIT_Y;
            kit_medico[1].w = BANHEIROS_MEDKIT_W;
            kit_medico[1].h = BANHEIROS_MEDKIT_H;
            kit_medico[1].sala = BANHEIROS_SALA_ID;
            kit_medico[1].ativo = (medkit_extra_lido == 1) ? (flag_medkit_banheiro != 0u) : true;
            kit_medico[1].cooldown_aviso = 0.0f;
        }

        if (puzzle_eletrica_resolvido) {
            *puzzle_eletrica_resolvido = dados.puzzle_eletrica_resolvido;
        }

        desserializar_inimigo(anomalia, &dados.anomalia);
        if (anomalia && !faxineiro->tutorial_sala1_feito &&
            anomalia->sala_origem == 1 && !anomalia->morto && anomalia->x < 300.0f) {
            anomalia->x = SALA1_INIMIGO_SPAWN_X;
            anomalia->y = SALA1_INIMIGO_SPAWN_Y;
            anomalia->direcao_atual = DIR_ESQUERDA;
        }
        desserializar_inimigo(inimigo_eletrica, &dados.inimigo_eletrica);
        if (inimigo_eletrica && inimigo_eletrica->sala_origem == ELETRICA_SALA_ID) {
            inimigo_eletrica->raio_visao = ELETRICA_INIMIGO_RAIO_VISAO;
            if (dados.puzzle_eletrica_resolvido) {
                inimigo_eletrica->timer_eletrificado = 0.0f;
            }
        }
        desserializar_inimigo(inimigo_escadaria5, &dados.inimigo_escadaria5);
        if (inimigo_escadaria5 && inimigo_escadaria5->sala_origem == 30) {
            inimigo_escadaria5->sala_origem = 29;
        }

        return true;
    }

    fclose(f);
    remove("save.dat");
    return false;
}

#define TABELA_MAGIC 0x54414230u
#define TABELA_VERSION 2u

typedef struct {
    unsigned int magic;
    unsigned int version;
    bool descoberto_global[MAX_ELEMENTOS + 1];
    char descobridor_global[MAX_ELEMENTOS + 1][32];
    bool novo_na_tabela[MAX_ELEMENTOS + 1];
} ProgressoTabelaDataV1;

typedef struct {
    unsigned int magic;
    unsigned int version;
    bool descoberto_global[MAX_ELEMENTOS + 1];
    char descobridor_global[MAX_ELEMENTOS + 1][32];
    bool novo_na_tabela[MAX_ELEMENTOS + 1];
    int aparicoes[MAX_ELEMENTOS + 1];
} ProgressoTabelaData;

static ProgressoTabelaData cache_progresso_tabela;
static bool cache_progresso_inicializado = false;

static void gravar_cache_progresso_tabela(void) {
    FILE *f = fopen("progresso_tabela.dat", "wb");
    if (!f) return;

    cache_progresso_tabela.magic = TABELA_MAGIC;
    cache_progresso_tabela.version = TABELA_VERSION;
    memcpy(cache_progresso_tabela.aparicoes, aparicoes_elementos, sizeof(cache_progresso_tabela.aparicoes));

    fwrite(&cache_progresso_tabela, sizeof(ProgressoTabelaData), 1, f);
    fclose(f);
}

void resetar_aparicoes_tabela(void) {
    memset(aparicoes_elementos, 0, sizeof(aparicoes_elementos));
    memset(cache_progresso_tabela.aparicoes, 0, sizeof(cache_progresso_tabela.aparicoes));
}

void salvar_progresso_tabela(const bool *descoberto_global,
                             const char descobridor_global[MAX_ELEMENTOS + 1][32],
                             const bool *novo_na_tabela) {
    if (!cache_progresso_inicializado) {
        memset(&cache_progresso_tabela, 0, sizeof(ProgressoTabelaData));
        cache_progresso_inicializado = true;
    }
    if (descoberto_global) {
        memcpy(cache_progresso_tabela.descoberto_global, descoberto_global, sizeof(cache_progresso_tabela.descoberto_global));
    }
    if (descobridor_global) {
        memcpy(cache_progresso_tabela.descobridor_global, descobridor_global, sizeof(cache_progresso_tabela.descobridor_global));
    }
    if (novo_na_tabela) {
        memcpy(cache_progresso_tabela.novo_na_tabela, novo_na_tabela, sizeof(cache_progresso_tabela.novo_na_tabela));
    }

    gravar_cache_progresso_tabela();
}

bool carregar_progresso_tabela(bool *descoberto_global,
                               char descobridor_global[MAX_ELEMENTOS + 1][32],
                               bool *novo_na_tabela) {
    if (descoberto_global) {
        memset(descoberto_global, 0, sizeof(bool) * (MAX_ELEMENTOS + 1));
    }
    if (descobridor_global) {
        memset(descobridor_global, 0, sizeof(char) * (MAX_ELEMENTOS + 1) * 32);
    }
    if (novo_na_tabela) {
        memset(novo_na_tabela, 0, sizeof(bool) * (MAX_ELEMENTOS + 1));
    }
    memset(aparicoes_elementos, 0, sizeof(aparicoes_elementos));
    memset(&cache_progresso_tabela, 0, sizeof(ProgressoTabelaData));
    cache_progresso_inicializado = true;

    FILE *f = fopen("progresso_tabela.dat", "rb");
    if (!f) return false;

    ProgressoTabelaData dados;
    memset(&dados, 0, sizeof(ProgressoTabelaData));
    size_t bytes_lidos = fread(&dados, 1, sizeof(ProgressoTabelaData), f);
    fclose(f);

    if (bytes_lidos == sizeof(ProgressoTabelaData) && dados.magic == TABELA_MAGIC && dados.version == TABELA_VERSION) {
        cache_progresso_tabela = dados;
        memcpy(aparicoes_elementos, dados.aparicoes, sizeof(aparicoes_elementos));
        if (descoberto_global) {
            memcpy(descoberto_global, dados.descoberto_global, sizeof(dados.descoberto_global));
        }
        if (descobridor_global) {
            memcpy(descobridor_global, dados.descobridor_global, sizeof(dados.descobridor_global));
        }
        if (novo_na_tabela) {
            memcpy(novo_na_tabela, dados.novo_na_tabela, sizeof(dados.novo_na_tabela));
        }
        return true;
    } else if (bytes_lidos == sizeof(ProgressoTabelaDataV1) && dados.magic == TABELA_MAGIC && dados.version == 1u) {
        memcpy(cache_progresso_tabela.descoberto_global, dados.descoberto_global, sizeof(dados.descoberto_global));
        memcpy(cache_progresso_tabela.descobridor_global, dados.descobridor_global, sizeof(dados.descobridor_global));
        memcpy(cache_progresso_tabela.novo_na_tabela, dados.novo_na_tabela, sizeof(dados.novo_na_tabela));
        if (descoberto_global) {
            memcpy(descoberto_global, dados.descoberto_global, sizeof(dados.descoberto_global));
        }
        if (descobridor_global) {
            memcpy(descobridor_global, dados.descobridor_global, sizeof(dados.descobridor_global));
        }
        if (novo_na_tabela) {
            memcpy(novo_na_tabela, dados.novo_na_tabela, sizeof(dados.novo_na_tabela));
        }
        return true;
    }

    return false;
}

char* proximo_campo_csv(char **cursor) {
    if (!*cursor) return NULL;
    char *inicio = *cursor;
    char *virgula = strchr(inicio, ',');
    if (virgula) {
        *virgula = '\0';
        *cursor = virgula + 1;
    } else {
        *cursor = NULL;
    }
    inicio[strcspn(inicio, "\r\n")] = 0;
    while (*inicio == ' ' || *inicio == '\t') {
        inicio++;
    }
    size_t len = strlen(inicio);
    while (len > 0 && (inicio[len - 1] == ' ' || inicio[len - 1] == '\t')) {
        inicio[len - 1] = '\0';
        len--;
    }
    return inicio;
}

static int grupo_gameplay_para_enum(const char *grupo_str) {
    if (!grupo_str || grupo_str[0] == '\0') return GRUPO_GP_NENHUM;
    if (strcmp(grupo_str, "Boss_Elemento_Zero") == 0) return GRUPO_GP_BOSS_ZERO;
    if (strcmp(grupo_str, "Metal_Termossensivel_Fase1") == 0) return GRUPO_GP_METAL_TERMO_FASE1;
    if (strcmp(grupo_str, "Magnetico") == 0) return GRUPO_GP_MAGNETICO;
    if (strcmp(grupo_str, "Estrutural_Condutor") == 0) return GRUPO_GP_ESTRUTURAL_CONDUTOR;
    if (strcmp(grupo_str, "Instavel_Decaimento_Nuclear") == 0) return GRUPO_GP_INSTAVEL_DECAIMENTO;
    if (strcmp(grupo_str, "Reativo_Agua") == 0) return GRUPO_GP_REATIVO_AGUA;
    if (strcmp(grupo_str, "Metal_Baixa_Fusao") == 0) return GRUPO_GP_METAL_BAIXA_FUSAO;
    if (strcmp(grupo_str, "Gas") == 0) return GRUPO_GP_GAS;
    if (strcmp(grupo_str, "Liquido") == 0) return GRUPO_GP_LIQUIDO;
    if (strcmp(grupo_str, "Volatil_Sublimador") == 0) return GRUPO_GP_VOLATIL_SUBLIMADOR;
    if (strcmp(grupo_str, "Terra_Rara_Semicondutor") == 0) return GRUPO_GP_TERRA_RARA_SEMICONDUTOR;
    if (strcmp(grupo_str, "Refratario_Blindado") == 0) return GRUPO_GP_REFRATARIO_BLINDADO;
    if (strcmp(grupo_str, "Radioativo_Fissil") == 0) return GRUPO_GP_RADIOATIVO_FISSIL;
    return GRUPO_GP_NENHUM;
}

static int reacao_agua_para_enum(const char *reacao_str, bool *explode) {
    if (explode) *explode = false;
    if (!reacao_str || reacao_str[0] == '\0') return REACAO_RESFRIAMENTO_4X;
    if (strcmp(reacao_str, "Explosao") == 0 || strcmp(reacao_str, "Explosao Violenta") == 0 || strcmp(reacao_str, "Explosao_Violenta") == 0) {
        if (explode) *explode = true;
        return REACAO_EXPLOSAO_VIOLENTA;
    }
    if (strcmp(reacao_str, "Chama Exotermica") == 0) return REACAO_CHAMA_EXOTERMICA;
    if (strcmp(reacao_str, "Efervescencia H2") == 0) return REACAO_EFERVESCENCIA_H2;
    if (strcmp(reacao_str, "Empurrao Gasoso") == 0) return REACAO_EMPURRAO_GASOSO;
    if (strcmp(reacao_str, "Moderacao Nuclear") == 0) return REACAO_MODERACAO_NUCLEAR;
    if (strcmp(reacao_str, "Nuvem Acida") == 0) return REACAO_NUVEM_ACIDA;
    if (strcmp(reacao_str, "Salpico Imiscivel") == 0) return REACAO_SALPICO_IMISCIVEL;
    if (strcmp(reacao_str, "Vapor Radioativo") == 0) return REACAO_VAPOR_RADIOATIVO;
    if (strcmp(reacao_str, "Resfriamento") == 0 || strcmp(reacao_str, "Resfriamento 4x") == 0 || strcmp(reacao_str, "Resfriamento_4x") == 0) {
        return REACAO_RESFRIAMENTO_4X;
    }
    return REACAO_RESFRIAMENTO_4X;
}

void carregar_tabela_periodica(const char *caminho_arquivo) {
    FILE *file = fopen(caminho_arquivo, "r");
    if (!file) {
        printf("ERRO CRITICO: Nao foi possivel abrir '%s'!\n", caminho_arquivo);
        return;
    }

    char linha[1024];
    if (!fgets(linha, sizeof(linha), file)) {
        fclose(file);
        return;
    }

    while (fgets(linha, sizeof(linha), file)) {
        linha[strcspn(linha, "\r\n")] = 0;
        if (linha[0] == '\0') continue;

        char *cursor = linha;
        DadosElemento e;
        memset(&e, 0, sizeof(DadosElemento));

        char *str_num = proximo_campo_csv(&cursor);
        if (str_num) str_num[strcspn(str_num, "\r\n")] = 0;
        e.numero_atomico = str_num ? atoi(str_num) : 0;

        char *str_simbolo = proximo_campo_csv(&cursor);
        if (str_simbolo) str_simbolo[strcspn(str_simbolo, "\r\n")] = 0;
        strncpy(e.simbolo, str_simbolo ? str_simbolo : "", sizeof(e.simbolo) - 1);
        e.simbolo[sizeof(e.simbolo) - 1] = '\0';

        char *str_nome = proximo_campo_csv(&cursor);
        if (str_nome) str_nome[strcspn(str_nome, "\r\n")] = 0;
        strncpy(e.nome, str_nome ? str_nome : "", sizeof(e.nome) - 1);
        e.nome[sizeof(e.nome) - 1] = '\0';

        char *str_periodo = proximo_campo_csv(&cursor);
        if (str_periodo) str_periodo[strcspn(str_periodo, "\r\n")] = 0;
        e.periodo = str_periodo ? atoi(str_periodo) : 0;

        char *str_familia = proximo_campo_csv(&cursor);
        if (str_familia) str_familia[strcspn(str_familia, "\r\n")] = 0;
        strncpy(e.grupo_familia, str_familia ? str_familia : "", sizeof(e.grupo_familia) - 1);
        e.grupo_familia[sizeof(e.grupo_familia) - 1] = '\0';

        char *str_categoria = proximo_campo_csv(&cursor);
        if (str_categoria) str_categoria[strcspn(str_categoria, "\r\n")] = 0;
        strncpy(e.categoria, str_categoria ? str_categoria : "", sizeof(e.categoria) - 1);
        e.categoria[sizeof(e.categoria) - 1] = '\0';

        char *str_estado = proximo_campo_csv(&cursor);
        if (str_estado) str_estado[strcspn(str_estado, "\r\n")] = 0;
        if (str_estado && (strcmp(str_estado, "Sólido") == 0 || strcmp(str_estado, "Solido") == 0)) e.estado_fisico_20C = SOLIDO;
        else if (str_estado && (strcmp(str_estado, "Líquido") == 0 || strcmp(str_estado, "Liquido") == 0)) e.estado_fisico_20C = LIQUIDO;
        else e.estado_fisico_20C = GASOSO;

        char *str_mag = proximo_campo_csv(&cursor);
        if (str_mag) str_mag[strcspn(str_mag, "\r\n")] = 0;
        e.magnetico = (str_mag && strcmp(str_mag, "Sim") == 0);

        char *str_rad = proximo_campo_csv(&cursor);
        if (str_rad) str_rad[strcspn(str_rad, "\r\n")] = 0;
        e.radioativo = (str_rad && strcmp(str_rad, "Sim") == 0);

        char *str_fusao = proximo_campo_csv(&cursor);
        if (str_fusao) str_fusao[strcspn(str_fusao, "\r\n")] = 0;
        e.ponto_fusao = (str_fusao && strlen(str_fusao) > 0) ? atof(str_fusao) : TEMP_INDETERMINADA;

        char *str_ebulicao = proximo_campo_csv(&cursor);
        if (str_ebulicao) str_ebulicao[strcspn(str_ebulicao, "\r\n")] = 0;
        e.ponto_ebulicao = (str_ebulicao && strlen(str_ebulicao) > 0) ? atof(str_ebulicao) : TEMP_INDETERMINADA;

        char *str_hp = proximo_campo_csv(&cursor);
        if (str_hp) str_hp[strcspn(str_hp, "\r\n")] = 0;
        e.pontos_de_vida_dureza = (str_hp && strlen(str_hp) > 0) ? atof(str_hp) : 100.0;

        char *str_estavel = proximo_campo_csv(&cursor);
        if (str_estavel) str_estavel[strcspn(str_estavel, "\r\n")] = 0;
        strncpy(e.estavel_argonio, (str_estavel && strlen(str_estavel) > 0) ? str_estavel : "Sim", sizeof(e.estavel_argonio) - 1);
        e.estavel_argonio[sizeof(e.estavel_argonio) - 1] = '\0';

        char *str_grupo_gp = proximo_campo_csv(&cursor);
        if (str_grupo_gp) str_grupo_gp[strcspn(str_grupo_gp, "\r\n")] = 0;
        strncpy(e.grupo_gameplay, (str_grupo_gp && strlen(str_grupo_gp) > 0) ? str_grupo_gp : "Nenhum", sizeof(e.grupo_gameplay) - 1);
        e.grupo_gameplay[sizeof(e.grupo_gameplay) - 1] = '\0';
        e.grupo_gameplay[strcspn(e.grupo_gameplay, "\r\n")] = 0;
        e.tipo_grupo_gameplay = grupo_gameplay_para_enum(e.grupo_gameplay);

        char *str_reacao_agua = proximo_campo_csv(&cursor);
        if (str_reacao_agua) str_reacao_agua[strcspn(str_reacao_agua, "\r\n")] = 0;
        strncpy(e.reacao_agua, (str_reacao_agua && strlen(str_reacao_agua) > 0) ? str_reacao_agua : "Resfriamento", sizeof(e.reacao_agua) - 1);
        e.reacao_agua[sizeof(e.reacao_agua) - 1] = '\0';
        e.reacao_agua[strcspn(e.reacao_agua, "\r\n")] = 0;
        e.tipo_reacao_agua = reacao_agua_para_enum(e.reacao_agua, &e.explode_na_agua);

        char *str_cor_r = proximo_campo_csv(&cursor);
        if (str_cor_r) str_cor_r[strcspn(str_cor_r, "\r\n")] = 0;
        e.cor_r = (str_cor_r && strlen(str_cor_r) > 0) ? atoi(str_cor_r) : 255;

        char *str_cor_g = proximo_campo_csv(&cursor);
        if (str_cor_g) str_cor_g[strcspn(str_cor_g, "\r\n")] = 0;
        e.cor_g = (str_cor_g && strlen(str_cor_g) > 0) ? atoi(str_cor_g) : 255;

        char *str_cor_b = proximo_campo_csv(&cursor);
        if (str_cor_b) str_cor_b[strcspn(str_cor_b, "\r\n")] = 0;
        e.cor_b = (str_cor_b && strlen(str_cor_b) > 0) ? atoi(str_cor_b) : 255;

        if (e.numero_atomico >= 0 && e.numero_atomico <= MAX_ELEMENTOS) {
            tabela_periodica[e.numero_atomico] = e;
        }
    }
    fclose(file);
}

int sortear_elemento_por_grupo(const char *grupo_gameplay) {
    if (!grupo_gameplay || grupo_gameplay[0] == '\0') {
        printf("ERRO [sortear_elemento_por_grupo]: Grupo invalido (NULL ou vazio)!\n");
        return -1;
    }

    int target_grupo = grupo_gameplay_para_enum(grupo_gameplay);
    int array_temporario[MAX_ELEMENTOS + 1];
    int quantidade_encontrada = 0;

    for (int i = 0; i <= MAX_ELEMENTOS; i++) {
        if (tabela_periodica[i].simbolo[0] == '\0') {
            continue;
        }
        if (tabela_periodica[i].tipo_grupo_gameplay == target_grupo) {
            array_temporario[quantidade_encontrada++] = tabela_periodica[i].numero_atomico;
        }
    }

    if (quantidade_encontrada > 0) {
        float pesos[MAX_ELEMENTOS + 1];
        float soma_pesos = 0.0f;

        for (int idx = 0; idx < quantidade_encontrada; idx++) {
            int z = array_temporario[idx];
            int ap = (z >= 0 && z <= MAX_ELEMENTOS && aparicoes_elementos[z] > 0) ? aparicoes_elementos[z] : 0;
            float peso = 1.0f / powf(2.0f, (float)ap);
            pesos[idx] = peso;
            soma_pesos += peso;
        }

        int escolhido = array_temporario[quantidade_encontrada - 1];
        if (soma_pesos > 0.0f) {
            float sorteio = ((float)rand() / (float)RAND_MAX) * soma_pesos;
            float acumulado = 0.0f;
            for (int idx = 0; idx < quantidade_encontrada; idx++) {
                acumulado += pesos[idx];
                if (sorteio <= acumulado) {
                    escolhido = array_temporario[idx];
                    break;
                }
            }
        }

        if (escolhido >= 0 && escolhido <= MAX_ELEMENTOS) {
            aparicoes_elementos[escolhido]++;
            gravar_cache_progresso_tabela();
        }
        return escolhido;
    }

    printf("ERRO [sortear_elemento_por_grupo]: Nenhum elemento encontrado para o grupo '%s'!\n", grupo_gameplay);
    return -1;
}

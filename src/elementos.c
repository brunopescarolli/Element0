#include "elementos.h"
#include <stddef.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

/* Resolve a raiz do projeto (diretorio que contem assets/elementos.csv) a partir
   do executavel, INDEPENDENTE do CWD. Assim save.dat e progresso_tabela.dat ficam
   ancorados no mesmo lugar tanto na build manual quanto em dist/jogo.exe. */
static char caminho_base_projeto[1024];
static bool caminho_base_inicializado = false;

static const char *obter_caminho_base(void) {
    if (caminho_base_inicializado) return caminho_base_projeto;
    caminho_base_projeto[0] = '\0';
    caminho_base_inicializado = true;
#ifdef _WIN32
    char exe[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(NULL, exe, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return caminho_base_projeto;
    for (DWORD i = len; i > 0; i--) {
        if (exe[i - 1] == '\\' || exe[i - 1] == '/') { exe[i - 1] = '\0'; break; }
    }
    char dir[MAX_PATH];
    strncpy(dir, exe, MAX_PATH - 1);
    dir[MAX_PATH - 1] = '\0';
    for (int nivel = 0; nivel < 5; nivel++) {
        char test[MAX_PATH * 2];
        snprintf(test, sizeof(test), "%s\\assets\\elementos.csv", dir);
        if (GetFileAttributesA(test) != INVALID_FILE_ATTRIBUTES) {
            strncpy(caminho_base_projeto, dir, sizeof(caminho_base_projeto) - 1);
            caminho_base_projeto[sizeof(caminho_base_projeto) - 1] = '\0';
            return caminho_base_projeto;
        }
        int n = (int)strlen(dir);
        int corte = -1;
        for (int i = n - 1; i > 0; i--) {
            if (dir[i] == '\\' || dir[i] == '/') { corte = i; break; }
        }
        if (corte <= 0) break;
        dir[corte] = '\0';
    }
    strncpy(caminho_base_projeto, exe, sizeof(caminho_base_projeto) - 1);
    caminho_base_projeto[sizeof(caminho_base_projeto) - 1] = '\0';
#endif
    return caminho_base_projeto;
}

static const char *caminho_dados(const char *nome) {
    static char save_buf[1200];
    static char prog_buf[1200];
    char *buf = (nome[0] == 's') ? save_buf : prog_buf;
    const char *base = obter_caminho_base();
    if (base[0] != '\0') {
#ifdef _WIN32
        snprintf(buf, 1200, "%s\\%s", base, nome);
#else
        snprintf(buf, 1200, "%s/%s", base, nome);
#endif
    } else {
        snprintf(buf, 1200, "%s", nome);
    }
    return buf;
}

static const char *caminho_save_dat(void) { return caminho_dados("save.dat"); }
static const char *caminho_progresso_dat(void) { return caminho_dados("progresso_tabela.dat"); }

/* Acesso publico ao mesmo caminho absoluto usado por salvar_jogo/carregar_jogo,
   evitando que checagens com "save.dat" relativo consultem outro arquivo. */
const char *caminho_arquivo_save(void) { return caminho_save_dat(); }

/* Acesso publico ao caminho absoluto do progresso_tabela.dat (diagnostico). */
const char *caminho_arquivo_progresso(void) { return caminho_progresso_dat(); }

static int scan_dbg_conta(const bool *arr) {
    int c = 0;
    if (arr) {
        for (int i = 0; i <= MAX_ELEMENTOS; i++) {
            if (arr[i]) c++;
        }
    }
    return c;
}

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
#define SAVE_VERSION 7u
#define SAVE_VERSION_LEGACY_6 6u
#define SAVE_VERSION_LEGACY_5 5u
#define SAVE_VERSION_LEGACY_4 4u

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
} SaveDataV4;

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
    InimigoSaveData capsula_deposito;
    InimigoSaveData inimigo_lab_liquido;
    InimigoSaveData inimigo_lab_gasoso;
    InimigoSaveData inimigo_lab_solidos;
    InimigoSaveData inimigo_ala_medica;
    InimigoSaveData inimigo_banheiro;
} SaveDataV5;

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
    InimigoSaveData capsula_deposito;
    InimigoSaveData inimigo_lab_liquido;
    InimigoSaveData inimigo_lab_gasoso;
    InimigoSaveData inimigo_lab_solidos;
    InimigoSaveData inimigo_ala_medica;
    InimigoSaveData inimigo_banheiro;

    bool descoberto_global[MAX_ELEMENTOS + 1];
    char descobridor_global[MAX_ELEMENTOS + 1][32];
    bool novo_na_tabela[MAX_ELEMENTOS + 1];
} SaveDataV6;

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
    InimigoSaveData capsula_deposito;
    InimigoSaveData inimigo_lab_liquido;
    InimigoSaveData inimigo_lab_gasoso;
    InimigoSaveData inimigo_lab_solidos;
    InimigoSaveData inimigo_ala_medica;
    InimigoSaveData inimigo_banheiro;

    bool descoberto_global[MAX_ELEMENTOS + 1];
    char descobridor_global[MAX_ELEMENTOS + 1][32];
    bool novo_na_tabela[MAX_ELEMENTOS + 1];
    bool descoberto_run[MAX_ELEMENTOS + 1];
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
    dst->no_chao = true;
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
    dst->preso_topo_escada = src->preso_topo_escada;
    dst->ima_normalizado = src->preso_topo_escada ? false : true;
    dst->vel_x_arremesso = 0.0f;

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
                 const Inimigo *capsula_deposito, const Inimigo *inimigo_lab_liquido,
                 const Inimigo *inimigo_lab_gasoso, const Inimigo *inimigo_lab_solidos,
                 const Inimigo *inimigo_ala_medica, const Inimigo *inimigo_banheiro,
                 bool puzzle_eletrica_resolvido,
                 const bool *descoberto_global,
                 const char descobridor_global[MAX_ELEMENTOS + 1][32],
                 const bool *novo_na_tabela,
                 const bool *descoberto_run) {
    printf("[SCAN-DBG] salvar_jogo: escrevendo '%s' (desc=%d novo=%d run=%d)\n",
           caminho_save_dat(), scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela),
           scan_dbg_conta(descoberto_run));
    FILE *f = fopen(caminho_save_dat(), "wb");
    if (!f) { printf("[SCAN-DBG] salvar_jogo: FALHOU ao abrir para escrita\n"); return; }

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
    serializar_inimigo(&dados.capsula_deposito, capsula_deposito);
    serializar_inimigo(&dados.inimigo_lab_liquido, inimigo_lab_liquido);
    serializar_inimigo(&dados.inimigo_lab_gasoso, inimigo_lab_gasoso);
    serializar_inimigo(&dados.inimigo_lab_solidos, inimigo_lab_solidos);
    serializar_inimigo(&dados.inimigo_ala_medica, inimigo_ala_medica);
    serializar_inimigo(&dados.inimigo_banheiro, inimigo_banheiro);

    if (descoberto_global) memcpy(dados.descoberto_global, descoberto_global, sizeof(dados.descoberto_global));
    if (descobridor_global) memcpy(dados.descobridor_global, descobridor_global, sizeof(dados.descobridor_global));
    if (novo_na_tabela) memcpy(dados.novo_na_tabela, novo_na_tabela, sizeof(dados.novo_na_tabela));
    if (descoberto_run) memcpy(dados.descoberto_run, descoberto_run, sizeof(dados.descoberto_run));

    size_t dbg_escrito = fwrite(&dados, sizeof(SaveData), 1, f);
    printf("[SCAN-DBG] salvar_jogo: fwrite struct=%d esperado=%d desc=%d novo=%d run=%d\n",
           (int)dbg_escrito, 1, scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela),
           scan_dbg_conta(descoberto_run));
    unsigned char flags_tutorial[2];
    flags_tutorial[0] = (faxineiro && faxineiro->tutorial_sala1_feito) ? 1u : 0u;
    flags_tutorial[1] = (faxineiro && faxineiro->tutorial_ima_feito) ? 1u : 0u;
    fwrite(flags_tutorial, sizeof(unsigned char), 2, f);
    unsigned char flag_medkit_banheiro = (kit_medico && TOTAL_KITS_MEDICOS_MAPA > 1 && kit_medico[1].ativo) ? 1u : 0u;
    fwrite(&flag_medkit_banheiro, sizeof(unsigned char), 1, f);
    fclose(f);
}

static void aplicar_save_comum(const char *src_nome, int src_sala, float src_jx, float src_jy, int src_dir,
                               bool possui_mop, bool possui_soprador, bool possui_ima,
                               int arma_equipada, int arma_slot_1, int arma_slot_2,
                               float barra_vida, float barra_radio, float barra_agua, float barra_bateria,
                               int refil_agua_qtd, int bateria_qtd,
                               bool mop_no_chao, int mop_sala, float mop_x, float mop_y,
                               bool soprador_no_chao, int soprador_sala, float soprador_x, float soprador_y,
                               bool ima_no_chao, int ima_sala, float ima_x, float ima_y,
                               const Coletavel *refis_agua_src, const Coletavel *baterias_src,
                               bool kit_medico_ativo, int kit_medico_sala, float kit_medico_x, float kit_medico_y,
                               bool puzzle_eletrica_resolvido_src,
                               char *nome, int *sala, Jogador *faxineiro,
                               Item *arma_mop, Item *arma_soprador, Item *arma_ima,
                               Coletavel *refis_agua, Coletavel *baterias, Coletavel *kit_medico,
                               bool *puzzle_eletrica_resolvido,
                               size_t flags_lidos, const unsigned char flags_tutorial[2],
                               size_t medkit_extra_lido, unsigned char flag_medkit_banheiro) {
    strncpy(nome, src_nome, 29);
    nome[29] = '\0';
    *sala = (src_sala >= 0 && src_sala < MAX_SALAS) ? src_sala : 0;

    faxineiro->x = src_jx;
    faxineiro->y = src_jy;
    faxineiro->direcao_atual = (src_dir == DIR_ESQUERDA) ? DIR_ESQUERDA : DIR_DIREITA;
    faxineiro->vel_y = 0.0f;
    faxineiro->no_chao = true;
    faxineiro->escalando = false;
    faxineiro->esta_andando = false;
    faxineiro->timer_dano = 0;
    faxineiro->timer_atravessar_plat = 0;
    faxineiro->morreu = false;
    faxineiro->debug_invulneravel = false;
    faxineiro->alpha_spawn = 1.0f;
    if (flags_lidos == 2) {
        faxineiro->tutorial_sala1_feito = (flags_tutorial[0] != 0u);
        faxineiro->tutorial_ima_feito = (flags_tutorial[1] != 0u) || possui_ima || (arma_equipada == ARMA_IMA);
    } else {
        faxineiro->tutorial_sala1_feito = (*sala > 1);
        faxineiro->tutorial_ima_feito = possui_ima || (arma_equipada == ARMA_IMA);
    }

    faxineiro->possui_mop = possui_mop;
    faxineiro->possui_soprador = possui_soprador;
    faxineiro->possui_ima = possui_ima;
    faxineiro->possui_scanner = true;
    faxineiro->ima_ativo = false;
    faxineiro->possui_arma = (possui_mop || possui_soprador || possui_ima);
    faxineiro->arma_equipada = arma_equipada;
    faxineiro->arma_slot_1 = arma_slot_1;
    faxineiro->arma_slot_2 = arma_slot_2;
    faxineiro->arma_slot_3 = ARMA_NENHUMA;
    if (faxineiro->possui_mop && faxineiro->possui_soprador && faxineiro->possui_ima) {
        if (faxineiro->arma_slot_1 != ARMA_MOP && faxineiro->arma_slot_2 != ARMA_MOP) faxineiro->arma_slot_3 = ARMA_MOP;
        else if (faxineiro->arma_slot_1 != ARMA_SOPRADOR && faxineiro->arma_slot_2 != ARMA_SOPRADOR) faxineiro->arma_slot_3 = ARMA_SOPRADOR;
        else if (faxineiro->arma_slot_1 != ARMA_IMA && faxineiro->arma_slot_2 != ARMA_IMA) faxineiro->arma_slot_3 = ARMA_IMA;
    }

    faxineiro->barra_vida = (barra_vida > 0.0f) ? barra_vida : 100.0f;
    faxineiro->barra_radio = (barra_radio < 100.0f && barra_radio >= 0.0f) ? barra_radio : 0.0f;
    faxineiro->barra_agua = barra_agua;
    faxineiro->barra_bateria = barra_bateria;
    faxineiro->refil_agua_qtd = refil_agua_qtd;
    faxineiro->bateria_qtd = bateria_qtd;

    arma_mop->no_chao = mop_no_chao; arma_mop->sala_origem = mop_sala; arma_mop->x = mop_x; arma_mop->y = mop_y; arma_mop->vel_y = 0.0f;
    arma_soprador->no_chao = soprador_no_chao; arma_soprador->sala_origem = soprador_sala; arma_soprador->x = soprador_x; arma_soprador->y = soprador_y; arma_soprador->vel_y = 0.0f;
    if (arma_ima) {
        arma_ima->no_chao = ima_no_chao; arma_ima->sala_origem = ima_sala; arma_ima->x = ima_x; arma_ima->y = ima_y; arma_ima->vel_y = 0.0f;
        if (arma_ima->no_chao && arma_ima->sala_origem == ELETRICA_SALA_ID) {
            arma_ima->x = ELETRICA_IMA_X; arma_ima->y = ELETRICA_IMA_Y; arma_ima->raio_interacao = ELETRICA_IMA_RAIO_INTERACAO;
        }
    }
    if (refis_agua) {
        memcpy(refis_agua, refis_agua_src, sizeof(Coletavel) * TOTAL_REFIS_MAPA);
        for (int i = 0; i < TOTAL_REFIS_MAPA; i++) refis_agua[i].cooldown_aviso = 0.0f;
        if (TOTAL_REFIS_MAPA >= 2 && refis_agua[0].sala == 10 && refis_agua[1].sala == 10) {
            refis_agua[0].x = ESTUFA_REFIL_1_X; refis_agua[0].y = ESTUFA_REFIL_Y;
            refis_agua[1].x = ESTUFA_REFIL_2_X; refis_agua[1].y = ESTUFA_REFIL_Y;
        }
    }
    if (sala && *sala == 10 && faxineiro) {
        float min_x_estufa = ESTUFA_PAREDE_INVISIVEL_X + (faxineiro->body_w / 2.0f);
        if (faxineiro->x < min_x_estufa) faxineiro->x = min_x_estufa;
    }
    if (baterias) {
        memcpy(baterias, baterias_src, sizeof(Coletavel) * TOTAL_BATERIAS_MAPA);
        for (int i = 0; i < TOTAL_BATERIAS_MAPA; i++) baterias[i].cooldown_aviso = 0.0f;
        for (int i = 0; i < TOTAL_BATERIAS_MAPA; i++) {
            if (baterias[i].sala != ELETRICA_SALA_ID) continue;
            if (i == 2 && baterias[i].ativo) {
                baterias[i].x = BANHEIROS_BATERIA_ESQUERDA_X; baterias[i].y = BANHEIROS_BATERIA_ESQUERDA_Y;
                baterias[i].w = 12.0f; baterias[i].h = 12.0f; baterias[i].sala = BANHEIROS_SALA_ID;
            } else {
                baterias[i].x = 0.0f; baterias[i].y = 0.0f; baterias[i].sala = -1; baterias[i].ativo = false;
            }
        }
    }
    kit_medico[0].ativo = kit_medico_ativo; kit_medico[0].sala = kit_medico_sala;
    kit_medico[0].x = kit_medico_x; kit_medico[0].y = kit_medico_y;
    if (TOTAL_KITS_MEDICOS_MAPA > 1) {
        kit_medico[1].x = BANHEIROS_MEDKIT_X; kit_medico[1].y = BANHEIROS_MEDKIT_Y;
        kit_medico[1].w = BANHEIROS_MEDKIT_W; kit_medico[1].h = BANHEIROS_MEDKIT_H;
        kit_medico[1].sala = BANHEIROS_SALA_ID;
        kit_medico[1].ativo = (medkit_extra_lido == 1) ? (flag_medkit_banheiro != 0u) : true;
        kit_medico[1].cooldown_aviso = 0.0f;
    }
    if (puzzle_eletrica_resolvido) *puzzle_eletrica_resolvido = puzzle_eletrica_resolvido_src;
}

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
                   bool *descoberto_run) {
    printf("[SCAN-DBG] carregar_jogo: abrindo '%s' (antes desc=%d novo=%d run=%d)\n",
           caminho_save_dat(), scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela),
           scan_dbg_conta(descoberto_run));
    FILE *f = fopen(caminho_save_dat(), "rb");
    if (!f) { printf("[SCAN-DBG] carregar_jogo: arquivo NAO abriu (retorna false)\n"); return false; }

    SaveData dados_v7;
    SaveDataV6 dados_v6;
    SaveDataV5 dados_v5;
    SaveDataV4 dados_v4;
    memset(&dados_v7, 0, sizeof(dados_v7));
    memset(&dados_v6, 0, sizeof(dados_v6));
    memset(&dados_v5, 0, sizeof(dados_v5));
    memset(&dados_v4, 0, sizeof(dados_v4));
    bool is_v7 = false, is_v6 = false, is_v5 = false, is_v4 = false;

    fseek(f, 0, SEEK_SET);
    size_t lidos_v7 = fread(&dados_v7, sizeof(SaveData), 1, f);
    is_v7 = (lidos_v7 == 1 && dados_v7.magic == SAVE_MAGIC && dados_v7.version == SAVE_VERSION);
    if (!is_v7) {
        fseek(f, 0, SEEK_SET);
        size_t lidos_v6 = fread(&dados_v6, sizeof(SaveDataV6), 1, f);
        is_v6 = (lidos_v6 == 1 && dados_v6.magic == SAVE_MAGIC && dados_v6.version == SAVE_VERSION_LEGACY_6);
    }
    if (!is_v7 && !is_v6) {
        fseek(f, 0, SEEK_SET);
        size_t lidos_v5 = fread(&dados_v5, sizeof(SaveDataV5), 1, f);
        is_v5 = (lidos_v5 == 1 && dados_v5.magic == SAVE_MAGIC && dados_v5.version == SAVE_VERSION_LEGACY_5);
    }
    if (!is_v7 && !is_v6 && !is_v5) {
        fseek(f, 0, SEEK_SET);
        size_t lidos_v4 = fread(&dados_v4, sizeof(SaveDataV4), 1, f);
        is_v4 = (lidos_v4 == 1 && dados_v4.magic == SAVE_MAGIC && dados_v4.version == SAVE_VERSION_LEGACY_4);
    }
    printf("[SCAN-DBG] carregar_jogo: versao v7=%d v6=%d v5=%d v4=%d (magic=0x%08X)\n",
           (int)is_v7, (int)is_v6, (int)is_v5, (int)is_v4, (unsigned)dados_v7.magic);
    if (!is_v7 && !is_v6 && !is_v5 && !is_v4) {
        printf("[SCAN-DBG] carregar_jogo: AVISO versao desconhecida -> removendo '%s'\n", caminho_save_dat());
        fclose(f); remove(caminho_save_dat()); return false;
    }

    unsigned char flags_tutorial[2] = { 0u, 0u };
    size_t flags_lidos = fread(flags_tutorial, sizeof(unsigned char), 2, f);
    unsigned char flag_medkit_banheiro = 1u;
    size_t medkit_extra_lido = fread(&flag_medkit_banheiro, sizeof(unsigned char), 1, f);
    fclose(f);

    /* Prefixo comum identico em v6/v5/v4; v4 nao tem os 6 inimigos extras. */
    SaveDataV5 base;
    memset(&base, 0, sizeof(base));
    if (is_v7) memcpy(&base, &dados_v7, sizeof(base));
    else if (is_v6) memcpy(&base, &dados_v6, sizeof(base));
    else if (is_v5) memcpy(&base, &dados_v5, sizeof(base));
    else memcpy(&base, &dados_v4, sizeof(dados_v4));

    aplicar_save_comum(base.nome_jogador, base.sala_atual, base.jogador_x, base.jogador_y, base.direcao_atual,
                       base.possui_mop, base.possui_soprador, base.possui_ima,
                       base.arma_equipada, base.arma_slot_1, base.arma_slot_2,
                       base.barra_vida, base.barra_radio, base.barra_agua, base.barra_bateria,
                       base.refil_agua_qtd, base.bateria_qtd,
                       base.mop_no_chao, base.mop_sala, base.mop_x, base.mop_y,
                       base.soprador_no_chao, base.soprador_sala, base.soprador_x, base.soprador_y,
                       base.ima_no_chao, base.ima_sala, base.ima_x, base.ima_y,
                       base.refis_agua, base.baterias,
                       base.kit_medico_ativo, base.kit_medico_sala, base.kit_medico_x, base.kit_medico_y,
                       base.puzzle_eletrica_resolvido,
                       nome, sala, faxineiro, arma_mop, arma_soprador, arma_ima,
                       refis_agua, baterias, kit_medico, puzzle_eletrica_resolvido,
                       flags_lidos, flags_tutorial, medkit_extra_lido, flag_medkit_banheiro);

    desserializar_inimigo(anomalia, &base.anomalia);
    if (anomalia && !faxineiro->tutorial_sala1_feito &&
        anomalia->sala_origem == 1 && !anomalia->morto && anomalia->x < 300.0f) {
        anomalia->x = SALA1_INIMIGO_SPAWN_X; anomalia->y = SALA1_INIMIGO_SPAWN_Y; anomalia->direcao_atual = DIR_ESQUERDA;
    }
    desserializar_inimigo(inimigo_eletrica, &base.inimigo_eletrica);
    if (inimigo_eletrica && inimigo_eletrica->sala_origem == ELETRICA_SALA_ID) {
        inimigo_eletrica->raio_visao = ELETRICA_INIMIGO_RAIO_VISAO;
        if (base.puzzle_eletrica_resolvido) inimigo_eletrica->timer_eletrificado = 0.0f;
    }
    desserializar_inimigo(inimigo_escadaria5, &base.inimigo_escadaria5);
    if (inimigo_escadaria5 && inimigo_escadaria5->sala_origem == 30) inimigo_escadaria5->sala_origem = 29;

    /* v7/v6/v5: restaura todos os inimigos sorteados; v4: mantem os ja sorteados pelo caller */
    if (is_v7 || is_v6 || is_v5) {
        if (capsula_deposito) desserializar_inimigo(capsula_deposito, &base.capsula_deposito);
        if (inimigo_lab_liquido) desserializar_inimigo(inimigo_lab_liquido, &base.inimigo_lab_liquido);
        if (inimigo_lab_gasoso) desserializar_inimigo(inimigo_lab_gasoso, &base.inimigo_lab_gasoso);
        if (inimigo_lab_solidos) desserializar_inimigo(inimigo_lab_solidos, &base.inimigo_lab_solidos);
        if (inimigo_ala_medica) desserializar_inimigo(inimigo_ala_medica, &base.inimigo_ala_medica);
        if (inimigo_banheiro) desserializar_inimigo(inimigo_banheiro, &base.inimigo_banheiro);
    }

    /* Historico GLOBAL (tabela/CATALOGADOS): v7/v6 gravam junto ao save; mescla (OR)
       com o estado ja carregado do progresso_tabela.dat para nao apagar descobertas
       de runs anteriores. */
    const bool *glob_src = NULL;
    const char (*desc_src)[32] = NULL;
    const bool *novo_src = NULL;
    if (is_v7) {
        glob_src = dados_v7.descoberto_global;
        desc_src = dados_v7.descobridor_global;
        novo_src = dados_v7.novo_na_tabela;
    } else if (is_v6) {
        glob_src = dados_v6.descoberto_global;
        desc_src = dados_v6.descobridor_global;
        novo_src = dados_v6.novo_na_tabela;
    }
    if (glob_src) {
        if (descoberto_global) {
            for (int i = 0; i <= MAX_ELEMENTOS; i++) {
                if (glob_src[i]) descoberto_global[i] = true;
            }
        }
        if (descobridor_global && desc_src) {
            for (int i = 0; i <= MAX_ELEMENTOS; i++) {
                if (desc_src[i][0] != '\0' && descobridor_global[i][0] == '\0') {
                    memcpy(descobridor_global[i], desc_src[i], 32);
                }
            }
        }
        if (novo_na_tabela && novo_src) {
            for (int i = 0; i <= MAX_ELEMENTOS; i++) {
                if (novo_src[i]) novo_na_tabela[i] = true;
            }
        }
    }

    /* Historico da RUN (painel do scanner): existe apenas em v7. Carrega exatamente
       o que foi escaneado nesta run, sobrescrevendo qualquer estado anterior. Em
       saves legados (v6/v5/v4) a run permanece vazia (reset feita no caller). */
    if (is_v7 && descoberto_run) {
        memcpy(descoberto_run, dados_v7.descoberto_run, sizeof(dados_v7.descoberto_run));
    }
    printf("[SCAN-DBG] carregar_jogo: merge global=%d, run=%d, novo=%d\n",
           scan_dbg_conta(descoberto_global), scan_dbg_conta(descoberto_run),
           scan_dbg_conta(novo_na_tabela));

    return true;
}

/* Le apenas o historico GLOBAL gravado no save.dat (v7), mesclando no estado atual.
   Usado no init para reconstruir o historico mesmo sem carregar o personagem. */
bool carregar_historico_scan(bool *descoberto_global,
                             char descobridor_global[MAX_ELEMENTOS + 1][32],
                             bool *novo_na_tabela) {
    printf("[SCAN-DBG] carregar_historico_scan: abrindo '%s' (antes desc=%d novo=%d)\n",
           caminho_save_dat(), scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela));
    FILE *f = fopen(caminho_save_dat(), "rb");
    if (!f) { printf("[SCAN-DBG] carregar_historico_scan: arquivo NAO abriu (retorna false)\n"); return false; }

    SaveData dados;
    memset(&dados, 0, sizeof(dados));
    size_t lidos = fread(&dados, sizeof(SaveData), 1, f);
    fclose(f);
    if (lidos != 1 || dados.magic != SAVE_MAGIC || dados.version != SAVE_VERSION) {
        printf("[SCAN-DBG] carregar_historico_scan: versao invalida (lidos=%d magic=0x%08X version=%u) -> false\n",
               (int)lidos, (unsigned)dados.magic, (unsigned)dados.version);
        return false;
    }
    printf("[SCAN-DBG] carregar_historico_scan: save v7 ok (desc_disco=%d novo_disco=%d)\n",
           scan_dbg_conta(dados.descoberto_global), scan_dbg_conta(dados.novo_na_tabela));

    if (descoberto_global) {
        for (int i = 0; i <= MAX_ELEMENTOS; i++) {
            if (dados.descoberto_global[i]) descoberto_global[i] = true;
        }
    }
    if (descobridor_global) {
        for (int i = 0; i <= MAX_ELEMENTOS; i++) {
            if (dados.descobridor_global[i][0] != '\0' && descobridor_global[i][0] == '\0') {
                memcpy(descobridor_global[i], dados.descobridor_global[i], 32);
            }
        }
    }
    if (novo_na_tabela) {
        for (int i = 0; i <= MAX_ELEMENTOS; i++) {
            if (dados.novo_na_tabela[i]) novo_na_tabela[i] = true;
        }
    }
    printf("[SCAN-DBG] carregar_historico_scan: merge concluido (depois desc=%d novo=%d)\n",
           scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela));
    return true;
}

/* Atualiza imediatamente o historico do scanner dentro do save.dat v6 existente,
   sem exigir o estado completo do jogo. Mantem o save sincronizado com o scan. */
void atualizar_scan_no_save(const bool *descoberto_global,
                            const char descobridor_global[MAX_ELEMENTOS + 1][32],
                            const bool *novo_na_tabela,
                            const bool *descoberto_run) {
    printf("[SCAN-DBG] atualizar_scan_no_save: abrindo '%s' r+b (desc=%d novo=%d run=%d)\n",
           caminho_save_dat(), scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela),
           scan_dbg_conta(descoberto_run));
    FILE *f = fopen(caminho_save_dat(), "r+b");
    if (!f) {
        printf("[SCAN-DBG] atualizar_scan_no_save: NO-OP - arquivo NAO abriu (inexistente/bloqueado)\n");
        return;
    }

    SaveData cabecalho;
    memset(&cabecalho, 0, sizeof(cabecalho));
    if (fread(&cabecalho, sizeof(SaveData), 1, f) != 1 ||
        cabecalho.magic != SAVE_MAGIC || cabecalho.version != SAVE_VERSION) {
        printf("[SCAN-DBG] atualizar_scan_no_save: NO-OP - versao invalida (magic=0x%08X version=%u, esperado %u)\n",
               (unsigned)cabecalho.magic, (unsigned)cabecalho.version, (unsigned)SAVE_VERSION);
        fclose(f);
        return;
    }
    int dbg_ok = 1;
    if (descoberto_global) {
        int sf = fseek(f, (long)offsetof(SaveData, descoberto_global), SEEK_SET);
        size_t w = fwrite(descoberto_global, sizeof(bool), MAX_ELEMENTOS + 1, f);
        if (sf != 0 || w != (size_t)(MAX_ELEMENTOS + 1)) dbg_ok = 0;
        printf("[SCAN-DBG] atualizar_scan_no_save: descoberto seek=%d write=%d/%d\n",
               sf, (int)w, MAX_ELEMENTOS + 1);
    }
    if (descobridor_global) {
        int sf = fseek(f, (long)offsetof(SaveData, descobridor_global), SEEK_SET);
        size_t w = fwrite(descobridor_global, sizeof(char), (size_t)(MAX_ELEMENTOS + 1) * 32, f);
        if (sf != 0 || w != (size_t)(MAX_ELEMENTOS + 1) * 32) dbg_ok = 0;
        printf("[SCAN-DBG] atualizar_scan_no_save: descobridor seek=%d write=%d/%d\n",
               sf, (int)w, (MAX_ELEMENTOS + 1) * 32);
    }
    if (novo_na_tabela) {
        int sf = fseek(f, (long)offsetof(SaveData, novo_na_tabela), SEEK_SET);
        size_t w = fwrite(novo_na_tabela, sizeof(bool), MAX_ELEMENTOS + 1, f);
        if (sf != 0 || w != (size_t)(MAX_ELEMENTOS + 1)) dbg_ok = 0;
        printf("[SCAN-DBG] atualizar_scan_no_save: novo seek=%d write=%d/%d\n",
               sf, (int)w, MAX_ELEMENTOS + 1);
    }
    if (descoberto_run) {
        int sf = fseek(f, (long)offsetof(SaveData, descoberto_run), SEEK_SET);
        size_t w = fwrite(descoberto_run, sizeof(bool), MAX_ELEMENTOS + 1, f);
        if (sf != 0 || w != (size_t)(MAX_ELEMENTOS + 1)) dbg_ok = 0;
        printf("[SCAN-DBG] atualizar_scan_no_save: run seek=%d write=%d/%d\n",
               sf, (int)w, MAX_ELEMENTOS + 1);
    }
    fclose(f);
    printf("[SCAN-DBG] atualizar_scan_no_save: %s (desc=%d novo=%d run=%d)\n",
           dbg_ok ? "GRAVOU" : "FALHA PARCIAL", scan_dbg_conta(descoberto_global),
           scan_dbg_conta(novo_na_tabela), scan_dbg_conta(descoberto_run));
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
static char progresso_tabela_caminho[260] = "progresso_tabela.dat";

static void gravar_cache_progresso_tabela(void) {
    const char *candidatos[] = {
        caminho_progresso_dat(),
        progresso_tabela_caminho,
        "progresso_tabela.dat",
        NULL
    };
    cache_progresso_tabela.magic = TABELA_MAGIC;
    cache_progresso_tabela.version = TABELA_VERSION;
    memcpy(cache_progresso_tabela.aparicoes, aparicoes_elementos, sizeof(cache_progresso_tabela.aparicoes));
    for (int i = 0; candidatos[i]; i++) {
        FILE *f = fopen(candidatos[i], "wb");
        if (!f) { printf("[SCAN-DBG] gravar_cache_progresso: candidato '%s' NAO abriu\n", candidatos[i]); continue; }
        size_t w = fwrite(&cache_progresso_tabela, sizeof(ProgressoTabelaData), 1, f);
        fclose(f);
        strncpy(progresso_tabela_caminho, candidatos[i], sizeof(progresso_tabela_caminho) - 1);
        progresso_tabela_caminho[sizeof(progresso_tabela_caminho) - 1] = '\0';
        printf("[SCAN-DBG] gravar_cache_progresso: GRAVOU '%s' struct=%d desc=%d novo=%d\n",
               candidatos[i], (int)w, scan_dbg_conta(cache_progresso_tabela.descoberto_global),
               scan_dbg_conta(cache_progresso_tabela.novo_na_tabela));
        return;
    }
    printf("[SCAN-DBG] gravar_cache_progresso: FALHA - nenhum candidato gravavel\n");
}

void resetar_aparicoes_tabela(void) {
    memset(aparicoes_elementos, 0, sizeof(aparicoes_elementos));
    memset(cache_progresso_tabela.aparicoes, 0, sizeof(cache_progresso_tabela.aparicoes));
}

void salvar_progresso_tabela(const bool *descoberto_global,
                             const char descobridor_global[MAX_ELEMENTOS + 1][32],
                             const bool *novo_na_tabela) {
    printf("[SCAN-DBG] salvar_progresso_tabela: desc=%d novo=%d -> '%s'\n",
           scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela), caminho_progresso_dat());
    if (descoberto_global) {
        memcpy(cache_progresso_tabela.descoberto_global, descoberto_global, sizeof(cache_progresso_tabela.descoberto_global));
    }
    if (descobridor_global) {
        memcpy(cache_progresso_tabela.descobridor_global, descobridor_global, sizeof(cache_progresso_tabela.descobridor_global));
    }
    if (novo_na_tabela) {
        memcpy(cache_progresso_tabela.novo_na_tabela, novo_na_tabela, sizeof(cache_progresso_tabela.novo_na_tabela));
    }
    cache_progresso_inicializado = true;
    gravar_cache_progresso_tabela();
}

bool carregar_progresso_tabela(bool *descoberto_global,
                               char descobridor_global[MAX_ELEMENTOS + 1][32],
                               bool *novo_na_tabela) {
    printf("[SCAN-DBG] carregar_progresso_tabela: '%s' (antes desc=%d novo=%d) cache_init=%d\n",
           caminho_progresso_dat(), scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela),
           (int)cache_progresso_inicializado);
    printf("[SCAN-DBG] carregar_progresso_tabela: LIMPANDO arrays de destino (reset pre-load)\n");
    if (descoberto_global) {
        memset(descoberto_global, 0, sizeof(bool) * (MAX_ELEMENTOS + 1));
    }
    if (descobridor_global) {
        memset(descobridor_global, 0, sizeof(char) * (MAX_ELEMENTOS + 1) * 32);
    }
    if (novo_na_tabela) {
        memset(novo_na_tabela, 0, sizeof(bool) * (MAX_ELEMENTOS + 1));
    }

    if (!cache_progresso_inicializado) {
        memset(aparicoes_elementos, 0, sizeof(aparicoes_elementos));
        memset(&cache_progresso_tabela, 0, sizeof(ProgressoTabelaData));
        cache_progresso_inicializado = true;

        const char *candidatos[] = {
            caminho_progresso_dat(),
            progresso_tabela_caminho,
            "progresso_tabela.dat",
            "../../progresso_tabela.dat",
            NULL
        };
        for (int i = 0; candidatos[i]; i++) {
            FILE *f = fopen(candidatos[i], "rb");
            if (!f) continue;
            ProgressoTabelaData dados;
            memset(&dados, 0, sizeof(ProgressoTabelaData));
            size_t bytes_lidos = fread(&dados, 1, sizeof(ProgressoTabelaData), f);
            fclose(f);
            printf("[SCAN-DBG] carregar_progresso_tabela: candidato '%s' bytes=%d magic=0x%08X version=%u\n",
                   candidatos[i], (int)bytes_lidos, (unsigned)dados.magic, (unsigned)dados.version);

            bool carregou = false;
            if (bytes_lidos == sizeof(ProgressoTabelaData) && dados.magic == TABELA_MAGIC && dados.version == TABELA_VERSION) {
                cache_progresso_tabela = dados;
                memcpy(aparicoes_elementos, dados.aparicoes, sizeof(aparicoes_elementos));
                carregou = true;
            } else if (bytes_lidos >= sizeof(ProgressoTabelaDataV1)) {
                ProgressoTabelaDataV1 dados_v1;
                memset(&dados_v1, 0, sizeof(dados_v1));
                memcpy(&dados_v1, &dados, sizeof(ProgressoTabelaDataV1));
                if (dados_v1.magic == TABELA_MAGIC && dados_v1.version == 1u) {
                    memcpy(cache_progresso_tabela.descoberto_global, dados_v1.descoberto_global, sizeof(dados_v1.descoberto_global));
                    memcpy(cache_progresso_tabela.descobridor_global, dados_v1.descobridor_global, sizeof(dados_v1.descobridor_global));
                    memcpy(cache_progresso_tabela.novo_na_tabela, dados_v1.novo_na_tabela, sizeof(dados_v1.novo_na_tabela));
                    carregou = true;
                }
            }
            if (carregou) {
                strncpy(progresso_tabela_caminho, candidatos[i], sizeof(progresso_tabela_caminho) - 1);
                progresso_tabela_caminho[sizeof(progresso_tabela_caminho) - 1] = '\0';
                break;
            }
        }
    }

    if (descoberto_global) {
        memcpy(descoberto_global, cache_progresso_tabela.descoberto_global, sizeof(cache_progresso_tabela.descoberto_global));
    }
    if (descobridor_global) {
        memcpy(descobridor_global, cache_progresso_tabela.descobridor_global, sizeof(cache_progresso_tabela.descobridor_global));
    }
    if (novo_na_tabela) {
        memcpy(novo_na_tabela, cache_progresso_tabela.novo_na_tabela, sizeof(cache_progresso_tabela.novo_na_tabela));
    }
    printf("[SCAN-DBG] carregar_progresso_tabela: DEPOIS desc=%d novo=%d (cache desc=%d novo=%d)\n",
           scan_dbg_conta(descoberto_global), scan_dbg_conta(novo_na_tabela),
           scan_dbg_conta(cache_progresso_tabela.descoberto_global),
           scan_dbg_conta(cache_progresso_tabela.novo_na_tabela));
    return true;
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
    const char *candidatos[] = {
        caminho_arquivo,
        "../assets/elementos.csv",
        "../../assets/elementos.csv",
        NULL
    };
    FILE *file = NULL;
    const char *aberto = NULL;
    for (int i = 0; candidatos[i]; i++) {
        file = fopen(candidatos[i], "r");
        if (file) { aberto = candidatos[i]; break; }
    }
    if (!file) {
        fprintf(stderr, "[ERRO CRITICO] Nao foi possivel abrir '%s' (CWD/dist?).\n", caminho_arquivo);
        return;
    }
    if (aberto && strcmp(aberto, caminho_arquivo) != 0) {
        printf("[INFO] elementos.csv carregado via '%s'\n", aberto);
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
            if (ap > 20) ap = 20; /* evita underflow de float em powf e mantém decaimento */
            float peso = 1.0f / powf(2.0f, (float)ap);
            if (peso < 0.0f) peso = 0.0f;
            pesos[idx] = peso;
            soma_pesos += peso;
        }

        int escolhido = array_temporario[quantidade_encontrada - 1];
        if (soma_pesos <= 0.0f) {
            /* fallback uniforme: todos os pesos colapsaram por overflow/underflow */
            for (int idx = 0; idx < quantidade_encontrada; idx++) {
                pesos[idx] = 1.0f;
                soma_pesos += 1.0f;
            }
        }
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
            printf("[Sorteio Grupo '%s'] escolhido Z=%d (%s), aparicoes=%d\n",
                   grupo_gameplay, escolhido, tabela_periodica[escolhido].simbolo,
                   aparicoes_elementos[escolhido]);
            gravar_cache_progresso_tabela();
        }
        return escolhido;
    }

    printf("ERRO [sortear_elemento_por_grupo]: Nenhum elemento encontrado para o grupo '%s'!\n", grupo_gameplay);
    return -1;
}

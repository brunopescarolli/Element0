#ifndef DEFS_H
#define DEFS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include "falas.h"

#define LARGURA_JANELA 1920
#define ALTURA_JANELA  1080
#define LARGURA_MAPA   480
#define ALTURA_MAPA    270
#define FPS          60.0
#define ESPESSURA_PAREDE 10.0

#define MAX_PROJETEIS 10
#define MAX_PARTICULAS 500
#define VELOCIDADE_PROJETIL 6.0
#define COOLDOWN_TIRO 60
#define MAX_REFIL_AGUA 3
#define MAX_BATERIA 3
#define TOTAL_REFIS_MAPA 2
#define TOTAL_BATERIAS_MAPA 3
#define TOTAL_KITS_MEDICOS_MAPA 5
#define ALA_MEDICA_SALA_ID 20
#define ALA_MEDICA_MEDKIT_X 220.0f
#define ALA_MEDICA_MEDKIT_Y 242.0f
#define ALA_MEDICA_MEDKIT_W 12.0f
#define ALA_MEDICA_MEDKIT_H 12.0f
#define ALA_MEDICA_ANTIRAD_X 320.0f
#define ALA_MEDICA_ANTIRAD_Y 242.0f
#define ALA_MEDICA_ANTIRAD_W 12.0f
#define ALA_MEDICA_ANTIRAD_H 12.0f

#define GRAVIDADE 0.3
#define FORCA_PULO -5.2

#define MAX_SALAS 32

#define LIMPEZA_SALA_ID 0

// Sala 10 (Estufa): Parede invisível em 40% da largura da sala (da esquerda para a direita) e posição do refil perto da porta
#define ESTUFA_SALA_ID 10
#define ESTUFA_PAREDE_INVISIVEL_PCT 0.44f
#define ESTUFA_PAREDE_INVISIVEL_X   ((float)LARGURA_MAPA * ESTUFA_PAREDE_INVISIVEL_PCT)
#define ESTUFA_REFIL_1_X            395.0f
#define ESTUFA_REFIL_2_X            425.0f
#define ESTUFA_REFIL_Y              242.0f
#define ESTUFA_CHAO_Y               254.0f
#define ESTUFA_INIMIGO_SPAWN_X      ((float)LARGURA_MAPA * ESTUFA_PAREDE_INVISIVEL_PCT) + 10.0F
#define ESTUFA_INIMIGO_SPAWN_Y      (ESTUFA_CHAO_Y - 15.0f)
#define ESTUFA_POCA_X               390.0f
#define ESTUFA_POCA_Y               (ESTUFA_CHAO_Y - 10.0f)
#define ESTUFA_POCA_W               90.0f
#define ESTUFA_POCA_H               10.0f
#define ESTUFA_POCA_INTERVALO_EXPLOSAO_SEG 1.0f

#define LAB_SOLIDOS_SALA_ID         7
#define LAB_LIQUIDO_SALA_ID         13
#define LAB_GASOSO_SALA_ID          16
#define HALL_2_SALA_ID              12
#define EVACUACAO_SALA_ID           18

// Sala 18 (Evacuacao): mini nave de fuga
#define NAVE_SPRITE_CAMINHO         "assets/sprites/nave.png"
#define NAVE_X                      320.0f
#define NAVE_Y                      140.0f
#define NAVE_LARGURA                160.0f
#define NAVE_ALTURA                 80.0f
#define NAVE_RAIO_INTERACAO         46.0f
#define NAVE_OFFSET_SAIDA_X         0
#define NAVE_NEGADO_TEMPO           1.5f

// Cutscene de fuga: estacao e nave saindo pela direita
#define FUGA_NAVE_SAIDA_Y           64.0f
#define FUGA_NAVE_ESTACAO_Y         150.0f
#define NAVE_FUGA_ESCALA            (1.0f / 13.0f)
#define NAVE_FUGA_INICIO_X          180.0f
#define NAVE_FUGA_INICIO_Y          20.0f
#define FUGA_NAVE_VEL_BASE          28.0f
#define FUGA_NAVE_FATOR_DISTANCIA   0.65f
#define FUGA_TEMPO_SAIDA_SALA       1.8f
#define FUGA_TEMPO_FADE_OUT_SALA    1.0f
#define FUGA_TEMPO_ESTACAO_FADE_IN  1.0f
#define FUGA_TEMPO_ESTACAO          4.0f
#define FUGA_TEMPO_FADE_OUT_FINAL   1.5f
#define FUGA_TEMPO_ALTERNANCIA      1.8f

#define LAB_LIQUIDO_CAIXA_X1        85.0f
#define LAB_LIQUIDO_CAIXA_Y1        40.0f
#define LAB_LIQUIDO_CAIXA_X2        250.0f
#define LAB_LIQUIDO_CAIXA_Y2        200.0f
#define LAB_GASOSO_CAIXA_X1         220.0f
#define LAB_GASOSO_CAIXA_Y1         70.0f
#define LAB_GASOSO_CAIXA_X2         380.0f
#define LAB_GASOSO_CAIXA_Y2         225.0f
#define LAB_LIQUIDO_SPAWN_X         ((LAB_LIQUIDO_CAIXA_X1 + LAB_LIQUIDO_CAIXA_X2) * 0.5f)
#define LAB_GASOSO_SPAWN_X          380.0f
#define LAB_GASOSO_SPAWN_Y          100.0f
#define LAB_GAS_VEL_FLUTUACAO       0.55f
#define LAB_INIMIGO_LAB_ALTURA      30.0f
#define LAB_LIQUIDO_BASE_MARGEM     3.0f
#define LAB_INIMIGO_DETECCAO_VERTICAL 160.0f
#define LAB_LIQUIDO_SPAWN_Y         (LAB_LIQUIDO_CAIXA_Y2 - LAB_LIQUIDO_BASE_MARGEM - (LAB_INIMIGO_LAB_ALTURA * 0.5f))
#define LAB_INIMIGO_ALPHA           128
#define LAB_OLHOS_ALPHA             204

#define LAB_SOLIDOS_PLAT1_X         0.0f
#define LAB_SOLIDOS_PLAT1_Y         215.0f
#define LAB_SOLIDOS_PLAT1_W         193.0f
#define LAB_SOLIDOS_PLAT1_H         8.0f
#define LAB_SOLIDOS_PLAT2_X         240.0f
#define LAB_SOLIDOS_PLAT2_Y         180.0f
#define LAB_SOLIDOS_PLAT2_W         193.0f
#define LAB_SOLIDOS_PLAT2_H         8.0f
#define LAB_SOLIDOS_PLAT3_X         130.0f
#define LAB_SOLIDOS_PLAT3_Y         145.0f
#define LAB_SOLIDOS_PLAT3_W         193.0f
#define LAB_SOLIDOS_PLAT3_H         8.0f

#define ALA_MEDICA_BG_CAMINHO_1     "assets/sprites/background/alamedica.jpg"
#define ALA_MEDICA_BG_CAMINHO_2     "assets/sprites/alamedica.jpg"

#define BOSS_ZERO_SPRITE_CAMINHO     "assets/sprites/boss.png"
#define BOSS_ZERO_SPRITE_BRE_CAMINHO "assets/sprites/boss_bre.png"
#define BOSS_ZERO_FLASH_SEG         0.25f
#define BOSS_ZERO_ENTRADA_ESPERA_SEG 2.0f
#define BOSS_ZERO_ALERTA_SEG        0.7f
#define BOSS_ZERO_ARREMESSO_PORTA_VEL 6.4f

#define BOSS_ZERO_FRAGMENTOS        4
#define BOSS_ZERO_ORBITA_RAIO       44.0f
#define BOSS_ZERO_FRAGMENTO_TAM     13.0f
#define BOSS_ZERO_CHAO_Y            254.0f
#define BOSS_ZERO_ALTURA_SOBRE_CHAO 15.0f
#define BOSS_ZERO_RAIO_ESFERA       15.0f
#define BOSS_ZERO_Y_BASE            (BOSS_ZERO_CHAO_Y - BOSS_ZERO_ALTURA_SOBRE_CHAO - BOSS_ZERO_RAIO_ESFERA)
#define BOSS_ZERO_NIVEL_PLAT1_Y     (LAB_SOLIDOS_PLAT1_Y - BOSS_ZERO_ALTURA_SOBRE_CHAO - BOSS_ZERO_RAIO_ESFERA)
#define BOSS_ZERO_NIVEL_PLAT2_Y     (LAB_SOLIDOS_PLAT2_Y - BOSS_ZERO_ALTURA_SOBRE_CHAO - BOSS_ZERO_RAIO_ESFERA)
#define BOSS_ZERO_NIVEL_PLAT3_Y     (LAB_SOLIDOS_PLAT3_Y - BOSS_ZERO_ALTURA_SOBRE_CHAO - BOSS_ZERO_RAIO_ESFERA)
#define BOSS_ZERO_FLUTUACAO         2.0f
#define BOSS_ZERO_DANO_POR_GOTA     200.0f
#define BOSS_ZERO_DANO_FASE1_FRACAO 0.20f
#define BOSS_ZERO_DANO_FASE2_FRACAO 0.10f
#define BOSS_ZERO_DANO_METAL        10.0f
#define BOSS_ZERO_DANO_INVESTIDA    30.0f
#define BOSS_ZERO_METAL_COOLDOWN    30
#define BOSS_ZERO_LANCAMENTO_INTERVALO 3.5f
#define BOSS_ZERO_LANCAMENTO_VEL    3.2f
#define BOSS_ZERO_QUICANDO_VEL      6.6f
#define BOSS_ZERO_TELEGUIADO_VEL    2.0f
#define BOSS_ZERO_VOLTA_VEL         2.4f
#define BOSS_ZERO_INVESTIDA_VEL     8.5f
#define BOSS_ZERO_INVESTIDA_FASE2_VEL 12.0f
#define BOSS_ZERO_GRAVIDADE_METAL   0.28f
#define BOSS_ZERO_TETO_Y            14.0f
#define BOSS_ZERO_PORTA_X           448.0f
#define BOSS_ZERO_PORTA_Y           206.0f
#define RAIO_AURA_RADIACAO          85.0f
#define BOSS_ZERO_ELEMENTO_ID       0
#define BOSS_ZERO_RAIO_RADIACAO     RAIO_AURA_RADIACAO
#define BOSS_ZERO_MARGEM_RADIACAO   1.0f
#define BOSS_ZERO_DISTANCIA_TOLERANCIA 6.0f
#define BOSS_ZERO_DISTANCIA_MINIMA  RAIO_AURA_RADIACAO
#define BOSS_ZERO_RECUO_FATOR       1.0f
#define BOSS_ZERO_PERSEGUICAO_FATOR 0.8f
#define BOSS_ZERO_INTERVALO_ATAQUE  3.0f
#define BOSS_ZERO_TRAVESSIA_SEG     1.0f
#define BOSS_ZERO_GIRO_SEG          2.0f
#define BOSS_ZERO_CANALIZACAO_SEG   1.0f
#define BOSS_ZERO_ATORDOADO_SEG     1.0f
#define BOSS_ZERO_TELEGUIADO_MAX_SEG 8.0f
#define BOSS_ZERO_QUICANDO_MAX_SEG  8.0f
#define BOSS_ZERO_INVESTIDA_MAX_SEG 1.2f
#define BOSS_ZERO_ZIGZAG_AMPLITUDE  58.0f
#define BOSS_ZERO_FASE2_HP_FRACAO   0.40f
#define BOSS_ZERO_FASE2_TEMP_INICIAL 20.0f
#define BOSS_ZERO_FASE2_TEMP        999.0f
#define BOSS_ZERO_FASE2_RAMPA_SEG   3.0f
#define BOSS_ZERO_FASE2_RAD_FATOR   2.0f
#define BOSS_ZERO_AURA_SPRITE_FATOR 1.55f
#define BOSS_ZERO_AURA_ALFA         0.30f
#define BOSS_ZERO_FASE2_VEL         1.0f
#define BOSS_ZERO_COLAPSO_SEG       1.0f
#define BOSS_ZERO_AVISO_SEG         4.0f
#define BOSS_ZERO_TRAILHA_INTERVALO 0.12f
#define BOSS_ZERO_TRAILHA_FASE2_INTERVALO 0.06f
#define BOSS_ZERO_NUVEM_VIDA        180.0f

enum EstadoFragmentoBossZero {
    BOSS_FRAG_ORBITANDO = 0,
    BOSS_FRAG_INDO = 1,
    BOSS_FRAG_VOLTANDO = 2,
    BOSS_FRAG_PORTA = 3,
    BOSS_FRAG_QUICANDO = 4,
    BOSS_FRAG_TELEGUIADO = 5,
    BOSS_FRAG_GIRO = 6,
    BOSS_FRAG_CAINDO = 7,
    BOSS_FRAG_NO_CHAO = 8,
    BOSS_FRAG_ARREMESSO_PORTA = 9
};

enum EstadoEntradaBossZero {
    BOSS_ENTRADA_PENDENTE = 0,
    BOSS_ENTRADA_OBSERVANDO = 1,
    BOSS_ENTRADA_ALERTA = 2,
    BOSS_ENTRADA_ARREMESSANDO = 3,
    BOSS_ENTRADA_CONCLUIDA = 4
};

enum AtaqueBossZero {
    BOSS_ATAQUE_NENHUM = 0,
    BOSS_ATAQUE_GIRO = 1,
    BOSS_ATAQUE_INVESTIDA = 2,
    BOSS_ATAQUE_QUICANDO = 3,
    BOSS_ATAQUE_TELEGUIADO = 4,
    BOSS_ATAQUE_ALINHAMENTO = 5,
    BOSS_ATAQUE_INVESTIDA_RAPIDA = 6
};

// ============================================================================
// CONFIGURAÇÕES DA SALA 11 (FASE DA ELÉTRICA) - AJUSTE MANUAL RÁPIDO
// ============================================================================
#define ELETRICA_SALA_ID                    11
#define ELETRICA_CHAO_Y                     254.0f
#define ELETRICA_BG_CAMINHO_1               "assets/sprites/background/eletrica.png"
#define ELETRICA_BG_CAMINHO_2               "assets/sprites/background/eletrica.jpg"
#define ELETRICA_BG_CAMINHO_3               "assets/sprites/eletrica.png"

// 1. Plataforma Superior (ponta a ponta, 20px mais baixa, atravessável com S) e Escada
#define ELETRICA_PLAT_X                     0.0f
#define ELETRICA_PLAT_Y                     150.0f
#define ELETRICA_PLAT_W                     ((float)LARGURA_MAPA)
#define ELETRICA_PLAT_H                     8.0f
#define ELETRICA_PLAT_ATRAVESSAVEL          true
#define ELETRICA_PLAT_DESCER_GRACE_FRAMES   15
#define ELETRICA_PLAT_DESCER_IMPULSO_Y      2.0f
#define ELETRICA_PLAT_DESCER_VEL_Y_INICIAL  1.2f

// Escada para subir/descer da plataforma (direcao: 0 = vertical estilo escadaria, -1 ou 1 = rampa)
#define ELETRICA_ESCADA_X                   50.0f
#define ELETRICA_ESCADA_Y                   ELETRICA_PLAT_Y
#define ELETRICA_ESCADA_W                   24.0f
#define ELETRICA_ESCADA_H                   (ELETRICA_CHAO_Y - ELETRICA_PLAT_Y)
#define ELETRICA_ESCADA_DIRECAO             0

// 2. Ímã (Eletroímã) e Baterias da Fase da Elétrica
#define ELETRICA_IMA_X                      420.0f
#define ELETRICA_IMA_Y                      ELETRICA_CHAO_Y
#define ELETRICA_IMA_RAIO_INTERACAO         30.0f
#define ELETRICA_IMA_ALCANCE_X              220.0f
#define ELETRICA_IMA_ALCANCE_Y              175.0f
#define ELETRICA_IMA_VEL_ATRACAO            2.6f
#define ELETRICA_IMA_FORCA_ARREMESSO_X      6.5f
#define ELETRICA_IMA_FORCA_ARREMESSO_Y      (-2.8f)
#define IMA_SPRITE_OFFSET_X                 12.0f
#define IMA_CAMPO_LINHAS                    3
#define IMA_CAMPO_ALPHA_BASE                22.0f
#define IMA_CAMPO_ALPHA_OSC                 18.0f

#define ELETRICA_BATERIA_W                  12.0f
#define ELETRICA_BATERIA_H                  12.0f

// Bateria 1: Em cima da plataforma, posicionada para a direita
#define ELETRICA_BATERIA1_OFFSET_DIR        48.0f
#define ELETRICA_BATERIA1_X                 (ELETRICA_PLAT_X + ELETRICA_PLAT_W - ELETRICA_BATERIA1_OFFSET_DIR)
#define ELETRICA_BATERIA1_Y                 (ELETRICA_PLAT_Y - ELETRICA_BATERIA_H)

// Bateria 2: Ao lado do ímã (offset horizontal/vertical configurável em relação ao ímã)
#define ELETRICA_BATERIA2_OFFSET_X          24.0f
#define ELETRICA_BATERIA2_OFFSET_Y          0.0f
#define ELETRICA_BATERIA2_X                 (ELETRICA_IMA_X + ELETRICA_BATERIA2_OFFSET_X)
#define ELETRICA_BATERIA2_Y                 (ELETRICA_IMA_Y - ELETRICA_BATERIA_H + ELETRICA_BATERIA2_OFFSET_Y)

// 3. Barreira de Choque (altura ajustada para impedir pulo limpo por cima) e Knockback Oposto
#define ELETRICA_CHOQUE_X                   225.0f
#define ELETRICA_CHOQUE_Y                   ELETRICA_CHAO_Y
#define ELETRICA_CHOQUE_OFFSET_Y            0.0f
#define ELETRICA_CHOQUE_BASE_Y              (ELETRICA_CHOQUE_Y + ELETRICA_CHOQUE_OFFSET_Y)
#define ELETRICA_CHOQUE_W                   20.0f
#define ELETRICA_CHOQUE_H                   40.0f
#define ELETRICA_CHOQUE_X1                  (ELETRICA_CHOQUE_X - (ELETRICA_CHOQUE_W * 0.5f))
#define ELETRICA_CHOQUE_X2                  (ELETRICA_CHOQUE_X + (ELETRICA_CHOQUE_W * 0.5f))
#define ELETRICA_CHOQUE_TOPO_Y              (ELETRICA_CHOQUE_BASE_Y - ELETRICA_CHOQUE_H)
#define ELETRICA_CHOQUE_DANO                15.0f
#define ELETRICA_CHOQUE_COOLDOWN_FRAMES     45
#define ELETRICA_CHOQUE_KNOCKBACK_X         4.8f
#define ELETRICA_CHOQUE_KNOCKBACK_Y         (-3.2f)
#define ELETRICA_CHOQUE_SEMPRE_ATIVO        0

// Sprite choque.png piscando (caminhos com fallback para choque1.png/choque2.png, posição/offset, escala e frequência/alpha do pisca)
#define ELETRICA_CHOQUE_SPRITE_CAMINHO_1    "assets/sprites/choque.png"
#define ELETRICA_CHOQUE_SPRITE_CAMINHO_2    "assets/sprites/choque1.png"
#define ELETRICA_CHOQUE_SPRITE_CAMINHO_3    "assets/sprites/props/choque.png"
#define ELETRICA_CHOQUE_SPRITE_CAMINHO_4    "assets/sprites/background/choque.png"
#define ELETRICA_CHOQUE2_SPRITE_CAMINHO_1   "assets/sprites/choque2.png"
#define ELETRICA_CHOQUE2_SPRITE_CAMINHO_2   "assets/sprites/props/choque2.png"
#define ELETRICA_CHOQUE_SPRITE_OFFSET_X     0.0f
#define ELETRICA_CHOQUE_SPRITE_OFFSET_Y     0.0f
#define ELETRICA_CHOQUE_SPRITE_ESCALA       2.0f
#define ELETRICA_CHOQUE_SPRITE_ESCALA_X     1.0f
#define ELETRICA_CHOQUE_SPRITE_ESCALA_Y     1.0f
#define ELETRICA_CHOQUE_SPRITE_USAR_HITBOX  0
#define ELETRICA_CHOQUE_ALTERNAR_FRAMES     1
#define ELETRICA_CHOQUE_PISCA_VELOCIDADE_HZ 8.0f
#define ELETRICA_CHOQUE_PISCA_DUTY_CYCLE    0.65f
#define ELETRICA_CHOQUE_PISCA_SUAVE         1
#define ELETRICA_CHOQUE_PISCA_ALPHA_MIN     0.15f
#define ELETRICA_CHOQUE_PISCA_ALPHA_MAX     1.00f
#define ELETRICA_CHOQUE_EMITIR_FAISCAS_CONTINUAS 0

// Parâmetros das faíscas de impacto ao receber choque
#define ELETRICA_FAISCA_INTERVALO_FRAMES    3
#define ELETRICA_FAISCA_QTD_POR_CICLO       3
#define ELETRICA_FAISCA_QTD_IMPACTO         12
#define ELETRICA_FAISCA_VEL_X_MAX           1.2f
#define ELETRICA_FAISCA_VEL_Y_MIN           1.0f
#define ELETRICA_FAISCA_VEL_Y_MAX           2.4f
#define ELETRICA_FAISCA_VIDA_FRAMES         14.0f
#define ELETRICA_FAISCA_TAMANHO             2.0f
#define ELETRICA_FAISCA_FREQ_ARCO_HZ        14.0

// 4. Prop da Fase da Elétrica (prop2.png) - Renderizado em primeiro plano (acima do jogador)
#define ELETRICA_PROP2_CAMINHO_1            "assets/sprites/props/prop2.png"
#define ELETRICA_PROP2_CAMINHO_2            "assets/sprites/prop2.png"
#define ELETRICA_PROP2_X                    215.0f
#define ELETRICA_PROP2_Y                    177.0f
#define ELETRICA_PROP2_W                    195.0f
#define ELETRICA_PROP2_H                    80.0f
#define ELETRICA_PROP2_ESCALA               1.0f
#define ELETRICA_PROP2_USAR_TAMANHO_FIXO    1
#define ELETRICA_PROP2_NA_FRENTE            1
#define ELETRICA_PROP2_MOSTRAR_FALLBACK     1

// 5. Inimigo Condutor, Perseguição em Plataforma e Fechamento do Circuito
#define ELETRICA_INIMIGO_SPAWN_X            150.0f
#define ELETRICA_INIMIGO_SPAWN_Y            (ELETRICA_CHAO_Y - 15.0f)
#define ELETRICA_INIMIGO_VELOCIDADE         0.55f
#define ELETRICA_INIMIGO_RAIO_VISAO         220.0f
#define ELETRICA_INIMIGO_DETECCAO_VERTICAL  160.0f
#define ELETRICA_INIMIGO_TEMPO_AGRO_FRAMES  300
#define ELETRICA_ELETROCUTADO_DURACAO_SEG   3.0f
#define ELETRICA_ELETROCUTADO_TEMP_MAX      1500.0f
#define ELETRICA_INIMIGO_TEMPO_CHOQUE_SEG   ELETRICA_ELETROCUTADO_DURACAO_SEG
#define ELETRICA_INIMIGO_COOLDOWN_CHOQUE    1.0f
#define ELETRICA_CIRCUITO_ALTURA_DETECCAO   ELETRICA_CHOQUE_H
#define ELETRICA_CHOQUE_EXPLOSAO_RAIO       90.0f
#define ELETRICA_CHOQUE_EXPLOSAO_DANO_MAX   50.0f

// ============================================================================
// CONFIGURAÇÕES DA SALA 22 (DORMITÓRIOS) - PLATAFORMA E ESCADA CENTRALIZADA
// Ajuste DORMITORIOS_PLAT_OFFSET_Y para subir (negativo) ou descer (positivo)
// a plataforma e o topo da escada mantendo a base conectada ao chão (254.0f).
// ============================================================================
#define DORMITORIOS_SALA_ID                 22
#define DORMITORIOS_CHAO_Y                  254.0f
#define DORMITORIOS_BG_CAMINHO_1            "assets/sprites/background/dormitorio.png"
#define DORMITORIOS_BG_CAMINHO_2            "assets/sprites/background/dormitorio.jpg"
#define DORMITORIOS_BG_CAMINHO_3            "assets/sprites/dormitorio.png"
#define DORMITORIOS_BG_CAMINHO_4            "assets/sprites/dormitorio.jpg"

#define DORMITORIOS_PLAT_BASE_Y             150.0f
#define DORMITORIOS_PLAT_OFFSET_Y           (-28.0f)
#define DORMITORIOS_PLAT_X                  0.0f
#define DORMITORIOS_PLAT_Y                  (DORMITORIOS_PLAT_BASE_Y + DORMITORIOS_PLAT_OFFSET_Y)
#define DORMITORIOS_PLAT_W                  ((float)LARGURA_MAPA)
#define DORMITORIOS_PLAT_H                  ELETRICA_PLAT_H
#define DORMITORIOS_PLAT_ATRAVESSAVEL       true

#define DORMITORIOS_ESCADA_W                ELETRICA_ESCADA_W
#define DORMITORIOS_ESCADA_OFFSET_X         0.0f
#define DORMITORIOS_ESCADA_TOPO_OFFSET_Y    0.0f
#define DORMITORIOS_ESCADA_BASE_OFFSET_Y    0.0f
#define DORMITORIOS_ESCADA_X                (DORMITORIOS_PLAT_X + ((DORMITORIOS_PLAT_W - DORMITORIOS_ESCADA_W) * 0.5f) + DORMITORIOS_ESCADA_OFFSET_X)
#define DORMITORIOS_ESCADA_Y                (DORMITORIOS_PLAT_Y + DORMITORIOS_ESCADA_TOPO_OFFSET_Y)
#define DORMITORIOS_ESCADA_BASE_Y           (DORMITORIOS_CHAO_Y + DORMITORIOS_ESCADA_BASE_OFFSET_Y)
#define DORMITORIOS_ESCADA_H                (DORMITORIOS_ESCADA_BASE_Y - DORMITORIOS_ESCADA_Y)
#define DORMITORIOS_ESCADA_DIRECAO          0

// Aliases no singular para edição/referência rápida
#define DORMITORIO_PLAT_BASE_Y              DORMITORIOS_PLAT_BASE_Y
#define DORMITORIO_PLAT_OFFSET_Y            DORMITORIOS_PLAT_OFFSET_Y
#define DORMITORIO_PLAT_X                   DORMITORIOS_PLAT_X
#define DORMITORIO_PLAT_Y                   DORMITORIOS_PLAT_Y
#define DORMITORIO_PLAT_W                   DORMITORIOS_PLAT_W
#define DORMITORIO_PLAT_H                   DORMITORIOS_PLAT_H
#define DORMITORIO_ESCADA_X                 DORMITORIOS_ESCADA_X
#define DORMITORIO_ESCADA_Y                 DORMITORIOS_ESCADA_Y
#define DORMITORIO_ESCADA_W                 DORMITORIOS_ESCADA_W
#define DORMITORIO_ESCADA_H                 DORMITORIOS_ESCADA_H

// ============================================================================
// CONFIGURAÇÕES DA SALA 23 (BANHEIROS) - PLATAFORMA E ESCADA À DIREITA
// ============================================================================
#define BANHEIROS_SALA_ID                   23
#define BANHEIROS_CHAO_Y                    254.0f
#define BANHEIROS_BG_CAMINHO_1              "assets/sprites/background/banheiro.png"
#define BANHEIROS_BG_CAMINHO_2              "assets/sprites/background/banheiro.jpg"
#define BANHEIROS_BG_CAMINHO_3              "assets/sprites/banheiro.png"
#define BANHEIROS_BG_CAMINHO_4              "assets/sprites/banheiro.jpg"

#define BANHEIROS_PLAT_W                    ((float)LARGURA_MAPA)
#define BANHEIROS_PLAT_H                    ELETRICA_PLAT_H
#define BANHEIROS_PLAT_X                    (((float)LARGURA_MAPA - BANHEIROS_PLAT_W) * 0.5f)
#define BANHEIROS_PLAT_Y                    ELETRICA_PLAT_Y
#define BANHEIROS_PLAT_ATRAVESSAVEL         true

#define BANHEIROS_ESCADA_W                  ELETRICA_ESCADA_W
#define BANHEIROS_ESCADA_OFFSET_DIREITA     50.0f
#define BANHEIROS_ESCADA_X                  (BANHEIROS_PLAT_X + BANHEIROS_PLAT_W - BANHEIROS_ESCADA_W - BANHEIROS_ESCADA_OFFSET_DIREITA)
#define BANHEIROS_ESCADA_Y                  BANHEIROS_PLAT_Y
#define BANHEIROS_ESCADA_H                  (BANHEIROS_CHAO_Y - BANHEIROS_PLAT_Y)
#define BANHEIROS_ESCADA_DIRECAO            0

// Kit Médico posicionado sobre a superfície da plataforma superior do Banheiro (Sala 23)
#define BANHEIROS_MEDKIT_W                  12.0f
#define BANHEIROS_MEDKIT_H                  12.0f
#define BANHEIROS_MEDKIT_OFFSET_X           0.0f
#define BANHEIROS_MEDKIT_X                  (BANHEIROS_PLAT_X + ((BANHEIROS_PLAT_W - BANHEIROS_MEDKIT_W) * 0.5f) + BANHEIROS_MEDKIT_OFFSET_X)
#define BANHEIROS_MEDKIT_Y                  (BANHEIROS_PLAT_Y - BANHEIROS_MEDKIT_H)

// Prop3 (Banheiro / Sala 23) - micro ajustes de posição, escala e hitbox
#define BANHEIROS_PROP3_CAMINHO_1           "assets/sprites/prop3.png"
#define BANHEIROS_PROP3_CAMINHO_2           "assets/sprites/props/prop3.png"
#define BANHEIROS_PROP3_X                   87.0f
#define BANHEIROS_PROP3_Y                   72.0f
#define BANHEIROS_PROP3_W                   167.0f  /* fallback/debug quando sprite ausente */
#define BANHEIROS_PROP3_H                   83.0f
#define BANHEIROS_PROP3_ESCALA              1.0f
#define BANHEIROS_PROP3_USAR_TAMANHO_FIXO   1  /* 1 = usa tamanho visual fixo; hitbox acompanha desenho */
#define BANHEIROS_PROP3_HITBOX_OFFSET_X     0.0f
#define BANHEIROS_PROP3_HITBOX_OFFSET_Y     0.0f
#define BANHEIROS_PROP3_HITBOX_W            (BANHEIROS_PROP3_W * BANHEIROS_PROP3_ESCALA)
#define BANHEIROS_PROP3_HITBOX_H            (BANHEIROS_PROP3_H * BANHEIROS_PROP3_ESCALA)

// Inimigo Metal_Baixa_Fusao na plataforma superior direita do Banheiro (Sala 23)
#define BANHEIROS_INIMIGO_X                 420.0f
#define BANHEIROS_INIMIGO_Y                 (BANHEIROS_PLAT_Y - 15.0f)
#define BANHEIROS_BATERIA_ACOPLADA_OFFSET_X 10.0f  /* micro ajuste X: +direita / -esquerda */
#define BANHEIROS_BATERIA_ACOPLADA_OFFSET_Y 5.0f  /* micro ajuste Y: +baixo / -cima */

// Bateria coletável sobre a plataforma esquerda do Banheiro (Sala 23)
#define BANHEIROS_BATERIA_ESQUERDA_X        60.0f
#define BANHEIROS_BATERIA_ESQUERDA_Y        (BANHEIROS_PLAT_Y - 12.0f)

// Bloco Conjunto no HUB: Numeração dos Andares + Mini Mapa Interativo da Estação
// Ajuste HUB_MAPA_BLOCO_OFFSET_X e HUB_MAPA_BLOCO_OFFSET_Y para mover todo o grupo junto
#define HUB_MAPA_BLOCO_BASE_X       176.0f
#define HUB_MAPA_BLOCO_BASE_Y       160.0f
#define HUB_MAPA_BLOCO_OFFSET_X     (-40.0f)
#define HUB_MAPA_BLOCO_OFFSET_Y     (-6.0f)
#define HUB_MAPA_REL_MINI_MAPA_Y    44.0f

#define MINI_MAPA_X                 (HUB_MAPA_BLOCO_BASE_X + HUB_MAPA_BLOCO_OFFSET_X)
#define MINI_MAPA_Y                 (HUB_MAPA_BLOCO_BASE_Y + HUB_MAPA_BLOCO_OFFSET_Y + HUB_MAPA_REL_MINI_MAPA_Y)
#define MINI_MAPA_W                 24.0f
#define MINI_MAPA_H                 18.0f
#define MINI_MAPA_RAIO_PROMPT       28.0f
#define MINI_MAPA_RAIO_ACAO         32.0f
#define MINI_MAPA_RAIO_FECHAR       40.0f

// Terminal da Central (Sala 21) - comunicacao Neuron/Terra e protocolo
// Micro-ajustes visuais/interacao do monitor da sala 21 (valores padrao preservados)
#define CENTRAL_SALA_ID                 21
#define SALA21_MONITOR_X                240.0f
#define SALA21_MONITOR_Y                203.0f
#define SALA21_MONITOR_W                34.0f
#define SALA21_MONITOR_H                20.0f
#define SALA21_MONITOR_TELA_OFFSET_X1   3.0f
#define SALA21_MONITOR_TELA_OFFSET_Y1   4.0f
#define SALA21_MONITOR_TELA_OFFSET_X2   3.0f  /* recuo a partir da borda direita */
#define SALA21_MONITOR_TELA_OFFSET_Y2   0.0f  /* recuo a partir da borda inferior (H) */
#define SALA21_MONITOR_INDICADOR_CX_OFF 0.0f
#define SALA21_MONITOR_INDICADOR_CY_OFF 10.0f
#define SALA21_MONITOR_INDICADOR_MEIA   2.0f
#define SALA21_MONITOR_INDICADOR_GLOW   3.0f
#define SALA21_MONITOR_PROMPT_Y_OFF     12.0f /* acima do topo do monitor (ty1 - offset) */
#define SALA21_MONITOR_RAIO_PROMPT      28.0f
#define SALA21_MONITOR_RAIO_ACAO        32.0f
#define SALA21_MONITOR_RAIO_FECHAR      40.0f

/* Aliases de compatibilidade (logica/interacao existentes usam TERMINAL_CENTRAL_*) */
#define TERMINAL_CENTRAL_X              SALA21_MONITOR_X
#define TERMINAL_CENTRAL_Y              SALA21_MONITOR_Y
#define TERMINAL_CENTRAL_TELA_X1        (SALA21_MONITOR_X - (SALA21_MONITOR_W * 0.5f) + SALA21_MONITOR_TELA_OFFSET_X1)
#define TERMINAL_CENTRAL_TELA_Y1        (SALA21_MONITOR_Y + SALA21_MONITOR_TELA_OFFSET_Y1)
#define TERMINAL_CENTRAL_TELA_X2        (SALA21_MONITOR_X + (SALA21_MONITOR_W * 0.5f) - SALA21_MONITOR_TELA_OFFSET_X2)
#define TERMINAL_CENTRAL_TELA_Y2        (SALA21_MONITOR_Y + SALA21_MONITOR_H - SALA21_MONITOR_TELA_OFFSET_Y2)
#define TERMINAL_CENTRAL_RAIO_PROMPT    SALA21_MONITOR_RAIO_PROMPT
#define TERMINAL_CENTRAL_RAIO_ACAO      SALA21_MONITOR_RAIO_ACAO
#define TERMINAL_CENTRAL_RAIO_FECHAR    SALA21_MONITOR_RAIO_FECHAR
// Layout 2/3 chat principal + 1/3 SecurityAI (modal Central)
#define TERMINAL_CENTRAL_MODAL_X1       16.0f
#define TERMINAL_CENTRAL_MODAL_Y1       30.0f
#define TERMINAL_CENTRAL_MODAL_X2       464.0f
#define TERMINAL_CENTRAL_MODAL_Y2       256.0f
#define TERMINAL_CENTRAL_SPLIT_X        312.0f
#define TERMINAL_CENTRAL_INPUT_MAX      48
#define TERMINAL_CENTRAL_INPUT_X1       24.0f
#define TERMINAL_CENTRAL_INPUT_Y1       232.0f
#define TERMINAL_CENTRAL_INPUT_X2       296.0f
#define TERMINAL_CENTRAL_INPUT_Y2       248.0f
#define TERMINAL_CENTRAL_BTN_X1         320.0f
#define TERMINAL_CENTRAL_BTN_Y1         232.0f
#define TERMINAL_CENTRAL_BTN_X2         456.0f
#define TERMINAL_CENTRAL_BTN_Y2         248.0f
#define TERMINAL_CENTRAL_MAX_LINHAS     64
#define TERMINAL_CENTRAL_LINHA_MAX      128
#define TERMINAL_CENTRAL_SCROLLBAR_W    6.0f
#define TERMINAL_CENTRAL_FONTE_ESCALA   0.80f

// ============================================================================
// SALA 19 (AREA COMUM) - ALAVANCA + MAQUINA DE REFRIGERANTE + REFRATARIO_BLINDADO
// Micro-ajustes: posições, dimensões, ângulos, tempos e constantes de física.
// ============================================================================
#define SALA19_SALA_ID                      19

/* Refratario_Blindado (spawna no chão da sala 19) */
#define REFRATARIO_SALA_ID                  SALA19_SALA_ID
#define REFRATARIO_SPAWN_X                  110.0f
#define REFRATARIO_SPAWN_Y                  239.0f  /* centro Y no chão (254 - h/2) */
#define SALA19_REFRATARIO_RAIO_VISAO        520.0f  /* percepção ampliada na sala 19 */
#define SALA19_REFRATARIO_DETECCAO_VERTICAL 220.0f  /* detecta jogador em escadas/plataformas */
#define SALA19_REFRATARIO_AGRO_FRAMES       1800    /* perseguição persistente após avistar (~30s a 60fps) */

/* Escadas da sala 19 (padrão sala 1: degraus/rampas com w=32,h=32, direcao=-1, sem colisão por trás) */
#define SALA19_ESCADA1_X                    2096.0f
#define SALA19_ESCADA1_Y                    222.0f
#define SALA19_ESCADA1_W                    32.0f
#define SALA19_ESCADA1_H                    32.0f
#define SALA19_ESCADA1_DIR                  (1)
#define SALA19_ESCADA1_DUP_X                296.0f
#define SALA19_ESCADA1_DUP_Y                158.0f
#define SALA19_ESCADA1_DUP_W                96.0f
#define SALA19_ESCADA1_DUP_H                96.0f
#define SALA19_ESCADA1_DUP_DIR              (1)
#define SALA19_ESCADA1_DUP_INVISIVEL        1
#define SALA19_ESCADA2_X                    3028.0f
#define SALA19_ESCADA2_Y                    190.0f
#define SALA19_ESCADA2_W                    32.0f
#define SALA19_ESCADA2_H                    32.0f
#define SALA19_ESCADA2_DIR                  (1)
#define SALA19_ESCADA3_X                    3060.0f
#define SALA19_ESCADA3_Y                    158.0f
#define SALA19_ESCADA3_W                    32.0f
#define SALA19_ESCADA3_H                    32.0f
#define SALA19_ESCADA3_DIR                  (1)

/* Plataformas fixas sala 19 (micro-ajuste rápido de posição/tamanho) */
#define SALA19_PLAT_FIXA_X                  128.0f
#define SALA19_PLAT_FIXA_Y                  158.0f
#define SALA19_PLAT_FIXA_W                  352.0f
#define SALA19_PLAT_FIXA_H                  8.0f
#define SALA19_PLAT_EXTRA1_X                328.0f
#define SALA19_PLAT_EXTRA1_Y                222.0f
#define SALA19_PLAT_EXTRA1_W                32.0f
#define SALA19_PLAT_EXTRA1_H                8.0f
#define SALA19_PLAT_EXTRA2_X                360.0f
#define SALA19_PLAT_EXTRA2_Y                190.0f
#define SALA19_PLAT_EXTRA2_W                32.0f
#define SALA19_PLAT_EXTRA2_H                8.0f

/* Plataforma-alavanca: comprimento 128 (meia=64), 10° anti-horário inicial. Pivô é apoio.
   Trigger = ponta mais alta (oposta à máquina). Sinal +1 = extremidade (+cos,+sin) a partir do pivô. */
#define SALA19_ALAVANCA_PIVO_X              70.0f
#define SALA19_ALAVANCA_PIVO_Y              240.0f
#define SALA19_ALAVANCA_COMPRIMENTO         128.0f
#define SALA19_ALAVANCA_MEIA_COMPRIMENTO    (SALA19_ALAVANCA_COMPRIMENTO * 0.5f)
#define SALA19_ALAVANCA_ESPESSURA           8.0f   /* espessura visual/textura da prancha (metade superior 8px de 16px) */
#define SALA19_ALAVANCA_ANGULO_INICIAL_RAD  (-0.17453292519f) /* 10° anti-horário */
#define SALA19_ALAVANCA_ANGULO_JOGADOR_RAD  (0.08726646260f)  /* +15° do inicial (parcial, peso insuficiente) */
#define SALA19_ALAVANCA_ANGULO_INIMIGO_RAD  (1.39626340160f)  /* 90° horário a partir do inicial (10° -> -80° = +90° sentido horário) */
#define SALA19_ALAVANCA_ANIM_DURACAO_SEG    0.5f   /* animação suave nem brusca nem lenta */
#define SALA19_ALAVANCA_PONTA_TRIGGER_SINAL 1.0f   /* +1 = extremidade (+cos,+sin) é a ponta alta/trigger; máquina fica no lado oposto */
#define SALA19_ALAVANCA_PONTA_TOL_X         20.0f  /* tolerância X para detectar queda na ponta alta */
#define SALA19_ALAVANCA_PONTA_TOL_Y         24.0f  /* tolerância Y acima da ponta alta */

/* Máquina de refrigerante (sprite assets/sprites/maquina.png, fallback primitivo) */
#define MAQUINA_REFRI_SALA_ID               SALA19_SALA_ID
#define MAQUINA_REFRI_W                     45.0f
#define MAQUINA_REFRI_H                     80.0f
#define MAQUINA_REFRI_GRAVIDADE             0.30f
#define MAQUINA_REFRI_TEMPO_VOO_SEG         0.90f
#define MAQUINA_REFRI_ARCO_EXTRA_Y          70.0f
#define MAQUINA_REFRI_OFFSCREEN_MARGEM      48.0f
#define MAQUINA_REFRI_HITBOX_INFLAR_X       0.0f  /* ajuste fino de hitbox letal */
#define MAQUINA_REFRI_HITBOX_INFLAR_Y       0.0f
#define MAQUINA_REFRI_ANGULO_VOO_RAD        (1.57079632679f) /* 90° durante o voo */
#define MAQUINA_REFRI_ANGULO_POUSO_RAD      (1.57079632679f) /* 90° tombada no chão */
#define MAQUINA_REFRI_ROTACAO_VEL_RAD       (3.14159265359f) /* velocidade de rotação em voo (rad/s) */
#define MAQUINA_REFRI_CHAO_Y                254.0f /* linha do chão da sala 19 para pouso */
#define MAQUINA_REFRI_POUSO_OFFSET_Y        0.0f   /* ajuste fino: + desce, - sobe (após cálculo rotacionado) */

// ============================================================================
// CONFIGURAÇÕES DA CUTSCENE DE ABERTURA (Fáceis de ajustar manualmente)
// ============================================================================
// Etapa 1: Rotação gradual de estacao.png durante o zoom (0° no início -> +45° no final)
// No Allegro 5: valor POSITIVO (+45.0f graus = +ALLEGRO_PI / 4.0f rad) gira a imagem no sentido horário
// (equivalente a girar a câmera 45° para a esquerda), e valor NEGATIVO gira no sentido anti-horário.
#define ESTACAO_ANGULO_INICIAL_GRAUS    0.0f
#define ESTACAO_ANGULO_FINAL_GRAUS      20.0f
#define ESTACAO_ANGULO_INICIAL_RAD      (ESTACAO_ANGULO_INICIAL_GRAUS * (ALLEGRO_PI / 180.0f))
#define ESTACAO_ANGULO_FINAL_RAD        (ESTACAO_ANGULO_FINAL_GRAUS * (ALLEGRO_PI / 180.0f))

// Aliases de compatibilidade para os ângulos de rotação
#define ESTACAO_ROTACAO_INICIAL_GRAUS   ESTACAO_ANGULO_INICIAL_GRAUS
#define ESTACAO_ROTACAO_FINAL_GRAUS     ESTACAO_ANGULO_FINAL_GRAUS
#define ESTACAO_ROTACAO_INICIAL_RAD     ESTACAO_ANGULO_INICIAL_RAD
#define ESTACAO_ROTACAO_FINAL_RAD       ESTACAO_ANGULO_FINAL_RAD

// Etapa 1: Posição/alvo do zoom em estacao.png em coordenadas NORMALIZADAS (0.0f a 1.0f) da imagem
// (0.50f, 0.50f = centro da imagem; ajuste entre 0.0f e 1.0f para mover o foco na imagem original)
#define ESTACAO_ZOOM_FOCO_X             0.35f
#define ESTACAO_ZOOM_FOCO_Y             0.73f

// Etapa 1: Ajuste fino de offset APÓS a rotação final de 45° (em PIXELS na tela base 480x270)
// +X desloca o foco para a direita na tela | -X desloca para a esquerda
// +Y desloca o foco para baixo na tela     | -Y desloca para cima
#define ESTACAO_ZOOM_OFFSET_X           0.0f
#define ESTACAO_ZOOM_OFFSET_Y           0.0f

// Etapa 1: Escala inicial e escala final do zoom
// (0.0f = escala base sem zoom adicional durante a espera inicial; aproxima até ESTACAO_ZOOM_FINAL enquanto gira)
#define ESTACAO_ZOOM_INICIAL            0.0f
#define ESTACAO_ZOOM_FINAL              6.5f

// Compatibilidade com nomes anteriores de constantes de zoom
#define CUTSCENE_ZOOM_ALVO_X            (ESTACAO_ZOOM_FOCO_X * (float)LARGURA_MAPA)
#define CUTSCENE_ZOOM_ALVO_Y            (ESTACAO_ZOOM_FOCO_Y * (float)ALTURA_MAPA)
#define CUTSCENE_ZOOM_ESCALA_INICIAL    ESTACAO_ZOOM_INICIAL
#define CUTSCENE_ZOOM_ESCALA_FINAL      ESTACAO_ZOOM_FINAL

// Etapa 1: Tempos de pausa inicial, do zoom progressivo e da transição suave para tela preta (em segundos)
#define CUTSCENE_TEMPO_ESPERA_ZOOM      3.0f
#define CUTSCENE_TEMPO_ZOOM             5.0f
#define CUTSCENE_TEMPO_FADE_PRETO       0.8f

// Etapa 1: Opacidade variável de estacao2.png sobre estacao.png (base fixa com alpha = 1.0f)
// CUTSCENE_TEMPO_TROCA_ESTACAO: duração de cada meio-ciclo (0.0 -> 1.0 e 1.0 -> 0.0, em segundos)
// CUTSCENE_TEMPO_FADE_ESTACAO: duração da transição suave de alpha dentro de cada meio-ciclo (em segundos)
#define CUTSCENE_TEMPO_TROCA_ESTACAO    1.5f
#define CUTSCENE_TEMPO_FADE_ESTACAO     0.5f

// Etapa 1: Cometa rápido durante a espera estática inicial (1s a 3s)
#define CUTSCENE_COMETA_INICIO_SEG      1.0f
#define CUTSCENE_COMETA_DURACAO_SEG     1.0f
#define CUTSCENE_COMETA_CAUDA_PX        14
#define CUTSCENE_COMETA_COR_R           0x9A
#define CUTSCENE_COMETA_COR_G           0xD1
#define CUTSCENE_COMETA_COR_B           0xF0

// Etapa 2: Textos do terminal centralizado e alerta de emergência
#define CUTSCENE_NOME_ESTACAO           "ESTACAO ESPACIAL NEURON"
#define CUTSCENE_DATA_HORA              "DATA: 03/12/2112  |  HORA: 14:37"
#define CUTSCENE_TEXTO_ALERTA           "PROTOCOLO DE EMERGENCIA - EVACUACAO IMEDIATA"

// Etapa 2: Tempos de digitação (typewriter), espera com cursor piscando e alerta vermelho (em segundos)
#define CUTSCENE_TEMPO_POR_CHAR         0.045f
#define CUTSCENE_PAUSA_ENTRE_LINHAS     0.35f
#define CUTSCENE_TEMPO_POS_DIGITACAO    2.75f
#define CUTSCENE_TEMPO_ALERTA           2.75f

// Transição para Sala 0: Tempo de fade-in do faxineiro (em segundos)
#define CUTSCENE_TEMPO_FADE_IN_JOGADOR  0.1f

// Etapa 3: Skip com ESC segurado por 2.0 segundos
#define CUTSCENE_TEXTO_SKIP             "[Segure Esc para pular]"
#define CUTSCENE_TEMPO_SKIP_ESC         1.5f

static inline bool sala_eh_hub(int sala) {
    return (sala == 2 || sala == 3 || sala == 6 || sala == 12 || sala == 15);
}

static inline int obter_andar_hub(int sala) {
    switch (sala) {
        case 15: return 1;
        case 12: return 2;
        case 6:  return 3;
        case 3:  return 4;
        case 2:  return 5;
        default: return 0;
    }
}

#define TEMP_ESTACAO 20.0
#define TEMP_JOGADOR 36.0
#define PONTO_DRAPER 525.0f
#define TEMP_INDETERMINADA 99999.0
#define TEMP_INDETERMINADA_CSV 999999.0f
#define MAX_ELEMENTOS 118

enum GameState {
    ESTADO_MENU_PRINCIPAL,
    ESTADO_CONFIRMAR_NOVO_JOGO,
    ESTADO_DIGITAR_NOME,
    ESTADO_CUTSCENE_ABERTURA,
    ESTADO_CONFIGURACOES,
    ESTADO_RECORDES,
    MENU_TABELA_PERIODICA,
    ESTADO_JOGANDO,
    ESTADO_PAUSADO,
    ESTADO_CUTSCENE_FUGA,
    ESTADO_VITORIA
};

enum EtapaCutsceneAbertura {
    CUTSCENE_ETAPA_ZOOM_ESTACAO = 0,
    CUTSCENE_ETAPA_FADE_PRETO,
    CUTSCENE_ETAPA_TERMINAL_DIGITANDO,
    CUTSCENE_ETAPA_TERMINAL_ESPERA,
    CUTSCENE_ETAPA_TERMINAL_ALERTA
};

enum EtapaCutsceneFuga {
    FUGA_ETAPA_SAIDA_SALA = 0,
    FUGA_ETAPA_FADE_OUT_SALA,
    FUGA_ETAPA_ESTACAO_FADE_IN,
    FUGA_ETAPA_ESTACAO,
    FUGA_ETAPA_FADE_OUT_FINAL,
    FUGA_ETAPA_VITORIA
};

enum ConfigSlot {
    SLOT_PULAR = 0,
    SLOT_ESQUERDA,
    SLOT_DIREITA,
    SLOT_ATIRAR,
    SLOT_PEGAR,
    SLOT_SOLTAR,
    SLOT_ENTRAR,
    TOTAL_SLOTS
};

enum EstadoFisico { SOLIDO, LIQUIDO, GASOSO };
enum Direcao { DIR_ESQUERDA = 0, DIR_DIREITA = 1 };
enum TipoFrame { FRAME_IDLE = 0, FRAME_BRE = 1, FRAME_WALK1 = 2, FRAME_WALK2 = 3 };

enum ModoScanner {
    SCANNER_FECHADO = 0,
    SCANNER_ESCANEANDO,
    SCANNER_DETALHES,
    SCANNER_MENU
};

enum ModoContexto {
    CONTEXTO_NENHUM = 0,
    CONTEXTO_SALA1_ZOOM_SCAN,
    CONTEXTO_SCAN_ZOOM,
    CONTEXTO_FALA_FAXINEIRO,
    CONTEXTO_IMA_ZOOM
};

enum AlvoZoomContexto {
    ZOOM_ALVO_NENHUM = 0,
    ZOOM_ALVO_INIMIGO,
    ZOOM_ALVO_JOGADOR
};

#define CONTEXTO_TEMPO_BLOQUEIO_INPUT 1.0f
#define CONTEXTO_ZOOM_FATOR           2.0f
#define CONTEXTO_ZOOM_DURACAO_SEG     0.85f
#define CONTEXTO_ZOOM_OUT_DURACAO_SEG 0.65f

// Tempo de exibição do indicador "!" quando qualquer inimigo percebe o jogador (em segundos)
#define INIMIGO_TEMPO_ALERTA_SEG      1.5f

// Sala 1: Posição fixa do inimigo perto do final da sala à direita
#define SALA1_INIMIGO_SPAWN_X         420.0f
#define SALA1_INIMIGO_SPAWN_CHAO_Y    254.0f
#define SALA1_INIMIGO_SPAWN_Y         (SALA1_INIMIGO_SPAWN_CHAO_Y - 15.0f)

// Sala 4 (Depósito Químico): Cápsula de Decaimento Nuclear e Tablet Caído no Chão
#define DEPOSITO_SALA_ID              4
#define DEPOSITO_CHAO_Y               254.0f
#define DEPOSITO_TABLET_X             215.0f
#define DEPOSITO_TABLET_Y             DEPOSITO_CHAO_Y
#define DEPOSITO_TABLET_W             8.0f
#define DEPOSITO_TABLET_H             6.0f
#define DEPOSITO_TABLET_RAIO_PROMPT   28.0f
#define DEPOSITO_TABLET_RAIO_ACAO     32.0f
#define DEPOSITO_TABLET_RAIO_FECHAR   40.0f
#define DEPOSITO_CAPSULA_X            260.0f
#define DEPOSITO_CAPSULA_W            10.0f
#define DEPOSITO_CAPSULA_H            10.0f
#define DEPOSITO_CAPSULA_Y            (DEPOSITO_CHAO_Y - (DEPOSITO_CAPSULA_H * 0.5f))
#define DEPOSITO_CAPSULA_RAD_POR_SEG  25.0f

// Configurações visuais do balão de fala do faxineiro (escala da fonte e bloco compacto)
#define BALAO_FALA_ESCALA_FONTE       0.5f
#define BALAO_FALA_LARGURA_MAX_TEXTO  64.0f
#define BALAO_FALA_PAD_X              4.0f
#define BALAO_FALA_PAD_Y              3.5f
#define BALAO_FALA_ESPACO_LINHA       2.0f
#define BALAO_FALA_MAX_LINHAS         8

#define SCANNER_PAINEL_X 347.0f
#define SCANNER_PAINEL_Y 6.0f
#define SCANNER_PAINEL_W 127.0f
#define SCANNER_PAINEL_H 123.0f

#define SCANNER_BTN_VOLTAR_X (SCANNER_PAINEL_X + 4.0f)
#define SCANNER_BTN_VOLTAR_Y (SCANNER_PAINEL_Y + 3.0f)
#define SCANNER_BTN_VOLTAR_W 35.0f
#define SCANNER_BTN_VOLTAR_H 8.0f

#define SCANNER_BTN_FECHAR_X (SCANNER_PAINEL_X + SCANNER_PAINEL_W - 11.0f)
#define SCANNER_BTN_FECHAR_Y (SCANNER_PAINEL_Y + 3.0f)
#define SCANNER_BTN_FECHAR_W 8.0f
#define SCANNER_BTN_FECHAR_H 8.0f

#define SCANNER_MENU_LIST_Y (SCANNER_PAINEL_Y + 22.0f)
#define SCANNER_MENU_ITEM_H 15.0f
#define SCANNER_MENU_ITEM_GAP 1.5f
#define SCANNER_MENU_ITEM_W (SCANNER_PAINEL_W - 8.0f)
#define SCANNER_MENU_ITEM_X (SCANNER_PAINEL_X + 4.0f)
#define SCANNER_TEMPO_AUTO_FECHAR_SEG 10.0f

enum TipoProjetil { PROJETIL_AGUA, PROJETIL_FOGO, PROJETIL_NORMAL };
enum TipoArma { ARMA_NENHUMA = -1, ARMA_MOP = 0, ARMA_SOPRADOR = 1, ARMA_IMA = 2 };
enum TipoParticula {
    PARTICULA_GOTA = 0,
    PARTICULA_VAPOR = 1,
    PARTICULA_CALOR = 2,
    PARTICULA_EXPLOSAO = 3,
    PARTICULA_CHOQUE = 4,
    PARTICULA_NUVEM_RAD = 5,
    PARTICULA_NUVEM_ACIDA = 6
};

#define MAX_MARCAS_FULIGEM 16

typedef struct {
    bool ativo;
    int sala;
    float x, y;
    int semente;
} MarcaFuligem;

typedef struct {
    float x, y;
    float vx, vy;
    float vida;
    float vida_maxima;
    int tipo;
    ALLEGRO_COLOR cor;
    float tamanho;
    float largura;
    float altura;
    bool ativa;
} Particula;

typedef struct {
    float eixo_x;
    bool pulo;
    bool atirando;
    bool acao_pegar;
    bool acao_soltar;
    bool acao_entrar;
    bool acao_descer;
    bool f3_pressionado;
} Input;

typedef struct {
    int tecla_pular;
    int tecla_esquerda;
    int tecla_direita;
    int tecla_atirar;
    int tecla_pegar;
    int tecla_soltar;
    int tecla_entrar;
} Controles;

typedef struct {
    float x, y;
    bool jogador_perto;
    bool jogador_dentro;
    float negado_timer;
} NaveSala18;

#define MAX_RECORDES 10

typedef struct {
    char nome[32];
    float tempo;
} RecordeRun;

typedef struct {
    float x, y;
    float w, h;
    float body_w, body_h;
    float velocidade;
    float vel_y;
    bool no_chao;
    int direcao_atual;
    int cooldown;

    ALLEGRO_BITMAP *sprites[4];
    bool esta_andando;
    int frame_atual;
    int tempo_animacao;

    bool possui_arma;
    bool possui_mop;
    bool possui_soprador;
    bool possui_ima;
    bool ima_ativo;
    bool escalando;
    int arma_equipada;
    int arma_slot_1;
    int arma_slot_2;
    int arma_slot_3;
    float barra_vida;
    float barra_radio;
    float barra_agua;
    float barra_bateria;
    int refil_agua_qtd;
    int bateria_qtd;
    int timer_dano;
    bool morreu;
    bool debug_invulneravel;

    bool possui_scanner;
    bool scanner_ativo;
    float vel_x_knockback;
    int timer_efeito_termico;
    int timer_atravessar_plat;
    float alpha_spawn;
    bool tutorial_sala1_feito;
    bool tutorial_ima_feito;
} Jogador;

typedef struct {
    float x, y;
    float w, h;
    int sala;
    bool atravessavel;
} Plataforma;

typedef struct {
    float x, y;
    float w, h;
    int sala;
    int direcao;
} Escada;

#define PORTA_TIPO_INVISIVEL_DEBUG 3
#define PORTA_TIPO_DEBUG_ATIVA     4

typedef struct {
    float x, y;
    float w, h;
    int sala_origem;
    int destino_sala;
    bool jogador_perto;
    int timer_animacao;
    int tipo;
} Porta;

enum TipoElevador {
    ELEVADOR_INDUSTRIAL = 0,
    ELEVADOR_CARGA = 0
};

typedef struct {
    float x, y;
    float w, h;
    int sala;
    int tipo;
} Elevador;

typedef struct {
    float x, y;
    char texto[64];
    float alpha;
    int timer;
    bool ativo;
    ALLEGRO_COLOR cor;
} TextoFlutuante;

typedef struct {
    float x, y;
    float vel_y;
    float raio_interacao;
    bool no_chao;
    int sala_origem;
    ALLEGRO_BITMAP *sprite;
    float cooldown_aviso;
} Item;

typedef struct {
    float x, y;
    float w, h;
    bool ativo;
} Soprador;

typedef struct {
    float x, y;
    float w, h;
    int sala;
    bool ativo;
    float cooldown_aviso;
} Coletavel;

typedef struct {
    float x, y;
    float vel_x;
    bool ativo;
    int tipo;
} Projetil;

enum TipoReacaoAgua {
    REACAO_RESFRIAMENTO_4X = 0,
    REACAO_EXPLOSAO_VIOLENTA,
    REACAO_CHAMA_EXOTERMICA,
    REACAO_EFERVESCENCIA_H2,
    REACAO_EMPURRAO_GASOSO,
    REACAO_MODERACAO_NUCLEAR,
    REACAO_NUVEM_ACIDA,
    REACAO_SALPICO_IMISCIVEL,
    REACAO_VAPOR_RADIOATIVO,
    REACAO_OUTRA
};

enum GrupoGameplay {
    GRUPO_GP_NENHUM = 0,
    GRUPO_GP_BOSS_ZERO,
    GRUPO_GP_METAL_TERMO_FASE1,
    GRUPO_GP_MAGNETICO,
    GRUPO_GP_ESTRUTURAL_CONDUTOR,
    GRUPO_GP_INSTAVEL_DECAIMENTO,
    GRUPO_GP_REATIVO_AGUA,
    GRUPO_GP_METAL_BAIXA_FUSAO,
    GRUPO_GP_GAS,
    GRUPO_GP_LIQUIDO,
    GRUPO_GP_VOLATIL_SUBLIMADOR,
    GRUPO_GP_TERRA_RARA_SEMICONDUTOR,
    GRUPO_GP_REFRATARIO_BLINDADO,
    GRUPO_GP_RADIOATIVO_FISSIL
};

typedef struct {
    int numero_atomico;
    char simbolo[5];
    char nome[30];
    int periodo;
    char grupo_familia[50];
    char categoria[50];
    int estado_fisico_20C;
    bool magnetico;
    bool radioativo;
    float ponto_fusao;
    float ponto_ebulicao;
    float pontos_de_vida_dureza;
    char estavel_argonio[8];
    char grupo_gameplay[32];
    char reacao_agua[32];
    int cor_r;
    int cor_g;
    int cor_b;
    int tipo_reacao_agua;
    bool explode_na_agua;
    int tipo_grupo_gameplay;
} DadosElemento;

extern DadosElemento tabela_periodica[MAX_ELEMENTOS + 1];
extern int g_ticks_hover_itens;

typedef struct {
    float x, y;
    float w, h;

    float velocidade;
    float vel_y;
    float vel_x_atual;
    bool no_chao;

    int sala_origem;
    float alvo_x;

    float raio_visao;

    int numero_atomico;

    float hp;
    float hp_max;
    bool morto;
    bool ativo;

    float temperatura;
    float agua_atual;
    float timer_poca_estufa;
    bool recebendo_calor;
    bool recebendo_calor_jogador;
    bool recebendo_calor_soprador;
    int estado_atual;
    ALLEGRO_COLOR cor;

    int tipo_reacao_agua;
    bool explode_na_agua;
    int tipo_grupo_gameplay;

    ALLEGRO_BITMAP *sprites_normal[5];
    ALLEGRO_BITMAP *sprites_bre[5];
    ALLEGRO_BITMAP *sprite_olho;
    ALLEGRO_BITMAP *sprite_olho_m;
    int frame_atual;
    int tempo_animacao;
    int frame_animacao;
    int direcao_atual;
    int timer_resfriamento;

    int timer_agro;
    int timer_patrulha;
    float timer_alerta;
    bool alerta_jogador_ativo;

    float timer_eletrificado;
    float timer_cooldown_choque;
    bool sendo_atraido_ima;
    bool preso_topo_escada;
    bool ima_normalizado;
    float vel_x_arremesso;
    int bateria_acoplada; /* indice em baterias[] ou -1 */
    bool caindo_pos_gasoso; /* caiu por resfriamento apos estado gasoso */

    bool boss_fragmento_ativo[BOSS_ZERO_FRAGMENTOS];
    int boss_fragmento_estado[BOSS_ZERO_FRAGMENTOS];
    float boss_fragmento_angulo[BOSS_ZERO_FRAGMENTOS];
    float boss_fragmento_x[BOSS_ZERO_FRAGMENTOS];
    float boss_fragmento_y[BOSS_ZERO_FRAGMENTOS];
    float boss_fragmento_vx[BOSS_ZERO_FRAGMENTOS];
    float boss_fragmento_vy[BOSS_ZERO_FRAGMENTOS];
    float boss_fragmento_tempo[BOSS_ZERO_FRAGMENTOS];
    int boss_fragmentos_ativos;
    float boss_timer_lancamento;
    float boss_timer_trilha;
    bool boss_colapsando;
    float boss_colapso_timer;
    float boss_vitoria_timer;
    float boss_travessia_timer;
    float boss_flash_timer;

    int boss_fase;
    float boss_fase2_tempo;
    int boss_ataque_atual;
    int boss_ataque_seguinte;
    float boss_ataque_timer;
    float boss_intervalo_timer;
    float boss_investida_dx;
    float boss_investida_dy;
    float boss_investida_timer;
    int boss_fragmento_ataque;
    bool boss_porta_bloqueada;
    bool boss_entrada_feita;
    int boss_entrada_estado;
    float boss_entrada_timer;
    int boss_fragmento_porta;
    bool boss_exposto;
    bool boss_canalizando;
    bool boss_atordoado;
    float boss_atordoado_timer;
    float boss_zigzag_timer;
    float boss_zigzag_direcao;
    float boss_flutuacao_fase;
    bool boss_alternar_ataque_fase2;
} Inimigo;

static inline bool inimigo_preso_laboratorio(const Inimigo *inimigo) {
    return inimigo != NULL &&
           (inimigo->sala_origem == LAB_LIQUIDO_SALA_ID ||
            inimigo->sala_origem == LAB_GASOSO_SALA_ID);
}

#endif

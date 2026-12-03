#ifndef FALAS_H
#define FALAS_H

// ============================================================================
// CENTRAL DE FALAS, PENSAMENTOS E INSPEÇÕES DO FAXINEIRO
// Edite as strings abaixo para alterar manualmente qualquer fala do personagem.
// - Balões de fala (FALA_*): limite de 95 caracteres (buffer char[96], UTF-8).
// - Textos flutuantes (FALA_FLUTUANTE_*): limite de 63 caracteres (buffer char[64]).
// ============================================================================

// 1. Falas do Balão de Diálogo Pós-Scan Químico (Sala 1 e Gerais)
#define FALA_SCAN_CESIO                     "Jurava que era radioativo"
#define FALA_SCAN_REACAO_EXPLOSAO           "Aparentemente não foi só uma turbulência"
#define FALA_SCAN_REACAO_RESFRIAMENTO       "Aparentemente não foi só uma turbulência"
#define FALA_SCAN_REACAO_PADRAO             "Nada"

// 2. Falas do Balão de Diálogo na Escadaria 4 (Sala 29 - Inimigo Magnético Entalado)
#define FALA_INIMIGO_ENTALADO_INICIAL       "Preciso de algo mais forte pra puxar"
#define FALA_INIMIGO_ENTALADO_REPETIDO      "Ainda preso"

// 3. Reações Curtas Flutuantes de Interação com Ambiente, Armas e Inventário
#define FALA_FLUTUANTE_ELEVADOR_SEM_ENERGIA "* Sem energia *"
#define FALA_FLUTUANTE_SEM_AGUA             "* Sem água *"
#define FALA_FLUTUANTE_SEM_BATERIA          "* Sem bateria *"
#define FALA_FLUTUANTE_SEM_ESPACO           "* Sem espaco *"
#define FALA_FLUTUANTE_PEGAR_MOP            "* Esfregão *"
#define FALA_FLUTUANTE_PEGAR_SOPRADOR       "* Soprador termico *"
#define FALA_FLUTUANTE_PEGAR_IMA            "* Eletro imã *"
#define FALA_FLUTUANTE_PEGAR_REFIL_AGUA     "* Refil de agua *"
#define FALA_FLUTUANTE_PEGAR_BATERIA        "* Bateria *"
#define FALA_PORTA_SALA19_BLOQUEADA         "* Bloqueado *"

// 3a. Falas de Introdução ao iniciar um novo jogo (exibidas em sequência)
#define FALA_INTRO_NOVO_JOGO_1              "Nada melhor que uma soneca depois do almoço"
#define FALA_INTRO_NOVO_JOGO_2              "Isso tudo bagunçado, deve ter acontecido outra turbulência"
#define FALA_INTRO_NOVO_JOGO_DURACAO_SEG    3.5f

// 4. Prompts de Contexto/Zoom e Inspeção de Ambiente
#define FALA_PROMPT_ZOOM_SCAN               "[T para scanear]"
#define FALA_PROMPT_ZOOM_IMA                "Eletro Imã"
#define FALA_TERMINAL_SALA9_TITULO          "PROTOCOLO DE EMERGENCIA"
#define FALA_TERMINAL_SALA9_MSG             "ENTRADAS E SAIDAS LACRADAS"
#define FALA_TABLET_DEPOSITO_TITULO         "REGISTRO DE CONTENCAO - DEPÓSITO QUÍMICO"
#define FALA_TABLET_DEPOSITO_MSG            "A cápsula amarela no chão guarda um material altamente instável em decaimento. Não encoste: o contato direto sobe a radiação na hora. Se encostar, tome uma pílula de antirradiação."

// 5. Terminal da Central (Sala 21) - Dialogo Neuron/Central e SecurityAI
#define FALA_TERMINAL_CENTRAL_TITULO        "COMUNICACAO - CENTRAL"
#define FALA_TERMINAL_CENTRAL_L1            "NEURON: problema com o projeto elemento 0, no momento da concepção causou um forte tremor na estação e instabilidade na energia, muitos equipamentos danificados"
#define FALA_TERMINAL_CENTRAL_L2            "CENTRAL: Evacuem imediatamente e ativem o protocolo de segurança"
#define FALA_TERMINAL_CENTRAL_L3            "NEURON: Não estamos conseguindo achar o zelador"
#define FALA_TERMINAL_CENTRAL_L4            "CENTRAL: Retornem mesmo assim, enviaremos outro caso necessário"
#define FALA_TERMINAL_CENTRAL_SAIR          "[Esq] Sair"
#define FALA_TERMINAL_CENTRAL_BTN           "Cancelar protocolo"
#define FALA_TERMINAL_CENTRAL_NEGADO        "Ameaca existente - Laboratorio de Solidos - Cancelamento negado"
#define FALA_TERMINAL_CENTRAL_LIBERADO      "Protocolo cancelado - Saida de evacuacao liberada"
#define FALA_BOSS_ZERO_NOME                 "Elemento 0"
#define FALA_BOSS_ZERO_NEUTRALIZADO         "Ameaça neutralizada"
#define FALA_BOSS_ZERO_SAIDA_BLOQUEADA      "SAIDA BLOQUEADA: DERROTE O ELEMENTO 0."
#define FALA_TERMINAL_CENTRAL_AGUARDANDO    "CENTRAL:..."
#define FALA_TERMINAL_CENTRAL_RESPOSTA      "CENTRAL: Caro Zelador, que bom que está vivo, enviaremos uma equipe de resgate em até 9 dias úteis"
#define FALA_TERMINAL_CENTRAL_INPUT_HINT    "Digite e pressione ENTER"
#define FALA_TERMINAL_SECURITYAI_TITULO     "SecurityAI"
#define FALA_TERMINAL_SECURITYAI_STATUS     "AMEAÇA DETECTADA"
#define FALA_TERMINAL_SECURITYAI_AGUARDO    "-Protocolo de emergência iniciado"
#define FALA_EVACUACAO_BLOQUEADA            "SAIDA DE EVACUACAO BLOQUEADA: CANCELE O PROTOCOLO NA CENTRAL."

// 6. Sala 18: mini nave de fuga e tela final
#define FALA_NAVE_ACESSO_NEGADO             "[Acesso negado - Protocolo de segurança]"
#define FALA_NAVE_DECOLANDO                 "[Decolando]"
#define FALA_NAVE_PROMPT_ENTRAR             "[E] Entrar"
#define FALA_NAVE_PROMPT_DENTRO             "[Esc] Sair   [Enter] Decolar"
#define FALA_VITORIA_TITULO                 "VOCÊ ESCAPOU"
#define FALA_VITORIA_SUBTITULO              "A estação foi evacuada com sucesso."
#define FALA_VITORIA_NOVO_JOGO              "[Novo Jogo]"
#define FALA_VITORIA_MENU_PRINCIPAL         "[Menu Principal]"

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "game.h"

static void configurar_diretorio_base(void) {
#ifdef _WIN32
    char exe_path[MAX_PATH] = {0};
    DWORD len = GetModuleFileNameA(NULL, exe_path, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return;
    for (DWORD i = len; i > 0; i--) {
        if (exe_path[i - 1] == '\\' || exe_path[i - 1] == '/') {
            exe_path[i - 1] = '\0';
            break;
        }
    }
    /* Procura a raiz do projeto (que contem assets/elementos.csv) subindo a partir
       do diretorio do executavel. Assim dist/jogo.exe usa exatamente os mesmos
       assets/save.dat/progresso_tabela.dat que a compilacao manual. */
    char dir[MAX_PATH];
    strncpy(dir, exe_path, MAX_PATH - 1);
    dir[MAX_PATH - 1] = '\0';
    for (int nivel = 0; nivel < 5; nivel++) {
        SetCurrentDirectoryA(dir);
        if (GetFileAttributesA("assets\\elementos.csv") != INVALID_FILE_ATTRIBUTES) return;
        int n = (int)strlen(dir);
        int corte = -1;
        for (int i = n - 1; i > 0; i--) {
            if (dir[i] == '\\' || dir[i] == '/') { corte = i; break; }
        }
        if (corte <= 0) break;
        dir[corte] = '\0';
    }
    /* fallback: restaura diretorio do exe */
    SetCurrentDirectoryA(exe_path);
#endif
}

int main(void) {
    configurar_diretorio_base();
    srand((unsigned int)time(NULL));
    (void)rand();

    Game game = {0};
    if (!game_init(&game)) {
        fprintf(stderr, "[ERRO] game_init falhou.\n");
        return -1;
    }

    game_run(&game);
    game_cleanup(&game);

    return 0;
}

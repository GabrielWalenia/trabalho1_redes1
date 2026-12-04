#ifndef __FUNCOES__
#define __FUNCOES__

#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>

// Muda de diretorio e retorna o caminho do diretorio para o qual mudou.
// Em caso de erro, não muda de diretorio e retorna o caminho do diretorio atual.
char *func_CD(char *caminho, char *buf, size_t tamanho);

// Escreve na tela o conteúdo de um diretorio. Retorna -1 em caso de erro.
int func_LS(const char *caminho, char *buf, size_t tamanho);

// func_LS com opção de flags.
int func_LSF(const char *caminho, int flag_a, int flag_l);

int print_dir_atual(char *dir, int tamanho);

// Mudar os parãmetros se necessario.
int func_PUT(int socket, char *caminho);

// Retorna o tamanho do arquivo
long retorna_tamanho(char *nomeArquivo);

// Função para receber arquivos do func_PUT.
int func_GET(int socket, char *nomeArquivo);

// Função para mudar e diretorio localmente.
int executa_lcd(char *caminho);

// Função para exibir o conteudo de um diretório localmente.
int executa_lls(void);

#endif
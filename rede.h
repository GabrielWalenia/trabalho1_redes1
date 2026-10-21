#ifndef __REDE__
#define __REDE__

// cria o raw socket, permitindo a comunicação entre dois computadores
int cria_raw_socket(char *nome_interface_rede);

// envia a mensagem m da origem para o destino
int envia_mensagem(int soquete, unsigned char *m, unsigned char *origem, unsigned char *destino);

// recebe a mensagem no soquete s
int recebe_mensagem(int soquete, int timeoutMillis, char *buffer, int tamanho_buffer);

// Le e decodifica a mensagem
int le_mensagem(unsigned char *mensagem);

// fecha o soquete
int fechar_socket(int soquete);

#endif

# Variáveis de Compilação
CC = gcc
CFLAGS = -Wall -Wextra

# Arquivos de biblioteca (Objetos)
LIBS_OBJ = pacote.o rede.o

# Alvos principais
all: servidor cliente

# Compilação do Servidor
# Ele depende do servidor.c e do objeto da biblioteca ethernet
servidor: server.c $(LIBS_OBJ)
	$(CC) $(CFLAGS) server.c $(LIBS_OBJ) -o servidor

# Compilação do Cliente
cliente: client.c $(LIBS_OBJ)
	$(CC) $(CFLAGS) client.c $(LIBS_OBJ) -o cliente


# Limpeza dos arquivos temporários
clean:
	rm -f servidor cliente pacote.o rede.o

# Para rodar de forma prática (ajuste os nomes se necessário)
run-server:
	sudo ip netns exec ns1 ./servidor 

run-client:
	sudo ip netns exec ns2 ./cliente 
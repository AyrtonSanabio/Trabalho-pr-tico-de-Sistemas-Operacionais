// rush.h
#ifndef RUSH_H
#define RUSH_H

#define TAMANHO_MAXIMO_COMANDO 1024
#define QUANTIDADE_MAXIMA_ARGUMENTOS 100
#define EXTREMIDADE_LEITURA 0
#define EXTREMIDADE_ESCRITA 1

int analisar_segmento_comando(char *segmento, char **argumentos, int *fd_entrada, int *fd_saida);

#endif // RUSH_H

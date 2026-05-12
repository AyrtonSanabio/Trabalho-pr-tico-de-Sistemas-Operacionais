#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include "rush.h"


/*
  Essa função faz o parsing de uma linha de comando (ex: "cat < in.txt > out.txt").
 
  Ela recebe como parâmetros:
  - segmento: representa uma string única mutável contendo os comandos que será alterada por strtok.
  - argumentos: vetor de strings que será preenchido para uso do execvp.
  - fd_entrada: recebe o descritor de arquivo aberto após "<" 
  - fd_saida: recebe o descritor de arquivo aberto após ">"
 
  A função retorna  quantidade de argumentos reais encontrados (sem contar com o NULL final).
 
  Funcionamento da função:
  - Tokeniza por espaço/tabulação/quebra de linha.
  - Quando encontra "<", lê o próximo token como nome de arquivo e abre em O_RDONLY.
  - Quando encontra ">", lê o próximo token como nome de arquivo e abre em escrita, criando/truncando o arquivo (O_WRONLY | O_CREAT | O_TRUNC).
  - Tokens que não são redirecionadores viram argumentos normais.
  - Finaliza o vetor argumentos com NULL que é necessário para execvp.
 
 */


int analisar_segmento_comando(char *segmento, char **argumentos, int *fd_entrada, int *fd_saida) {
    int quantidade_args = 0;
    char *token = strtok(segmento, " \t\n"); 
    while (token != NULL) 
    {
        // Se encontrar "<" o próximo token é um descritor de entrada
        if (strcmp(token, "<") == 0) 
        {
            token = strtok(NULL, " \t\n"); // Continua com o proximo token da mesma string que estavamos manipulando 
            if (!token) 
            {
                fprintf(stderr, "rush: ERRO de sintaxe: esperado arquivo após '<'\n");
                return -1;
            }
            *fd_entrada = open(token, O_RDONLY); 
            if (*fd_entrada < 0) {
                perror("open input");
                return -1; 
            }

        // Se encontrar ">" o próximo token é um descritor de saida
        } 
        else if (strcmp(token, ">") == 0) 
        {
            token = strtok(NULL, " \t\n"); // Continua com o proximo token da mesma string que estavamos manipulando    
            if (!token) 
            {
                fprintf(stderr, "rush: ERRO de sintaxe: esperado arquivo após '>'\n");
                return -1;
            }
            *fd_saida = open(token, O_WRONLY | O_CREAT | O_TRUNC, 0666); 
            if (*fd_saida < 0) {
                perror("open output");
                return -1; 
            }
        } 
        // Se o token não é nem "<" ou ">", é um argumento normal, guarda esse token no vetor de argumentos e incrementa para a próxima posição
        else 
        {
            if (quantidade_args >= QUANTIDADE_MAXIMA_ARGUMENTOS - 1) 
            {
                fprintf(stderr, "rush: quantidade de argumentos excedida\n");
                return -1;
            }
            argumentos[quantidade_args++] = token;
        }
        token = strtok(NULL, " \t\n");  
    }
    argumentos[quantidade_args] = NULL; 
    return quantidade_args; 
}

int main() {
    char linha[TAMANHO_MAXIMO_COMANDO]; 
    char *segmentos[QUANTIDADE_MAXIMA_ARGUMENTOS]; 
    char *argumentos[QUANTIDADE_MAXIMA_ARGUMENTOS]; 

    while (1) {
        
        printf("$ ");

        if (!fgets(linha, sizeof(linha), stdin)) break;

        /*
            strcspn() procura o primeiro caractere de uma string que aparece em outra string.
            "oi" = 'o' 'i' '\n' '\0'
            strcspn(texto, "\n"), retorna = 2, pois "\n" está na posição 2
            Depois texto[2] = '\0';
        */

        // Ou seja, nessa parte, no vetor linha, na posição que strcspn retornar quando encontrar o "\n", troque por "\0"
        // isso evita problemas no parsing/comparacoes - "exit\n" vira "exit" (para comparacao funcionar corretamente)


        linha[strcspn(linha, "\n")] = '\0';

        // Encerra se "exit" estiver nos 4 primeiros caracteres (terceiro parametro de strncmp) E TAMBÉM se o 5 caractere terminar em "\0" ou ' ' ou "\t"
        // Essa segunda condição existe para diferenciar exit de coisas como exiting, em que os 4 primeiros caracteres são justamente exit.
        if (strncmp(linha, "exit", 4) == 0 &&
            (linha[4] == '\0' || linha[4] == ' ' || linha[4] == '\t')) break;
        if (strlen(linha) == 0) continue;  


        

        int total_segmentos = 0; 
        char *segmento = strtok(linha, "|"); 

        while (segmento && total_segmentos < QUANTIDADE_MAXIMA_ARGUMENTOS - 1) {
            segmentos[total_segmentos++] = segmento; 
            segmento = strtok(NULL, "|"); 
        }
        segmentos[total_segmentos] = NULL; 


        // Cria um pipe para cada conexão entre dois comandos, se você tem N comandos, você precisa de N-1 pipes
        int descritores_pipe[QUANTIDADE_MAXIMA_ARGUMENTOS][2]; 

        /* 
            Cria uma matriz de inteiros onde cada linha representa 1 pipe, e cada pipe tem 2 descritores [0] leitura ou [1] escrita
                descritores_pipe[i][0] = ponta de leitura do pipe i
                descritores_pipe[i][1] = ponta de escrita do pipe i
        */
        
        for (int i = 0; i < total_segmentos - 1; i++) {
            if (pipe(descritores_pipe[i]) < 0) {
                perror("pipe"); exit(1);
            }
        }

        pid_t pids_filhos[QUANTIDADE_MAXIMA_ARGUMENTOS]; 

        int filhos_criados = 0;
        int erro_parse = 0;
        for (int i = 0; i < total_segmentos; i++) {

            int fd_entrada = STDIN_FILENO; // 0
            int fd_saida = STDOUT_FILENO; // 1


            // realiza o parsing do segmento/comando atual         
            if (analisar_segmento_comando(segmentos[i], argumentos, &fd_entrada, &fd_saida) < 0) {
                erro_parse = 1;
                break;
            }

            // Se não for o primeiro comando, a entrada vem do pipe anterior
            if (i > 0) fd_entrada = descritores_pipe[i - 1][EXTREMIDADE_LEITURA];
            // Se não é o último comando, saída vai para o pipe atual
            if (i < total_segmentos - 1) fd_saida = descritores_pipe[i][EXTREMIDADE_ESCRITA];


            pids_filhos[i] = fork();
            if (pids_filhos[i] < 0) {
                perror("fork"); exit(1);
            } else if (pids_filhos[i] == 0) {
                if (fd_entrada != STDIN_FILENO) dup2(fd_entrada, STDIN_FILENO);
                if (fd_saida != STDOUT_FILENO) dup2(fd_saida, STDOUT_FILENO);

                for (int j = 0; j < total_segmentos - 1; j++) {
                    close(descritores_pipe[j][EXTREMIDADE_LEITURA]);
                    close(descritores_pipe[j][EXTREMIDADE_ESCRITA]);
                }

                //Substitui o código do processo filho
                execvp(argumentos[0], argumentos);
                perror("execvp");
                exit(1);
            }

            filhos_criados++;
            // Parte executada no processo pai, aqui o pai fecha os pipes, para não manter cópias abertas sem necessidade, pois os FDS já foram entregues ao filho
            if (fd_entrada != STDIN_FILENO) close(fd_entrada);
            if (fd_saida != STDOUT_FILENO) close(fd_saida);
        }

        for (int i = 0; i < total_segmentos - 1; i++) {
            close(descritores_pipe[i][EXTREMIDADE_LEITURA]);
            close(descritores_pipe[i][EXTREMIDADE_ESCRITA]);
        }

        if (erro_parse) {
            for (int i = 0; i < filhos_criados; i++) {
                waitpid(pids_filhos[i], NULL, 0);
            }
            continue;
        }

        for (int i = 0; i < filhos_criados; i++) {
            waitpid(pids_filhos[i], NULL, 0);
        }
    }
    return 0;
}




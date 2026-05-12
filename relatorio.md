# Trabalho 1 - rush (Rudimentary Shell)

## Integrantes
- Ayrton Sanabio
- Felipe Lacerda
- Matheus Henrique Silva

## Resumo do projeto
O `rush` é um interpretador de comandos simples, implementado em C para ambiente Unix/Linux, com foco em criação de processos e comunicação por pipes usando chamadas POSIX.

O programa roda em modo interativo, mostra prompt, lê uma linha de comando, interpreta a entrada e executa os processos filhos que forem necessários. A execução termina quando o usuário digita `exit` no início da linha.

---

## Como compilar e executar
Compilar:

```bash
make
```

Executar:

```bash
./rush
```

Limpar binário:

```bash
make clean
```

O binário gerado é `rush` e não recebe argumentos de linha de comando.

---

## Estruturas e procedimentos principais
Estruturas de dados usadas no `main`:
- `linha`: buffer com o comando digitado.
- `segmentos`: vetor de ponteiros com os comandos separados por `|`.
- `argumentos`: vetor de ponteiros usado no `execvp` (terminado com `NULL`).
- `descritores_pipe`: matriz de pipes para conectar os comandos.
- `pids_filhos`: vetor com os PIDs dos filhos criados.

Procedimentos principais:
- `analisar_segmento_comando(...)`: faz parsing de um segmento, separa argumentos e trata `<` e `>`.
- `strtok(...)`: separa primeiro por `|` (pipeline) e depois por espaço/tab (argumentos).
- `pipe(...)`: cria os canais entre comandos.
- `fork(...)`: cria um processo filho para cada comando.
- `dup2(...)`: redireciona `stdin` e `stdout` quando necessário.
- `execvp(...)`: executa o binário do comando no processo filho.
- `waitpid(...)`: pai aguarda todos os filhos da linha atual terminarem.


## Funcionalidades implementadas
- Prompt interativo (`$ `).
- Comando interno `exit`.
- Execução de comandos com argumentos.
- Pipeline com múltiplos comandos (`|`).
- Redirecionamento de entrada (`<`).
- Redirecionamento de saída (`>`), criando ou sobrescrevendo arquivo.
- Tratamento básico de erros com `perror` e mensagens em `stderr`.
- O parsing foi feito com `strtok` .
- A linha é quebrada primeiro por `|`, depois cada segmento é quebrado por espaços.
- Foi adotado limite máximo de argumentos/comandos via constantes em `rush.h`.
- Em caso de erro de sintaxe em redirecionamento (`<`/`>` sem nome de arquivo), a execução da linha é interrompida.


## Bugs conhecidos, limitações e recursos não implementados
- Não há suporte completo a aspas/escape de shell (ex.: tratamento avançado de `"..."`).
- O comportamento em entradas malformadas foi tratado apenas no nível básico exigido.


## Arquivos entregues
- `rush.c`
- `rush.h`
- `Makefile`
- `relatorio.md` 




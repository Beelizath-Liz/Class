// - Nome: Elizabeth Ferreira
// - Matricula: 26.2.4167
// - Disciplina: Introducao a Programacao (UFOP)
// - Projeto: Potion Sort

#include <stdio.h>  // entrada e saida (printf, scanf, fopen, fread, fwrite, etc.)
#include <stdlib.h> // alocacao dinamica (malloc, calloc, free), rand, srand e qsort
#include <string.h> // manipulacao de strings (strcmp, strlen, strcat, strncat, snprintf)
#include <time.h>   // time() para gerar semente aleatoria

#ifdef _WIN32 // para caso a pessoa esteja no windows, poder usar cores no terminal
    #include <windows.h>
#endif

#define MAX_RANKING 10              // limite de ate 10 jogadores no ranking
#define ARQUIVO_RANKING "ranking.rnk" // nome do arquivo binario do ranking
#define MAX_NOME 51                 // 50 caracteres + '\0' para o nome do jogador
#define MAX_CAMINHO 128             // tamanho maximo do nome/caminho do arquivo de save
#define CAPACIDADE_FRASCO 4         // cada frasco cabe 4 unidades de liquido

typedef struct { // Estrutura reduzida usada apenas para o ranking
    char nome[51];
    int nivel;
    int movimentos;
} Ranking;

typedef struct { // Estrutura usada para criar o perfil e controlar o estado do jogo
    char nome[MAX_NOME];
    int nivel;           // 1 = Facil, 2 = Medio, 3 = Dificil
    int numCores;        // 3, 5 ou 7
    int numFrascos;      // 5, 7 ou 9
    int movimentos;      // Comeca em 0
    int jogoAtivo;       // 1 se ha partida em andamento, 0 caso contrario
    int **frascos;       // Matriz alocada dinamicamente: [numFrascos][CAPACIDADE_FRASCO]
} Partida;

// prototipos das funcoes de menu, interface e terminal
char menu(void); // imprime o menu principal, le a opcao digitada e retorna o caractere
void sobreJogo(void); // exibe objetivo, dificuldades, regras e comandos do jogo
void sobreCriadora(void); // exibe informacoes sobre a criadora e o trabalho de BCC201
void limpar_buffer(void); // limpa o buffer do teclado para evitar sujeira no proximo scanf
void ativarCoresTerminal(void); // ativa suporte a sequencias ANSI no console (especialmente no Windows)
void limparTela(void); // limpa a tela do terminal e joga o cursor para o topo
const char *corFundoANSI(int cor); // retorna a sequencia ANSI de cor correspondente ao numero da cor
const char *nomeCor(int cor); // retorna o nome da cor correspondente ao numero da cor

// prototipos das funcoes de ranking (arquivo binario)
int compararRanking(const void *a, const void *b); // criterio de ordenacao usado pelo qsort no ranking
int registrarNoRanking(const Partida *p); // grava/atualiza o ranking em arquivo binario e retorna a posicao
void exibirRankingSeExistir(void); // le e exibe o ranking salvo, se houver registros

// prototipos das funcoes de memoria e configuracao da partida
void inicializarPartidaVazia(Partida *p); // zera/inicializa os campos da struct Partida
int **alocarFrascos(int numFrascos, int capacidade); // aloca dinamicamente a matriz de frascos
void liberarFrascos(Partida *p); // libera toda a memoria alocada dos frascos e zera o ponteiro
void gerarFrascosAleatorios(Partida *p); // embaralha as cores e preenche os frascos iniciais
void criarperfil(Partida *jogador); // le nome e dificuldade, configura o nivel e cria a partida

// prototipos das funcoes de salvamento, validacao e carregamento (.potion)
void garantirExtensaoPotion(char *destino, size_t tamDestino, const char *entrada); // garante o final ".potion"
int validarFrascosCarregados(int **frascos, int numFrascos, int numCores); // valida valores, sem buracos e 4 de cada cor
int salvarJogo(const Partida *p); // salva o estado da partida em arquivo texto (.potion)
int carregarJogo(Partida *p); // carrega uma partida salva de um arquivo (.potion)

// prototipos das funcoes da mecanica do jogo
int indiceTopo(const Partida *p, int f); // acha o indice do liquido mais alto no frasco f (ou -1 se vazio)
int proximoSlotVazio(const Partida *p, int f); // acha o primeiro slot livre de baixo para cima (ou -1 se cheio)
int moverLiquido(Partida *p, int origemIdx, int destinoIdx, char *msgErro, size_t tamMsg); // valida e executa 1 movimento
int verificarVitoria(const Partida *p); // confere se todos os frascos estao vazios ou completos com 1 cor so
void imprimirFrascos(const Partida *p, const char *mensagemStatus); // desenha os frascos, legenda e avisos
void jogarPartida(Partida *p); // loop principal da partida: le comandos, move liquido e checa vitoria

int main(void) {
    char menuResult;
    Partida jogador;

    ativarCoresTerminal(); // habilita cores ANSI se estiver no Windows
    srand((unsigned int)time(NULL)); // muda a semente aleatoria a cada execucao
    inicializarPartidaVazia(&jogador); // comeca a struct limpa (sem partida ativa e frascos = NULL)

    while (1) {
        menuResult = menu();

        switch (menuResult) {
            case 'n':
            case 'N':
                criarperfil(&jogador); // cria perfil do jogador e monta os frascos
                if (jogador.jogoAtivo == 1) {
                    jogarPartida(&jogador);
                    if (jogador.jogoAtivo == 0) { // so libera se venceu/encerrou a partida de vez
                        liberarFrascos(&jogador);
                    }
                }
                continue;

            case 'c':
            case 'C':
                if (carregarJogo(&jogador) == 1) { // carrega o jogo salvo se abrir, ler e validar sem erro
                    jogarPartida(&jogador);
                    if (jogador.jogoAtivo == 0) {
                        liberarFrascos(&jogador);
                    }
                }
                continue;

            case 's':
            case 'S':
                salvarJogo(&jogador); // salva a partida em andamento, se existir alguma
                continue;

            case 'r':
            case 'R':
                exibirRankingSeExistir(); // mostra o top 10 se existir ranking.rnk
                continue;

            case 'a':
            case 'A':
                sobreJogo(); // exibe regras, niveis e comandos
                continue;

            case '3':
                sobreCriadora(); // exibe informacoes sobre a criadora e o trabalho
                continue;

            case 'x':
            case 'X':
                if (jogador.jogoAtivo == 1 && jogador.frascos != NULL) { // se tem jogo ativo, pergunta se quer salvar
                    char resp;
                    printf("\nHa uma partida em andamento. Deseja salvar antes de sair? (S/N): ");
                    if (scanf(" %c", &resp) == 1) {
                        limpar_buffer();
                        if (resp == 'S' || resp == 's') {
                            salvarJogo(&jogador);
                        }
                    } else {
                        limpar_buffer();
                    }
                }
                liberarFrascos(&jogador); // evita vazamento de memoria ao sair
                printf("\nSaindo do programa...\n");
                return 0;

            default:
                printf("\nOpcao invalida!\n\n"); // qualquer tecla fora do menu da aviso de erro
                continue;
        }
    }
}

void ativarCoresTerminal(void) {
#ifdef _WIN32 // so compila esse trecho no Windows; no Linux o terminal ja entende ANSI direto
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE); // pega o identificador da saida do console
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) { // le as configuracoes atuais do console
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING; // liga a flag de sequencias virtuais ANSI
            SetConsoleMode(hOut, dwMode); // aplica o novo modo no console
        }
    }
#endif
}

void limparTela(void) { // funcao que limpa a tela e volta o cursor pro inicio
    printf("\033[H\033[2J"); // \033[H vai pro topo esquerdo; \033[2J apaga a tela
    fflush(stdout); // forca imprimir na hora sem esperar o buffer encher
}

const char *corFundoANSI(int cor) { // seta a combinacao de cor ANSI para cada numero de liquido
    switch (cor) {
        case 1: return "\033[41m\033[97m"; // Vermelho (fundo vermelho, texto branco)
        case 2: return "\033[42m\033[30m"; // Verde (fundo verde, texto preto)
        case 3: return "\033[43m\033[30m"; // Amarelo (fundo amarelo, texto preto)
        case 4: return "\033[44m\033[97m"; // Azul (fundo azul, texto branco)
        case 5: return "\033[45m\033[97m"; // Roxo / Magenta
        case 6: return "\033[46m\033[30m"; // Ciano
        case 7: return "\033[47m\033[30m"; // Branco
        default: return "\033[0m";        // reseta qualquer formatacao de cor
    }
}

const char *nomeCor(int cor) { // traduz o codigo numerico da cor para o nome por extenso
    switch (cor) {
        case 1: return "Vermelho";
        case 2: return "Verde";
        case 3: return "Amarelo";
        case 4: return "Azul";
        case 5: return "Roxo";
        case 6: return "Ciano";
        case 7: return "Branco";
        default: return "Vazio";
    }
}

void limpar_buffer(void) { // descarta o que sobrou no teclado ate o '\n' ou fim de entrada (EOF)
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

char menu(void) { // imprime o menu principal estilizado em ASCII + ANSI, le a opcao e retorna
    char opcao;

    printf("\n\033[1;35m+====================================================+\033[0m\n");
    printf("\033[1;35m|\033[0m       \033[1;33m***  P O T I O N   S O R T  ***\033[0m              \033[1;35m|\033[0m\n");
    printf("\033[1;35m|\033[0m       \033[0;37mLaboratorio de Pocoes do Alquimista\033[0m        \033[1;35m|\033[0m\n");
    printf("\033[1;35m+====================================================+\033[0m\n");
    printf("\033[1;35m|\033[0m  \033[1;32m[N]\033[0m Novo jogo            \033[1;36m[C]\033[0m Carregar jogo salvo \033[1;35m|\033[0m\n");
    printf("\033[1;35m|\033[0m  \033[1;33m[S]\033[0m Salvar jogo          \033[1;34m[R]\033[0m Visualizar ranking  \033[1;35m|\033[0m\n");
    printf("\033[1;35m|\033[0m  \033[1;35m[A]\033[0m Instrucoes           \033[1;37m[3]\033[0m Sobre a criadora    \033[1;35m|\033[0m\n");
    printf("\033[1;35m+----------------------------------------------------+\033[0m\n");
    printf("\033[1;35m|\033[0m  \033[1;31m[X]\033[0m Sair do programa                                  \033[1;35m|\033[0m\n");
    printf("\033[1;35m+====================================================+\033[0m\n");
    printf("\033[1;33m >> Escolha uma opcao: \033[0m");

    if (scanf(" %c", &opcao) != 1) { // o espaco antes de %c ignora espacos/quebras anteriores
        limpar_buffer();
        return '?';
    }
    limpar_buffer();
    return opcao;
}

void sobreJogo(void) { // exibe objetivo, niveis, regras de movimentacao e comandos
    printf("\n\033[1;35m+==============================================================+\033[0m\n");
    printf("\033[1;35m|\033[0m                    \033[1;33m*** COMO JOGAR ***\033[0m                        \033[1;35m|\033[0m\n");
    printf("\033[1;35m+==============================================================+\033[0m\n");
    printf("Objetivo: Organize os liquidos ate que cada frasco esteja\n");
    printf("vazio ou completamente cheio com 4 unidades da mesma cor.\n\n");
    printf("Niveis de dificuldade:\n");
    printf("  1 - Facil   : 3 cores e 5 frascos (3 cheios, 2 vazios)\n");
    printf("  2 - Medio   : 5 cores e 7 frascos (5 cheios, 2 vazios)\n");
    printf("  3 - Dificil : 7 cores e 9 frascos (7 cheios, 2 vazios)\n\n");
    printf("Regras de movimentacao:\n");
    printf("  1. Informe origem e destino juntos (ex.: 14 move de F1 -> F4).\n");
    printf("  2. Origem e destino devem existir e ser frascos diferentes.\n");
    printf("  3. O frasco de origem nao pode estar vazio.\n");
    printf("  4. O frasco de destino nao pode estar cheio.\n");
    printf("  5. O destino deve estar vazio ou ter o mesmo numero no topo.\n");
    printf("  6. Cada jogada transfere 1 unidade do topo da origem ao destino.\n\n");
    printf("Comandos durante a partida:\n");
    printf("  [12..89] Mover liquido   |   [S] Salvar   |   [0] Voltar ao menu\n");
    printf("\033[1;35m+==============================================================+\033[0m\n\n");
}

void sobreCriadora(void) { // apresentacao da aluna e contexto do trabalho em BCC201
    printf("\n\033[1;35m+==============================================================+\033[0m\n");
    printf("\033[1;35m|\033[0m                  \033[1;33m*** SOBRE A CRIADORA ***\033[0m                    \033[1;35m|\033[0m\n");
    printf("\033[1;35m+==============================================================+\033[0m\n");
    printf("Meu nome e Elizabeth Ferreira, tenho 19 anos e sou estudante\n");
    printf("de Ciencia da Computacao na UFOP.\n");
    printf("Este jogo foi desenvolvido como Trabalho Final da disciplina\n");
    printf("de Introducao a Programacao (BCC201), aplicando alocacao\n");
    printf("dinamica, structs, modularizacao e manipulacao de arquivos.\n");
    printf("\033[1;35m+==============================================================+\033[0m\n\n");
}

int compararRanking(const void *a, const void *b) { // funcao usada pelo qsort para ordenar o ranking
    const Ranking *r1 = (const Ranking *)a; // converte ponteiro generico para struct Ranking
    const Ranking *r2 = (const Ranking *)b;

    if ((*r1).movimentos != (*r2).movimentos) { // 1o criterio: menos movimentos vem primeiro
        return ((*r1).movimentos < (*r2).movimentos) ? -1 : 1;
    }
    if ((*r1).nivel != (*r2).nivel) { // 2o criterio (desempate): nivel maior (dificil -> facil) vem primeiro
        return ((*r1).nivel > (*r2).nivel) ? -1 : 1;
    }
    return strcmp((*r1).nome, (*r2).nome); // 3o criterio: ordem alfabetica do nome
}

int registrarNoRanking(const Partida *p) { // atualiza o arquivo binario ranking.rnk e retorna a colocacao
    Ranking lista[MAX_RANKING + 1]; // espaco pros 10 antigos + 1 novo resultado
    int qtd = 0;

    FILE *fp = fopen(ARQUIVO_RANKING, "rb"); // abre em modo binario de leitura (se ja existir)
    if (fp != NULL) {
        qtd = (int)fread(lista, sizeof(Ranking), MAX_RANKING, fp);
        fclose(fp);
        if (qtd < 0) {
            qtd = 0;
        }
    }

    Ranking novo; // monta o registro enxuto do jogador que venceu
    novo.nome[0] = '\0';
    strncat(novo.nome, (*p).nome, MAX_NOME - 1);
    novo.nivel = (*p).nivel;
    novo.movimentos = (*p).movimentos;

    lista[qtd] = novo; // coloca o novo registro no fim antes de ordenar
    qtd++;

    qsort(lista, (size_t)qtd, sizeof(Ranking), compararRanking); // ordena segundo as regras do trabalho

    int totalSalvar = (qtd > MAX_RANKING) ? MAX_RANKING : qtd; // garante no maximo 10 registros

    fp = fopen(ARQUIVO_RANKING, "wb"); // regrava o arquivo binario atualizado
    if (fp == NULL) {
        printf("Aviso: nao foi possivel salvar o arquivo de ranking '%s'.\n", ARQUIVO_RANKING);
        return -1;
    }
    fwrite(lista, sizeof(Ranking), (size_t)totalSalvar, fp);
    fclose(fp);

    for (int i = 0; i < totalSalvar; i++) { // procura em que posicao (1 a 10) o jogador ficou
        if (strcmp(lista[i].nome, novo.nome) == 0 &&
            lista[i].nivel == novo.nivel &&
            lista[i].movimentos == novo.movimentos) {
            return i + 1;
        }
    }

    return -1; // nao entrou no top 10
}

void exibirRankingSeExistir(void) { // le o arquivo binario de ranking e imprime a tabela do top 10
    FILE *fp = fopen(ARQUIVO_RANKING, "rb");
    if (fp == NULL) {
        printf("\nAinda nao ha registros no ranking.\n");
        return;
    }

    Ranking tab[MAX_RANKING];
    int qtd = (int)fread(tab, sizeof(Ranking), MAX_RANKING, fp);
    fclose(fp);

    if (qtd <= 0) {
        printf("\nAinda nao ha registros no ranking.\n");
        return;
    }

    printf("\n\033[1;34m+========================================================+\033[0m\n");
    printf("\033[1;34m|\033[0m                \033[1;33m*** RANKING TOP %d ***\033[0m                  \033[1;34m|\033[0m\n", MAX_RANKING);
    printf("\033[1;34m+----+----------------------+-----------+----------------+\033[0m\n");
    printf("\033[1;34m|\033[0m #  \033[1;34m|\033[0m Jogador              \033[1;34m|\033[0m Nivel     \033[1;34m|\033[0m Movimentos     \033[1;34m|\033[0m\n");
    printf("\033[1;34m+----+----------------------+-----------+----------------+\033[0m\n");

    for (int i = 0; i < qtd; i++) { // imprime cada linha do ranking com nome do nivel
        const char *nomeNivel = (tab[i].nivel == 1) ? "Facil" :
                                (tab[i].nivel == 2) ? "Medio" : "Dificil";
        printf("\033[1;34m|\033[0m %2d \033[1;34m|\033[0m %-20s \033[1;34m|\033[0m %-9s \033[1;34m|\033[0m %-14d \033[1;34m|\033[0m\n",
               i + 1, tab[i].nome, nomeNivel, tab[i].movimentos);
    }

    printf("\033[1;34m+----+----------------------+-----------+----------------+\033[0m\n\n");
}

void inicializarPartidaVazia(Partida *p) { // coloca valores iniciais seguros antes de ter jogo
    (*p).nome[0] = '\0';
    (*p).nivel = 1;
    (*p).numCores = 3;
    (*p).numFrascos = 5;
    (*p).movimentos = 0;
    (*p).jogoAtivo = 0;
    (*p).frascos = NULL;
}

int **alocarFrascos(int numFrascos, int capacidade) { // cria dinamicamente a matriz [numFrascos][capacidade]
    int **mat = (int **)malloc((size_t)numFrascos * sizeof(int *)); // vetor de ponteiros (um por frasco)
    if (mat == NULL) {
        return NULL;
    }

    for (int i = 0; i < numFrascos; i++) {
        mat[i] = (int *)calloc((size_t)capacidade, sizeof(int)); // cada frasco comeca com 0 (vazio)
        if (mat[i] == NULL) { // se falhar no meio, libera o que ja foi alocado
            for (int j = 0; j < i; j++) {
                free(mat[j]);
            }
            free(mat);
            return NULL;
        }
    }
    return mat;
}

void liberarFrascos(Partida *p) { // libera linha por linha e depois o vetor principal
    if ((*p).frascos == NULL) {
        return;
    }
    for (int i = 0; i < (*p).numFrascos; i++) {
        free((*p).frascos[i]);
    }
    free((*p).frascos);
    (*p).frascos = NULL; // evita ponteiro pendente (dangling pointer)
}

void gerarFrascosAleatorios(Partida *p) { // distribui 4 unidades de cada cor embaralhadas nos frascos
    int totalUnidades = (*p).numCores * CAPACIDADE_FRASCO; // ex.: 3 cores * 4 = 12 unidades
    int *pool = (int *)malloc((size_t)totalUnidades * sizeof(int));
    if (pool == NULL) {
        printf("Erro de memoria ao gerar a sequencia de pocoes.\n");
        return;
    }

    int idx = 0;
    for (int cor = 1; cor <= (*p).numCores; cor++) { // preenche 4 vezes cada cor (1..numCores)
        for (int rep = 0; rep < CAPACIDADE_FRASCO; rep++) {
            pool[idx++] = cor;
        }
    }

    for (int i = totalUnidades - 1; i > 0; i--) { // embaralhamento Fisher-Yates usando rand()
        int j = rand() % (i + 1);
        int temp = pool[i];
        pool[i] = pool[j];
        pool[j] = temp;
    }

    idx = 0;
    for (int f = 0; f < (*p).numFrascos; f++) { // preenche os frascos iniciais e deixa os 2 extras vazios
        for (int slot = 0; slot < CAPACIDADE_FRASCO; slot++) {
            if (f < (*p).numCores) {
                (*p).frascos[f][slot] = pool[idx++];
            } else {
                (*p).frascos[f][slot] = 0;
            }
        }
    }

    free(pool); // vetor auxiliar nao precisa mais
}

void criarperfil(Partida *jogador) { // configura jogador, dificuldade e tabuleiro inicial
    int valido = 0;

    liberarFrascos(jogador); // garante que nao sobrou matriz de uma partida anterior

    printf("\nDigite o nome do jogador: ");
    if (scanf(" %50[^\n]", (*jogador).nome) != 1) { // le ate o Enter, aceitando espacos no nome
        limpar_buffer();
        (*jogador).nome[0] = '\0';
        strcat((*jogador).nome, "Jogador1");
    } else {
        limpar_buffer();

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TAM_HASH 17
#define MAX_PISTAS 10

typedef struct Sala {
    char nome[50];
    char pista[100];    // pista presente no comodo (ou "")
    int pistaColetada;  // 0 = nao coletada, 1 = coletada
    struct Sala *esq, *dir, *pai;
    char personagem[30]; // nome do personagem presente (ou "")
} Sala;

typedef struct PistaNode {
    char pista[100];
    struct PistaNode *esq, *dir;
} PistaNode;

typedef struct HashEntry {
    char pista[100];
    char suspeito[50];
    struct HashEntry *prox;
} HashEntry;

HashEntry *hashTable[TAM_HASH];

int hfunc(const char *s) {
    unsigned int h = 0;
    while (*s) h = h * 31 + (unsigned char)(*s++);
    return h % TAM_HASH;
}

void hashInsert(const char *pista, const char *suspeito) {
    int idx = hfunc(pista);
    HashEntry *e = malloc(sizeof(HashEntry));
    strcpy(e->pista, pista);
    strcpy(e->suspeito, suspeito);
    e->prox = hashTable[idx];
    hashTable[idx] = e;
}

char* hashLookup(const char *pista) {
    int idx = hfunc(pista);
    for (HashEntry *e = hashTable[idx]; e; e = e->prox)
        if (strcmp(e->pista, pista) == 0) return e->suspeito;
    return NULL;
}

void liberarHash() {
    for (int i = 0; i < TAM_HASH; i++) {
        HashEntry *e = hashTable[i];
        while (e) {
            HashEntry *t = e->prox;
            free(e);
            e = t;
        }
        hashTable[i] = NULL;
    }
}

Sala* novaSala(const char *nome, const char *personagem) {
    Sala *s = malloc(sizeof(Sala));
    strncpy(s->nome, nome, sizeof(s->nome)-1); s->nome[sizeof(s->nome)-1]=0;
    s->pista[0]=0;
    s->pistaColetada = 0;
    s->esq = s->dir = s->pai = NULL;
    if (personagem) strncpy(s->personagem, personagem, sizeof(s->personagem)-1);
    else s->personagem[0]=0;
    s->personagem[sizeof(s->personagem)-1]=0;
    return s;
}

PistaNode* inserirPistaBST(PistaNode *r, const char *p) {
    if (!r) {
        PistaNode *n = malloc(sizeof(PistaNode));
        strncpy(n->pista, p, sizeof(n->pista)-1); n->pista[sizeof(n->pista)-1]=0;
        n->esq = n->dir = NULL;
        return n;
    }
    int c = strcmp(p, r->pista);
    if (c < 0) r->esq = inserirPistaBST(r->esq, p);
    else if (c > 0) r->dir = inserirPistaBST(r->dir, p);
    return r;
}

void exibirPistas(PistaNode *r) {
    if (!r) return;
    exibirPistas(r->esq);
    printf(" - %s\n", r->pista);
    exibirPistas(r->dir);
}

void liberarPistas(PistaNode *r) {
    if (!r) return;
    liberarPistas(r->esq);
    liberarPistas(r->dir);
    free(r);
}

void listarSuspeitos(const char suspeitos[][50], int n) {
    printf("\nSuspeitos:\n");
    for (int i=0;i<n;i++) printf(" - %s\n", suspeitos[i]);
}

void distribuirPistasAleatorias(Sala *salas[], int ns, const char pistas[][100], int np, int indiceCulpado, const char suspeitos[][50]) {
    // queremos que o culpado tenha mais pistas: dar 3 pistas ao culpado, as demais distribuídas aleatoriamente
    int usadas[MAX_PISTAS] = {0};
    // associe 3 pistas a culpado
    int dado = 0;
    for (int i = 0; i < 3 && i < np; i++) {
        int p;
        do { p = rand() % np; } while (usadas[p]);
        usadas[p]=1;
        // colocar essa pista em uma sala aleatoria que esteja vazia
        int sidx;
        do { sidx = rand() % ns; } while (salas[sidx]->pista[0] != 0);
        strncpy(salas[sidx]->pista, pistas[p], sizeof(salas[sidx]->pista)-1);
        hashInsert(pistas[p], suspeitos[indiceCulpado]);
    }
    // distribuir as demais pistas
    for (int p=0;p<np;p++){
        if (usadas[p]) continue;
        int sidx;
        // achar sala vazia
        int tent = 0;
        do {
            sidx = rand() % ns;
            tent++;
            if (tent>100) break;
        } while (salas[sidx]->pista[0] != 0);
        if (tent>100) continue;
        strncpy(salas[sidx]->pista, pistas[p], sizeof(salas[sidx]->pista)-1);
        // atribuir suspeito aleatorio (pode repetir)
        int s = rand() % 4;
        hashInsert(pistas[p], suspeitos[s]);
    }
}

void mostrarComodo(Sala *s) {
    printf("\nVoce esta no comodo: %s\n", s->nome);
    if (s->personagem[0]) printf("Voce encontra %s aqui.\n", s->personagem);
    if (s->pista[0] && !s->pistaColetada) printf("Ha algo interessante aqui.\n");
}

void falarCom(Sala *s) {
    if (!s->personagem[0]) { printf("Nao ha ninguem aqui para conversar.\n"); return; }
    if (strcmp(s->personagem, "Ana")==0) printf("Ana: \"Sou a cozinheira. Cuido da comida.\" \n");
    else if (strcmp(s->personagem, "Bruno")==0) printf("Bruno: \"Cuido do jardim. Planto e rego as flores.\" \n");
    else if (strcmp(s->personagem, "Clara")==0) printf("Clara: \"Sou medica, ajudo a familia quando necessario.\" \n");
    else if (strcmp(s->personagem, "Diego")==0) printf("Diego: \"Sou o mordomo. Conheco cada canto desta casa.\" \n");
    else printf("%s: \"...\"\n", s->personagem);
}

void explorar(Sala *inicio, PistaNode **colecao) {
    Sala *atual = inicio;
    char linha[32];
    while (1) {
        mostrarComodo(atual);
        printf("\nOpcoes:\n");
        if (atual->esq) printf(" e - ir esquerda (%s)\n", atual->esq->nome);
        if (atual->dir) printf(" d - ir direita (%s)\n", atual->dir->nome);
        if (atual->pai) printf(" v - voltar (%s)\n", atual->pai->nome);
        printf(" c - conversar com personagem\n");
        printf(" p - pegar pista aqui\n");
        printf(" l - listar pistas coletadas\n");
        printf(" s - abrir menu de acusacao / sair\n");
        printf("> ");
        if (!fgets(linha, sizeof(linha), stdin)) break;
        char op = linha[0];
        if (op=='e' && atual->esq) atual = atual->esq;
        else if (op=='d' && atual->dir) atual = atual->dir;
        else if (op=='v' && atual->pai) atual = atual->pai;
        else if (op=='c') falarCom(atual);
        else if (op=='p') {
            if (atual->pista[0]==0) printf("Nao ha pista aqui.\n");
            else if (atual->pistaColetada) printf("Pista ja coletada.\n");
            else {
                printf("Voce coletou: %s\n", atual->pista);
                *colecao = inserirPistaBST(*colecao, atual->pista);
                atual->pistaColetada = 1;
            }
        }
        else if (op=='l') {
            if (!*colecao) printf("Voce ainda nao coletou pistas.\n");
            else { printf("Pistas coletadas:\n"); exibirPistas(*colecao); }
        }
        else if (op=='s') break;
        else printf("Opcao invalida.\n");
    }
}

int contarPistasQueApontam(PistaNode *r, const char *acusado) {
    if (!r) return 0;
    int c = 0;
    char *s = hashLookup(r->pista);
    if (s && strcasecmp(s, acusado) == 0) c++;
    c += contarPistasQueApontam(r->esq, acusado);
    c += contarPistasQueApontam(r->dir, acusado);
    return c;
}

int main() {
    srand((unsigned)time(NULL));

    // Suspeitos reduzidos
    const char suspeitos[4][50] = {"Ana", "Bruno", "Clara", "Diego"};

    // pistas possiveis (10)
    const char pistas[MAX_PISTAS][100] = {
        "Copo quebrado",
        "Bilhete rasgado",
        "Luvas sujas de terra",
        "Pegadas de lama",
        "Remedio aberto",
        "Cacho de chaves",
        "Colar no chao",
        "Pano com vinho",
        "Pegada molhada",
        "Botao de uniforme"
    };

    // criar 8 comodos e personagens
    Sala *sala1 = novaSala("Sala de Estar", "Ana");
    Sala *sala2 = novaSala("Cozinha", "Ana");
    Sala *sala3 = novaSala("Jardim", "Bruno");
    Sala *sala4 = novaSala("Escritorio", "Diego");
    Sala *sala5 = novaSala("Quarto Principal", "Clara");
    Sala *sala6 = novaSala("Biblioteca", "");
    Sala *sala7 = novaSala("Porao", "");
    Sala *sala8 = novaSala("Garagem", "Diego");

    // montar arvore (mapa) com pais para permitir voltar
    sala1->esq = sala2; sala2->pai = sala1;
    sala1->dir = sala3; sala3->pai = sala1;
    sala2->esq = sala4; sala4->pai = sala2;
    sala2->dir = sala5; sala5->pai = sala2;
    sala3->esq = sala6; sala6->pai = sala3;
    sala3->dir = sala7; sala7->pai = sala3;
    sala6->esq = sala8; sala8->pai = sala6;

    // array de salas para distribuir pistas
    Sala *salas_arr[8] = {sala1,sala2,sala3,sala4,sala5,sala6,sala7,sala8};

    // escolher culpado aleatorio (index)
    int culpadoIdx = rand() % 4;
    // distribuir pistas: culpado recebe 3 pistas garantidas; outras aleatorias
    distribuirPistasAleatorias(salas_arr, 8, pistas, MAX_PISTAS, culpadoIdx, suspeitos);

    // iniciar colecao de pistas (BST)
    PistaNode *colecao = NULL;

    printf("=== DETECTIVE QUEST (versao enxuta) ===\n");
    printf("Voce pode explorar a casa, conversar e coletar pistas.\n");
    printf("Suspeitos conhecidos: ");
    for (int i=0;i<4;i++) { if (i) printf(", "); printf("%s", suspeitos[i]); }
    printf("\n\nPressione Enter para comecar...");
    getchar();

    // comeco no sala1 (Sala de Estar)
    explorar(sala1, &colecao);

    printf("\nExploracao encerrada. Pistas coletadas:\n");
    if (!colecao) printf(" Nenhuma\n");
    else exibirPistas(colecao);

    printf("\nSuspeitos:\n");
    for (int i=0;i<4;i++) printf(" - %s\n", suspeitos[i]);

    char acusado[50];
    printf("\nDigite o nome do suspeito para acusar: ");
    if (!fgets(acusado, sizeof(acusado), stdin)) strcpy(acusado, "");
    acusado[strcspn(acusado, "\n")] = 0;
    if (strlen(acusado)==0) { printf("Acusacao vazia. Fim.\n"); }
    else {
        int n = contarPistasQueApontam(colecao, acusado);
        printf("\nNumero de pistas que ligam a %s: %d\n", acusado, n);
        if (n >= 2) printf("Voce acertou! %s e o culpado.\n", acusado);
        else {
            printf("Acusacao rejeitada. O verdadeiro culpado era: %s\n", suspeitos[culpadoIdx]);
        }
    }

    printf("\nPressione Enter para sair...");
    getchar();

    // liberar memoria basica
    liberarPistas(colecao);
    liberarHash();
    free(sala1); free(sala2); free(sala3); free(sala4);
    free(sala5); free(sala6); free(sala7); free(sala8);
    return 0;
}

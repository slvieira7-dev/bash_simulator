#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define CAMINHO_INODES "inodes.dat"
#define CAMINHO_FREESPACE "freespace.dat"
#define CAMINHO_BLOCKS "blocks"
#define CAMINHO_SUPERBLOCO "superblock.dat"

#define FILESYSTEM "sandjfs"

#define QUANTIDADE_BLOCOS 80 // quantidade maxima de blocos no sistema de arquivos
#define QUANTIDADE_BLOCOS_POR_INODE 10
#define QUANTIDADE_INODES 100 // quantidade maxima de inodes no sistema de arquivos
#define QUANTIDADE_EDS 60 // quantidade maxima de ed por diretorio

#define TAMMAX_BLOCO 128 // tamanho maximo do bloco
#define TAMMAX_COMANDO 6
#define TAMMAX_NOME_ARQUIVO 14 
#define TAMMAX_INSTRUCAO 112
#define TAMMAX_TABELA_HASH 101


//                                                     structs
typedef struct sInode {
    int id;
    int blocos[QUANTIDADE_BLOCOS_POR_INODE];
    char tipo; // d = dir | f = txt | u = indefinido
}Inode;

typedef struct sEntradaDeDiretorio {
    int id_inode;
    char nome_arquivo[14];
}EntradaDeDiretorio;

typedef struct sNoCaminho {
    int dado;
    struct sNoCaminho* proximo;
}NoCaminho;

typedef struct sNoLista {
    EntradaDeDiretorio dado;
    struct sNoLista* proximo;
}NoLista;

//                                              operacoes auxiliares
void remover_quebra(char string[]) {
    if (string[strlen(string) - 1] == '\n') {
        string[strlen(string) - 1] = '\0';
    }
}

void limpar_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF){
    }
}

void extrair_informacoes(char instrucao[], char comando[], char nome_arquivo[]) {
    
    int i = 0, j = 0;
    
    while (i < (int)strlen(instrucao)) {

        while (instrucao[i] == ' ' && i < (int)strlen(instrucao)) {
            i++;
        }
        while (instrucao[i] != ' ' && i < (int)strlen(instrucao)) {
            comando[j] = instrucao[i];
            j++;
            i++;
        }
        comando[j] = '\0';

        while (instrucao[i] == ' ' && i < (int)strlen(instrucao)) {
            i++;
        }
        j = 0;
        while (instrucao[i] != '\0' && i < (int)strlen(instrucao)) {
            nome_arquivo[j] = instrucao[i];
            i++;
            j++;
        }
        nome_arquivo[j] = '\0';

    }
}

char extrair_tipo_arquivo(char nome_arquivo[]) {
    
    int i = 0;
    char auxiliar;

    // percorre a string ate encontrar um '.'
    while (nome_arquivo[i] != '\0' && auxiliar != '.') { 
        auxiliar = nome_arquivo[i];
        i++;
    }
    
    if (auxiliar == '.') { // txt
        if (nome_arquivo[i] == 't' && nome_arquivo[i + 1] == 'x' && nome_arquivo[i + 2] == 't' && (nome_arquivo[i + 3] == ' ' || nome_arquivo[i + 3] == '\0')) {
            return 'f'; // file
        } else {
            // verifica se o . encontrado nao e de um diretorio . ou ..
            if (strcmp(nome_arquivo, ".") == 0 || strcmp(nome_arquivo, "..") == 0) {
                return 'd';
            } else {
                return 'u'; // indefinido
            }
        }
    } else { // dir
        return 'd'; // diretorio
    }
}

int particionar(EntradaDeDiretorio vetor[], int inicio, int fim) {
    int indice_menor = inicio - 1;
    int indice_atual;
    char pivo[TAMMAX_NOME_ARQUIVO];  
    EntradaDeDiretorio temp; 

    strcpy(pivo, vetor[fim].nome_arquivo);

    for (indice_atual = inicio; indice_atual < fim; indice_atual++) {
        if (strcmp(vetor[indice_atual].nome_arquivo, pivo) < 0) {
            indice_menor++;
            temp = vetor[indice_menor];
            vetor[indice_menor] = vetor[indice_atual];
            vetor[indice_atual] = temp;
        }
    }
    temp = vetor[indice_menor + 1];
    vetor[indice_menor + 1] = vetor[fim];
    vetor[fim] = temp;

    return indice_menor + 1;
}

void quick_sort(EntradaDeDiretorio vetor[], int inicio, int fim) {
    int indicePivo;
    if (inicio < fim) {
        indicePivo = particionar(vetor, inicio, fim);

        quick_sort(vetor, inicio, indicePivo - 1);
        quick_sort(vetor, indicePivo + 1, fim);
    }
}

void apresentar_tabela(NoLista* tabela[]) {
    int i;
    NoLista* no_auxiliar;
    for ( i = 0; i < TAMMAX_TABELA_HASH; i++) {
        no_auxiliar = tabela[i];
        if (no_auxiliar == NULL) {
            printf("null\n");
        } else {
            while (no_auxiliar != NULL) {
                printf("-> %d\n", no_auxiliar->dado.id_inode);
                 no_auxiliar = no_auxiliar->proximo;
            }
        }
         
    }
}
//                                          operacoes com bloco
void gerar_blocos() {

    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];
    
    for (int i = 0; i < QUANTIDADE_BLOCOS; i++) {
        
        strcpy(caminho, CAMINHO_BLOCKS);
        sprintf(bloco, "/%d.dat", i);
        strcat(caminho, bloco);
        
        FILE *arq = fopen(caminho, "wb");
        if (arq != NULL) {
            fclose(arq);
        }
    }
}

int alocar_bloco(int index_bloco) {
    
    char blocos[QUANTIDADE_BLOCOS];
    
    FILE* mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb+");
    if (index_bloco >= 0 && index_bloco < QUANTIDADE_BLOCOS) {
        
        if (mapa_de_bits != NULL) {
        
            fgets(blocos, QUANTIDADE_BLOCOS, mapa_de_bits);
            
            blocos[index_bloco] = '1';
            
            fseek(mapa_de_bits, 0, SEEK_SET);

            fprintf(mapa_de_bits, "%s", blocos);

            fclose(mapa_de_bits);
        
            return index_bloco;
        }
    }
    return -1;
}

int buscar_bloco_livre() {
    int i = 0;

    char blocos[QUANTIDADE_BLOCOS];
    
    FILE *mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb");    
    if (mapa_de_bits != NULL) {
    
        fgets(blocos, QUANTIDADE_BLOCOS, mapa_de_bits);
        while(i < QUANTIDADE_BLOCOS) {
            if (blocos[i] == '0'){
                fclose(mapa_de_bits);
                return i; // retorna a posicao no mapa de bits do bloco livre
            }
            i++;
        }
        fclose(mapa_de_bits);
    }
    return -1; // se nao achou bloco livre ou se nao conseguiu abrir o arquivo
}


void liberar_bloco(int index_bloco) {
    
    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];
    
    char blocos[QUANTIDADE_BLOCOS];
    
    strcpy(caminho, CAMINHO_BLOCKS);
    sprintf(bloco, "/%d.dat", index_bloco);
    strcat(caminho, bloco);
    
    if (index_bloco >= 0 && index_bloco < QUANTIDADE_BLOCOS) {

        FILE* mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb+");
        FILE* caminho_bloco = fopen(caminho, "wb");
        if (mapa_de_bits != NULL && caminho_bloco != NULL) {
            fclose(caminho_bloco);
            
            fgets(blocos, QUANTIDADE_BLOCOS, mapa_de_bits);

            blocos[index_bloco] = '0';
        
            fseek(mapa_de_bits, 0, SEEK_SET);

            fprintf(mapa_de_bits, "%s", blocos);

            fclose(mapa_de_bits);
        }
    }
    
}

int tamanho_bloco(int index_bloco) { // retorna a quantidade de bytes gravadas naquele bloco

    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];    
        
    
    if (index_bloco >= 0 && index_bloco < QUANTIDADE_BLOCOS) {
        
        strcpy(caminho, CAMINHO_BLOCKS);
        sprintf(bloco, "/%d.dat", index_bloco);
        strcat(caminho, bloco);
        
        FILE* arquivo = fopen(caminho, "rb");
        if (arquivo != NULL) {
            fseek(arquivo, 0, SEEK_END);
            return (int)ftell(arquivo);
        }
    }
    return 0;
}

int total_blocos_livres() {
    int i = 0, total = 0;
    char blocos[QUANTIDADE_BLOCOS];

    FILE* mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb");
    if (mapa_de_bits != NULL) {

        fgets(blocos, QUANTIDADE_BLOCOS, mapa_de_bits);
        while (i < QUANTIDADE_BLOCOS) {
            if (blocos[i] == '0') {
                total++;
            }
            i++;
        }
        fclose(mapa_de_bits);
    }
    return total;
}
//                                              operacoes com inode
void gerar_inodes() {
    
    int i, j;
    
    Inode aux;
    
    FILE *arq = fopen(CAMINHO_INODES, "wb"); 
    
    if (arq != NULL) {
        fclose(arq);
    }
    
    arq = fopen(CAMINHO_INODES, "ab");
    if (arq != NULL) {
        for (i = 0; i < QUANTIDADE_INODES; i++) {
            aux.id = i;
            aux.tipo = 'u';
            for (j = 0; j < 10; j++) {
                aux.blocos[j] = -1;
            }
            fwrite(&aux, sizeof(Inode), 1, arq);
        }
        fclose(arq);
    }
}

void apresentar_inodes() {
    Inode aux;
    FILE *arq = fopen(CAMINHO_INODES, "rb");
    if (arq != NULL){
        while (fread(&aux, sizeof(Inode), 1, arq) != 0) {
            printf("| id: %2d | tipo: %c |\n", aux.id, aux.tipo);
            for (int i = 0; i < 10; i++) {
                printf("| bloco: %9d |\n", aux.blocos[i]);
            }
        }
        fclose(arq);
    }
}

int buscar_inode_livre() {
    int i = 0;
    char c;

    Inode inode;
    
    FILE *arq = fopen(CAMINHO_INODES, "rb");
    if (arq != NULL) {
        while (fread(&inode, sizeof(Inode), 1, arq) != 0) {
            c = inode.tipo;
            if (c == 'u') {
                fclose(arq);
                return i; // se achou um inode livre retorna o id dele
            }
            i++;
        }
        fclose(arq);
    }
    return -1;  // se nao achou bloco livre ou se nao conseguiu abrir o arquivo
}


int alocar_inode(char tipo_arquivo, int index_inode) {
    
    Inode aux;
    
    FILE *arquivo;
    if (index_inode != -1) {
        arquivo = fopen(CAMINHO_INODES,"rb+");
        if (arquivo != NULL) {

            fseek(arquivo, index_inode * sizeof(Inode), SEEK_SET);
            fread(&aux, sizeof(Inode), 1, arquivo);
            
            aux.tipo = tipo_arquivo;
            
            fseek(arquivo, index_inode * sizeof(Inode), SEEK_SET);
            fwrite(&aux, sizeof(Inode), 1, arquivo);
            
            fclose(arquivo);
            
            return index_inode;
        }
    }
    return -1;
}

void liberar_inode(int index_inode) {
    
    Inode aux;
    
    FILE *arquivo = fopen(CAMINHO_INODES, "rb+");
    if (arquivo != NULL) {
        
        fseek(arquivo, index_inode * sizeof(Inode), SEEK_SET);
        fread(&aux, sizeof(Inode), 1, arquivo);
        
        aux.tipo = 'u';
        for (int i = 0; i < QUANTIDADE_BLOCOS_POR_INODE; i++) {
            liberar_bloco(aux.blocos[i]);
            aux.blocos[i] = -1; // remove as referencias para blocos que o antigo arquivo referenciava
        }
        
        fseek(arquivo, index_inode * sizeof(Inode), SEEK_SET);
        fwrite(&aux, sizeof(Inode), 1, arquivo);
        fclose(arquivo);
    }
}

//                                           operacoes com mapa de bits
void gerar_bitmap() {
    
    int i;
    char blocos[QUANTIDADE_BLOCOS];
    
    FILE* mapa_de_bits = fopen(CAMINHO_FREESPACE, "wb");
    if (mapa_de_bits != NULL) {
        
        for ( i = 0; i < QUANTIDADE_BLOCOS; i++) {
            blocos[i] = '0';
        }
        blocos[i] = '\0';
        fprintf(mapa_de_bits, "%s", blocos);
        fclose(mapa_de_bits);
    }
}

void apresentar_bitmap() {

    char blocos[QUANTIDADE_BLOCOS]; 
    
    FILE* mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb");
    if (mapa_de_bits != NULL) {
        fgets(blocos, QUANTIDADE_BLOCOS, mapa_de_bits);
        for (int i = 0; i < QUANTIDADE_BLOCOS; i++) {
            printf("%c ", blocos[i]);
        }
        printf("\n");
    
        fclose(mapa_de_bits);
    }
}

//                                              operacoes com pilha 
NoCaminho* get_node() {
    return (NoCaminho*) malloc(sizeof(NoCaminho)); // aloca um espaco em memoria para a criacao de um no
}

void inicializar_pilha(NoCaminho** pilha) {
    (*pilha) = NULL;
}

int pilha_vazia(NoCaminho* pilha) { // verifica se a pilha esta pilha_vazia e retorna 1 caso esteja
    return (pilha == NULL);
}

void inserir_pilha(NoCaminho** pilha, int dado) {
    NoCaminho *auxiliar;

    auxiliar = get_node(); // criando o novo no que sera empilhado
    if (auxiliar == NULL) {
        printf("\nERRO: nao foi possivel alocar o nó\n");
    }
    else {
        auxiliar->dado = dado;  //a variavel auxiliar criada recebe o valor de x
        auxiliar->proximo = *pilha; // a variavel auxiliar criada passa a apontar para o endereco do nó anterior
        *pilha = auxiliar; // a pilha agora aponta para o endereço do novo nó que passa a ser o primeiro
    }
}

int remover_pilha(NoCaminho** pilha) { // retorna a dado da NoCaminho removida 
    NoCaminho* auxiliar;
    int dado;

    auxiliar = *pilha;
    if (pilha_vazia(*pilha)) {
        return -1;
    }
    else {
        dado = auxiliar->dado;
        *pilha = auxiliar->proximo;
        free(auxiliar);
        return dado;
    }
}

int retornar_topo_pilha(NoCaminho* pilha) { // retorna o primeiro elemento da pilha sem remove-lo
    if (pilha_vazia(pilha)) {
        return -1;
    }
    else {
        return pilha->dado;
    }
}


//                                          operacoes com lista 
void inicializar_lista(NoLista** lista) {
    *lista = NULL;
}

NoLista* get_no_lista() {
    return (NoLista*)malloc(sizeof(NoLista));
}

EntradaDeDiretorio buscar_na_lista(NoLista* lista, char nome_arquivo[]) {

    EntradaDeDiretorio ed_auxiliar;
    NoLista* no_auxiliar = lista;

    ed_auxiliar.id_inode = -1;
    
    // percorre a lista
    while (no_auxiliar != NULL) {
        // verifica se os nomes sao iguais
        if (strcmp(no_auxiliar->dado.nome_arquivo, nome_arquivo) == 0) {
            return no_auxiliar->dado;
        }
        no_auxiliar = no_auxiliar->proximo;
    }
    return ed_auxiliar;
}

void inserir_no_inicio_da_lista(NoLista** lista, EntradaDeDiretorio nova_ed) {
    
    NoLista* novo_no = get_no_lista();
    
    // verifica se nao ja existe uma ocorrencia do nome na lista
    if (buscar_na_lista(*lista, nova_ed.nome_arquivo).id_inode == -1) {

        if (novo_no != NULL) {
            novo_no->dado = nova_ed;
            novo_no->proximo = *lista;
            *lista = novo_no;
        }
    }    
}

EntradaDeDiretorio remover_da_lista(NoLista** lista, char nome_arquivo[]) {
 
    EntradaDeDiretorio ed_auxiliar;
    NoLista* no_anterior;
    NoLista* no_atual = *lista;

    ed_auxiliar.id_inode = -1;

    if (no_atual != NULL) {
        // verifica se a ed a ser removida esta na primeira posicao da lista
        if (strcmp(no_atual->dado.nome_arquivo, nome_arquivo) == 0) {
            strcpy(ed_auxiliar.nome_arquivo, no_atual->dado.nome_arquivo);
            ed_auxiliar.id_inode = no_atual->dado.id_inode;
            *lista = no_atual->proximo;
            free(no_atual);
        } else {
            // percorre a lista ate o fim ou ate encontrar a ed
            while (no_atual != NULL && strcmp(no_atual->dado.nome_arquivo, nome_arquivo) != 0) {
                no_anterior = no_atual;
                no_atual = no_atual->proximo;
            }
            // encontrou a ed
            if (no_atual != NULL) {
                strcpy(ed_auxiliar.nome_arquivo, no_atual->dado.nome_arquivo);
                ed_auxiliar.id_inode = no_atual->dado.id_inode;
                no_anterior->proximo = no_atual->proximo;
                free(no_atual);
            } 
        }
    }
    return ed_auxiliar;
}

//                                          operacoes com tabela hash
void init_tabela_hash(NoLista* tabela_hash[] ) {
    int i;
    for ( i = 0; i < TAMMAX_TABELA_HASH; i++) {
        inicializar_lista(&tabela_hash[i]);
    }
}

int codigo_hash(char nome_arquivo[]) {
    int posicao = 0;
    int i = 0;
    while (nome_arquivo[i] != '\0') {
        posicao += tolower(nome_arquivo[i]);
        i++;
    }
    return posicao % TAMMAX_TABELA_HASH;
}

void inserir_na_tabela_hash(NoLista* tabela_hash[], EntradaDeDiretorio nova_ed) {
    inserir_no_inicio_da_lista(&tabela_hash[codigo_hash(nova_ed.nome_arquivo)], nova_ed);
}

// retorna id inode -1 caso a ed nao seja encontrada
EntradaDeDiretorio remover_da_tabela_hash(NoLista* tabela_hash[], EntradaDeDiretorio ed_removida) {
    return remover_da_lista(&tabela_hash[codigo_hash(ed_removida.nome_arquivo)], ed_removida.nome_arquivo);
}

// retorna id inode -1 caso a ed nao seja encontrada
EntradaDeDiretorio buscar_na_tabela_hash(NoLista* tabela_hash[], char nome_arquivo[]) {
    return buscar_na_lista(tabela_hash[codigo_hash(nome_arquivo)], nome_arquivo);
}

//                                          operacoes principais

// buscar o id de um determinado arquivo nas entradas de diretorio
void carregar_eds_na_memoria(NoCaminho* caminho_pilha, NoLista* tabela_hash[], EntradaDeDiretorio eds_ordenadas[], int* TL_EDS_ORDENADAS) {
    int i = 0;
    
    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];
    
    Inode inode_auxiliar;
    EntradaDeDiretorio ed_auxiliar;
    
    FILE* inodes = fopen(CAMINHO_INODES, "rb");
    if (inodes != NULL) {

        // le o inode do diretorio atual
        fseek(inodes, sizeof(Inode) * caminho_pilha->dado, SEEK_SET);
        fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
        
        init_tabela_hash(tabela_hash);
        *TL_EDS_ORDENADAS = 0;

        // percorre os blocos refenciados pelo inode
        while (inode_auxiliar.blocos[i] != -1 && i < QUANTIDADE_BLOCOS_POR_INODE) { 

            strcpy(caminho, CAMINHO_BLOCKS);
            sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[i]);
            strcat(caminho, bloco);

            FILE* eds = fopen(caminho, "rb");
            if (eds != NULL) {

                // percorre as entradas de diretorio
                while (fread(&ed_auxiliar, sizeof(EntradaDeDiretorio), 1, eds)) {   
                    inserir_na_tabela_hash(tabela_hash, ed_auxiliar);
                    strcpy(eds_ordenadas[*TL_EDS_ORDENADAS].nome_arquivo, ed_auxiliar.nome_arquivo);
                    eds_ordenadas[*TL_EDS_ORDENADAS].id_inode = ed_auxiliar.id_inode;
                    (*TL_EDS_ORDENADAS)++;
                }
                fclose(eds);
            } else {
                printf("erro: falha ao abrir o arquivo: '%s'.\n", caminho);
                fclose(inodes);
            }
            i++;
        }

        //ordena as eds por ordem alfabetica
        quick_sort(eds_ordenadas, 0, *TL_EDS_ORDENADAS - 1);
        fclose(inodes);

    } else {
        printf("erro: falha ao abrir o arquivo: '%s'.\n", CAMINHO_INODES);
    }
}


// ls
void ls(EntradaDeDiretorio eds_ordenadas[], int tl_eds_ordenadas) {
    
    int i = 0, j = 0, tamanho_arquivo = 0;
    char caminho[TAMMAX_INSTRUCAO];
    
    Inode inode_filho;
    
    strcpy(caminho, CAMINHO_INODES);
    FILE* inodes = fopen(caminho, "rb");
    if (inodes != NULL) {

        for ( i = 0; i < tl_eds_ordenadas; i++) {

            fseek(inodes, sizeof(Inode) * eds_ordenadas[i].id_inode, SEEK_SET);
            fread(&inode_filho, sizeof(Inode), 1, inodes);
            for ( j = 0; j < QUANTIDADE_BLOCOS_POR_INODE; j++) {
                tamanho_arquivo += tamanho_bloco(inode_filho.blocos[j]);
            }
            
            printf("%c - %d %-14s %d\n", 
                extrair_tipo_arquivo(eds_ordenadas[i].nome_arquivo),
                eds_ordenadas[i].id_inode,
                eds_ordenadas[i].nome_arquivo,
                tamanho_arquivo
            );
            tamanho_arquivo = 0;
        }
        fclose(inodes);        
    }
}

// retorna o id do inode do novo diretorio em caso de sucesso e em caso de falha retorna -1
int montar_diretorio(NoCaminho* caminho_pilha, char tipo_arquivo) {
    int id_inode = buscar_inode_livre();
    int id_bloco = buscar_bloco_livre();

    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];

    Inode inode;
    EntradaDeDiretorio ed;

    // verifica se o arquivo e realmente um diretorio
    if (tipo_arquivo == 'd') {
        
        // verifica se foi possivel encontrar um inode livre para o novo diretorio e um bloco livre pra armazenar as eds
        if (id_inode != -1 && id_bloco != -1) {
            FILE* inodes = fopen(CAMINHO_INODES, "rb+");
            if (inodes != NULL) {
    
                // verifica se o bloco consegue armazenar as eds . e ..
                if ((tamanho_bloco(id_bloco) + ((int)sizeof(EntradaDeDiretorio) * 2)) <= TAMMAX_BLOCO) {
                    
                    alocar_bloco(id_bloco);
                    alocar_inode(tipo_arquivo, id_inode);

                    // le os dados do inode do novo diretorio
                    fseek(inodes, sizeof(Inode) * id_inode, SEEK_SET);
                    fread(&inode, sizeof(Inode), 1, inodes);
                    

                    strcpy(caminho, CAMINHO_BLOCKS);
                    sprintf(bloco, "/%d.dat", id_bloco);
                    strcat(caminho, bloco);

                    FILE* eds = fopen(caminho, "ab");
                    if (eds != NULL) {
                        
                        // criando o diretorio .
                        strcpy(ed.nome_arquivo, ".");
                        ed.id_inode = id_inode;
                        fwrite(&ed, sizeof(EntradaDeDiretorio), 1, eds);
                        
                        // criando o diretorio ..
                        strcpy(ed.nome_arquivo, "..");
                        ed.id_inode = caminho_pilha->dado;
                        fwrite(&ed, sizeof(EntradaDeDiretorio), 1, eds);
                        
                        
                        inode.blocos[0] = id_bloco;
                        
                        // sobrescreve o inode referente ao novo diretorio
                        fseek(inodes, sizeof(Inode) * inode.id, SEEK_SET);
                        fwrite(&inode, sizeof(Inode), 1, inodes);
                        
                        fclose(eds);
                        fclose(inodes);
                        return id_inode;
                    } else {
                        printf("erro: ao abrir o arquivo '%d.dat'.\n", id_bloco);
                        fclose(inodes);
                        return -1;
                    }
                } else {
                    printf("erro: o bloco encontrado nao tem espaco suficiente.\n");
                }
                fclose(inodes);
            } else {
                printf("erro: falha ao abrir o arquivo 'inodes.dat'.\n");
            }
        }  else {
            if (id_inode == -1) {
                printf("erro: nao foi possivel encontrar um inode livre.\n");
            } else {
                // altera o id do inode para zero ja que nao e possivel criar um novo diretorio sem um bloco livre
                printf("erro: nao foi possivel encontrar um bloco livre.\n");
            }
        }  
    }
    return -1;
}
                       
// mkdir
// retorna em caso de sucesso retorna 1 e em caso de falha retorna 0
int mkdir(NoCaminho* caminho_pilha, NoLista* tabela_hash[], EntradaDeDiretorio eds_ordenadas[], int* tl_eds_ordendas, char nome_arquivo[]) {
    
    int i = 0;
    int inode_novo_diretorio;
    int id_bloco = -1;
    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];

    Inode inode_auxiliar;
    EntradaDeDiretorio ed;
    
    // verifica se o sistema ainda suporta criar um novo diretorio
    if (total_blocos_livres() >= 2 && buscar_na_tabela_hash(tabela_hash, nome_arquivo).id_inode == -1){
        
        FILE* inodes = fopen(CAMINHO_INODES, "rb+");
        if (inodes != NULL) {

            fseek(inodes, sizeof(Inode) * caminho_pilha->dado, SEEK_SET);
            fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
            
            // percorre os blocos referenciados pelo inode do diretorio atual ate encontrar um bloco que consiga armazenar a entrada de diretorio do novo diretorio
            while (i < QUANTIDADE_BLOCOS_POR_INODE && 
                inode_auxiliar.blocos[i] != -1 && 
                (tamanho_bloco(inode_auxiliar.blocos[i]) + (int)sizeof(EntradaDeDiretorio)) >= TAMMAX_BLOCO) {
                i++;
            }

            // verifica se o inode nao esta cheio
            if (i < QUANTIDADE_BLOCOS_POR_INODE) {
                
                // os blocos anteriores nao conseguem armazenar uma nova entrada de diretorio mas o inode ainda consegue referenciar blocos
                if (inode_auxiliar.blocos[i] == -1) {
                    id_bloco = buscar_bloco_livre();                
                    inode_auxiliar.blocos[i] = id_bloco;
                    alocar_bloco(id_bloco);
                }
                
                inode_novo_diretorio = montar_diretorio(caminho_pilha, extrair_tipo_arquivo(nome_arquivo));
                
                // foi possivel criar um novo diretorio
                if (inode_novo_diretorio != -1) {
                    
                    strcpy(caminho, CAMINHO_BLOCKS);
                    sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[i]);
                    strcat(caminho, bloco);
                    
                    FILE* eds = fopen(caminho, "ab");
                    if (eds != NULL) {

                        // cria e insere a nova ed as eds referenciadas pelo diretorio atual
                        ed.id_inode = inode_novo_diretorio;
                        strcpy(ed.nome_arquivo, nome_arquivo);
                        
                        // atualiza os dados na memoria
                        inserir_na_tabela_hash(tabela_hash, ed);
                        eds_ordenadas[*tl_eds_ordendas] = ed;
                        (*tl_eds_ordendas)++;
                        quick_sort(eds_ordenadas, 0, (*tl_eds_ordendas) - 1);
                        
                        fwrite(&ed, sizeof(EntradaDeDiretorio), 1, eds);
                        fclose(eds);
                        
                        // sobreescreve o inode do diretorio atual caso tenha sido necessario adicionar mais um bloco
                        fseek(inodes, sizeof(Inode) * caminho_pilha->dado, SEEK_SET);
                        fwrite(&inode_auxiliar, sizeof(Inode), 1, inodes);
                        fclose(inodes);
                        return 1;
                    }
                }
                if (id_bloco != -1) {
                    liberar_bloco(id_bloco);
                }
            }
            fclose(inodes);
        } 
    }
    return 0;
}


// cd
void cd(NoCaminho** caminho_pilha, NoLista* tabela_hash[], EntradaDeDiretorio eds_ordenadas[], int* tl_eds_ordenadas, char nome_arquivo[], char caminho[]) {
    
    int ultima_barra = -1, i = 0;
    int inode_cd = buscar_na_tabela_hash(tabela_hash, nome_arquivo).id_inode;
    char novo_caminho[TAMMAX_INSTRUCAO];
        
    strcpy(novo_caminho, "/");

    // o diretorio buscado foi localizado dentro do diretorio atual
    if (inode_cd != -1) {

        // o diretorio localizado trata-se de uma volta ao diretorio anterior
        if (strcmp(nome_arquivo, "..") == 0) { 

            // se o diretorio anterior nao for o raiz
            if ((*caminho_pilha)->dado != 0) {
                while (caminho[i] != '\0') {
                    if (caminho[i] == '/') {
                        ultima_barra = i;
                    }
                    i++;
                }
                caminho[ultima_barra] = '\0';
                remover_pilha(caminho_pilha);
            }
            
        } else {
            // se nao for o diretorio atual
            if (strcmp(nome_arquivo, ".") != 0) {
                strcat(novo_caminho, nome_arquivo);
                strcat(caminho, novo_caminho);
                inserir_pilha(caminho_pilha, inode_cd);
            } 
        }
        // o diretorio buscado nao foi encontrado
    } else {

        // verifica se a busca nao e pelo diretorio raiz
        if (strcmp(nome_arquivo, "/") == 0) {
            while (!pilha_vazia(*caminho_pilha)) {
                remover_pilha(caminho_pilha);
            }
            strcpy(caminho, "fs");
            inserir_pilha(caminho_pilha, 0);
        }
    }

    carregar_eds_na_memoria(*caminho_pilha, tabela_hash, eds_ordenadas, tl_eds_ordenadas);
}

// touch
int touch(NoCaminho* caminho_pilha, NoLista* tabela_hash[], char nome_arquivo[], EntradaDeDiretorio eds_ordenadas[], int* tl_eds_ordenadas) {
    
    int i = 0, j = 0, k = 0;
    int c, id_bloco_livre = -1, id_inode_livre, tamanho_conteudo, quantidade_blocos;
    int tam_max_arquivo = total_blocos_livres() * TAMMAX_BLOCO;
    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];
    
    char conteudo[tam_max_arquivo];

    Inode inode_auxiliar;
    EntradaDeDiretorio ed_auxiliar;

    // busca no diretorio atual, um arquivo com o mesmo nome do novo arquivo e se encontrar retorna um erro
    if (buscar_na_tabela_hash(tabela_hash, nome_arquivo).id_inode == -1) {    
        // le o conteudo do arquivo
        while ((c = getchar()) != EOF && i < tam_max_arquivo) {
            conteudo[i] = (char)c;
            i++;
        }
        conteudo[i] = '\0';
        
        // determina o custo de criar o arquivo
        tamanho_conteudo = (int)strlen(conteudo);
        quantidade_blocos = (int)((tamanho_conteudo / TAMMAX_BLOCO) + 1);
        
        id_inode_livre = buscar_inode_livre();
        
        // verifica se foi possivel alocar um inode
        if (id_inode_livre != -1) {
            alocar_inode('f', id_inode_livre);
            
            // ah blocos livres o suficiente para armazenar os dados do arquivo e se um inode consegue enderecar essa quantidade de blocos
            if (total_blocos_livres() >= quantidade_blocos && quantidade_blocos < QUANTIDADE_BLOCOS_POR_INODE) { 
                
                FILE* inodes = fopen(CAMINHO_INODES, "rb+");
                if (inodes != NULL) {
                    
                    // le os dados do inode do diretorio atual
                    fseek(inodes, sizeof(Inode) * caminho_pilha->dado, SEEK_SET); 
                    fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
                    
                    i = 0;
                    
                    // enquanto nao houver espaco para adicionar uma nova entrada de diretorio avance
                    while (((tamanho_bloco(inode_auxiliar.blocos[i]) + 
                    sizeof(EntradaDeDiretorio)) > TAMMAX_BLOCO) && 
                    (i < QUANTIDADE_BLOCOS_POR_INODE) && 
                    (inode_auxiliar.blocos[i] != -1)) { 
                        i++;
                    }
                    // o diretorio atual ainda consegue gerenciar entradas de diretorio 
                    if (i < QUANTIDADE_BLOCOS_POR_INODE) { 
                        
                        // e necessario alocar mais um bloco para gerenciar a nova entrada de diretorio/novo arquivo
                        if (inode_auxiliar.blocos[i] == -1) {                             
                            id_bloco_livre = buscar_bloco_livre();  
                            inode_auxiliar.blocos[i] = id_bloco_livre;
                            alocar_bloco(id_bloco_livre);
                        }
                        
                        strcpy(caminho, CAMINHO_BLOCKS);
                        sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[i]);
                        strcat(caminho, bloco);
                        
                        FILE* eds = fopen(caminho, "ab");
                        if (eds != NULL) {
                            
                            // adiciona a nova entrada de diretorio ao diretorio atual
                            ed_auxiliar.id_inode = id_inode_livre;
                            strcpy(ed_auxiliar.nome_arquivo, nome_arquivo);
                            fwrite(&ed_auxiliar, sizeof(EntradaDeDiretorio), 1, eds);
                            fclose(eds);
                            
                            inserir_na_tabela_hash(tabela_hash, ed_auxiliar);
                            eds_ordenadas[*tl_eds_ordenadas] = ed_auxiliar;
                            (*tl_eds_ordenadas)++;
                            quick_sort(eds_ordenadas, 0, (*tl_eds_ordenadas) - 1);
                        
                            // sobreescreve o diretorio atual caso tenha sido necessario gerenciar mais um bloco
                            fseek(inodes, sizeof(Inode) * caminho_pilha->dado, SEEK_SET);
                            fwrite(&inode_auxiliar, sizeof(Inode), 1, inodes);
                            
                            // carrega as informacoes do no arquivo
                            inode_auxiliar.id = id_inode_livre;
                            inode_auxiliar.tipo = extrair_tipo_arquivo(nome_arquivo);
                            
                            // busca e monta os blocos necessarios para o enderecamento dos dados do novo arquivo
                            for ( i = 0; i < quantidade_blocos; i++) { 
                                
                                id_bloco_livre = buscar_bloco_livre(); 
                                alocar_bloco(id_bloco_livre);
                                inode_auxiliar.blocos[i] = id_bloco_livre;
                                
                                strcpy(caminho, CAMINHO_BLOCKS);
                                sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[i]);
                                strcat(caminho, bloco);
                                
                                FILE* arquivo_texto = fopen(caminho, "ab");
                                if(arquivo_texto != NULL) {
                                    
                                    // enquanto couber no bloco caracteres no bloco, insere
                                    while (k < TAMMAX_BLOCO && j < tamanho_conteudo) {
                                        fputc(conteudo[j], arquivo_texto);
                                        j++;
                                        k++;
                                    }
                                    k = 0;
                                    fclose(arquivo_texto);
                                }
                            }
                            
                            // atualizando o inode do novo arquivo
                            fseek(inodes, sizeof(Inode) * inode_auxiliar.id, SEEK_SET);
                            fwrite(&inode_auxiliar, sizeof(Inode), 1, inodes);
                        } else {
                            printf("erro: falha ao abrir o arquivo: '%s'.\n", caminho);
                            if (id_bloco_livre != -1) {
                                liberar_bloco(id_bloco_livre);
                            }
                            fclose(inodes);
                            return 0;
                        }
                    }
                    fclose(inodes);  
                    return 1;
                
                } else {
                    printf("erro: falha ao abrir o arquivo: '%s'.\n", CAMINHO_INODES);
                }
            } else {
                liberar_inode(id_inode_livre);
            }
        }
    }           
    return 0;
}

// cat
void cat(NoLista* tabela_hash[], char nome_arquivo[]) {
    int i = 0;
    int c;
    char caminho[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];

    Inode inode_auxiliar;
    
    inode_auxiliar.id = buscar_na_tabela_hash(tabela_hash, nome_arquivo).id_inode; 

    // o arquivo foi encontrado
    if (inode_auxiliar.id != -1) {
        
        FILE* inodes = fopen(CAMINHO_INODES, "rb");
        if (inodes != NULL) {

            // le os dados do inode do arquivo que sera apresentado 
            fseek(inodes, sizeof(Inode) * inode_auxiliar.id, SEEK_SET);
            fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
            
            // enquanto existirem blocos a serem lidos 
            while (i < QUANTIDADE_BLOCOS_POR_INODE && inode_auxiliar.blocos[i] != -1) {
                
                strcpy(caminho, CAMINHO_BLOCKS);
                sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[i]);
                strcat(caminho, bloco);

                FILE* arquivo_texto = fopen(caminho, "rb");
                if (arquivo_texto != NULL) {
                    
                    // c recebe o caractere dentro do arquivo/bloco e apresenta 
                    c = fgetc(arquivo_texto);
                    while (c != EOF) {
                        printf("%c", (char)c);
                        c = fgetc(arquivo_texto);
                    }
                    fclose(arquivo_texto);
                }
                i++;
            }
            fclose(inodes);
        }            
    }
}

int rm(NoCaminho* caminho_pilha, NoLista* tabela_hash[], EntradaDeDiretorio eds_ordenadas[], int* TL_EDS_ORDENADAS, char nome_arquivo[]) {

    int i = 0; 
    int index_bloco = -1;
    int id_removido = buscar_na_tabela_hash(tabela_hash, nome_arquivo).id_inode;
    
    char caminho[TAMMAX_INSTRUCAO];
    char caminho_aux[TAMMAX_INSTRUCAO];
    char bloco[TAMMAX_INSTRUCAO];

    Inode inode_auxiliar;
    
    EntradaDeDiretorio ed_auxiliar;    
    
    // verifica se o arquivo a ser removido existe no diretorio atual
    if (id_removido != -1) {
        FILE* inodes = fopen(CAMINHO_INODES, "rb+");
        if (inodes != NULL) {
            
            // le o inode do arquivo a ser removido
            fseek(inodes, sizeof(Inode) * id_removido, SEEK_SET);
            fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
            
            // se o arquivo for um diretorio verifica-se se ah algum outro arquivo dentro dele
            if (extrair_tipo_arquivo(nome_arquivo) == 'd') {
                
                // verificar apenas o bloco na posicao 0 ja basta para determinar se a ou nao outros arquivos dentro do diretorio (ignora os diretorios . e ..)
                if (tamanho_bloco(inode_auxiliar.blocos[0]) > ((int)sizeof(EntradaDeDiretorio) * 2)) {
                    printf("erro: o diretorio nao esta vazio\n");
                    fclose(inodes);
                    return 0;
                }
            }
            
            // le o inode do diretorio atual
            fseek(inodes, sizeof(Inode) * caminho_pilha->dado, SEEK_SET);
            fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
            
            // percorre os blocos do diretorio pai para saber em qual deles esta a entrada de diretorio referente ao arquivo que sera excluido
            while (i < QUANTIDADE_BLOCOS_POR_INODE && inode_auxiliar.blocos[i] != -1) {

                strcpy(caminho, CAMINHO_BLOCKS);
                sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[i]);
                strcat(caminho, bloco);

                FILE* eds = fopen(caminho, "rb");
                if (eds != NULL) {

                    while (fread(&ed_auxiliar, sizeof(EntradaDeDiretorio), 1, eds) && index_bloco == -1) {

                        // achou entrada de diretorio do arquivo que sera removido dentro das entradas de diretorio do diretorio pai 
                        if (strcmp(ed_auxiliar.nome_arquivo, nome_arquivo) == 0) {

                            // Guarda o índice no vetor de blocos do inode pai que aponta para o bloco que esta a entrada de diretorio a ser removida
                            index_bloco = i; 
                        }
                    }
                    fclose(eds);
                } else {
                    fclose(inodes);
                    return 0;
                }
                i++;
            }
                
            // verifica se a entrada de diretorio nao era unica dentro do bloco
            if (tamanho_bloco(inode_auxiliar.blocos[index_bloco]) == sizeof(EntradaDeDiretorio)) {

                // sobreescreve o inode pai e para de referenciar o bloco  liberado
                liberar_bloco(inode_auxiliar.blocos[index_bloco]);
                fseek(inodes, sizeof(Inode) * inode_auxiliar.id, SEEK_SET);
                inode_auxiliar.blocos[index_bloco] = -1;
                fwrite(&inode_auxiliar, sizeof(Inode), 1, inodes);

            } else {
                
                // o bloco ainda tem outras eds   
                strcpy(caminho, CAMINHO_BLOCKS);
                sprintf(bloco, "/%d.dat", inode_auxiliar.blocos[index_bloco]);
                strcat(caminho, bloco);
                
                strcpy(caminho_aux, CAMINHO_BLOCKS);
                sprintf(bloco, "/%d_aux.dat", inode_auxiliar.blocos[index_bloco]);
                strcat(caminho_aux, bloco);

                FILE* eds = fopen(caminho, "rb");
                FILE* eds_copia = fopen(caminho_aux, "wb");
                
                if (eds != NULL && eds_copia != NULL) {
                    
                    // Remove a entrada de diretorio do arquivo que foi removido, das eds referenciadas pelo diretorio pai
                    while (fread(&ed_auxiliar, sizeof(EntradaDeDiretorio), 1, eds)) {
                        if (ed_auxiliar.id_inode != id_removido) {
                            fwrite(&ed_auxiliar, sizeof(EntradaDeDiretorio), 1, eds_copia);
                        }
                    }

                    fclose(eds);
                    fclose(eds_copia);
                    
                    remove(caminho);
                    rename(caminho_aux, caminho);
                } else {
                    if (eds == NULL) {
                        printf("erro: falha ao abrir o arquivo '%s'\n", caminho);
                    } else {
                        printf("erro: falha ao abrir o arquivo '%s'\n", caminho_aux);
                    }
                    fclose(inodes);
                    return 0;
                }
            }
                // Libera o inode e os blocos que o arquivo removido referenciava referenciava
                fseek(inodes, sizeof(Inode) * id_removido, SEEK_SET);
                fread(&inode_auxiliar, sizeof(Inode), 1, inodes);
                
                fclose(inodes);
                
                liberar_inode(id_removido);

                carregar_eds_na_memoria(caminho_pilha, tabela_hash, eds_ordenadas, TL_EDS_ORDENADAS);

                return 1;
        } else {
            printf("erro: falha ao abrir o arquivo: '%s'.\n", caminho);
        }
    } else {
        printf("erro: arquivo nao encontrado\n");
    }
    return 0;
}

void limpartela() {
  #ifdef __linux__
    system("clear");
  #elif _WIN32
    system("cls");
  #endif
}

int init_sistema() {
    
    char caminho[TAMMAX_INSTRUCAO];
    EntradaDeDiretorio ed;
    Inode inode;


    strcpy(caminho, CAMINHO_BLOCKS);
    strcat(caminho, "/0.dat");
    FILE* blocos = fopen(caminho, "rb");
    if (blocos == NULL) {
        strcpy(caminho, "mkdir ");
        strcat(caminho, CAMINHO_BLOCKS);
        printf("primeira vez executando, caminho: %s\n", caminho);
        // pede ao sistema para criar um diretorio blocks
        system(caminho);
        printf("diretorio blocks criado.\n");
        
        gerar_blocos();
    } else {
        fclose(blocos);
        printf("o sistema ja foi inicializado anteriormente.\n");
        // o sistema ja foi inicializado anteriormente
        return 1;
    }
    
    FILE* inodes = fopen(CAMINHO_INODES, "rb");
    if (inodes == NULL) {
        gerar_inodes();
    } else {
        fclose(inodes);
    }

    FILE* mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb");
    if (mapa_de_bits == NULL) {
        gerar_bitmap();
    } else {
        fclose(mapa_de_bits);
    }

    FILE* superbloco = fopen(CAMINHO_SUPERBLOCO, "rb");
    if (superbloco == NULL) {
        superbloco = fopen(CAMINHO_SUPERBLOCO, "wb");
        if (superbloco != NULL) {
            fprintf(superbloco, "%s%s\n", "filesystem=", FILESYSTEM);
            fprintf(superbloco, "%s%d\n", "blocksize=", TAMMAX_BLOCO);
            fprintf(superbloco, "%s%d\n", "partitionsize=", (QUANTIDADE_BLOCOS * TAMMAX_BLOCO));
            fclose(superbloco);
        } else {
            printf("nao foi possivel gerar o superbloco\n");
        }
    } else {
        fclose(superbloco);
    }

    blocos = fopen(CAMINHO_BLOCKS, "rb");
    if (blocos != NULL) {
        inodes = fopen(CAMINHO_INODES, "rb");
        if (inodes != NULL) {
            mapa_de_bits = fopen(CAMINHO_FREESPACE, "rb");
            if (mapa_de_bits != NULL) {
                superbloco = fopen(CAMINHO_SUPERBLOCO, "rb");
                if (superbloco != NULL) {
                    alocar_inode('d', 0);
                    alocar_bloco(0);
                
                    strcpy(caminho, CAMINHO_BLOCKS);
                    strcat(caminho, "/0.dat");
                    FILE* eds_raiz = fopen(caminho, "wb");
                    FILE* inode_raiz = fopen(CAMINHO_INODES, "rb+");
                    if (eds_raiz != NULL && inode_raiz != NULL) {
                
                        // criando o diretorio raiz
                        ed.id_inode = 0;
                        strcpy(ed.nome_arquivo, ".");
                        fwrite(&ed, sizeof(EntradaDeDiretorio), 1, eds_raiz);
                        strcpy(ed.nome_arquivo, "..");
                        fwrite(&ed, sizeof(EntradaDeDiretorio), 1, eds_raiz);
                        
                        fread(&inode, sizeof(Inode), 1, inode_raiz);
                        inode.blocos[0] = 0;
                        
                        fseek(inode_raiz, 0, SEEK_SET);
                        fwrite(&inode, sizeof(Inode), 1, inode_raiz);

                        fclose(eds_raiz);
                        fclose(inode_raiz);

                        return 1;
                    } else {
                        liberar_bloco(0);
                        liberar_inode(0);
                    }
                } else {
                    printf("erro: falha ao abrir o arquivo 'superblock.dat'\n");
                }
            } else {
                printf("erro: falha ao abrir o arquivo 'freespace.dat'\n");
            }
        } else {
            printf("erro: falha ao abrir o arquivo 'inodes.dat'\n");
        }
    } else {
        printf("erro: falha ao abrir o diretorio 'blocks/'\n");
    }
    return 0;
}

int main() {
    
    if (init_sistema() == 0) {
        printf("erro: falha ao inicializar o sistema\n");
        return 0;
    }

    char instrucao[TAMMAX_INSTRUCAO];
    char comando[TAMMAX_COMANDO];
    char nome_arquivo[TAMMAX_NOME_ARQUIVO];
    char caminho[TAMMAX_INSTRUCAO];

    int TL_EDS_ORDENADAS = 0;
        
    NoCaminho* caminho_pilha;
    NoLista* eds[TAMMAX_TABELA_HASH];
    EntradaDeDiretorio eds_ordenadas[QUANTIDADE_EDS];

    inicializar_pilha(&caminho_pilha);
    inserir_pilha(&caminho_pilha, 0);
    
    init_tabela_hash(eds);
    carregar_eds_na_memoria(caminho_pilha, eds, eds_ordenadas, &TL_EDS_ORDENADAS);
    
    strcpy(caminho, "fs");

    do {

        strcpy(comando, "\0");
        strcpy(instrucao, "\0");
        printf("%s$ ", caminho);
        
        if (fgets(instrucao, TAMMAX_INSTRUCAO, stdin) == NULL) {
            if (feof(stdin)) {
                clearerr(stdin);
                printf("\n");
            }
        }

        remover_quebra(instrucao);
        extrair_informacoes(instrucao, comando, nome_arquivo);
        if (strcmp(comando, "mkdir") == 0) {
            if ((int)strlen(nome_arquivo) > 0 && extrair_tipo_arquivo(nome_arquivo) == 'd') {
                if (mkdir(caminho_pilha, eds, eds_ordenadas, &TL_EDS_ORDENADAS, nome_arquivo) == 0) {
                    printf("erro: nao foi possivel criar o diretorio '%s'.\n", nome_arquivo);
                }
            } else {
                printf("erro: nome invalido.\n");
            }
                                
        }
        
        if (strcmp(comando, "cd") == 0){
            // verifica se o nome e valido
            if ((int)strlen(nome_arquivo) > 0 && (int)strlen(nome_arquivo) < TAMMAX_NOME_ARQUIVO) {
                // verifica se o arquivo se trata de um diretorio
                if (extrair_tipo_arquivo(nome_arquivo) == 'd') {
                    cd(&caminho_pilha, eds, eds_ordenadas, &TL_EDS_ORDENADAS, nome_arquivo, caminho);
                }                
            }
        }
        
        if (strcmp(comando, "pwd") == 0) {
            printf("/%s\n", caminho);
        }
        
        if (strcmp(comando, "touch") == 0) {
            if (extrair_tipo_arquivo(nome_arquivo) == 'f' && 
            (int)strlen(nome_arquivo) <= TAMMAX_NOME_ARQUIVO) {
                if (touch(caminho_pilha, eds, nome_arquivo, eds_ordenadas, &TL_EDS_ORDENADAS) == 0) {
                    printf("erro: nao foi possivel criar o arquivo '%s'.\n", nome_arquivo);
                }
            }   
            
        }
        
        if (strcmp(comando, "cat") == 0) {
            if (extrair_tipo_arquivo(nome_arquivo) == 'f') {
                cat(eds, nome_arquivo);
            }
        }
        
        if (strcmp(comando, "ls") == 0) {
            ls(eds_ordenadas, TL_EDS_ORDENADAS);
        }
        
        if (strcmp(comando, "rm") == 0) {
            if ((strcmp(nome_arquivo, ".") != 0 && strcmp(nome_arquivo, "..") != 0)) {
                if (rm(caminho_pilha, eds, eds_ordenadas, &TL_EDS_ORDENADAS, nome_arquivo) == 0) {
                    // printf("erro: o diretorio nao esta vazio.\n");
                }
            }
        }
        
        if (strcmp(comando, "stat") == 0) {
            printf("Espaco livre: %d Bytes\n", (total_blocos_livres() * TAMMAX_BLOCO));
            printf("Blocos livres: %d\n", total_blocos_livres());
            printf("Tamanho do bloco: %d Bytes\n", TAMMAX_BLOCO);
        }
        
        if (strcmp(comando, "clear") == 0 || strcmp(comando, "cls") == 0) {
            limpartela();    
        }

    } while (strcmp(comando, "exit") != 0);

    return 0;
}
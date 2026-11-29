#include "mapa.h"
#include "jogador.h"
#include "inimigo.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>

char mapa[LINHAS][COLUNAS];
int faseAtual = 1;
int totalInimigosFase = 0;
int tempoEsperaInimigos = 0;

// Texturas do chão e dos canos
static Texture2D texturaChao;
static Texture2D texturaCanoS;
static Texture2D texturaCanoReto;
static int recursosCarregados = 0;

void CarregarFase(const char *nomeArquivo) {
    FILE *file = fopen(nomeArquivo, "r");
    if (file == NULL) {
        TraceLog(LOG_ERROR, "FALHA AO ABRIR O ARQUIVO DE MAPA: %s", nomeArquivo);
        return;
    }

    InicializarInimigos();

    if (!recursosCarregados) {
        texturaChao = LoadTexture("floor.png");
        texturaCanoS = LoadTexture("canoS.png");
        texturaCanoReto = LoadTexture("canoReto.png");
        recursosCarregados = 1;
    
    // Teste rápido no terminal para ver se carregou
        if (texturaCanoS.id == 0) TraceLog(LOG_WARNING, "AVISO: Falha ao carregar canoS.png!");
        if (texturaCanoReto.id == 0) TraceLog(LOG_WARNING, "AVISO: Falha ao carregar canoReto.png!");

        recursosCarregados = 1;
    }
    
    // Inicializa o mapa com espaços em branco (limpar matriz fase anterior)
    for (int i = 0; i < LINHAS; i++) {
        for (int j = 0; j < COLUNAS; j++) {
            mapa[i][j] = ' ';
        }
    }

    // Lê o arquivo de mapa linha por linha (armazenando todos os caracteres, incluindo espaços em branco de uma linha de texto)
    char linhaBuffer[COLUNAS + 20];
    // Qual linha do mapa no momento entre 0-28 (29 linhas no total)
    int linhaAtual = 0;

    while (linhaAtual < LINHAS && fgets(linhaBuffer, sizeof(linhaBuffer), file) != NULL) {
        
        // Linha 29 (índice 28) armazena a quantidade de inimigos e o tempo de espera
        if (linhaAtual == 28) {
            int qtd = 0, tempo = 0;
            // Se a ultima linha tiver dois números inteiros, armazena nas variáveis correspondentes
            if (sscanf(linhaBuffer, "%d %d", &qtd, &tempo) == 2) {
                // Armazena a quantidade de inimigos e o tempo de espera nas variáveis globais
                totalInimigosFase = qtd;
                tempoEsperaInimigos = tempo;
            } else {
                // Se a última linha não tiver dois números inteiros, define valores padrão 
                totalInimigosFase = 3;
                tempoEsperaInimigos = 5;
            }
            break;
        }
        
        // Preenche a matriz do mapa com os caracteres lidos do arquivo, ignorando os caracteres de nova linha e nulos
        for (int j = 0; j < COLUNAS; j++) {
            char c = linhaBuffer[j];
            
            // Se encontrar quebra de linha ou fim da string, preenche o resto com espaço vazio
            if (c == '\n' || c == '\r' || c == '\0') {
                for (int k = j; k < COLUNAS; k++) {
                    mapa[linhaAtual][k] = ' ';
                }
                break;
            }
            // Armazena o caractere na matriz do mapa   
            mapa[linhaAtual][j] = c;

            // Mario
            if (c == 'm' || c == 'M') {
                InicializarJogador((float)(j * 10), (float)(linhaAtual * 25 + 80));
                mapa[linhaAtual][j] = ' '; 
            }
            // Inimigos
            else if (c == 'e' || c == 'E') {
                AdicionarInimigo((float)(j * 10), (float)(linhaAtual * 25 + 80));
                mapa[linhaAtual][j] = ' ';
            }
        }
        linhaAtual++;
    }

    fclose(file);
}

void DesenharMapa(void) {
    // Desenha as plataformas azuis e os canos baseados na matriz do mapa
    for (int i = 0; i < LINHAS; i++) {
        for (int j = 0; j < COLUNAS; j++) {
            char c = mapa[i][j];
            
            // Plataformas
            if (c == 'p' || c == 'P' || c == '#') {
                DrawRectangle(j * 10, i * 25 + 80, 10, 25, BLUE);
            }
            // Cano S (Início do cano) - Ampliado em 2x
            else if (c == 'S' && texturaCanoS.id > 0) {
                Rectangle origem = { 0.0f, 0.0f, (float)texturaCanoS.width, (float)texturaCanoS.height };
                Rectangle destino = { 
                    (float)(j * 10), 
                    (float)(i * 25 + 80), 
                    (float)texturaCanoS.width * 2.0f, 
                    (float)texturaCanoS.height * 2.0f 
                };
                DrawTexturePro(texturaCanoS, origem, destino, (Vector2){0, 0}, 0.0f, WHITE);
            }
            // Cano Reto (Retornos 1 e 2) - Ampliado em 2x
            else if ((c == '1' || c == '2') && texturaCanoReto.id > 0) {
                Rectangle origem = { 0.0f, 0.0f, (float)texturaCanoReto.width, (float)texturaCanoReto.height };
                Rectangle destino = { 
                    (float)(j * 10), 
                    (float)(i * 25 + 80), 
                    (float)texturaCanoReto.width * 2.0f, 
                    (float)texturaCanoReto.height * 2.0f 
                };
                DrawTexturePro(texturaCanoReto, origem, destino, (Vector2){0, 0}, 0.0f, WHITE);
            }
        }
    }
    // Desenha o chão de tijolinhos esticado na base da tela
    if (texturaChao.id > 0) {
        Rectangle origemRec = { 0.0f, 0.0f, (float)texturaChao.width, (float)texturaChao.height };
        Rectangle destinoRec = { 0.0f, 615.0f, 1200.0f, 35.0f }; 
        DrawTexturePro(texturaChao, origemRec, destinoRec, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        DrawRectangle(0, 615, 1200, 35, BROWN);
    }
}

void VerificarTeletransporteCano(void) {
    // Usando 'mario' declarado em jogador.h
    int colunaMario = (int)(mario.x / 10.0f);
    int linhaMario = (int)((mario.y - 80.0f) / 25.0f);

    if (linhaMario >= 0 && linhaMario < LINHAS && colunaMario >= 0 && colunaMario < COLUNAS) {
        char atual = mapa[linhaMario][colunaMario];

        if (atual == 'S' && IsKeyPressed(KEY_DOWN)) {
            char destinoDesejado = '1'; 
            //M - Posição inicial de Mário (Jogador)
            //P - Plataformas
            //S - Início do canos
            //1-2: Retornos dos canos
            for (int i = 0; i < LINHAS; i++) {
                for (int j = 0; j < COLUNAS; j++) {
                    if (mapa[i][j] == destinoDesejado) {
                        mario.x = (float)(j * 10);
                        mario.y = (float)(i * 25 + 80);
                        return;
                    }
                }
            }
        }
    }
}

int EBloqueio(float x, float y) {
    // Converte as coordenadas do mundo para índices da matriz do mapa
    int coluna = (int)(x / 10.0f);
    int linha = (int)((y - 80.0f) / 25.0f);
    // Verifica se a posição está fora dos limites do mapa
    if (linha < 0 || linha >= LINHAS || coluna < 0 || coluna >= COLUNAS) {
        return 0;
    }
    char c = mapa[linha][coluna];
    // Verifica se o caractere na posição do mapa é um bloqueio (plataforma ou cano)    
    if (c == 'p' || c == 'P' || c == '#' || c == 'S' || c == '1' || c == '2') {
        return 1;
    }
    return 0;
}
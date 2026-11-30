#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>


#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/keyboard.h>

#include "funcoes.h"

#define LARGURA_INTERNA 1280.0f
#define ALTURA_INTERNA  720.0f

#define LARGURA_TELA 1280
#define ALTURA_TELA 720
#define FPS 60.0
#define CHAO_Y 600.0f
#define VELOCIDADE_PROJETIL 12.0f
#define RAIO_PROJETIL 12.0f
#define PROJ_FRAME 128
#define PROJ_FRAMES 11
#define PROJ_BOLA_RAIO 28.0f
#define PROJ_CENTRO_X 89.0f
#define PROJ_CENTRO_Y 64.0f
#define MAGO_FRAME_LARGURA 384
#define MAGO_FRAME_ALTURA 320
#define MAGO_FRAMES 5
#define MAGO_LARGURA 230.0f
#define MAGO_ALTURA 200.0f
#define ALVO_SRC_POS 128
#define ALVO_SRC_TAM 800
#define ALVO_DIAMETRO 130.0f
#define TEMPO_LIMITE_FASE 25.0f

#define COR_MADEIRA_ESCURA al_map_rgb(105,65,30)
#define COR_MADEIRA_MEDIA al_map_rgb(160,105,55)
#define COR_MADEIRA_CLARA al_map_rgb(205,155,95)
#define COR_VEIO_ESCURO al_map_rgb(80,48,22)
#define COR_VEIO_MEDIO al_map_rgb(130,82,40)
#define COR_VEIO_CLARO al_map_rgb(175,125,70)
#define COR_BORDA al_map_rgb(55,32,14)
#define COR_CREME al_map_rgb(250,235,200)
#define COR_TEXTO al_map_rgb(50,28,12)
#define COR_FORMULA al_map_rgb(100,62,28)

typedef enum {
    TELA_INICIAL,
    TELA_TUTORIAL,
    TELA_ESCOLHA_FUNCAO,
    TELA_PARAMETROS,
    TELA_JOGO,
    TELA_PAUSA,
    TELA_FASE_CONCLUIDA,
    TELA_GAME_OVER,
    TELA_RECORDES,
    TELA_NOVO_RECORDE
} EstadoJogo;

typedef struct {
    float x, y, distancia, angulo;
    bool ativo;
} Projetil;

typedef enum {
    MOV_ESQUERDA_DIREITA,
    MOV_CIMA_BAIXO,
    MOV_CIRCULAR,
    MOV_DIAGONAL
} TipoMovimentoAlvo;

typedef struct {
    char nome[32];
    float tempo;
} Recorde;

typedef struct {
    TipoFuncao tipo;
    const char* nome;
    const char* descricao;
    const char* formula;
    float alvo_x, alvo_y;
    bool tem_obstaculo;
    float obs_x, obs_y, obs_w, obs_h;
    bool tem_obstaculo2;
    float obs2_x, obs2_y, obs2_w, obs2_h;
    bool alvo_movel;
    float amp_movimento;
    float vel_movimento;
} DadosFase;

// Fases de Treino (Como Jogar - Alvos estáticos e sem limite de tempo)
const DadosFase fases_tutorial[4] = {
    { FUNCAO_LINEAR, "TREINO 1: FUNCAO LINEAR", "Desafio da Linha Reta", "y = ax + b", 1040.0f, CHAO_Y - (ALVO_DIAMETRO / 2.0f) - 60.0f, false, 0, 0, 0, 0, false, 0, 0, 0, 0, false, 0.0f, 0.0f },
    { FUNCAO_QUADRATICA, "TREINO 2: FUNCAO QUADRATICA", "Salte por cima da Muralha!", "y = ax^2 + bx + c", 1040.0f, CHAO_Y - (ALVO_DIAMETRO / 2.0f) - 60.0f, true, 580.0f, 300.0f, 60.0f, 300.0f, false, 0, 0, 0, 0, false, 0.0f, 0.0f },
    { FUNCAO_EXPONENCIAL, "TREINO 3: FUNCAO EXPONENCIAL", "Curva de Subida Veloz", "y = a^x", 980.0f, 250.0f, false, 0, 0, 0, 0, false, 0, 0, 0, 0, false, 0.0f, 0.0f },
    { FUNCAO_TRIGONOMETRICA, "TREINO 4: ONDA SENOIDAL", "Ziguezague entre duas muralhas!", "y = a sen(bx) + c", 1080.0f, 420.0f, true, 480.0f, 340.0f, 50.0f, 260.0f, true, 740.0f, 80.0f, 60.0f, 300.0f, false, 0.0f, 0.0f }
};

// Fases da Campanha Real (Alvos em movimento e cronômetro ativo!)
const DadosFase fases_campanha[4] = {
    { FUNCAO_LINEAR, "FASE 1: ALVO EM MOVIMENTO", "Acerte a plataforma flutuante", "y = ax + b", 1040.0f, 350.0f, false, 0, 0, 0, 0, false, 0, 0, 0, 0, true, 110.0f, 1.8f },
    { FUNCAO_QUADRATICA, "FASE 2: PARABOLA DINAMICA", "Supere a muralha e acerte o alvo oscilante", "y = ax^2 + bx + c", 1040.0f, 400.0f, true, 580.0f, 270.0f, 60.0f, 330.0f, false, 0, 0, 0, 0, true, 90.0f, 2.2f },
    { FUNCAO_EXPONENCIAL, "FASE 3: ASCENSAO RAPIDA", "Alcance o alvo nas alturas", "y = a^x", 980.0f, 260.0f, false, 0, 0, 0, 0, false, 0, 0, 0, 0, true, 80.0f, 2.0f },
    { FUNCAO_TRIGONOMETRICA, "FASE 4: DANCA DAS ONDAS", "Desvie das barreiras e acerte no ritmo", "y = a sen(bx) + c", 1080.0f, 360.0f, true, 480.0f, 320.0f, 50.0f, 280.0f, true, 740.0f, 60.0f, 60.0f, 320.0f, true, 100.0f, 2.5f }
};

// Recordes da Sessão: 3 melhores tempos para cada uma das 4 fases
Recorde top_recordes[4][3] = {
    { { "", 999.0f }, { "", 999.0f }, { "", 999.0f } },
    { { "", 999.0f }, { "", 999.0f }, { "", 999.0f } },
    { { "", 999.0f }, { "", 999.0f }, { "", 999.0f } },
    { { "", 999.0f }, { "", 999.0f }, { "", 999.0f } }
};

// Retorna a posição do novo recorde: 0, 1 ou 2. Retorna -1 se não entrou.
int registrar_tempo_fase(int fase_idx, float tempo_gasto) {
    if (fase_idx < 0 || fase_idx >= 4) return -1;

    for (int i = 0; i < 3; i++) {
        if (tempo_gasto < top_recordes[fase_idx][i].tempo) {
            for (int j = 2; j > i; j--) {
                top_recordes[fase_idx][j] = top_recordes[fase_idx][j - 1];
            }

            top_recordes[fase_idx][i].tempo = tempo_gasto;
            top_recordes[fase_idx][i].nome[0] = '\0';
            return i;
        }
    }

    return -1;
}

float calcular_y_ajustado(float x, ParametrosFuncao f) {
    if (f.tipo == FUNCAO_LINEAR) {
        return ((f.a * x) / 10) + f.b;
    }
    else if (f.tipo == FUNCAO_QUADRATICA) {
        return ((f.a / 1000.0f) * x * x) + ((f.b * x) / 10) + f.c;
    }
    else if (f.tipo == FUNCAO_EXPONENCIAL) {
        if (f.a <= 0.0f) return 0.0f;
        float taxa = (f.a * 0.1f) / 1.5f;
        return 30.0f * (expf(taxa * (x / 100.0f)) - 1.0f);
    }
    else if (f.tipo == FUNCAO_TRIGONOMETRICA) {
        float freq = f.b / 1000.0f;
        return ((f.a * 10) * sinf(freq * x)) + f.c;
    }
    return 0.0f;
}

bool validar_parametros_local(ParametrosFuncao f, const char** motivo) {
    float y_zero = calcular_y_ajustado(0, f);
    if (!isfinite(y_zero)) {
        if (motivo) *motivo = "Erro matematico na origem.";
        return false;
    }
    return true;
}

void atualizar_posicao_alvo(TipoMovimentoAlvo movimento, float tempo,
    float base_x, float base_y, float* x, float* y) {

    const float margem_x = ALVO_DIAMETRO / 2.0f + 25.0f;
    const float margem_y = ALVO_DIAMETRO / 2.0f + 35.0f;

    switch (movimento) {
    case MOV_ESQUERDA_DIREITA: {
        const float amplitude = 180.0f;
        *x = base_x + sinf(tempo * 1.35f) * amplitude;
        *y = base_y;
        break;
    }

    case MOV_CIMA_BAIXO: {
        const float amplitude = 135.0f;
        *x = base_x;
        *y = base_y + sinf(tempo * 1.45f) * amplitude;
        break;
    }

    case MOV_CIRCULAR: {
        const float raio = 115.0f;
        const float velocidade = 1.15f;
        *x = base_x + cosf(tempo * velocidade) * raio;
        *y = base_y + sinf(tempo * velocidade) * raio;
        break;
    }

    case MOV_DIAGONAL: {
        const float amplitude = 145.0f;
        float t = (sinf(tempo * 1.15f) + 1.0f) * 0.5f;
        *x = base_x - amplitude + (2.0f * amplitude * t);
        *y = base_y - amplitude + (2.0f * amplitude * t);
        break;
    }
    }

    // Mantém o centro do alvo dentro da área jogável.
    if (*x < margem_x) *x = margem_x;
    if (*x > LARGURA_TELA - margem_x) *x = LARGURA_TELA - margem_x;
    if (*y < margem_y) *y = margem_y;
    if (*y > CHAO_Y - margem_y) *y = CHAO_Y - margem_y;
}

void desenhar_trajetoria_local(float ox, float oy, float max_x, ParametrosFuncao f, ALLEGRO_COLOR cor) {
    float x_ant = ox;
    float y_base = calcular_y_ajustado(0, f);
    float y_ant = oy;

    for (float d = 2.0f; d <= max_x; d += 4.0f) {
        float px = ox + d;
        float py = oy - (calcular_y_ajustado(d, f) - y_base);

        if (!isfinite(py)) break;

        if (py > -8000.0f && py < 8000.0f && y_ant > -8000.0f && y_ant < 8000.0f) {
            al_draw_line(x_ant, y_ant, px, py, cor, 2.0f);
        }

        x_ant = px;
        y_ant = py;
    }
}

bool colisao_segmento_circulo(float x1, float y1, float x2, float y2, float cx, float cy, float raio) {
    float dx = x2 - x1; float dy = y2 - y1;
    float d = dx * dx + dy * dy; float t = 0;
    if (d > 0.0001f) t = ((cx - x1) * dx + (cy - y1) * dy) / d;
    if (t < 0) t = 0; if (t > 1) t = 1;
    float px = x1 + t * dx; float py = y1 + t * dy;
    float ex = cx - px; float ey = cy - py;
    return ex * ex + ey * ey <= raio * raio;
}

bool colisao_circulo_retangulo(float cx, float cy, float raio, float rx, float ry, float rw, float rh) {
    float px = (cx < rx) ? rx : (cx > rx + rw ? rx + rw : cx);
    float py = (cy < ry) ? ry : (cy > ry + rh ? ry + rh : cy);
    float dx = cx - px;
    float dy = cy - py;
    return (dx * dx + dy * dy) < (raio * raio);
}

bool campo_usado(TipoFuncao tipo, int campo) {
    if (campo == 0) return true;
    if (tipo == FUNCAO_EXPONENCIAL) return false;
    if (tipo == FUNCAO_LINEAR && campo == 2) return false;
    return true;
}

int proximo_campo(TipoFuncao tipo, int atual) {
    for (int i = 1; i <= 3; i++) {
        int c = (atual + i) % 3;
        if (campo_usado(tipo, c)) return c;
    }
    return 0;
}

bool converter_float(const char* texto, float* valor) {
    char* fim;
    if (!texto[0] || !strcmp(texto, "-") || !strcmp(texto, ".")) return false;
    double numero = strtod(texto, &fim);
    if (*fim != '\0') return false;
    *valor = (float)numero; return true;
}

bool montar_previa(TipoFuncao tipo, char entradas[3][32], ParametrosFuncao* f) {
    float* destino[3] = { &f->a, &f->b, &f->c };
    bool preenchido = false;
    f->tipo = tipo; f->a = f->b = f->c = 0;

    for (int i = 0; i < 3; i++) {
        if (!campo_usado(tipo, i)) continue;
        if (entradas[i][0] == '\0') { *destino[i] = 0; continue; }
        if (!converter_float(entradas[i], destino[i])) return false;
        preenchido = true;
    }
    return preenchido;
}

void resetar_projetil(Projetil* p) {
    p->x = 0; p->y = 0; p->distancia = 0; p->angulo = 0; p->ativo = false;
}

void adicionar_caractere(char* texto, size_t capacidade, int unichar) {
    if (unichar < 0 || unichar > 127) return;
    char c = (char)unichar; size_t tamanho = strlen(texto);
    if (tamanho + 1 >= capacidade) return;
    if (c == '-' && tamanho != 0) return;
    if (c == '.' && strchr(texto, '.')) return;
    if ((c >= '0' && c <= '9') || c == '.' || c == '-') {
        texto[tamanho] = c; texto[tamanho + 1] = '\0';
    }
}

void apagar_ultimo(char* texto) {
    size_t tamanho = strlen(texto);
    if (tamanho > 0) texto[tamanho - 1] = '\0';
}

bool mouse_na_caixa(float mx, float my, float x1, float y1, float x2, float y2) {
    return mx >= x1 && mx <= x2 && my >= y1 && my <= y2;
}

void desenhar_prego(float x, float y) {
    al_draw_filled_circle(x, y, 3.5f, al_map_rgb(60, 60, 65));
    al_draw_filled_circle(x - 1, y - 1, 1.5f, al_map_rgb(180, 180, 190));
}

void desenhar_tabua(float x1, float y1, float x2, float y2, ALLEGRO_COLOR base, ALLEGRO_COLOR veio, int semente) {
    al_draw_filled_rounded_rectangle(x1, y1, x2, y2, 6, 6, base);
    for (float y = y1 + 4; y < y2 - 3; y += 5) {
        int v = (semente * 37 + (int)y * 13) % 100;
        float inicio = x1 + 6 + (v % 20);
        float fim = x2 - 6 - ((v * 7) % 30);
        al_draw_line(inicio, y, fim, y + (v % 3) - 1, veio, 1);
    }
    float nx = x1 + (x2 - x1) * (0.2f + (semente % 6) * 0.12f);
    float ny = (y1 + y2) / 2;
    al_draw_ellipse(nx, ny, 6, 3, veio, 1);
    al_draw_ellipse(nx, ny, 3, 1.5f, veio, 1);
    al_draw_rounded_rectangle(x1, y1, x2, y2, 6, 6, COR_BORDA, 2);
}

void desenhar_placa(float x1, float y1, float x2, float y2) {
    al_draw_filled_rounded_rectangle(x1 + 6, y1 + 6, x2 + 6, y2 + 6, 12, 12, al_map_rgba(0, 0, 0, 90));
    desenhar_tabua(x1, y1, x2, y2, COR_MADEIRA_ESCURA, COR_VEIO_ESCURO, 1);
    al_draw_rounded_rectangle(x1, y1, x2, y2, 12, 12, COR_BORDA, 4);
    desenhar_prego(x1 + 10, y1 + 10); desenhar_prego(x2 - 10, y1 + 10);
    desenhar_prego(x1 + 10, y2 - 10); desenhar_prego(x2 - 10, y2 - 10);
}

void desenhar_medalhao(ALLEGRO_FONT* font, float cx, float cy, const char* texto) {
    al_draw_filled_circle(cx, cy, 18, al_map_rgb(60, 60, 65));
    al_draw_filled_circle(cx, cy, 15, al_map_rgb(95, 95, 105));
    al_draw_circle(cx, cy, 15, al_map_rgb(190, 190, 200), 1.5f);
    al_draw_text(font, COR_CREME, cx, cy - 5, ALLEGRO_ALIGN_CENTER, texto);
}

void texto_com_sombra(ALLEGRO_FONT* font, float x, float y, int alinhamento, const char* texto) {
    al_draw_text(font, COR_TEXTO, x + 1, y + 1, alinhamento, texto);
    al_draw_text(font, COR_CREME, x, y, alinhamento, texto);
}

ALLEGRO_SAMPLE* carregar_sample_recurso(const char* nome) {
    ALLEGRO_PATH* caminho = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    ALLEGRO_SAMPLE* sample = NULL;

    if (caminho) {
        al_append_path_component(caminho, nome);
        sample = al_load_sample(al_path_cstr(caminho, ALLEGRO_NATIVE_PATH_SEP));
        al_destroy_path(caminho);
    }

    if (!sample) sample = al_load_sample(nome);
    return sample;
}

ALLEGRO_AUDIO_STREAM* carregar_musica_recurso(const char* nome) {
    ALLEGRO_PATH* caminho = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    ALLEGRO_AUDIO_STREAM* stream = NULL;

    if (caminho) {
        al_append_path_component(caminho, nome);
        stream = al_load_audio_stream(al_path_cstr(caminho, ALLEGRO_NATIVE_PATH_SEP), 4, 2048);
        al_destroy_path(caminho);
    }

    if (!stream) stream = al_load_audio_stream(nome, 4, 2048);
    return stream;
}


void trocar_musica(ALLEGRO_AUDIO_STREAM** atual, ALLEGRO_AUDIO_STREAM* nova) {
    if (*atual == nova) return;

    if (*atual) {
        al_set_audio_stream_playing(*atual, false);
    }

    *atual = nova;

    if (*atual) {
        al_set_audio_stream_playmode(*atual, ALLEGRO_PLAYMODE_LOOP);
        al_set_audio_stream_loop_secs(*atual, 0.0, al_get_audio_stream_length_secs(*atual));
        al_set_audio_stream_gain(*atual, 0.35f);
        al_set_audio_stream_playing(*atual, true);
    }
}

void atualizar_audio_estado(
    EstadoJogo estado,
    EstadoJogo* estado_anterior,
    bool modo_tutorial,
    ALLEGRO_AUDIO_STREAM* musica_menu,
    ALLEGRO_AUDIO_STREAM* musica_fases,
    ALLEGRO_AUDIO_STREAM** musica_atual,
    ALLEGRO_SAMPLE* som_vitoria,
    ALLEGRO_SAMPLE* som_derrota
) {
    // Troca de música conforme a tela atual.
    bool tela_menu =
        estado == TELA_INICIAL ||
        estado == TELA_ESCOLHA_FUNCAO ||
        estado == TELA_TUTORIAL ||
        estado == TELA_RECORDES;

    if (tela_menu) {
        trocar_musica(musica_atual, musica_menu);
    }
    else {
        trocar_musica(musica_atual, musica_fases);
    }

    // Toca os efeitos apenas uma vez quando entramos nas telas de resultado.
    if (estado != *estado_anterior) {
        if (estado == TELA_FASE_CONCLUIDA || estado == TELA_NOVO_RECORDE) {
            if (som_vitoria) {
                al_play_sample(som_vitoria, 0.85f, 0.0f, 1.0f,
                    ALLEGRO_PLAYMODE_ONCE, NULL);
            }
        }
        else if (estado == TELA_GAME_OVER) {
            if (som_derrota) {
                al_play_sample(som_derrota, 0.85f, 0.0f, 1.0f,
                    ALLEGRO_PLAYMODE_ONCE, NULL);
            }
        }
    }

    *estado_anterior = estado;
}

ALLEGRO_BITMAP* carregar_bitmap_recurso(const char* nome) {
    ALLEGRO_PATH* caminho = al_get_standard_path(ALLEGRO_RESOURCES_PATH);
    ALLEGRO_BITMAP* bitmap = NULL;
    if (caminho) {
        al_append_path_component(caminho, nome);
        bitmap = al_load_bitmap(al_path_cstr(caminho, ALLEGRO_NATIVE_PATH_SEP));
        al_destroy_path(caminho);
    }
    if (!bitmap) bitmap = al_load_bitmap(nome);
    return bitmap;
}

void desenhar_tela_selecao_completa(ALLEGRO_FONT* font, ALLEGRO_BITMAP* bg_selecao, bool modo_tutorial) {
    al_clear_to_color(al_map_rgb(25, 25, 35));

    if (bg_selecao) {
        al_draw_scaled_bitmap(bg_selecao, 0, 0,
            al_get_bitmap_width(bg_selecao),
            al_get_bitmap_height(bg_selecao),
            0, 0, LARGURA_TELA, ALTURA_TELA, 0);
    }

    desenhar_placa(180, 25, 1100, 115);
    desenhar_tabua(200, 35, 1080, 105, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 3);
    if (modo_tutorial) {
        texto_com_sombra(font, 640, 45, ALLEGRO_ALIGN_CENTER, "CENTRO DE TREINAMENTO (COMO JOGAR)");
        texto_com_sombra(font, 640, 72, ALLEGRO_ALIGN_CENTER, "Alvos estaticos e sem tempo limite. Treine antes de ir para a Campanha!");
    }
    else {
        texto_com_sombra(font, 640, 45, ALLEGRO_ALIGN_CENTER, "CAMPANHA: SELECAO DE FASES");
        texto_com_sombra(font, 640, 72, ALLEGRO_ALIGN_CENTER, "Alvos em movimento e tempo limite de 40s! Escolha um desafio:");
    }

    float pos_fases[4][4] = {
        { 160, 150, 600, 370 },
        { 680, 150, 1120, 370 },
        { 160, 400, 600, 620 },
        { 680, 400, 1120, 620 }
    };

    const char* nums[4] = { "1", "2", "3", "4" };
    const DadosFase* lista = modo_tutorial ? fases_tutorial : fases_campanha;

    for (int i = 0; i < 4; i++) {
        float x1 = pos_fases[i][0];
        float y1 = pos_fases[i][1];
        float x2 = pos_fases[i][2];
        float y2 = pos_fases[i][3];

        desenhar_placa(x1, y1, x2, y2);
        desenhar_tabua(x1 + 15, y1 + 15, x2 - 15, y2 - 15, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 12 + i);

        desenhar_medalhao(font, x1 + 50, y1 + 50, nums[i]);

        texto_com_sombra(font, x1 + 85, y1 + 35, 0, lista[i].nome);
        al_draw_text(font, COR_TEXTO, x1 + 85, y1 + 62, 0, lista[i].descricao);
        al_draw_textf(font, COR_FORMULA, x1 + 85, y1 + 95, 0, "Formula: %s", lista[i].formula);

        desenhar_tabua(x1 + 85, y1 + 135, x2 - 40, y1 + 180, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 50 + i);
        texto_com_sombra(font, (x1 + 85 + x2 - 40) / 2.0f, y1 + 150, ALLEGRO_ALIGN_CENTER, "JOGAR FASE");
    }

    texto_com_sombra(font, 640, 665, ALLEGRO_ALIGN_CENTER, "ESC = Voltar ao Menu Principal");
}

void desenhar_menu_parametros(ALLEGRO_FONT* font, int fase_idx, int campo, char entradas[3][32],
    bool erro_ativo, const char* erro, bool modo_tutorial, float tempo_restante) {
    static const char* letras[3] = { "A", "B", "C" };
    static const char* rotulos[3] = { "Valor de A", "Valor de B", "Valor de C" };
    char titulo[64];
    const DadosFase* lista = modo_tutorial ? fases_tutorial : fases_campanha;
    TipoFuncao tipo = lista[fase_idx].tipo;

    desenhar_placa(20, 30, 420, 370);
    desenhar_tabua(40, 42, 400, 85, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 2);
    snprintf(titulo, sizeof(titulo), "%s", lista[fase_idx].nome);
    texto_com_sombra(font, 56, 48, 0, titulo);
    texto_com_sombra(font, 56, 65, 0, lista[fase_idx].formula);

    for (int i = 0; i < 3; i++) {
        float y = 98 + i * 45;
        desenhar_tabua(40, y, 400, y + 38, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 20 + i);
        if (i == campo && campo_usado(tipo, i)) al_draw_rounded_rectangle(40, y, 400, y + 38, 6, 6, al_map_rgb(255, 230, 120), 3);
        desenhar_medalhao(font, 62, y + 19, letras[i]);

        if (!campo_usado(tipo, i)) {
            al_draw_text(font, al_map_rgb(110, 90, 70), 86, y + 12, 0, "Nao utilizado nesta fase");
        }
        else {
            al_draw_text(font, COR_TEXTO, 86, y + 6, 0, rotulos[i]);
            al_draw_textf(font, COR_FORMULA, 86, y + 21, 0, "%s%s", entradas[i], i == campo ? "_" : "");
        }
    }

    // O cronômetro da campanha fica no topo da tela durante o gameplay.
    // O tutorial continua sem limite de tempo.
    if (modo_tutorial) {
        texto_com_sombra(font, 220, 240, ALLEGRO_ALIGN_CENTER, "Modo Treino (Sem tempo limite)");
    }

    texto_com_sombra(font, 40, 265, 0, "ENTER = disparar projetil");
    texto_com_sombra(font, 40, 283, 0, "TAB = trocar campo");
    texto_com_sombra(font, 40, 301, 0, "ESC = voltar para selecao de fases");

    if (erro_ativo) {
        al_draw_filled_rounded_rectangle(40, 320, 400, 350, 6, 6, al_map_rgb(255, 225, 225));
        al_draw_rounded_rectangle(40, 320, 400, 350, 6, 6, al_map_rgb(150, 30, 30), 2);
        al_draw_text(font, al_map_rgb(200, 30, 30), 220, 328, ALLEGRO_ALIGN_CENTER, erro);
    }
}

void desenhar_tela_recordes(ALLEGRO_FONT* font, ALLEGRO_BITMAP* bg_selecao) {
    al_clear_to_color(al_map_rgb(25, 25, 35));
    if (bg_selecao) {
        al_draw_scaled_bitmap(bg_selecao, 0, 0, al_get_bitmap_width(bg_selecao),
            al_get_bitmap_height(bg_selecao), 0, 0, LARGURA_TELA, ALTURA_TELA, 0);
    }

    desenhar_placa(280, 25, 1000, 115);
    desenhar_tabua(300, 35, 980, 105, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 3);
    texto_com_sombra(font, 640, 48, ALLEGRO_ALIGN_CENTER, "RECORDES POR FASE (CAMPANHA)");
    texto_com_sombra(font, 640, 75, ALLEGRO_ALIGN_CENTER,
        "Melhores tempos de conclusao registrados nesta sessao:");

    float pos[4][4] = {
        { 160, 150, 600, 360 },
        { 680, 150, 1120, 360 },
        { 160, 390, 600, 600 },
        { 680, 390, 1120, 600 }
    };
    const char* nomes[4] = {
        "FASE 1: LINEAR", "FASE 2: QUADRATICA",
        "FASE 3: EXPONENCIAL", "FASE 4: TRIGONOMETRICA"
    };

    for (int f = 0; f < 4; f++) {
        float x1 = pos[f][0], y1 = pos[f][1], x2 = pos[f][2], y2 = pos[f][3];
        desenhar_placa(x1, y1, x2, y2);
        desenhar_tabua(x1 + 15, y1 + 15, x2 - 15, y2 - 15,
            COR_MADEIRA_CLARA, COR_VEIO_CLARO, 40 + f);
        texto_com_sombra(font, (x1 + x2) / 2.0f, y1 + 25,
            ALLEGRO_ALIGN_CENTER, nomes[f]);

        for (int i = 0; i < 3; i++) {
            char txt[96];
            if (top_recordes[f][i].tempo < 900.0f) {
                const char* nome = top_recordes[f][i].nome[0]
                    ? top_recordes[f][i].nome : "JOGADOR";
                sprintf(txt, "%d. %s - %.2f segundos",
                    i + 1, nome, top_recordes[f][i].tempo);
            }
            else {
                sprintf(txt, "%d. Lugar: ---", i + 1);
            }
            al_draw_text(font, COR_TEXTO, (x1 + x2) / 2.0f,
                y1 + 65 + (i * 35), ALLEGRO_ALIGN_CENTER, txt);
        }
    }

    desenhar_placa(500, 630, 780, 690);
    texto_com_sombra(font, 640, 650, ALLEGRO_ALIGN_CENTER, "ESC = Voltar ao Menu");
}

void desenhar_estado(EstadoJogo estado, ALLEGRO_FONT* font, ALLEGRO_BITMAP* mage, ALLEGRO_BITMAP* alvo_bmp,
    ALLEGRO_BITMAP* bg_fases[4], ALLEGRO_BITMAP* intro, ALLEGRO_BITMAP* bg_selecao, ALLEGRO_BITMAP* proj_bmp,
    int fase_idx, char entradas[3][32], int campo, ParametrosFuncao funcao, Projetil* projetil,
    int vidas, float frame, bool msg_ativa, const char* msg, float ox, float oy, float mx, float my,
    bool modo_tutorial, float tempo_restante, float tempo_vitoria, float tempo_anim_alvo,
    TipoMovimentoAlvo movimento_alvo, const char* nome_recorde) {

    const DadosFase* lista = modo_tutorial ? fases_tutorial : fases_campanha;
    const DadosFase* fase = &lista[fase_idx];

    // Posição renderizada do alvo
    float alvo_render_x = fase->alvo_x;
    float alvo_render_y = fase->alvo_y;
    if (fase->alvo_movel && !modo_tutorial) {
        atualizar_posicao_alvo(movimento_alvo, tempo_anim_alvo,
            fase->alvo_x, fase->alvo_y, &alvo_render_x, &alvo_render_y);
    }

    // TELA INICIAL
    if (estado == TELA_INICIAL) {
        al_clear_to_color(al_map_rgb(25, 25, 35));
        if (intro) {
            al_draw_scaled_bitmap(intro, 0, 0, al_get_bitmap_width(intro), al_get_bitmap_height(intro), 0, 0, LARGURA_TELA, ALTURA_TELA, 0);
        }

        desenhar_placa(380, 25, 900, 110);
        desenhar_tabua(400, 35, 880, 100, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 7);
        texto_com_sombra(font, 640, 48, ALLEGRO_ALIGN_CENTER, "FUNCTION WARS");
        texto_com_sombra(font, 640, 72, ALLEGRO_ALIGN_CENTER, "A magia da matematica esta em suas maos");

        // Placas levemente menores, mantendo a mesma estética e proporção.
        desenhar_placa(735, 180, 1190, 255);
        texto_com_sombra(font, 962, 201, ALLEGRO_ALIGN_CENTER, "CAMPANHA");
        texto_com_sombra(font, 962, 225, ALLEGRO_ALIGN_CENTER, "ENTER / Clique - iniciar");

        desenhar_placa(735, 285, 1190, 360);
        texto_com_sombra(font, 962, 306, ALLEGRO_ALIGN_CENTER, "COMO JOGAR (TREINO)");
        texto_com_sombra(font, 962, 330, ALLEGRO_ALIGN_CENTER, "T - instrucoes e treino");

        desenhar_placa(735, 390, 1190, 465);
        texto_com_sombra(font, 962, 411, ALLEGRO_ALIGN_CENTER, "RECORDES");
        texto_com_sombra(font, 962, 435, ALLEGRO_ALIGN_CENTER, "Melhores tempos da sessao");

        desenhar_placa(825, 500, 1100, 565);
        texto_com_sombra(font, 962, 522, ALLEGRO_ALIGN_CENTER, "SAIR - ESC");

        if (mage) {
            al_draw_scaled_bitmap(mage, ((int)frame % MAGO_FRAMES) * MAGO_FRAME_LARGURA, 0,
                MAGO_FRAME_LARGURA, MAGO_FRAME_ALTURA, 35, 183, 520, 417, 0);
        }
        return;
    }

    if (estado == TELA_ESCOLHA_FUNCAO) {
        desenhar_tela_selecao_completa(font, bg_selecao, false);
        return;
    }

    if (estado == TELA_TUTORIAL) {
        desenhar_tela_selecao_completa(font, bg_selecao, true);
        return;
    }

    if (estado == TELA_RECORDES) {
        desenhar_tela_recordes(font, bg_selecao);
        return;
    }

    // TELAS DE JOGO / PARAMETROS
    al_clear_to_color(al_map_rgb(25, 25, 35));
    if (bg_fases[fase_idx]) {
        al_draw_scaled_bitmap(bg_fases[fase_idx], 0, 0, al_get_bitmap_width(bg_fases[fase_idx]), al_get_bitmap_height(bg_fases[fase_idx]), 0, 0, LARGURA_TELA, ALTURA_TELA, 0);
    }

    // Desenhar Mago
    if (mage) {
        al_draw_scaled_bitmap(mage, ((int)frame % MAGO_FRAMES) * MAGO_FRAME_LARGURA, 0,
            MAGO_FRAME_LARGURA, MAGO_FRAME_ALTURA, mx, my, MAGO_LARGURA, MAGO_ALTURA, 0);
    }

    // Desenhar Alvo (recorte centralizado do sprite)
    float araio = ALVO_DIAMETRO / 2.0f;
    if (alvo_bmp) {
        al_draw_scaled_bitmap(alvo_bmp, ALVO_SRC_POS, ALVO_SRC_POS, ALVO_SRC_TAM, ALVO_SRC_TAM,
            alvo_render_x - araio, alvo_render_y - araio, ALVO_DIAMETRO, ALVO_DIAMETRO, 0);
    }

    // Desenhar Obstáculos no estilo tábua original
    if (fase->tem_obstaculo) {
        desenhar_tabua(fase->obs_x, fase->obs_y,
            fase->obs_x + fase->obs_w, fase->obs_y + fase->obs_h,
            COR_MADEIRA_ESCURA, COR_VEIO_ESCURO, 15);
    }
    if (fase->tem_obstaculo2) {
        desenhar_tabua(fase->obs2_x, fase->obs2_y,
            fase->obs2_x + fase->obs2_w, fase->obs2_y + fase->obs2_h,
            COR_MADEIRA_ESCURA, COR_VEIO_ESCURO, 28);
    }

    if (!modo_tutorial) {
        ALLEGRO_COLOR cor_tempo = (tempo_restante <= 10.0f)
            ? al_map_rgb(220, 35, 35) : COR_CREME;
        desenhar_placa(500, 18, 780, 62);
        al_draw_textf(font, cor_tempo, 640, 28, ALLEGRO_ALIGN_CENTER,
            "TEMPO: %.1fs", tempo_restante);
    }

    if (estado == TELA_PARAMETROS) {
        ParametrosFuncao previa;
        if (!montar_previa(fase->tipo, entradas, &previa)) {
            previa = (ParametrosFuncao){ fase->tipo, 0, 0, 0 };
        }
        if (isfinite(calcular_y_ajustado(0, previa))) {
            desenhar_trajetoria_local(ox, oy, LARGURA_TELA - ox + 150, previa, al_map_rgb(80, 150, 255));
        }
        desenhar_menu_parametros(font, fase_idx, campo, entradas, msg_ativa, msg, modo_tutorial, tempo_restante);
    }
    else {
        desenhar_trajetoria_local(ox, oy, LARGURA_TELA - ox + 150, funcao, al_map_rgb(80, 150, 255));

        if (projetil->ativo) {
            float pulso = 1.0f + 0.12f * sinf(projetil->distancia * 0.15f);
            float escala = RAIO_PROJETIL / PROJ_BOLA_RAIO * pulso;
            int atual = (int)(projetil->distancia / VELOCIDADE_PROJETIL / 2.0f) % PROJ_FRAMES;
            if (proj_bmp) {
                al_draw_tinted_scaled_rotated_bitmap_region(proj_bmp, atual * PROJ_FRAME, 0, PROJ_FRAME, PROJ_FRAME,
                    al_map_rgb(255, 255, 255), PROJ_CENTRO_X, PROJ_CENTRO_Y,
                    projetil->x, projetil->y, escala, escala, projetil->angulo, 0);
            }
            else {
                al_draw_filled_circle(projetil->x, projetil->y, RAIO_PROJETIL, al_map_rgb(255, 200, 50));
            }
        }

        // Placa HUD superior esquerda clássica
        desenhar_placa(20, 30, 420, 150);
        desenhar_tabua(40, 44, 400, 136, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 30);
        al_draw_textf(font, COR_TEXTO, 56, 52, 0, "%s", fase->nome);
        al_draw_textf(font, COR_TEXTO, 56, 72, 0, "Vidas do alvo: %d", vidas);
        if (modo_tutorial) {
            al_draw_text(font, al_map_rgb(40, 120, 40), 56, 92, 0, "Modo Treino (Sem tempo limite)");
        }
        al_draw_text(font, COR_FORMULA, 56, 114, 0, "P = Pausar  |  R = Reiniciar");

    }

    if (estado == TELA_NOVO_RECORDE) {
        al_draw_filled_rounded_rectangle(330, 145, 950, 565, 12, 12,
            al_map_rgba(0, 0, 0, 210));
        desenhar_placa(350, 165, 930, 545);
        desenhar_tabua(375, 185, 905, 255, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 50);
        texto_com_sombra(font, 640, 207, ALLEGRO_ALIGN_CENTER, "NOVO RECORDE!");

        char buf_recorde[96];
        sprintf(buf_recorde, "Tempo: %.2f segundos", tempo_vitoria);
        texto_com_sombra(font, 640, 280, ALLEGRO_ALIGN_CENTER, buf_recorde);
        texto_com_sombra(font, 640, 315, ALLEGRO_ALIGN_CENTER, "Digite seu nome:");

        desenhar_tabua(440, 350, 840, 405, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 51);
        al_draw_textf(font, COR_TEXTO, 640, 366, ALLEGRO_ALIGN_CENTER,
            "%s_", nome_recorde);
        desenhar_tabua(440, 420, 840, 495, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 52);
        texto_com_sombra(font, 640, 438, ALLEGRO_ALIGN_CENTER,
            "CONFIRMAR NOME");
        texto_com_sombra(font, 640, 478, ALLEGRO_ALIGN_CENTER,
            "ENTER = confirmar  |  ESC = usar JOGADOR");
        return;
    }

    if (estado == TELA_PAUSA) {
        al_draw_filled_rounded_rectangle(430, 235, 850, 475, 12, 12, al_map_rgba(0, 0, 0, 190));
        desenhar_placa(440, 245, 840, 465);
        texto_com_sombra(font, 640, 285, ALLEGRO_ALIGN_CENTER, "JOGO PAUSADO");
        texto_com_sombra(font, 640, 350, ALLEGRO_ALIGN_CENTER, "ENTER / P / ESC = continuar");
    }

    if (estado == TELA_FASE_CONCLUIDA) {
        al_draw_filled_rounded_rectangle(340, 180, 940, 540, 12, 12, al_map_rgba(0, 0, 0, 210));
        desenhar_placa(360, 200, 920, 520);
        desenhar_tabua(380, 220, 900, 290, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 10);
        texto_com_sombra(font, 640, 245, ALLEGRO_ALIGN_CENTER, "VITORIA! FASE CONCLUIDA!");

        texto_com_sombra(font, 640, 320, ALLEGRO_ALIGN_CENTER, fase->nome);

        char buf_vit[64];
        if (!modo_tutorial) {
            sprintf(buf_vit, "Tempo Total de Conclusao: %.2f segundos", tempo_vitoria);
            texto_com_sombra(font, 640, 350, ALLEGRO_ALIGN_CENTER, buf_vit);
        }
        else {
            texto_com_sombra(font, 640, 350, ALLEGRO_ALIGN_CENTER, "Treino Finalizado com Exito Matematico!");
        }

        desenhar_tabua(450, 410, 830, 470, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 35);
        texto_com_sombra(font, 640, 430, ALLEGRO_ALIGN_CENTER, "Clique ou ESPACO para Voltar");
    }

    if (estado == TELA_GAME_OVER) {
        al_draw_filled_rounded_rectangle(340, 180, 940, 540, 12, 12, al_map_rgba(60, 0, 0, 220));
        desenhar_placa(360, 200, 920, 520);
        desenhar_tabua(380, 220, 900, 290, COR_MADEIRA_ESCURA, COR_VEIO_ESCURO, 12);
        texto_com_sombra(font, 640, 245, ALLEGRO_ALIGN_CENTER, "TEMPO ESGOTADO!");

        texto_com_sombra(font, 640, 320, ALLEGRO_ALIGN_CENTER, "Os 40 segundos da fase se esgotaram!");

        desenhar_tabua(450, 380, 830, 430, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 36);
        texto_com_sombra(font, 640, 395, ALLEGRO_ALIGN_CENTER, "[R] Tentar Novamente");

        desenhar_tabua(450, 445, 830, 495, COR_MADEIRA_CLARA, COR_VEIO_CLARO, 37);
        texto_com_sombra(font, 640, 460, ALLEGRO_ALIGN_CENTER, "[ESC] Voltar ao Menu");
    }

    if (estado == TELA_JOGO && msg_ativa) {
        al_draw_filled_rounded_rectangle(490, 106, 790, 176, 8, 8, al_map_rgba(0, 0, 0, 90));
        desenhar_tabua(484, 100, 784, 170, COR_MADEIRA_MEDIA, COR_VEIO_MEDIO, 40);
        texto_com_sombra(font, 634, 131, ALLEGRO_ALIGN_CENTER, msg);
    }
}

void atualizar_projetil(Projetil* p, ParametrosFuncao funcao, int fase_idx, float ox, float oy,
    int* vidas, bool* m_ativa, float* m_tempo, const char** msg, EstadoJogo* estado,
    float alvo_render_x, float alvo_render_y, bool modo_tutorial, float tempo_restante,
    float* tempo_vitoria, int* pos_novo_recorde) {
    if (!p->ativo) return;

    float x_ant = p->x;
    float y_ant = p->y;
    float d_atual = p->distancia;
    float y_atual = calcular_y_ajustado(d_atual, funcao);
    float y_prox = calcular_y_ajustado(d_atual + 1.0f, funcao);

    float derivada = y_prox - y_atual;
    float passo_x = VELOCIDADE_PROJETIL / sqrtf(1.0f + derivada * derivada);

    p->distancia += passo_x;
    p->x = ox + p->distancia;
    p->y = oy - (calcular_y_ajustado(p->distancia, funcao) - calcular_y_ajustado(0, funcao));

    if (!isfinite(p->y) || p->y > CHAO_Y + 100 || p->x > LARGURA_TELA + 100 || p->y < -200) {
        p->ativo = false;
    }
    p->angulo = atan2f(p->y - y_ant, p->x - x_ant);

    const DadosFase* lista = modo_tutorial ? fases_tutorial : fases_campanha;
    const DadosFase* fase = &lista[fase_idx];
    float araio = ALVO_DIAMETRO / 2.0f;

    // Colisão com Alvo
    if (p->ativo && colisao_segmento_circulo(x_ant, y_ant, p->x, p->y, alvo_render_x, alvo_render_y, araio + RAIO_PROJETIL)) {
        p->ativo = false;
        (*vidas)--;
        if (*vidas <= 0) {
            *vidas = 3;
            *tempo_vitoria = TEMPO_LIMITE_FASE - tempo_restante;
            if (!modo_tutorial) {
                int pos = registrar_tempo_fase(fase_idx, *tempo_vitoria);
                if (pos >= 0) {
                    *pos_novo_recorde = pos;
                    *estado = TELA_NOVO_RECORDE;
                }
                else {
                    *estado = TELA_FASE_CONCLUIDA;
                }
            }
            else {
                *estado = TELA_FASE_CONCLUIDA;
            }
        }
        else {
            *msg = "ACERTO NO ALVO!";
            *m_tempo = 2.0f;
            *m_ativa = true;
        }
    }

    // Colisão com Obstáculo 1
    if (p->ativo && fase->tem_obstaculo) {
        if (colisao_circulo_retangulo(p->x, p->y, RAIO_PROJETIL,
            fase->obs_x, fase->obs_y, fase->obs_w, fase->obs_h)) {
            p->ativo = false;
            *msg = "BATEU NA MURALHA! AJUSTE A CURVA!";
            *m_tempo = 2.5f;
            *m_ativa = true;
        }
    }

    // Colisão com Obstáculo 2
    if (p->ativo && fase->tem_obstaculo2) {
        if (colisao_circulo_retangulo(p->x, p->y, RAIO_PROJETIL,
            fase->obs2_x, fase->obs2_y, fase->obs2_w, fase->obs2_h)) {
            p->ativo = false;
            *msg = "BATEU NO TETO SUSPENSO! ONDULE POR BAIXO!";
            *m_tempo = 2.5f;
            *m_ativa = true;
        }
    }
}

int main(void) {
    if (!al_init()) return 1;
    srand((unsigned int)time(NULL));

    al_init_font_addon(); al_init_image_addon(); al_init_primitives_addon();
    al_init_acodec_addon();
    al_install_keyboard(); al_install_mouse();
    if (!al_install_audio()) return 1;
    al_reserve_samples(8);
    al_set_new_bitmap_flags(ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);

    // ==========================================
    // TELA CHEIA AUTOMÁTICA EM QUALQUER RESOLUÇÃO
    // ==========================================
    al_set_new_display_flags(ALLEGRO_FULLSCREEN_WINDOW);
    ALLEGRO_DISPLAY* display = al_create_display(1920, 1080);
    if (!display) {
        display = al_create_display(LARGURA_TELA, ALTURA_TELA);
    }

    int disp_w = al_get_display_width(display);
    int disp_h = al_get_display_height(display);
    float escala_x = (float)disp_w / LARGURA_INTERNA;
    float escala_y = (float)disp_h / ALTURA_INTERNA;

    ALLEGRO_TRANSFORM transform;
    al_identity_transform(&transform);
    al_scale_transform(&transform, escala_x, escala_y);
    al_use_transform(&transform);

    ALLEGRO_FONT* font = al_create_builtin_font();
    ALLEGRO_TIMER* timer = al_create_timer(1.0 / FPS);
    ALLEGRO_EVENT_QUEUE* fila = al_create_event_queue();
    al_set_window_title(display, "Function Wars");

    ALLEGRO_BITMAP* mage = carregar_bitmap_recurso("mage_spritesheet.png");
    ALLEGRO_BITMAP* alvo_bmp = carregar_bitmap_recurso("alvo.png");
    ALLEGRO_BITMAP* intro = carregar_bitmap_recurso("Tela_inicial.png");
    ALLEGRO_BITMAP* bg_selecao = carregar_bitmap_recurso("Tela_inicial.png");
    ALLEGRO_BITMAP* proj_bmp = carregar_bitmap_recurso("projetil.png");


 
    ALLEGRO_AUDIO_STREAM* musica_menu =
        carregar_musica_recurso("assets/music/menu_selection.ogg");

 
    ALLEGRO_AUDIO_STREAM* musica_fases =
        carregar_musica_recurso("assets/music/background_music.ogg");


    ALLEGRO_SAMPLE* som_disparo =
        carregar_sample_recurso("assets/music/shoot.ogg");

    ALLEGRO_SAMPLE* som_vitoria =
        carregar_sample_recurso("assets/music/victory.ogg");

    ALLEGRO_SAMPLE* som_derrota =
        carregar_sample_recurso("assets/music/defeat.ogg");

    ALLEGRO_AUDIO_STREAM* musica_atual = NULL;

   
    if (musica_menu) {
        al_attach_audio_stream_to_mixer(musica_menu, al_get_default_mixer());
        al_set_audio_stream_playmode(musica_menu, ALLEGRO_PLAYMODE_LOOP);
        al_set_audio_stream_gain(musica_menu, 0.35f);
    }

    if (musica_fases) {
        al_attach_audio_stream_to_mixer(musica_fases, al_get_default_mixer());
        al_set_audio_stream_playmode(musica_fases, ALLEGRO_PLAYMODE_LOOP);
        al_set_audio_stream_gain(musica_fases, 0.35f);
    }

    ALLEGRO_BITMAP* bg_fases[4];
    bg_fases[0] = carregar_bitmap_recurso("background1.png");
    bg_fases[1] = carregar_bitmap_recurso("background1.png");
    bg_fases[2] = carregar_bitmap_recurso("background3.jpeg");
    bg_fases[3] = carregar_bitmap_recurso("background4.jpeg");

    al_register_event_source(fila, al_get_display_event_source(display));
    al_register_event_source(fila, al_get_timer_event_source(timer));
    al_register_event_source(fila, al_get_keyboard_event_source());
    al_register_event_source(fila, al_get_mouse_event_source());
    al_start_timer(timer);

    EstadoJogo estado = TELA_INICIAL;
    EstadoJogo estado_anterior_audio = TELA_INICIAL;
    int fase_idx = 0;
    bool modo_tutorial = false;

    char entradas[3][32] = { "", "", "" };
    int campo = 0;
    int vidas = 3;
    ParametrosFuncao funcao = { FUNCAO_LINEAR, 0, 0, 0 };
    Projetil projetil; resetar_projetil(&projetil);

    float frame = 0, msg_tempo = 0;
    bool msg_ativa = false, executando = true, redraw = true;
    const char* msg = "";

    float tempo_restante = TEMPO_LIMITE_FASE;
    float tempo_vitoria = 0.0f;
    float tempo_anim_alvo = 0.0f;
    TipoMovimentoAlvo movimento_alvo = MOV_ESQUERDA_DIREITA;
    int posicao_novo_recorde = -1;
    char nome_recorde[32] = "";

    float pos_fases[4][4] = {
        { 160, 150, 600, 370 },
        { 680, 150, 1120, 370 },
        { 160, 400, 600, 620 },
        { 680, 400, 1120, 620 }
    };

    while (executando) {
        float mx = (fase_idx == 2) ? 200.0f : 100.0f;
        float my = (fase_idx == 2) ? 350.0f : (CHAO_Y - MAGO_ALTURA);
        float ox = mx + MAGO_LARGURA - 25.0f;
        float oy = my + 80.0f;

        const DadosFase* lista_atual = modo_tutorial ? fases_tutorial : fases_campanha;
        const DadosFase* fase = &lista_atual[fase_idx];

        float alvo_render_x = fase->alvo_x;
        float alvo_render_y = fase->alvo_y;
        if (fase->alvo_movel && !modo_tutorial) {
            atualizar_posicao_alvo(movimento_alvo, tempo_anim_alvo,
                fase->alvo_x, fase->alvo_y, &alvo_render_x, &alvo_render_y);
        }

        ALLEGRO_EVENT ev;
        al_wait_for_event(fila, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            executando = false;
        }
        else if (ev.type == ALLEGRO_EVENT_TIMER) {
            frame += 0.2f;
            if (estado != TELA_PAUSA && estado != TELA_NOVO_RECORDE) {
                tempo_anim_alvo += 1.0f / (float)FPS;
            }

            if (msg_ativa && (msg_tempo -= 1.0f / (float)FPS) <= 0) {
                msg_ativa = false;
            }

            // Cronômetro diminuindo enquanto pensa nos parâmetros e no tiro
            if ((estado == TELA_PARAMETROS || estado == TELA_JOGO) && !modo_tutorial) {
                tempo_restante -= 1.0f / (float)FPS;
                if (tempo_restante <= 0.0f) {
                    tempo_restante = 0.0f;
                    resetar_projetil(&projetil);
                    estado = TELA_GAME_OVER;
                }
            }

            if (projetil.ativo && estado == TELA_JOGO) {
                atualizar_projetil(&projetil, funcao, fase_idx, ox, oy,
                    &vidas, &msg_ativa, &msg_tempo, &msg, &estado,
                    alvo_render_x, alvo_render_y, modo_tutorial, tempo_restante,
                    &tempo_vitoria, &posicao_novo_recorde);

                if (estado == TELA_NOVO_RECORDE) {
                    nome_recorde[0] = '\0';
                }
            }

            redraw = true;
        }
        else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_UP && ev.mouse.button == 1) {
            float mouse_x = (float)ev.mouse.x / escala_x;
            float mouse_y = (float)ev.mouse.y / escala_y;

            if (estado == TELA_INICIAL) {
                // CAMPANHA
                if (mouse_na_caixa(mouse_x, mouse_y, 735, 180, 1190, 255)) {
                    modo_tutorial = false;
                    estado = TELA_ESCOLHA_FUNCAO;
                }
                // COMO JOGAR (TREINO)
                else if (mouse_na_caixa(mouse_x, mouse_y, 735, 285, 1190, 360)) {
                    modo_tutorial = true;
                    estado = TELA_TUTORIAL;
                }
                // RECORDES
                else if (mouse_na_caixa(mouse_x, mouse_y, 735, 390, 1190, 465)) {
                    estado = TELA_RECORDES;
                }
                // SAIR
                else if (mouse_na_caixa(mouse_x, mouse_y, 825, 500, 1100, 565)) {
                    executando = false;
                }
            }
            else if (estado == TELA_ESCOLHA_FUNCAO || estado == TELA_TUTORIAL) {
                for (int i = 0; i < 4; i++) {
                    if (mouse_na_caixa(mouse_x, mouse_y, pos_fases[i][0], pos_fases[i][1], pos_fases[i][2], pos_fases[i][3])) {
                        fase_idx = i;
                        entradas[0][0] = entradas[1][0] = entradas[2][0] = '\0';
                        campo = 0;
                        vidas = 3;
                        tempo_restante = TEMPO_LIMITE_FASE;
                        tempo_anim_alvo = 0.0f;
                        movimento_alvo = MOV_ESQUERDA_DIREITA;
                        if (!modo_tutorial) {
                            movimento_alvo = (TipoMovimentoAlvo)(rand() % 4);
                        }
                        msg_ativa = false;
                        resetar_projetil(&projetil);
                        estado = TELA_PARAMETROS;
                        break;
                    }
                }
            }
            else if (estado == TELA_NOVO_RECORDE) {
                if (mouse_na_caixa(mouse_x, mouse_y, 440, 420, 840, 495) &&
                    nome_recorde[0] != '\0' && posicao_novo_recorde >= 0) {
                    strncpy(top_recordes[fase_idx][posicao_novo_recorde].nome,
                        nome_recorde,
                        sizeof(top_recordes[fase_idx][posicao_novo_recorde].nome) - 1);
                    top_recordes[fase_idx][posicao_novo_recorde].nome[
                        sizeof(top_recordes[fase_idx][posicao_novo_recorde].nome) - 1] = '\0';
                    estado = TELA_FASE_CONCLUIDA;
                    posicao_novo_recorde = -1;
                }
            }
            else if (estado == TELA_RECORDES) {
                if (mouse_na_caixa(mouse_x, mouse_y, 500, 630, 780, 690)) {
                    estado = TELA_INICIAL;
                }
            }
            else if (estado == TELA_FASE_CONCLUIDA) {
                if (mouse_na_caixa(mouse_x, mouse_y, 450, 410, 830, 470)) {
                    estado = modo_tutorial ? TELA_TUTORIAL : TELA_ESCOLHA_FUNCAO;
                }
            }
            else if (estado == TELA_GAME_OVER) {
                if (mouse_na_caixa(mouse_x, mouse_y, 450, 380, 830, 430)) {
                    vidas = 3;
                    tempo_restante = TEMPO_LIMITE_FASE;
                    tempo_anim_alvo = 0.0f;
                    movimento_alvo = MOV_ESQUERDA_DIREITA;
                    if (!modo_tutorial) {
                        movimento_alvo = (TipoMovimentoAlvo)(rand() % 4);
                    }
                    resetar_projetil(&projetil);
                    estado = TELA_PARAMETROS;
                }
                else if (mouse_na_caixa(mouse_x, mouse_y, 450, 445, 830, 495)) {
                    estado = modo_tutorial ? TELA_TUTORIAL : TELA_ESCOLHA_FUNCAO;
                }
            }
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_CHAR) {
            if (estado == TELA_NOVO_RECORDE) {
                if (ev.keyboard.keycode == ALLEGRO_KEY_BACKSPACE) {
                    apagar_ultimo(nome_recorde);
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER ||
                    ev.keyboard.keycode == ALLEGRO_KEY_PAD_ENTER) {
                    if (nome_recorde[0] != '\0' && posicao_novo_recorde >= 0) {
                        strncpy(top_recordes[fase_idx][posicao_novo_recorde].nome,
                            nome_recorde,
                            sizeof(top_recordes[fase_idx][posicao_novo_recorde].nome) - 1);
                        top_recordes[fase_idx][posicao_novo_recorde].nome[
                            sizeof(top_recordes[fase_idx][posicao_novo_recorde].nome) - 1] = '\0';
                        estado = TELA_FASE_CONCLUIDA;
                        posicao_novo_recorde = -1;
                    }
                }
                else {
                    int c = ev.keyboard.unichar;
                    if (c >= 'a' && c <= 'z') c -= ('a' - 'A');
                    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ') {
                        size_t tam = strlen(nome_recorde);
                        if (tam + 1 < sizeof(nome_recorde)) {
                            nome_recorde[tam] = (char)c;
                            nome_recorde[tam + 1] = '\0';
                        }
                    }
                }
            }
            else if (estado == TELA_PARAMETROS) {
                if (ev.keyboard.keycode == ALLEGRO_KEY_TAB) {
                    campo = proximo_campo(fase->tipo, campo);
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_BACKSPACE) {
                    apagar_ultimo(entradas[campo]);
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER || ev.keyboard.keycode == ALLEGRO_KEY_PAD_ENTER) {
                    if (montar_previa(fase->tipo, entradas, &funcao)) {
                        const char* motivo = NULL;
                        if (validar_parametros_local(funcao, &motivo)) {
                            estado = TELA_JOGO;
                            msg_ativa = false;
                        }
                        else {
                            msg = motivo;
                            msg_tempo = 3.0f;
                            msg_ativa = true;
                        }
                    }
                    else {
                        msg = "Preencha os valores antes de disparar!";
                        msg_tempo = 3.0f;
                        msg_ativa = true;
                    }
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    estado = modo_tutorial ? TELA_TUTORIAL : TELA_ESCOLHA_FUNCAO;
                }
                else {
                    adicionar_caractere(entradas[campo], sizeof(entradas[campo]), ev.keyboard.unichar);
                }
            }
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            if (ev.keyboard.keycode == ALLEGRO_KEY_P && (estado == TELA_JOGO || estado == TELA_PAUSA)) {
                estado = (estado == TELA_PAUSA) ? TELA_JOGO : TELA_PAUSA;
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_R && (estado == TELA_JOGO || estado == TELA_GAME_OVER)) {
                vidas = 3;
                tempo_restante = TEMPO_LIMITE_FASE;
                tempo_anim_alvo = 0.0f;
                movimento_alvo = MOV_ESQUERDA_DIREITA;
                if (!modo_tutorial) {
                    movimento_alvo = (TipoMovimentoAlvo)(rand() % 4);
                }
                resetar_projetil(&projetil);
                estado = TELA_PARAMETROS;
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_SPACE && estado == TELA_JOGO) {
                if (!projetil.ativo) {
                    projetil.ativo = true;
                    projetil.distancia = 0;
                    projetil.x = ox;
                    projetil.y = oy;
                    if (som_disparo) {
                        al_play_sample(som_disparo, 0.65f, 0.0f, 1.0f, ALLEGRO_PLAYMODE_ONCE, NULL);
                    }
                }
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_SPACE && estado == TELA_FASE_CONCLUIDA) {
                estado = modo_tutorial ? TELA_TUTORIAL : TELA_ESCOLHA_FUNCAO;
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                if (estado == TELA_NOVO_RECORDE) {
                    if (posicao_novo_recorde >= 0) {
                        strcpy(top_recordes[fase_idx][posicao_novo_recorde].nome, "JOGADOR");
                    }
                    posicao_novo_recorde = -1;
                    estado = TELA_FASE_CONCLUIDA;
                }
                else
                    if (estado == TELA_ESCOLHA_FUNCAO || estado == TELA_TUTORIAL || estado == TELA_RECORDES) {
                        estado = TELA_INICIAL;
                    }
                    else if (estado == TELA_PARAMETROS || estado == TELA_PAUSA || estado == TELA_GAME_OVER) {
                        estado = modo_tutorial ? TELA_TUTORIAL : TELA_ESCOLHA_FUNCAO;
                    }
                    else if (estado == TELA_INICIAL) {
                        executando = false;
                    }
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER && estado == TELA_INICIAL) {
                modo_tutorial = false;
                estado = TELA_ESCOLHA_FUNCAO;
            }
            else if (ev.keyboard.keycode == ALLEGRO_KEY_T && estado == TELA_INICIAL) {
                modo_tutorial = true;
                estado = TELA_TUTORIAL;
            }
        }

        // Atualiza música e efeitos sonoros conforme a tela atual.
        atualizar_audio_estado(
            estado,
            &estado_anterior_audio,
            modo_tutorial,
            musica_menu,
            musica_fases,
            &musica_atual,
            som_vitoria,
            som_derrota
        );

        if (redraw && al_is_event_queue_empty(fila)) {
            redraw = false;
            desenhar_estado(estado, font, mage, alvo_bmp, bg_fases, intro, bg_selecao, proj_bmp,
                fase_idx, entradas, campo, funcao, &projetil, vidas, frame, msg_ativa, msg,
                ox, oy, mx, my, modo_tutorial, tempo_restante, tempo_vitoria,
                tempo_anim_alvo, movimento_alvo, nome_recorde);

            al_flip_display();
        }
    }

    if (intro) al_destroy_bitmap(intro);
    if (bg_selecao) al_destroy_bitmap(bg_selecao);
    if (mage) al_destroy_bitmap(mage);
    if (alvo_bmp) al_destroy_bitmap(alvo_bmp);
    if (proj_bmp) al_destroy_bitmap(proj_bmp);
    for (int i = 0; i < 4; i++) {
        if (bg_fases[i]) al_destroy_bitmap(bg_fases[i]);
    }
    if (musica_menu) al_destroy_audio_stream(musica_menu);
    if (musica_fases) al_destroy_audio_stream(musica_fases);
    if (som_disparo) al_destroy_sample(som_disparo);
    if (som_vitoria) al_destroy_sample(som_vitoria);
    if (som_derrota) al_destroy_sample(som_derrota);
    al_uninstall_audio();

    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(fila);
    al_destroy_display(display);

    return 0;
}

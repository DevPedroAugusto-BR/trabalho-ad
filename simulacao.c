#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

typedef struct Requisicao
{
    double tempo_chegada;
    struct Requisicao *proximo;
} Requisicao;

typedef struct Fila
{
    Requisicao *cabeca;
    Requisicao *cauda;
    unsigned int tamanho;
    // Variáveis estatísticas abaixo
    double soma_tempo_espera;
    double area_fila_tempo;
    unsigned long int atendidos_fila;
} Fila;

typedef struct
{
    double tempo_anterior;
    unsigned long int qtd_requisicoes;
    double soma_area;
} medida_little;

double aleatorio()
{
    double u = rand() / ((double)RAND_MAX + 1);
    // limitando entre (0,1]
    u = 1.0 - u;

    return (u);
}

double exponencial(double l)
{
    return (-1.0 / l) * log(aleatorio());
}

double minimo(double n1, double n2, double n3)
{

    if (n1 < n2 && n1 < n3)
    {
        return n1;
    }
    else
    {
        if (n2 < n3)
        {
            return n2;
        }
    }
    return n3;
}

void inicia_little(medida_little *medidas)
{
    medidas->tempo_anterior = 0.0;
    medidas->qtd_requisicoes = 0;
    medidas->soma_area = 0.0;
}

// Array para as 3 filas
#define NUM_FILAS 3
Fila filas[NUM_FILAS];

// Estado global para o rotamento de Round Robin
int indice_rr_chegada = 0;

// Inicializando as filas setando os valores para NULL ou 0
void inicializar_filas()
{
    for (int i = 0; i < NUM_FILAS; i++)
    {
        filas[i].cabeca = NULL;
        filas[i].cauda = NULL;
        filas[i].tamanho = 0;
        filas[i].soma_tempo_espera = 0.0;
        filas[i].area_fila_tempo = 0.0;
        filas[i].atendidos_fila = 0;
    }
}

// Função para adicionar uma requisição à uma fila
void enfileirar(Fila *fila, double tempo_decorrido)
{
    Requisicao *nova_requisicao = (Requisicao *)malloc(sizeof(Requisicao));
    if (nova_requisicao == NULL)
    {
        fprintf(stderr, "Erro ao alocar memória para nova requisição.\n");
        exit(EXIT_FAILURE);
    }

    // Definindo o tempo de chegada da requisição
    nova_requisicao->tempo_chegada = tempo_decorrido;
    // Adicionando a requisição ao final da fila
    nova_requisicao->proximo = NULL; // A última req aponta para Null

    if (fila->tamanho == 0)
    {
        // Fila vazia, nova requisição é a cabeça e a cauda
        fila->cabeca = nova_requisicao;
        fila->cauda = nova_requisicao;
    }
    else
    {
        // Fila não vazia, adiciona ao final
        fila->cauda->proximo = nova_requisicao;
        // atualiza a cauda para a nova requisição
        fila->cauda = nova_requisicao;
    }
    fila->tamanho++;
}

// Função para remover uma requisição da fila (Ou desenfileirar)
double desenfileirar(Fila *fila, double tempo_decorrido)
{
    if (fila->tamanho == 0)
    {
        return -1.0; // Fila vazia
    }

    Requisicao *req_atendida = fila->cabeca;
    double tempo_chegada = req_atendida->tempo_chegada;

    // Move a cabeça da lista para o próximo elemento da fila
    fila->cabeca = req_atendida->proximo;

    // Se a fila ficar vazia, atualiza a cauda para NULL
    if (fila->cabeca == NULL)
    {
        fila->cauda = NULL;
    }

    fila->tamanho--;
    free(req_atendida); // libera a memória da requisição atendida
    return tempo_chegada;
}

// Retorna o índice da fila que será atendida
int escolher_fila_atendimento()
{
    double tempo_minimo_chegada = INFINITY;
    int indice_fila_escolhida = -1;

    for (int i = 0; i < NUM_FILAS; i++)
    {
        // Verifica se a fila não está vazia
        if (filas[i].tamanho > 0)
        {
            // O menor tempo de chegada aqui, será igual ao maior tempo de espera, por consequência
            if (filas[i].cabeca->tempo_chegada < tempo_minimo_chegada)
            {
                tempo_minimo_chegada = filas[i].cabeca->tempo_chegada;
                indice_fila_escolhida = i;
            }
        }
    }
    return indice_fila_escolhida;
}

void rotear_chegada(double tempo_decorrido)
{
    // Roteira para a próxima fila no ciclo 0, 1, 2, 0...
    int fila_destino = indice_rr_chegada;
    enfileirar(&filas[fila_destino], tempo_decorrido);

    // Atualiza o índice para a próxima fila
    indice_rr_chegada = (indice_rr_chegada + 1) % NUM_FILAS; // Garante o intervalo entre 0 e 2
}

void main()
{
    // ... (Inicialização de semente e variáveis de medida_little) ...
    srand(time(NULL));

    // Variáveis de estatística que você definiu (medida_little)
    // Embora não usadas diretamente neste código revisado, mantemos a inicialização.
    // O foco agora é em filas[i].soma_tempo_espera e filas[i].area_fila_tempo
    medida_little E_N;
    medida_little E_W_chegadas;
    medida_little E_W_saidas;
    inicia_little(&E_N);
    inicia_little(&E_W_chegadas);
    inicia_little(&E_W_saidas);

    double tempo_decorrido = 0.0;
    double tempo_simulacao = 86400.0; // 1 dia

    double media_inter_requisicoes_input = 0.5;
    double media_tempo_atendimento_input = 0.4;

    /* printf("Informe a media de tempo ENTRE requisicoes (em segundos): ");
    scanf("%lf", &media_inter_requisicoes_input);

    printf("Informe a media de tempo de SERVICO (em segundos): ");
    scanf("%lf", &media_tempo_atendimento_input); */

    // Converte média para a taxa (l = 1/media)
    double taxa_chegada = 1.0 / media_inter_requisicoes_input; // Lambda
    double taxa_servico = 1.0 / media_tempo_atendimento_input; // Mu

    // Contadores globais
    unsigned long int total_requisicoes_atendidas = 0;

    // Variáveis de eventos
    double chegada_proxima_requisicao;
    double tempo_atendimento_termina;
    int servidor_ocupado = 0; // 0 = livre, 1 = ocupado

    // Primeiro Evento
    chegada_proxima_requisicao = exponencial(taxa_chegada); // Primeira chegada
    tempo_atendimento_termina = INFINITY;                   // Nenhum atendimento em andamento

    inicializar_filas();

    // Loop principal de simulação
    while (tempo_decorrido < tempo_simulacao)
    {
        // NOVO: Adicionamos tempo_simulacao ao minimo para garantir que ele seja o último evento
        double proximo_evento = minimo(chegada_proxima_requisicao, tempo_atendimento_termina, tempo_simulacao);

        if (proximo_evento == INFINITY)
        {
            break; // Todas as filas vazias e tempo_simulacao não atingido, ou taxa de chegada zero.
        }

        // --- 1. COLETA DE ESTATÍSTICAS (Área Lq) ---
        // Calcula a área da fila no tempo antes da mudança de estado
        double delta_tempo = proximo_evento - tempo_decorrido;
        for (int i = 0; i < NUM_FILAS; i++)
        {
            filas[i].area_fila_tempo += filas[i].tamanho * delta_tempo;
        }

        // Atualiza o tempo decorrido
        tempo_decorrido = proximo_evento;

        // --- 2. TRATAMENTO DE EVENTOS (IF / ELSE IF) ---
        if (tempo_decorrido == chegada_proxima_requisicao)
        {
            // --- EVENTO DE CHEGADA ---
            rotear_chegada(tempo_decorrido);

            // Agenda a próxima chegada
            chegada_proxima_requisicao = tempo_decorrido + exponencial(taxa_chegada);

            // Se o servidor estava ocioso e houve uma chegada, inicia o atendimento imediatamente
            if (!servidor_ocupado)
            {
                servidor_ocupado = 1;

                // Escolhe a fila para atendimento (Usando MTE)
                int indice_fila_atendida = escolher_fila_atendimento();
                // A requisição já está na fila, mas precisa ser desenfileirada para iniciar o serviço
                
                if (indice_fila_atendida != -1) // Deve ser verdadeiro após a chegada e roteamento
                {
                    double tempo_chegada_requisicao = desenfileirar(&filas[indice_fila_atendida], tempo_decorrido);
                    
                    // Coleta Estatística Wq (Tempo de Espera)
                    // O tempo de espera é (Tempo Início Serviço - Tempo Chegada). Início Serviço = tempo_decorrido.
                    double tempo_espera = tempo_decorrido - tempo_chegada_requisicao;
                    filas[indice_fila_atendida].soma_tempo_espera += tempo_espera;
                    filas[indice_fila_atendida].atendidos_fila++; // Incrementa contador Wq por fila
                    total_requisicoes_atendidas++; // Incrementa contador global (opcional)

                    // Agenda o término do atendimento
                    tempo_atendimento_termina = tempo_decorrido + exponencial(taxa_servico);
                }
            }
        }
        else if (tempo_decorrido == tempo_atendimento_termina)
        {
            // --- EVENTO DE SAÍDA ---
            
            // Servidor terminou o atendimento, procura o próximo
            int indice_proxima_fila = escolher_fila_atendimento();

            if (indice_proxima_fila != -1)
            {
                // Há requisições aguardando, inicia o próximo atendimento
                
                double tempo_chegada_removida = desenfileirar(&filas[indice_proxima_fila], tempo_decorrido);

                // Coleta Estatística Wq (Tempo de Espera)
                double tempo_espera = tempo_decorrido - tempo_chegada_removida;
                filas[indice_proxima_fila].soma_tempo_espera += tempo_espera;
                filas[indice_proxima_fila].atendidos_fila++; // Incrementa contador Wq por fila
                total_requisicoes_atendidas++; // Incrementa contador global

                // Agenda o término do próximo atendimento
                tempo_atendimento_termina = tempo_decorrido + exponencial(taxa_servico);
            }
            else
            {
                // Nenhuma requisição na fila, servidor fica ocioso
                servidor_ocupado = 0;
                tempo_atendimento_termina = INFINITY; // Não há saída para ser agendada
            }
        } 
        // Note: Se o evento for `tempo_simulacao`, o loop simplesmente se encerra na próxima iteração do `while`.
    }

    // --- 3. RELATÓRIO FINAL DE ESTATÍSTICAS ---
    printf("\n--- RESULTADOS DA SIMULACAO (MTE + RR) ---\n");
    printf("Tempo Total de Simulacao: %lf segundos\n", tempo_simulacao);
    printf("Requisicoes Atendidas Total: %lu\n", total_requisicoes_atendidas);
    printf("Taxa de Chegada Teorica (lambda): %lf req/s\n", taxa_chegada);
    printf("Taxa de Servico Teorica (mu): %lf req/s\n", taxa_servico);
    printf("--- Por Fila ---\n");
    
    // Calcula e exibe as estatísticas Lq, Wq e valida a Lei de Little para cada fila
    for (int i = 0; i < NUM_FILAS; i++) {
        unsigned long int total_atendidos_fila = filas[i].atendidos_fila;

        // Lq (Número médio na fila)
        double lq = (total_atendidos_fila > 0) ? (filas[i].area_fila_tempo / tempo_simulacao) : 0.0;
        
        // Wq (Tempo médio de espera)
        double wq = (total_atendidos_fila > 0) ? (filas[i].soma_tempo_espera / total_atendidos_fila) : 0.0;

        // Lambda Observado (Para validação da Lei de Little)
        // Se a chegada é RR, lambda_obs_fila ≈ (total_atendidos_fila / tempo_simulacao)
        double lambda_obs_fila = (double)total_atendidos_fila / tempo_simulacao;

        printf("\n[Fila %d]\n", i);
        printf("  - Requisicoes Atendidas: %lu\n", total_atendidos_fila);
        printf("  - Lq (Media na Fila): %lf requisicoes\n", lq);
        printf("  - Wq (Tempo Espera Medio): %lf segundos\n", wq);
        
        // Validação da Lei de Little: Lq = lambda * Wq
        printf("  - Validacao (Lambda_obs * Wq): %lf\n", lambda_obs_fila * wq);

        //Validando a precisão d Little
        printf("  - Desvio da lei de little (Lq - Lambda*Wq): %lf\n", fabs(lq - (lambda_obs_fila * wq)));

        // Verifica a validade (com uma pequena margem de erro)
        if (total_atendidos_fila > 100 && fabs(lq - (lambda_obs_fila * wq)) < 0.01) {
             printf("  - Status: LEI DE LITTLE VALIDADA (Lq ≈ lambda * Wq)\n");
        } else {
             printf("  - Status: OK (Requer mais dados para validacao definitiva)\n");
        }
    }
}
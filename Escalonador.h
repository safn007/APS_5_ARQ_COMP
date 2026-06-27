#ifndef ESCALONADOR_H
#define ESCALONADOR_H

#include <vector>
#include <string>
using namespace std;

struct Processo {
    int id;
    int tch;            // tempo de chegada/criação
    int prio;            // prioridade (menor valor = MAIOR prioridade!)
    int tcpu;            // tempo total de CPU necessário (demanda original)

    int tcpuRestante;    // quanto ainda falta executar
    int tempoFim;        // quando o processo termina (-1 = ainda não terminou)
};

// =======================================================================
// Escalonador: interface comum aos dois algoritmos (Round Robin e Por
// Prioridade). O programa principal (main.cpp) chama estes 4 métodos a
// cada tick de tempo; cada classe abaixo decide a SUA lógica de escolha.
// =======================================================================

class Escalonador {
public:
    virtual ~Escalonador() {}

    // chamado quando um processo chega (tch == tempo atual da simulação)
    virtual void aoChegarProcesso(const Processo& p) = 0;

    // decide quem deve ocupar a CPU no próximo tick.
    //   processoAtual  = id do processo que rodou no tick anterior (-1 se nenhum)
    //   ticksNoQuantum = quantos ticks seguidos processoAtual já rodou sem
    //                    trocar (usado pelo Round Robin; PorPrioridade ignora)
    // retorna o id escolhido, ou -1 se não há ninguém pronto.
    virtual int escolherProximo(int processoAtual, int ticksNoQuantum) = 0;

    // chamado quando um processo termina (tcpuRestante chega a 0)
    virtual void aoTerminarProcesso(int id) = 0;

    virtual string nome() = 0;
};

// =======================================================================
// RoundRobin: mantém uma fila simples (vector usado como fila FIFO).
// =======================================================================
class RoundRobin : public Escalonador {
private:
    int quantum;
    vector<int> filaProntos;   // ids dos processos prontos, em ordem de fila

public:
    RoundRobin(int q) : quantum(q){}

    void aoChegarProcesso(const Processo& p) {
        filaProntos.push_back(p.id);
        // TODO: coloquem p.id no FINAL da fila.
        //   filaProntos.push_back(p.id);
        //
        // Lembrete do enunciado: se dois processos chegam no MESMO tick, a
        // ordem entre eles segue o ID (menor primeiro). O programa
        // principal já chama este método em ordem de ID dentro do mesmo
        // tick, então normalmente basta inserir na ordem em que for chamado.
    }

    int escolherProximo(int processoAtual, int ticksNoQuantum) {
        // TODO: lógica central do Round Robin. Pontos a decidir:
        //
        // 1. Se processoAtual ainda está rodando (ele não terminou -- como
        //    saber isso aqui?) e ticksNoQuantum < quantum -> ele continua,
        //    retornem processoAtual.
        //
        // 2. Se ticksNoQuantum == quantum (quantum expirou) -> ele volta
        //    pro FINAL da fila, e o primeiro da fila assume a CPU.
        //
        // 3. Se a fila estiver vazia -> retornem -1.
        //
        // Dica: com vector usado como fila,
        //   - o "primeiro da fila" é filaProntos[0]
        //   - pra remover o primeiro: filaProntos.erase(filaProntos.begin())
        //   - pra colocar no fim: filaProntos.push_back(id)

        return -1;  // placeholder -- substituam pela lógica real
    }

    void aoTerminarProcesso(int id) {
        // TODO: garantam que esse id não fique (ou não volte) na fila.
        // Procurem com um for simples; se encontrarem, removam com erase.
        // Exemplo de busca simples:
        //   for (int i = 0; i < (int)filaProntos.size(); i++) {
        //       if (filaProntos[i] == id) {
        //           filaProntos.erase(filaProntos.begin() + i);
        //           break;
        //       }
        //   }
    }

    string nome() {
        return "Round Robin";
    }
};

// =======================================================================
// PorPrioridade: escolhe sempre, entre os prontos, o de maior prioridade
// (ou seja, MENOR valor de prio); em empate, o de menor id.
// =======================================================================
class PorPrioridade : public Escalonador {
private:
    struct ProntoInfo {
        int id;
        int prio;
    };
    vector<ProntoInfo> prontos;

public:
    void aoChegarProcesso(const Processo& p) {
        
        
        // TODO: adicionem {p.id, p.prio} em `prontos`. Exemplo:
        //   ProntoInfo info;
        //   info.id = p.id;
        //   info.prio = p.prio;
        //   prontos.push_back(info);
    }

    int escolherProximo(int processoAtual, int ticksNoQuantum) {
        // TODO: percorram `prontos` com um for simples e encontrem o de
        // MENOR prio (maior prioridade); em empate, o de menor id. Se
        // `prontos` estiver vazio, retornem -1.
        //
        // Dica: não precisam de nenhuma lógica especial de "interromper"
        // o processo atual -- a cada tick vocês perguntam de novo quem
        // tem a maior prioridade entre os prontos. Se um processo de
        // prioridade mais alta tiver chegado, ele já "ganha" essa
        // comparação, e o programa principal detecta a troca sozinho.

        return -1;  // placeholder -- substituam pela lógica real
    }

    void aoTerminarProcesso(int id) {
        // TODO: removam de `prontos` o processo com esse id (for simples + erase).
    }

    string nome() {
        return "Por Prioridade";
    }
};

#endif

#ifndef ESCALONADOR_H
#define ESCALONADOR_H

#include <vector>
#include <string>
using namespace std;

// =======================================================================
// Processo: dados de cada processo (lidos do arquivo + estado durante a
// simulação).
// =======================================================================
struct Processo {
    int id;
    int tch;          // tempo de chegada/criação
    int prio;         // prioridade (menor valor = MAIOR prioridade!)
    int tcpu;         // tempo total de CPU necessário (demanda original)
    int tcpuRestante; // quanto ainda falta executar
    int tempoFim;     // quando o processo termina (-1 = ainda não terminou)
};

// =======================================================================
// Escalonador: interface comum aos dois algoritmos.
// O simulador (main.cpp) chama estes métodos a cada tick de tempo.
// Cada classe concreta decide a SUA lógica de escolha.
// =======================================================================
class Escalonador {
public:
    virtual ~Escalonador() {}

    // Chamado quando um processo chega (tch == tempo atual da simulação).
    virtual void aoChegarProcesso(const Processo& p) = 0;

    // Decide quem deve ocupar a CPU neste tick.
    //   processoAtual  = id do processo que rodou no tick anterior (-1 se nenhum)
    //   ticksNoQuantum = quantos ticks seguidos processoAtual já rodou sem trocar
    //                    (usado pelo Round Robin; PorPrioridade ignora este parâmetro)
    // Retorna o id escolhido, ou -1 se não há ninguém pronto.
    virtual int escolherProximo(int processoAtual, int ticksNoQuantum) = 0;

    // Chamado quando um processo termina (tcpuRestante chega a 0).
    virtual void aoTerminarProcesso(int id) = 0;

    virtual string nome() = 0;
};

// =======================================================================
// RoundRobin
//
// Modelo de fila adotado: o processo em execução FICA na posição 0 de
// filaProntos enquanto roda. Isso resolve naturalmente duas perguntas:
//   - "o processo atual ainda está vivo?" -> sim se filaProntos[0] == processoAtual
//   - "o quantum expirou?" -> sim se ticksNoQuantum >= quantum
// Quando termina, aoTerminarProcesso o remove da fila (ele estava em [0]).
// Quando o quantum expira, escolherProximo o move do [0] para o final.
// =======================================================================
class RoundRobin : public Escalonador {
private:
    int quantum;
    vector<int> filaProntos; // ids em ordem de fila; [0] é quem está (ou vai) rodar

public:
    RoundRobin(int q) {
        quantum = q;
    }

    void aoChegarProcesso(const Processo& p) {
        // Insere no final da fila.
        // O simulador já chama este método em ordem de ID dentro do mesmo
        // tick (por causa do sort em Simulador), então a fila já fica com
        // a ordem correta de desempate automaticamente.
        filaProntos.push_back(p.id);
    }

    int escolherProximo(int processoAtual, int ticksNoQuantum) {
        if (filaProntos.empty()) {
            return -1;
        }

        // Caso 1: o processo atual ainda está na frente da fila (não terminou)
        // E o quantum ainda não se esgotou -> ele continua rodando.
        if (processoAtual != -1
            && filaProntos[0] == processoAtual
            && ticksNoQuantum < quantum) {
            return processoAtual;
        }

        // Caso 2: o quantum expirou E o processo atual ainda está na fila
        // (ou seja, ele não terminou -- se tivesse terminado, aoTerminarProcesso
        // já o teria removido da fila e filaProntos[0] != processoAtual).
        // Neste caso, movemos o processo atual do início para o FINAL da fila.
        if (processoAtual != -1 && filaProntos[0] == processoAtual) {
            filaProntos.erase(filaProntos.begin());
            filaProntos.push_back(processoAtual);
        }

        // Caso 3: ou o processo atual terminou (foi removido por aoTerminarProcesso,
        // então filaProntos[0] != processoAtual), ou acabou de haver uma rotação
        // acima. Em ambos os casos, o próximo a rodar é quem está na frente da fila.
        if (filaProntos.empty()) {
            return -1;
        }
        return filaProntos[0];
    }

    void aoTerminarProcesso(int id) {
        // O processo que termina sempre está em filaProntos[0] (estava rodando),
        // mas usamos um for por segurança.
        for (int i = 0; i < (int)filaProntos.size(); i++) {
            if (filaProntos[i] == id) {
                filaProntos.erase(filaProntos.begin() + i);
                break;
            }
        }
    }

    string nome() {
        return "Round Robin";
    }
};

// =======================================================================
// PorPrioridade
//
// Modelo adotado: o processo em execução PERMANECE em `prontos` enquanto
// roda (só sai quando termina, via aoTerminarProcesso). A cada tick,
// escolherProximo varre o vetor inteiro e devolve o id de quem tem o
// menor valor de prio (= maior prioridade); em empate, o menor id.
// Se um processo de maior prioridade chegar no meio da execução de outro,
// na próxima chamada de escolherProximo ele já "ganha" a comparação --
// o simulador detecta a troca (escolhido != processoAtual) e dispara o
// chaveamento de contexto automaticamente. A preempção não precisa de
// nenhuma lógica extra aqui.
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
        ProntoInfo info;
        info.id   = p.id;
        info.prio = p.prio;
        prontos.push_back(info);
    }

    int escolherProximo(int processoAtual, int ticksNoQuantum) {
        if (prontos.empty()) {
            return -1;
        }

        // Varre todo o vetor procurando o de menor prio (= maior prioridade).
        // Em empate de prio, escolhe o de menor id.
        int melhorIdx = 0;
        for (int i = 1; i < (int)prontos.size(); i++) {
            bool iEhMelhor;
            if (prontos[i].prio != prontos[melhorIdx].prio) {
                iEhMelhor = (prontos[i].prio < prontos[melhorIdx].prio);
            } else {
                iEhMelhor = (prontos[i].id < prontos[melhorIdx].id);
            }
            if (iEhMelhor) {
                melhorIdx = i;
            }
        }

        return prontos[melhorIdx].id;
    }

    void aoTerminarProcesso(int id) {
        for (int i = 0; i < (int)prontos.size(); i++) {
            if (prontos[i].id == id) {
                prontos.erase(prontos.begin() + i);
                break;
            }
        }
    }

    string nome() {
        return "Por Prioridade";
    }
};

#endif

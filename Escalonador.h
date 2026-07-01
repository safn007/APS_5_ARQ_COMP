#ifndef ESCALONADOR_H
#define ESCALONADOR_H

#include <vector>
#include <string>
using namespace std;


struct Processo {
    int id;
    int tch;          // tempo de chegada/criação
    int prio;         // prioridade (menor valor = MAIOR prio)
    int tcpu;         // tempo total de CPU necessário (demanda original)
    int tcpuRestante; // quanto ainda falta executar
    int tempoFim;     // quando processo termina
};

class Escalonador {
public:
    virtual ~Escalonador() {}

    virtual void aoChegarProcesso(const Processo& p) = 0;

    virtual int escolherProximo(int processoAtual, int ticksNoQuantum) = 0;

    virtual void aoTerminarProcesso(int id) = 0;

    virtual string nome() = 0;
};


class RoundRobin : public Escalonador {
private:
    int quantum;
    vector<int> filaProntos; 

public:
    RoundRobin(int q) {
        quantum = q;
    }

    void aoChegarProcesso(const Processo& p) {
        filaProntos.push_back(p.id);
    }

    int escolherProximo(int processoAtual, int ticksNoQuantum) {
        if (filaProntos.empty()) {
            return -1;
        }

        if (processoAtual != -1
            && filaProntos[0] == processoAtual
            && ticksNoQuantum < quantum) {
            return processoAtual;
        }

        if (processoAtual != -1 && filaProntos[0] == processoAtual) {
            filaProntos.erase(filaProntos.begin());
            filaProntos.push_back(processoAtual);
        }

        if (filaProntos.empty()) {
            return -1;
        }
        return filaProntos[0];
    }

    void aoTerminarProcesso(int id) {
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

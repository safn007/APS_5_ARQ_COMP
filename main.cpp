#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include "Escalonador.h"

using namespace std;


struct Resultado {
    string nomeAlgoritmo;
    vector<string> timeline;       
    int numChaveamentos;
    int tempoTotalSimulacao;
    double overheadChaveamento;
    double tempoMedioRetorno;
};

struct EntradaSimulacao {
    int nProc;
    int quantum;
    int tTroca;
    vector<Processo> processos;
};


void ordenarPorChegada(vector<Processo>& processos) { // fila de prontos já em ordem (desempate feito antes)
    int n = (int)processos.size();

    for (int i = 0; i < n - 1; i++) {
        int menorIdx = i;

        for (int j = i + 1; j < n; j++) {
            bool jEhMenor;
            if (processos[j].tch != processos[menorIdx].tch) {
                jEhMenor = (processos[j].tch < processos[menorIdx].tch);
            } else {
                jEhMenor = (processos[j].id < processos[menorIdx].id);
            }
            if (jEhMenor) {
                menorIdx = j;
            }
        }

        if (menorIdx != i) {
            Processo temp = processos[i];
            processos[i] = processos[menorIdx];
            processos[menorIdx] = temp;
        }
    }
}


Processo* encontrarPorId(vector<Processo>& processos, int id) {
    for (int i = 0; i < (int)processos.size(); i++) {
        if (processos[i].id == id) {
            return &processos[i];
        }
    }
    return 0;  
}


Resultado simular(vector<Processo> processos, Escalonador& escalonador, int tTroca) { // um simular para cada algoritmo
    ordenarPorChegada(processos);

    int n = (int)processos.size();
    int terminados = 0;
    int t = 0;
    int proximaChegadaIdx = 0;

    int processoAtual = -1;     
    int ticksNoQuantum = 0;     
    int ticksTrocaRestantes = 0;

    int numChaveamentos = 0;
    int ticksGastosTrocando = 0;

    vector<string> timeline;

    while (terminados < n) {
        
        while (proximaChegadaIdx < n && processos[proximaChegadaIdx].tch == t) { //add processos que chegam no tempo atual
            escalonador.aoChegarProcesso(processos[proximaChegadaIdx]);
            proximaChegadaIdx++;
        }

       
        if (ticksTrocaRestantes > 0) { // 
            timeline.push_back("Escalonador");
            ticksTrocaRestantes--;
            ticksGastosTrocando++;
            t++;
            continue;
        }

       
        int escolhido = escalonador.escolherProximo(processoAtual, ticksNoQuantum);

        if (escolhido == -1) {
            
            timeline.push_back("-");
            processoAtual = -1;
            ticksNoQuantum = 0;
            t++;
            continue;
        }

        if (escolhido != processoAtual && processoAtual != -1) {
            numChaveamentos++;
            ticksTrocaRestantes = tTroca;
            processoAtual = escolhido;
            ticksNoQuantum = 0;

            if (ticksTrocaRestantes > 0) {
                timeline.push_back("Escalonador");
                ticksTrocaRestantes--;
                ticksGastosTrocando++;
                t++;
                continue;
            }
        }

        
        Processo* p = encontrarPorId(processos, escolhido);
        p->tcpuRestante--;
        timeline.push_back(to_string(p->id));

        if (escolhido == processoAtual) {
            ticksNoQuantum++;
        } else {
           
            processoAtual = escolhido;
            ticksNoQuantum = 1;
        }

        t++;

        if (p->tcpuRestante == 0) {
            p->tempoFim = t;
            escalonador.aoTerminarProcesso(p->id);
            terminados++;
            
        }
    }

    Resultado r;
    r.nomeAlgoritmo = escalonador.nome();
    r.timeline = timeline;
    r.numChaveamentos = numChaveamentos;
    r.tempoTotalSimulacao = t;

    r.overheadChaveamento = 0.0;
    if (t > 0) {
        r.overheadChaveamento = (double)ticksGastosTrocando / (double)t;
    }

    double somaRetornos = 0;
    for (int i = 0; i < n; i++) {
        somaRetornos += (processos[i].tempoFim - processos[i].tch);
    }
    r.tempoMedioRetorno = 0.0;
    if (n > 0) {
        r.tempoMedioRetorno = somaRetornos / (double)n;
    }

    return r;
}


vector<int> dividirInteiros(const string& linha) {
    vector<int> valores;
    stringstream ss(linha);
    string token;
    while (getline(ss, token, ',')) {
        valores.push_back(stoi(token));
    }
    return valores;
}


EntradaSimulacao lerEntrada(const string& caminho) {
    EntradaSimulacao entrada;
    entrada.nProc = 0;

    ifstream arquivo(caminho.c_str());
    if (!arquivo.is_open()) {
        cerr << "Erro: nao foi possivel abrir o arquivo " << caminho << endl;
        return entrada;
    }

    string linha;
    getline(arquivo, linha);
    vector<int> parametros = dividirInteiros(linha);
    entrada.nProc = parametros[0];
    entrada.quantum = parametros[1];
    entrada.tTroca = parametros[2];

    for (int i = 0; i < entrada.nProc && getline(arquivo, linha); i++) {
        if (linha.empty()) continue;
        vector<int> valores = dividirInteiros(linha);

        Processo p;
        p.id = valores[0];
        p.tch = valores[1];
        p.prio = valores[2];
        p.tcpu = valores[3];
        p.tcpuRestante = p.tcpu;
        p.tempoFim = -1;

        entrada.processos.push_back(p);
    }

    return entrada;
}


void escreverSaida(const string& caminho, vector<Resultado>& resultados) {
    ofstream arquivo(caminho.c_str());

    for (int i = 0; i < (int)resultados.size(); i++) {
        Resultado& r = resultados[i];

        arquivo << "=== " << r.nomeAlgoritmo << " ===" << endl;
        arquivo << "Tempo medio de retorno: " << fixed << setprecision(2) << r.tempoMedioRetorno << endl;
        arquivo << "Numero de chaveamentos de contexto: " << r.numChaveamentos << endl;
        arquivo << "Overhead de chaveamento: " << fixed << setprecision(2) << r.overheadChaveamento << endl;
        arquivo << "Tempo total da simulacao: " << r.tempoTotalSimulacao << endl;
        arquivo << "Linha do tempo de ocupacao da CPU:" << endl;

        for (int j = 0; j < (int)r.timeline.size(); j++) {
            arquivo << r.timeline[j] << " ";
        }
        arquivo << endl << endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cerr << "Uso: " << argv[0] << " <arquivo_entrada> <arquivo_saida>" << endl;
        return 1;
    }

    string caminhoEntrada = argv[1];
    string caminhoSaida = argv[2];

    EntradaSimulacao entrada = lerEntrada(caminhoEntrada);

    // Round Robin
    RoundRobin rr(entrada.quantum);
    Resultado resultadoRR = simular(entrada.processos, rr, entrada.tTroca);

    // Por Prioridade
    PorPrioridade pp;
    Resultado resultadoPP = simular(entrada.processos, pp, entrada.tTroca);

    vector<Resultado> resultados;
    resultados.push_back(resultadoRR);
    resultados.push_back(resultadoPP);

    escreverSaida(caminhoSaida, resultados);

    cout << "Simulacao concluida. Saida escrita em: " << caminhoSaida << endl;
    return 0;
}

#ifndef TREM_H
#define TREM_H

#include <QPoint>
#include <QSemaphore>
#include <QThread>
#include <QString>
#include <QVector>

// Classe Trem, roda numa thread separada.
// Controla batidas usando semaforos em ordem crescente p/ evitar deadlock.

class Trem : public QThread{
 Q_OBJECT
public:
    // Nomes das regioes (semaforos)
    enum RegiaoCritica {
        REGIAO_NENHUMA = 0,
        REGIAO_T1_T2 = 1,
        REGIAO_T4_T2 = 2,
        REGIAO_T4_T5 = 3,
        REGIAO_T2_T3 = 4,
        REGIAO_T2_T6 = 5,
        REGIAO_T5_T6 = 6,
        REGIAO_T1_T4 = 7,
        REGIAO_T2_T5 = 8,
        REGIAO_T3_T6 = 9
    };

    Trem(int id,
         const QPoint &posicaoInicial,
         const QVector<QPoint> &trajeto,
         const QVector<int> &regioesCriticasDoTrajeto,
         QObject *pai = 0);
    void run();

    static void liberarRegioesCriticasParaEncerramento();

public slots:
    void mudarVelocidade(int valor);

signals:
    void atualizarTela(int,int,int);

private:
    bool avancarUmPasso();
    int atrasoDaIteracao() const;
    QPoint preverProximaPosicao() const;
    int indiceTrechoAtual() const;
    int regiaoCriticaDoTrecho(int indiceTrecho) const;
    QVector<int> regioesDoBlocoCritico(int indiceInicio) const;
    int regiaoCriticaDaProximaPosicao(const QPoint &proximaPosicao) const;
    static QString nomeRegiaoCritica(int regiaoId);

    QString nomesRegioes(const QVector<int> &regioes);
    void registrarTentativa(int regiao, const QPoint &coordenadas);
    void registrarEntrada(int regiao, const QPoint &coordenadas);
    void registrarSaida(int regiao, const QPoint &coordenadas);
    bool adquirirRegiaoCritica(int regiao, const QPoint &coordenadas);
    void liberarRegiaoCritica(int regiao, const QPoint &coordenadas);
    bool adquirirBlocoCritico(const QVector<int> &regioes, const QPoint &coordenadas);
    void enfileirarLiberacao(int regiao, const QPoint &transicao);
    void processarLiberacoesPendentes();
    void liberarTudo();

    static QSemaphore regioesCriticas[10];

    struct LiberacaoPendente {
        int regiao;
        QPoint transicao;
    };

    QPoint posicaoAtual;
    QVector<QPoint> trajeto;
    QVector<int> regioesCriticasDoTrajeto;
    int indiceProximoPonto;
    int regiaoAtual;
    QVector<int> regioesEmUso;
    QVector<LiberacaoPendente> liberacoesPendentes;
    int idTrem;
    int velocidade;
};

#endif // TREM_H

#include "trem.h"

#include <algorithm>
#include <QDateTime>
#include <QDebug>
#include <QtGlobal>

QSemaphore Trem::regioesCriticas[10] = {
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1),
    QSemaphore(1)
};

#define PASSO_MOVIMENTO 2
#define TREM_LARGURA 24
#define TREM_ALTURA 24
#define BUFFER_ENTRADA 10
// Espera o trem todo passar da linha p/ liberar
#define BUFFER_SAidTremA TREM_LARGURA
#define TOTAL_REGIOES_CRITICAS 10
#define TOTAL_TRENS 6

namespace {

QString coordenadasTexto(int x, int y)
{
    return QString("(%1,%2)").arg(x).arg(y);
}

QString coordenadasTexto(const QPoint &ponto)
{
    return coordenadasTexto(ponto.x(), ponto.y());
}

int distanciaManhattan(const QPoint &a, const QPoint &b)
{
    return qAbs(a.x() - b.x()) + qAbs(a.y() - b.y());
}
}

Trem::Trem(int id,
           const QPoint &posicaoInicial,
           const QVector<QPoint> &trajeto,
           const QVector<int> &regioesCriticasDoTrajeto,
           QObject *pai)
    : QThread(pai),
      posicaoAtual(posicaoInicial),
      trajeto(trajeto),
      regioesCriticasDoTrajeto(regioesCriticasDoTrajeto),
      indiceProximoPonto(0),
      regiaoAtual(REGIAO_NENHUMA),
      regioesEmUso(),
      liberacoesPendentes(),
      idTrem(id),
      velocidade(100)
{
    if (this->trajeto.size() > 1) {
        indiceProximoPonto = 1;
    }

    if (this->regioesCriticasDoTrajeto.size() != this->trajeto.size()) {
        qWarning() << "Trem" << idTrem
                   << "trajeto e regioes criticas com tamanhos diferentes; ajustando para REGIAO_NENHUMA";
        this->regioesCriticasDoTrajeto.fill(REGIAO_NENHUMA, this->trajeto.size());
    }
}

void Trem::mudarVelocidade(int valor)
{
    if (valor < 0) {
        valor = 0;
    } else if (valor > 200) {
        valor = 200;
    }

    velocidade = valor;
}

int Trem::atrasoDaIteracao() const
{
    int atraso = 201 - velocidade;
    if (atraso < 1) {
        atraso = 1;
    } else if (atraso > 201) {
        atraso = 201;
    }

    return atraso;
}

QPoint Trem::preverProximaPosicao() const
{
    if (trajeto.size() < 2) {
        return posicaoAtual;
    }

    int indice = indiceProximoPonto;
    if (indice < 0 || indice >= trajeto.size()) {
        indice = 0;
    }

    QPoint destino = trajeto.at(indice);
    QPoint proxima = posicaoAtual;

    if (proxima == destino) {
        indice = (indice + 1) % trajeto.size();
        destino = trajeto.at(indice);
    }

    if (proxima.x() < destino.x()) {
        proxima.setX(proxima.x() + PASSO_MOVIMENTO);
        if (proxima.x() > destino.x()) {
            proxima.setX(destino.x());
        }
    } else if (proxima.x() > destino.x()) {
        proxima.setX(proxima.x() - PASSO_MOVIMENTO);
        if (proxima.x() < destino.x()) {
            proxima.setX(destino.x());
        }
    } else if (proxima.y() < destino.y()) {
        proxima.setY(proxima.y() + PASSO_MOVIMENTO);
        if (proxima.y() > destino.y()) {
            proxima.setY(destino.y());
        }
    } else if (proxima.y() > destino.y()) {
        proxima.setY(proxima.y() - PASSO_MOVIMENTO);
        if (proxima.y() < destino.y()) {
            proxima.setY(destino.y());
        }
    }

    return proxima;
}

int Trem::indiceTrechoAtual() const
{
    if (trajeto.size() < 2) {
        return -1;
    }

    int indiceProximo = indiceProximoPonto;
    if (indiceProximo < 0 || indiceProximo >= trajeto.size()) {
        indiceProximo = 0;
    }

    int indiceTrecho = indiceProximo - 1;
    if (indiceTrecho < 0) {
        indiceTrecho = trajeto.size() - 1;
    }

    if (indiceTrecho < 0 || indiceTrecho >= trajeto.size()) {
        return -1;
    }

    return indiceTrecho;
}

int Trem::regiaoCriticaDoTrecho(int indiceTrecho) const
{
    if (regioesCriticasDoTrajeto.isEmpty() || trajeto.isEmpty()) {
        return REGIAO_NENHUMA;
    }

    if (indiceTrecho < 0 || indiceTrecho >= regioesCriticasDoTrajeto.size()) {
        return REGIAO_NENHUMA;
    }

    return regioesCriticasDoTrajeto.at(indiceTrecho);
}

QVector<int> Trem::regioesDoBlocoCritico(int indiceInicio) const
{
    QVector<int> regioes;

    if (trajeto.size() < 2 || regioesCriticasDoTrajeto.isEmpty()) {
        return regioes;
    }

    if (indiceInicio < 0 || indiceInicio >= trajeto.size()) {
        return regioes;
    }

    int indice = indiceInicio;
    // Pega regioes e ordena p/ nao travar
    for (int passos = 0; passos < trajeto.size(); passos++) {
        int regiao = regiaoCriticaDoTrecho(indice);
        if (regiao == REGIAO_NENHUMA) {
            break;
        }

        if (!regioes.contains(regiao)) {
            regioes << regiao;
        }

        indice = (indice + 1) % trajeto.size();
    }

    // ordena (bubble sort pq eh mais facil)
    for (int i = 0; i < regioes.size(); i++) {
        for (int j = 0; j < regioes.size() - 1; j++) {
            if (regioes[j] > regioes[j+1]) {
                int aux = regioes[j];
                regioes[j] = regioes[j+1];
                regioes[j+1] = aux;
            }
        }
    }
    // tira repetidos
    QVector<int> unicos;
    for (int i = 0; i < regioes.size(); i++) {
        if (!unicos.contains(regioes[i])) {
            unicos.append(regioes[i]);
        }
    }
    return unicos;
}

int Trem::regiaoCriticaDaProximaPosicao(const QPoint &proximaPosicao) const
{
    if (trajeto.size() < 2 || regioesCriticasDoTrajeto.isEmpty()) {
        return REGIAO_NENHUMA;
    }

    int indiceTrecho = indiceTrechoAtual();
    if (indiceTrecho < 0) {
        return REGIAO_NENHUMA;
    }

    int indiceSeguinte = (indiceTrecho + 1) % trajeto.size();
    int regiaoAtualTrecho = regiaoCriticaDoTrecho(indiceTrecho);
    int regiaoSeguinteTrecho = regiaoCriticaDoTrecho(indiceSeguinte);
    int indiceDestino = indiceProximoPonto;
    if (indiceDestino < 0 || indiceDestino >= trajeto.size()) {
        indiceDestino = 0;
    }
    QPoint destinoAtual = trajeto.at(indiceDestino);

    if (distanciaManhattan(proximaPosicao, destinoAtual) <= BUFFER_ENTRADA &&
        regiaoSeguinteTrecho != REGIAO_NENHUMA) {
        return regiaoSeguinteTrecho;
    }

    return regiaoAtualTrecho;
}

QString Trem::nomeRegiaoCritica(int regiaoId)
{
    switch (regiaoId) {
    case REGIAO_T1_T2: return QStringLiteral("RC1 - T1/T2");
    case REGIAO_T4_T2: return QStringLiteral("RC2 - T4/T2");
    case REGIAO_T4_T5: return QStringLiteral("RC3 - T4/T5");
    case REGIAO_T2_T3: return QStringLiteral("RC4 - T2/T3");
    case REGIAO_T2_T6: return QStringLiteral("RC5 - T2/T6");
    case REGIAO_T5_T6: return QStringLiteral("RC6 - T5/T6");
    case REGIAO_T1_T4: return QStringLiteral("RC7 - T1/T4");
    case REGIAO_T2_T5: return QStringLiteral("RC8 - T2/T5");
    case REGIAO_T3_T6: return QStringLiteral("RC9 - T3/T6");
    default: return QStringLiteral("REGIAO_LIVRE");
    }
}

bool Trem::avancarUmPasso()
{
    if (trajeto.size() < 2) {
        return false;
    }

    if (indiceProximoPonto < 0 || indiceProximoPonto >= trajeto.size()) {
        indiceProximoPonto = 0;
    }

    QPoint destino = trajeto.at(indiceProximoPonto);

    if (posicaoAtual == destino) {
        indiceProximoPonto = (indiceProximoPonto + 1) % trajeto.size();
        destino = trajeto.at(indiceProximoPonto);
    }

    bool concluiuTrecho = false;

    if (posicaoAtual.x() < destino.x()) {
        posicaoAtual.setX(posicaoAtual.x() + PASSO_MOVIMENTO);
        if (posicaoAtual.x() > destino.x()) {
            posicaoAtual.setX(destino.x());
        }
    } else if (posicaoAtual.x() > destino.x()) {
        posicaoAtual.setX(posicaoAtual.x() - PASSO_MOVIMENTO);
        if (posicaoAtual.x() < destino.x()) {
            posicaoAtual.setX(destino.x());
        }
    } else if (posicaoAtual.y() < destino.y()) {
        posicaoAtual.setY(posicaoAtual.y() + PASSO_MOVIMENTO);
        if (posicaoAtual.y() > destino.y()) {
            posicaoAtual.setY(destino.y());
        }
    } else if (posicaoAtual.y() > destino.y()) {
        posicaoAtual.setY(posicaoAtual.y() - PASSO_MOVIMENTO);
        if (posicaoAtual.y() < destino.y()) {
            posicaoAtual.setY(destino.y());
        }
    }

    if (posicaoAtual == destino) {
        concluiuTrecho = true;
        indiceProximoPonto = (indiceProximoPonto + 1) % trajeto.size();
    }

    return concluiuTrecho;
}

    QString Trem::nomesRegioes(const QVector<int> &regioes)
{
        if (regioes.isEmpty()) {
            return QStringLiteral("[]");
        }

        QString texto = QStringLiteral("[");
        for (int i = 0; i < regioes.size(); i++) {
            if (i > 0) {
                texto += QStringLiteral(", ");
            }
            int regiao = regioes.at(i);
            texto += QString::number(regiao);
            texto += QStringLiteral(" ");
            texto += nomeRegiaoCritica(regiao);
        }
        texto += QStringLiteral("]");
        return texto;
    }

    void Trem::registrarTentativa(int regiao, const QPoint &coordenadas)
{
        qDebug() << "Trem" << idTrem << "tentando RC" << regiao
                 << nomeRegiaoCritica(regiao)
                 << "coordenadas" << coordenadasTexto(coordenadas)
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);
    }

    void Trem::registrarEntrada(int regiao, const QPoint &coordenadas)
{
        qDebug() << "Trem" << idTrem << "adquiriu RC" << regiao
                 << nomeRegiaoCritica(regiao)
                 << "coordenadas" << coordenadasTexto(coordenadas)
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);
    }

    void Trem::registrarSaida(int regiao, const QPoint &coordenadas)
{
        qDebug() << "Trem" << idTrem << "liberou RC" << regiao
                 << nomeRegiaoCritica(regiao)
                 << "coordenadas" << coordenadasTexto(coordenadas)
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);
    }

    bool Trem::adquirirRegiaoCritica(int regiao, const QPoint &coordenadas)
{
        if (regiao == REGIAO_NENHUMA) {
            return true;
        }

        registrarTentativa(regiao, coordenadas);

        bool avisouEspera = false;
        while (!regioesCriticas[regiao - 1].tryAcquire(1)) {
            if (!avisouEspera) {
                qDebug() << "Trem" << idTrem << "esperando RC" << regiao
                         << nomeRegiaoCritica(regiao)
                         << "enquanto possui" << nomesRegioes(regioesEmUso)
                         << "coordenadas" << coordenadasTexto(coordenadas)
                         << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);
                avisouEspera = true;
            }
            if (isInterruptionRequested()) {
                return false;
            }
            msleep(1);
        }

        registrarEntrada(regiao, coordenadas);
        return true;
    }

    void Trem::liberarRegiaoCritica(int regiao, const QPoint &coordenadas)
{
        if (regiao == REGIAO_NENHUMA) {
            return;
        }

        regioesCriticas[regiao - 1].release();
        regioesEmUso.removeAll(regiao);
        registrarSaida(regiao, coordenadas);
    }

    bool Trem::adquirirBlocoCritico(const QVector<int> &regioes, const QPoint &coordenadas)
{
        if (regioes.isEmpty()) {
            return true;
        }

        qDebug() << "Trem" << idTrem << "reservando bloco critico" << nomesRegioes(regioes)
                 << "coordenadas" << coordenadasTexto(coordenadas)
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);

        QVector<int> adquiridas;
        adquiridas.reserve(regioes.size());

        for (int regiao : regioes) {
            if (!adquirirRegiaoCritica(regiao, coordenadas)) {
                for (int i = adquiridas.size() - 1; i >= 0; --i) {
                    liberarRegiaoCritica(adquiridas.at(i), coordenadas);
                }
                return false;
            }
            adquiridas << regiao;
            regioesEmUso = adquiridas;
        }

        regioesEmUso = adquiridas;
        qDebug() << "Trem" << idTrem << "bloco reservado" << nomesRegioes(regioesEmUso)
                 << "coordenadas" << coordenadasTexto(coordenadas)
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);
        return true;
    }

    void Trem::enfileirarLiberacao(int regiao, const QPoint &transicao)
{
        if (regiao == REGIAO_NENHUMA) {
            return;
        }

        if (!regioesEmUso.contains(regiao)) {
            return;
        }

        liberacoesPendentes.push_back(LiberacaoPendente{regiao, transicao});
        qDebug() << "Trem" << idTrem << "preparando saida RC" << regiao
                 << nomeRegiaoCritica(regiao)
                 << "coordenadas" << coordenadasTexto(posicaoAtual)
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);
    }

    void Trem::processarLiberacoesPendentes()
{
        while (!liberacoesPendentes.isEmpty()) {
            const LiberacaoPendente pendente = liberacoesPendentes.first();
            if (distanciaManhattan(posicaoAtual, pendente.transicao) < BUFFER_SAidTremA) {
                break;
            }

            liberarRegiaoCritica(pendente.regiao, posicaoAtual);
            liberacoesPendentes.removeFirst();
        }
    }

    void Trem::liberarTudo()
{
        while (!liberacoesPendentes.isEmpty()) {
            liberarRegiaoCritica(liberacoesPendentes.first().regiao, posicaoAtual);
            liberacoesPendentes.removeFirst();
        }

        const QVector<int> regioesRestantes = regioesEmUso;
        for (int i = regioesRestantes.size() - 1; i >= 0; --i) {
            liberarRegiaoCritica(regioesRestantes.at(i), posicaoAtual);
        }

        regioesEmUso.clear();
    }

void Trem::run()
{
    emit atualizarTela(idTrem, posicaoAtual.x(), posicaoAtual.y());

    while (!isInterruptionRequested()) {
        if (velocidade <= 0) {
            msleep(static_cast<unsigned long>(atrasoDaIteracao()));
            continue;
        }

        if (trajeto.isEmpty()) {
            msleep(static_cast<unsigned long>(atrasoDaIteracao()));
            continue;
        }

        int indiceTrecho = indiceTrechoAtual();
        if (indiceTrecho < 0) {
            msleep(static_cast<unsigned long>(atrasoDaIteracao()));
            continue;
        }

        int indiceDestino = indiceProximoPonto;
        if (indiceDestino < 0 || indiceDestino >= trajeto.size()) {
            indiceDestino = 0;
        }

        QPoint destinoAtual = trajeto.at(indiceDestino);
        QPoint proximaPosicao = preverProximaPosicao();
        int distanciaAteFim = distanciaManhattan(proximaPosicao, destinoAtual);
        int regiaoTrechoAtual = regiaoCriticaDoTrecho(indiceTrecho);
        int indiceSeguinteTrecho = (indiceTrecho + 1) % trajeto.size();
        int regiaoSeguinteTrecho = regiaoCriticaDoTrecho(indiceSeguinteTrecho);

        // Reserva o caminho td p/ evitar deadlock (espera circular)
        if (regiaoAtual == REGIAO_NENHUMA &&
            regiaoTrechoAtual == REGIAO_NENHUMA &&
            regiaoSeguinteTrecho != REGIAO_NENHUMA &&
            regioesEmUso.isEmpty() &&
            distanciaAteFim <= BUFFER_ENTRADA) {
            const QVector<int> blocoCritico = regioesDoBlocoCritico(indiceSeguinteTrecho);
            if (!blocoCritico.isEmpty()) {
                if (!adquirirBlocoCritico(blocoCritico, posicaoAtual)) {
                    break;
                }
            }
        }

        int regiaoAntesDoPasso = regiaoAtual;
        QPoint pontoTransicao = destinoAtual;

        avancarUmPasso();
        emit atualizarTela(idTrem, posicaoAtual.x(), posicaoAtual.y());
        qDebug() << "Trem" << idTrem << "x=" << posicaoAtual.x()
                 << "y=" << posicaoAtual.y()
                 << "hora" << QDateTime::currentDateTime().toString(Qt::ISODate);

        int regiaoDepoisDoPasso = regiaoCriticaDoTrecho(indiceTrechoAtual());
        if (regiaoDepoisDoPasso != regiaoAntesDoPasso) {
            if (regiaoAntesDoPasso != REGIAO_NENHUMA) {
                enfileirarLiberacao(regiaoAntesDoPasso, pontoTransicao);
            }

            regiaoAtual = regiaoDepoisDoPasso;
        } else if (regiaoAtual == REGIAO_NENHUMA && regiaoDepoisDoPasso != REGIAO_NENHUMA) {
            regiaoAtual = regiaoDepoisDoPasso;
        }

        processarLiberacoesPendentes();

        msleep(static_cast<unsigned long>(atrasoDaIteracao()));
    }

    liberarTudo();
    regiaoAtual = REGIAO_NENHUMA;
}

void Trem::liberarRegioesCriticasParaEncerramento()
{
    // Libera os semaforos qnd fecha a tela
    for (int regiao = 0; regiao < TOTAL_REGIOES_CRITICAS; regiao++) {
        regioesCriticas[regiao].release(TOTAL_TRENS);
    }
}

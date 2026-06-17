#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>

#define TREM_LARGURA 24
#define TREM_ALTURA 24
#define MARGEM_ROTA -8
#define PERCURSO_LARGURA 240
#define ALTURA_BASE 170
#define ALTURA_TOPO_CENTRO (ALTURA_BASE + (ALTURA_BASE / 2))
#define ALTURA_INFERIOR_CENTRO (ALTURA_BASE / 2)
#define GRADE_X 40
#define GRADE_Y 60
#define ESPESSURA_TRILHO 8
#define GRADE_LARGURA (PERCURSO_LARGURA * 3)
#define GRADE_ALTURA (ALTURA_BASE * 2)
#define DIVISAO_T1_T2_Y (GRADE_Y + ((ALTURA_BASE - TREM_ALTURA) / 2))

namespace {

QFrame *criarSegmento(QWidget *pai, const QRect &geometry, const QString &cor)
{
    QFrame *segmento = new QFrame(parent);
    segmento->setGeometry(geometry);
    segmento->setStyleSheet(
        QString("QFrame { background-color: %1; border: 0px; }")
            .arg(cor)
    );
    return segmento;
}

QPoint centroEsquerda(const QRect &celula)
{
    return QPoint(celula.x() + MARGEM_ROTA, celula.y() + (celula.height() - TREM_ALTURA) / 2);
}

QPoint centroTopo(const QRect &celula)
{
    return QPoint(celula.x() + (celula.width() - TREM_LARGURA) / 2, celula.y() + MARGEM_ROTA);
}

QPoint centroBase(const QRect &celula)
{
    return QPoint(celula.x() + (celula.width() - TREM_LARGURA) / 2,
                  celula.y() + celula.height() - TREM_ALTURA - MARGEM_ROTA);
}

QPoint cantoSuperiorEsquerdo(const QRect &celula)
{
    return QPoint(celula.x() + MARGEM_ROTA, celula.y() + MARGEM_ROTA);
}

QPoint cantoSuperiorDireito(const QRect &celula)
{
    return QPoint(celula.x() + celula.width() - TREM_LARGURA - MARGEM_ROTA,
                  celula.y() + MARGEM_ROTA);
}

QPoint cantoInferiorDireito(const QRect &celula)
{
    return QPoint(celula.x() + celula.width() - TREM_LARGURA - MARGEM_ROTA,
                  celula.y() + celula.height() - TREM_ALTURA - MARGEM_ROTA);
}

QPoint cantoInferiorEsquerdo(const QRect &celula)
{
    return QPoint(celula.x() + MARGEM_ROTA,
                  celula.y() + celula.height() - TREM_ALTURA - MARGEM_ROTA);
}

}

MainWindow::MainWindow(QWidget *pai) :
    QMainWindow(pai),
    ui(new Ui::MainWindow),
    areaMalha(0),
    painelVelocidade(0)
{
    ui->setupUi(this);

    setWindowTitle("Trabalho dos Trens");
    setMinimumSize(1260, 560);
    resize(1260, 560);

    criarInterface();
    criarTrens();
    iniciarTrens();
}

MainWindow::~MainWindow()
{
    for (int id = 1; id <= 6; id++) {
        if (trens[id]) {
            trens[id]->requestInterruption();
        }
    }

    Trem::liberarRegioesCriticasParaEncerramento();

    for (int id = 1; id <= 6; id++) {
        if (trens[id] && trens[id]->isRunning()) {
            trens[id]->wait();
        }
    }

    delete ui;
}

MainWindow::TremConfig MainWindow::configuracaoPorId(int id) const
{
    TremConfig config;
    config.id = id;

    switch (id) {
    case 1:
        config.nome = "Verde";
        config.cor = "green";
        config.celula = QRect(GRADE_X, GRADE_Y, PERCURSO_LARGURA, ALTURA_BASE);
        break;
    case 2:
        config.nome = "Vermelho";
        config.cor = "red";
        config.celula = QRect(GRADE_X + PERCURSO_LARGURA, GRADE_Y, PERCURSO_LARGURA, ALTURA_TOPO_CENTRO);
        break;
    case 3:
        config.nome = "Azul";
        config.cor = "blue";
        config.celula = QRect(GRADE_X + (2 * PERCURSO_LARGURA), GRADE_Y, PERCURSO_LARGURA, ALTURA_BASE);
        break;
    case 4:
        config.nome = "Laranja";
        config.cor = "orange";
        config.celula = QRect(GRADE_X, GRADE_Y + ALTURA_BASE, PERCURSO_LARGURA, ALTURA_BASE);
        break;
    case 5:
        config.nome = "Ciano";
        config.cor = "cyan";
        config.celula = QRect(GRADE_X + PERCURSO_LARGURA, GRADE_Y + ALTURA_TOPO_CENTRO, PERCURSO_LARGURA, ALTURA_INFERIOR_CENTRO);
        break;
    case 6:
        config.nome = "Roxo";
        config.cor = "purple";
        config.celula = QRect(GRADE_X + (2 * PERCURSO_LARGURA), GRADE_Y + ALTURA_BASE, PERCURSO_LARGURA, ALTURA_BASE);
        break;
    default:
        config.nome = "Desconhecido";
        config.cor = "#94a3b8";
        config.celula = QRect(GRADE_X, GRADE_Y, PERCURSO_LARGURA, ALTURA_BASE);
        break;
    }

    config.trajeto = gerarTrajetoHorario(id, config.celula);
    config.regioesCriticas = gerarRegioesCriticasHorario(id);
    config.posicaoInicial = config.trajeto.isEmpty() ? QPoint() : config.trajeto.first();
    return config;
}

QVector<QPoint> MainWindow::gerarTrajetoHorario(int id, const QRect &celula) const
{
    QVector<QPoint> trajeto;
    // Y coordinates where vertical tracks are split
    int Y_MEIO_T4_TOP = GRADE_Y + ALTURA_BASE + MARGEM_ROTA; // 238
    int Y_MEIO_T2_BOT = GRADE_Y + ALTURA_TOPO_CENTRO - TREM_ALTURA - MARGEM_ROTA; // 283

    switch (id) {
    case 1:
    {
        trajeto << centroEsquerda(celula)
                << cantoSuperiorEsquerdo(celula)
                << cantoSuperiorDireito(celula)
                << cantoInferiorDireito(celula)
                << cantoInferiorEsquerdo(celula);
        break;
    }
    case 4:
    {
        QPoint td = cantoSuperiorDireito(celula);
        QPoint bd = cantoInferiorDireito(celula);
        const QPoint meioDireitoT4(td.x(), Y_MEIO_T2_BOT); // 283
        trajeto << centroEsquerda(celula)
                << cantoSuperiorEsquerdo(celula)
                << td
                << meioDireitoT4
                << bd
                << cantoInferiorEsquerdo(celula);
        break;
    }
    case 2:
    {
        QPoint topo = centroTopo(celula);
        QPoint topoDireito = cantoSuperiorDireito(celula);
        QPoint baixoDireito = cantoInferiorDireito(celula);
        const QPoint meioDireitoT2(topoDireito.x(), Y_MEIO_T4_TOP); // 238
        
        QPoint baixoEsquerdo = cantoInferiorEsquerdo(celula);
        const QPoint meioEsquerdoT2(baixoEsquerdo.x(), Y_MEIO_T4_TOP); // 238
        QPoint topoEsquerdo = cantoSuperiorEsquerdo(celula);

        trajeto << topo
                << topoDireito
                << meioDireitoT2
                << baixoDireito
                << baixoEsquerdo
                << meioEsquerdoT2
                << topoEsquerdo;
        break;
    }
    case 3:
    {
        trajeto << centroTopo(celula)
                << cantoSuperiorDireito(celula)
                << cantoInferiorDireito(celula)
                << cantoInferiorEsquerdo(celula)
                << cantoSuperiorEsquerdo(celula);
        break;
    }
    case 5:
    {
        trajeto << centroBase(celula)
                << cantoInferiorDireito(celula)
                << cantoSuperiorDireito(celula)
                << cantoSuperiorEsquerdo(celula)
                << cantoInferiorEsquerdo(celula);
        break;
    }
    case 6:
    {
        QPoint te = cantoSuperiorEsquerdo(celula);
        QPoint be = cantoInferiorEsquerdo(celula);
        const QPoint meioEsquerdoT6(te.x(), Y_MEIO_T2_BOT); // 283
        
        trajeto << centroBase(celula)
                << cantoInferiorDireito(celula)
                << cantoSuperiorDireito(celula)
                << te
                << meioEsquerdoT6
                << be;
        break;
    }
    default:
        trajeto << cantoSuperiorEsquerdo(celula)
                << cantoSuperiorDireito(celula)
                << cantoInferiorDireito(celula)
                << cantoInferiorEsquerdo(celula);
        break;
    }

    return trajeto;
}

QVector<int> MainWindow::gerarRegioesCriticasHorario(int id) const
{
    QVector<int> regioes;

    switch (id) {
    case 1:
        // T1: T1-T2 + T1-T4
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_T1_T2
                << Trem::REGIAO_T1_T4
                << Trem::REGIAO_NENHUMA;
        break;
    case 4:
        // T4: T1-T4 + T4-T2 + T4-T5
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_T1_T4
                << Trem::REGIAO_T4_T2
                << Trem::REGIAO_T4_T5
                << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA;
        break;
    case 2:
        // T2: T2-T3 + T2-T6 + T2-T5 + T4-T2 + T1-T2
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_T2_T3
                << Trem::REGIAO_T2_T6
                << Trem::REGIAO_T2_T5
                << Trem::REGIAO_T4_T2
                << Trem::REGIAO_T1_T2
                << Trem::REGIAO_NENHUMA;
        break;
    case 3:
        // T3: T2-T3 + T3-T6
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_T2_T3
                << Trem::REGIAO_T3_T6
                << Trem::REGIAO_NENHUMA;
        break;
    case 5:
        // T5: T5-T6 + T2-T5 + T4-T5
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_T5_T6
                << Trem::REGIAO_T2_T5
                << Trem::REGIAO_T4_T5
                << Trem::REGIAO_NENHUMA;
        break;
    case 6:
        // T6: T3-T6 + T2-T6 + T5-T6
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_T3_T6
                << Trem::REGIAO_T2_T6
                << Trem::REGIAO_T5_T6
                << Trem::REGIAO_NENHUMA;
        break;
    default:
        regioes << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA
                << Trem::REGIAO_NENHUMA;
        break;
    }

    return regioes;
}

void MainWindow::criarInterface()
{
    ui->centralWidget->setStyleSheet("background-color: lightgray;");

    desenhosTrens.resize(7);
    barrasVelocidade.resize(7);
    textosVelocidade.resize(7);
    trens.resize(7);

    areaMalha = new QFrame(ui->centralWidget);
    areaMalha->setObjectName("areaMalha");
    areaMalha->setGeometry(20, 20, 880, 500);
    areaMalha->setStyleSheet(
        "QFrame#areaMalha {"
        " background-color: white;"
        " border: 1px solid gray;"
        ""
        "}"
    );



    desenharMalhaConectada();

    for (int id = 1; id <= 6; id++) {
        TremConfig config = configuracaoPorId(id);

        QLabel *rotuloPercurso = new QLabel(QString("T%1").arg(id), areaMalha);
        rotuloPercurso->setAlignment(Qt::AlignCenter);
        rotuloPercurso->setStyleSheet("color: black; background: transparent; font-size: 28px; font-weight: bold;");

        switch (id) {
        case 1:
            rotuloPercurso->setGeometry(config.celula.x(), config.celula.y() + 14, config.celula.width(), 44);
            break;
        case 2:
            rotuloPercurso->setGeometry(config.celula.x(), config.celula.y() + 18, config.celula.width(), 44);
            break;
        case 3:
            rotuloPercurso->setGeometry(config.celula.x(), config.celula.y() + 14, config.celula.width(), 44);
            break;
        case 4:
            rotuloPercurso->setGeometry(config.celula.x(), config.celula.y() + 14, config.celula.width(), 44);
            break;
        case 5:
            rotuloPercurso->setGeometry(config.celula.x() + 6, config.celula.y() + 4, config.celula.width() - 12, 38);
            rotuloPercurso->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            break;
        case 6:
            rotuloPercurso->setGeometry(config.celula.x(), config.celula.y() + 14, config.celula.width(), 44);
            break;
        default:
            rotuloPercurso->setGeometry(config.celula.x(), config.celula.y(), config.celula.width(), 44);
            break;
        }
    }

    for (int id = 1; id <= 6; id++) {
        TremConfig config = configuracaoPorId(id);

        QLabel *trem = new QLabel(areaMalha);
        trem->setObjectName(QString("label_trem%1").arg(id));
        trem->setFixedSize(TREM_LARGURA, TREM_ALTURA);
        trem->setText(QString());
        trem->setStyleSheet(
            QString("QLabel { background-color: %1; border: 1px solid black; }")
                .arg(config.cor)
        );
        trem->move(config.posicaoInicial);
        trem->raise();
        desenhosTrens[id] = trem;
    }

    painelVelocidade = new QFrame(ui->centralWidget);
    painelVelocidade->setObjectName("painelVelocidade");
    painelVelocidade->setGeometry(920, 20, 320, 500);
    painelVelocidade->setStyleSheet(
        "QFrame#painelVelocidade {"
        " background-color: #333333;"
        " border: 1px solid gray;"
        ""
        "}"
    );

    QVBoxLayout *layoutPainel = new QVBoxLayout(painelVelocidade);
    layoutPainel->setContentsMargins(16, 16, 16, 16);
    layoutPainel->setSpacing(10);

    QLabel *tituloPainel = new QLabel("Velocidade", painelVelocidade);
    tituloPainel->setStyleSheet("color: white; font-size: 16px; font-weight: bold;");
    layoutPainel->addWidget(tituloPainel);

    QLabel *descricaoPainel = new QLabel("0 = parado | 200 = muito rapido", painelVelocidade);
    descricaoPainel->setStyleSheet("color: lightgray; font-size: 10px;");
    layoutPainel->addWidget(descricaoPainel);

    for (int id = 1; id <= 6; id++) {
        TremConfig config = configuracaoPorId(id);

        QFrame *quadro = new QFrame(painelVelocidade);
        quadro->setStyleSheet(
            "QFrame {"
            " background-color: darkgray;"
            " border: 1px solid gray;"
            ""
            "}"
        );

        QVBoxLayout *quadroLayout = new QVBoxLayout(quadro);
        quadroLayout->setContentsMargins(12, 10, 12, 10);
        quadroLayout->setSpacing(6);

        QLabel *nomeTrem = new QLabel(QString("Trem %1 - %2").arg(id).arg(config.nome), quadro);
        nomeTrem->setStyleSheet(QString("color: %1; font-weight: bold;").arg(config.cor));
        quadroLayout->addWidget(nomeTrem);

        QHBoxLayout *linhaBarra = new QHBoxLayout();
        linhaBarra->setContentsMargins(0, 0, 0, 0);
        linhaBarra->setSpacing(8);

        QSlider *barra = new QSlider(Qt::Horizontal, quadro);
        barra->setObjectName(QString("barra_trem%1").arg(id));
        barra->setRange(0, 200);
        barra->setValue(100);
        barra->setStyleSheet(
            QString(
                "QSlider::groove:horizontal { height: 6px; background: #334155; }"
                "QSlider::sub-page:horizontal { background: %1; }"
                "QSlider::handle:horizontal { background: %2; width: 16px; margin: -6px 0; }"
            ).arg(config.cor, config.cor)
        );

        QLabel *valor = new QLabel("100", quadro);
        valor->setFixedWidth(34);
        valor->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        valor->setStyleSheet("color: white; font-weight: bold;");

        linhaBarra->addWidget(barra, 1);
        linhaBarra->addWidget(valor);
        quadroLayout->addLayout(linhaBarra);

        layoutPainel->addWidget(quadro);

        barrasVelocidade[id] = barra;
        textosVelocidade[id] = valor;
    }

    QLabel *notaPainel = new QLabel("Os 6 trens iniciam automaticamente ao abrir a aplicacao.", painelVelocidade);
    notaPainel->setWordWrap(true);
    notaPainel->setStyleSheet("color: lightgray; font-size: 10px;");
    layoutPainel->addStretch(1);
    layoutPainel->addWidget(notaPainel);
}

void MainWindow::desenharMalhaConectada()
{
    QFrame *baseMalha = new QFrame(areaMalha);
    baseMalha->setGeometry(GRADE_X - 18, GRADE_Y - 18, GRADE_LARGURA + 36, GRADE_ALTURA + 36);
    baseMalha->setStyleSheet(
        "QFrame {"
        " background-color: white;"
        " border: 1px solid gray;"
        ""
        "}"
    );
    baseMalha->lower();

    const QString corTrilho = "black";
    const QString corJuncoes = "darkgray";

    criarSegmento(areaMalha, QRect(GRADE_X, GRADE_Y, GRADE_LARGURA, ESPESSURA_TRILHO), corTrilho);
    criarSegmento(areaMalha, QRect(GRADE_X, GRADE_Y + GRADE_ALTURA - ESPESSURA_TRILHO, GRADE_LARGURA, ESPESSURA_TRILHO), corTrilho);
    criarSegmento(areaMalha, QRect(GRADE_X, GRADE_Y, ESPESSURA_TRILHO, GRADE_ALTURA), corTrilho);
    criarSegmento(areaMalha, QRect(GRADE_X + GRADE_LARGURA - ESPESSURA_TRILHO, GRADE_Y, ESPESSURA_TRILHO, GRADE_ALTURA), corTrilho);

    int xDivisoria1 = GRADE_X + PERCURSO_LARGURA - (ESPESSURA_TRILHO / 2);
    int xDivisoria2 = GRADE_X + (2 * PERCURSO_LARGURA) - (ESPESSURA_TRILHO / 2);
    int yDivisoria1 = GRADE_Y + ALTURA_BASE - (ESPESSURA_TRILHO / 2);
    int yDivisoria2 = GRADE_Y + ALTURA_TOPO_CENTRO - (ESPESSURA_TRILHO / 2);

    criarSegmento(areaMalha, QRect(xDivisoria1, GRADE_Y, ESPESSURA_TRILHO, GRADE_ALTURA), corTrilho);
    criarSegmento(areaMalha, QRect(xDivisoria2, GRADE_Y, ESPESSURA_TRILHO, GRADE_ALTURA), corTrilho);
    criarSegmento(areaMalha, QRect(GRADE_X, yDivisoria1, PERCURSO_LARGURA, ESPESSURA_TRILHO), corTrilho);
    criarSegmento(areaMalha, QRect(GRADE_X + 2 * PERCURSO_LARGURA, yDivisoria1, PERCURSO_LARGURA, ESPESSURA_TRILHO), corTrilho);
    criarSegmento(areaMalha, QRect(GRADE_X + PERCURSO_LARGURA, yDivisoria2, PERCURSO_LARGURA, ESPESSURA_TRILHO), corTrilho);

    // Os trechos desenhados acima sao os mesmos usados na sincronizacao:
    // cada subtrecho compartilhado possui seu proprio semaforo.
    criarSegmento(areaMalha, QRect(xDivisoria1 - 3, yDivisoria1 - 3, 14, 14), corJuncoes);
    criarSegmento(areaMalha, QRect(xDivisoria2 - 3, yDivisoria1 - 3, 14, 14), corJuncoes);
    criarSegmento(areaMalha, QRect(xDivisoria1 - 3, yDivisoria2 - 3, 14, 14), corJuncoes);
    criarSegmento(areaMalha, QRect(xDivisoria2 - 3, yDivisoria2 - 3, 14, 14), corJuncoes);
}

void MainWindow::criarTrens()
{
    for (int id = 1; id <= 6; id++) {
        TremConfig config = configuracaoPorId(id);

        Trem *trem = new Trem(id, config.posicaoInicial, config.trajeto, config.regioesCriticas, this);
        trens[id] = trem;

        connect(trem, SIGNAL(atualizarTela(int,int,int)), this, SLOT(atualizarJanela(int,int,int)));
        connect(barrasVelocidade[id], SIGNAL(valueChanged(int)), textosVelocidade[id], SLOT(setNum(int)));
        connect(barrasVelocidade[id], SIGNAL(valueChanged(int)), trem, SLOT(mudarVelocidade(int)));

        trem->mudarVelocidade(barrasVelocidade[id]->value());
    }
}

void MainWindow::iniciarTrens()
{
    for (int id = 1; id <= 6; id++) {
        if (trens[id]) {
            trens[id]->start();
        }
    }
}

void MainWindow::atualizarJanela(int id, int x, int y)
{
    if (id < 1 || id >= desenhosTrens.size()) {
        return;
    }

    if (!desenhosTrens[id]) {
        return;
    }

    desenhosTrens[id]->move(x, y);
}

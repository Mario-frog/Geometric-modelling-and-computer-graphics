#include <QApplication>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QScrollArea>
#include <array>
#include "Canvas.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("Лаб. 6 - Білінійна порція у дробово-раціональному вигляді + контур (варіант 15)");
    auto* root = new QHBoxLayout(&window);

    auto* canvas = new Canvas;
    root->addWidget(canvas, 1);

    auto* panel = new QWidget;
    auto* col = new QVBoxLayout(panel);
    auto* scroll = new QScrollArea;
    scroll->setWidget(panel);
    scroll->setWidgetResizable(true);
    scroll->setFixedWidth(370);
    root->addWidget(scroll);

    auto makeSpin = [](int lo, int hi, int val) {
        auto* s = new QSpinBox;
        s->setRange(lo, hi);
        s->setValue(val);
        return s;
    };
    auto makeDSpin = [](double lo, double hi, double val, double step) {
        auto* s = new QDoubleSpinBox;
        s->setRange(lo, hi);
        s->setDecimals(2);
        s->setSingleStep(step);
        s->setValue(val);
        return s;
    };
    const char* axisNames[3] = {"X", "Y", "Z"};

    auto* gProj = new QGroupBox("Проекціювання (ортографічне, x=0 / y=0 / z=0)");
    auto* lp = new QVBoxLayout(gProj);
    auto* view = new QComboBox;
    view->addItems({"Площина x = 0 (збоку)", "Площина y = 0 (зверху)",
                    "Площина z = 0 (спереду)", "Усі три площини"});
    view->setCurrentIndex(3);
    lp->addWidget(view);
    QObject::connect(view, &QComboBox::currentIndexChanged, canvas, &Canvas::setView);
    col->addWidget(gProj);

    auto* gSurf = new QGroupBox("Параметри поверхні: вершини ri та ваги wi");
    auto* gs = new QGridLayout(gSurf);
    for (int i = 0; i < 3; ++i) gs->addWidget(new QLabel(axisNames[i]), 0, i + 1, Qt::AlignCenter);
    gs->addWidget(new QLabel("w"), 0, 4, Qt::AlignCenter);

    std::array<std::array<QSpinBox*, 3>, 4> sc;
    std::array<QDoubleSpinBox*, 4> sw;
    for (int i = 0; i < 4; ++i) {
        gs->addWidget(new QLabel(QString("r%1").arg(i + 1)), i + 1, 0);
        for (int a = 0; a < 3; ++a) {
            sc[i][a] = makeSpin(-300, 300, int(Canvas::kDefCorner[i][a]));
            gs->addWidget(sc[i][a], i + 1, a + 1);
        }
        sw[i] = makeDSpin(0.1, 20.0, 1.0, 0.1);
        gs->addWidget(sw[i], i + 1, 4);
        QObject::connect(sw[i], &QDoubleSpinBox::valueChanged, canvas,
                         [canvas, i](double v) { canvas->setWeight(i, v); });
        for (int a = 0; a < 3; ++a)
            QObject::connect(sc[i][a], &QSpinBox::valueChanged, canvas, [canvas, sc, i](int) {
                canvas->setCorner(i, sc[i][0]->value(), sc[i][1]->value(), sc[i][2]->value());
            });
    }
    auto* sMesh = makeSpin(4, 40, Canvas::kDefMesh);
    gs->addWidget(new QLabel("UV-сітка (поділів)"), 5, 0, 1, 3);
    gs->addWidget(sMesh, 5, 3, 1, 2);
    QObject::connect(sMesh, &QSpinBox::valueChanged, canvas, [canvas](int v) { canvas->setMesh(v); });
    col->addWidget(gSurf);

    auto* gFig = new QGroupBox("Евклідові перетворення поверхні");
    auto* gf = new QGridLayout(gFig);
    for (int i = 0; i < 3; ++i) gf->addWidget(new QLabel(axisNames[i]), 0, i + 1, Qt::AlignCenter);
    std::array<QSpinBox*, 3> fPos, fRot;
    gf->addWidget(new QLabel("Зсув"), 1, 0);
    gf->addWidget(new QLabel("Оберт.,°"), 2, 0);
    for (int i = 0; i < 3; ++i) {
        fPos[i] = makeSpin(-250, 250, 0);
        fRot[i] = makeSpin(-360, 360, 0);
        gf->addWidget(fPos[i], 1, i + 1);
        gf->addWidget(fRot[i], 2, i + 1);
    }
    auto* bFig = new QPushButton("Застосувати (поверхня)");
    gf->addWidget(bFig, 3, 0, 1, 4);
    gf->addWidget(new QLabel("Обертання - навколо власного центру поверхні"), 4, 0, 1, 4);
    col->addWidget(gFig);
    QObject::connect(bFig, &QPushButton::clicked, canvas, [=] {
        canvas->applyFigureTransform(
            {double(fPos[0]->value()), double(fPos[1]->value()), double(fPos[2]->value())},
            {double(fRot[0]->value()), double(fRot[1]->value()), double(fRot[2]->value())});
    });

    auto* gTex = new QGroupBox("Перетворення контуру (UV-простір)");
    auto* gt = new QGridLayout(gTex);
    auto* tU = makeSpin(-100, 100, 0);
    auto* tV = makeSpin(-100, 100, 0);
    auto* tA = makeSpin(-360, 360, 0);
    auto* tS = makeSpin(5, 300, int(Canvas::kDefScale));
    gt->addWidget(new QLabel("Зсув delta U, %"), 0, 0);   gt->addWidget(tU, 0, 1);
    gt->addWidget(new QLabel("Зсув delta V, %"), 1, 0);   gt->addWidget(tV, 1, 1);
    gt->addWidget(new QLabel("Кут, °"), 2, 0);            gt->addWidget(tA, 2, 1);
    gt->addWidget(new QLabel("Масштаб, %"), 3, 0);        gt->addWidget(tS, 3, 1);
    auto* bTex = new QPushButton("Застосувати (контур)");
    gt->addWidget(bTex, 4, 0, 1, 2);
    gt->addWidget(new QLabel("Обертання - навколо центру контуру (pivot)"), 5, 0, 1, 2);
    col->addWidget(gTex);
    QObject::connect(bTex, &QPushButton::clicked, canvas, [=] {
        canvas->applyContourTransform(tU->value(), tV->value(), tA->value(), tS->value());
    });

    auto* bDefault = new QPushButton("За замовчуванням (усе)");
    col->addWidget(bDefault);
    QObject::connect(bDefault, &QPushButton::clicked, canvas, [=] {
        for (int i = 0; i < 4; ++i) {
            for (int a = 0; a < 3; ++a) sc[i][a]->setValue(int(Canvas::kDefCorner[i][a]));
            sw[i]->setValue(1.0);
        }
        sMesh->setValue(Canvas::kDefMesh);
        for (int i = 0; i < 3; ++i) { fPos[i]->setValue(0); fRot[i]->setValue(0); }
        tU->setValue(0); tV->setValue(0); tA->setValue(0); tS->setValue(int(Canvas::kDefScale));
        canvas->resetTransforms();
    });

    auto* gAn = new QGroupBox("Анімація (ваги wi: мін ↔ макс)");
    auto* ga = new QGridLayout(gAn);
    auto* wMin = makeDSpin(0.1, 20.0, 0.3, 0.1);
    auto* wMax = makeDSpin(0.1, 20.0, 4.0, 0.1);
    ga->addWidget(new QLabel("w мін"), 0, 0);  ga->addWidget(wMin, 0, 1);
    ga->addWidget(new QLabel("w макс"), 1, 0); ga->addWidget(wMax, 1, 1);
    auto* bAnim = new QPushButton("Старт анімації");
    ga->addWidget(bAnim, 2, 0, 1, 2);
    ga->addWidget(new QLabel("w1,w4 і w2,w3 змінюються у протифазі"), 3, 0, 1, 2);
    col->addWidget(gAn);

    auto pushAnim = [=] { canvas->setAnimation(wMin->value(), wMax->value()); };
    QObject::connect(wMin, &QDoubleSpinBox::valueChanged, canvas, [=](double) { pushAnim(); });
    QObject::connect(wMax, &QDoubleSpinBox::valueChanged, canvas, [=](double) { pushAnim(); });
    pushAnim();
    QObject::connect(bAnim, &QPushButton::clicked, canvas, [=] {
        pushAnim();
        const bool running = canvas->toggleAnimation();
        bAnim->setText(running ? "Стоп анімації" : "Старт анімації");
        for (auto* s : sw) s->setEnabled(!running);
    });

    col->addStretch(1);
    window.resize(1280, 800);
    window.show();
    return app.exec();
}

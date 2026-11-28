#include <QApplication>
#include <QWidget>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QImage>
#include <QPixmap>
#include <QRandomGenerator>
#include <QVector>
#include <array>
#include <cmath>
#include <algorithm>

using Row = std::array<double, 7>;

struct Preset {
    QString name;
    QVector<Row> rows;
};

static QVector<Preset> makePresets()
{
    return {
        {"1 Корал", {
            {.307692, -.531469, -.461538, -.293706, 5.401953, 8.655175, .40},
            {.307692, -.076923, .153846, -.447552, -1.295248, 4.152990, .15},
            {.0, .545455, .692308, -.195804, -4.893637, 7.269794, .45}}},
        {"2 Бінарний", {
            {.5, 0, 0, .5, -2.563477, -0.000003, .333333},
            {.5, 0, 0, .5, 2.436544, -0.000003, .333333},
            {0, -.5, .5, 0, 4.873085, 7.563492, .333333}}},
        {"3 Кристал", {
            {.696970, -.481061, -.393939, -.662879, 2.147003, 10.310288, .747826},
            {.090909, -.443182, .515152, -.094697, 4.286558, 2.925762, .252174}}},
        {"4 Дракон", {
            {.824074, .281482, -.212346, .864198, -1.882290, -0.110607, .787473},
            {.088272, .520988, -.463889, -.377778, 0.785360, 8.095795, .212527}}},
        {"5 Папороть Барнслі", {
            {0, 0, 0, .16, 0, 0, .01},
            {.85, .04, -.04, .85, 0, 1.6, .85},
            {.2, -.26, .23, .22, 0, 1.6, .07},
            {-.15, .28, .26, .24, 0, .44, .07}}},
        {"6 Підлога", {
            {0, -.5, .5, 0, -1.732366, 3.366182, .333333},
            {.5, 0, 0, .5, -0.027891, 5.014877, .333333},
            {0, .5, -.5, 0, 1.620804, 3.310401, .333333}}},
        {"7 Вир", {
            {.745455, -.459091, .406061, .887121, 1.460279, 0.691072, .912675},
            {-.424242, -.065152, -.175758, -.218182, 3.809567, 6.741476, .087325}}},
        {"8 Кох-3", {
            {.307692, 0, 0, .294118, 4.119164, 1.604278, .151515},
            {.192308, -.205882, .653846, .088235, -0.688840, 5.978916, .253788},
            {.192308, .205882, -.653846, .088235, 0.668580, 5.962514, .253788},
            {.307692, 0, 0, .294118, -4.136530, 1.604278, .151515},
            {.384615, 0, 0, -.294118, -0.007718, 2.941176, .189394}}},
        {"9 Спіраль", {
            {.787879, -.424242, .242424, .859848, 1.758647, 1.408065, .895652},
            {-.121212, .257576, .151515, .053030, -6.721654, 1.377236, .052174},
            {.181818, -.136364, .090909, .181818, 6.086107, 1.568035, .052174}}},
        {"10 Дерево", {
            {0, 0, 0, .5, 0, 0, .05},
            {.42, -.42, .42, .42, 0, .2, .4},
            {.42, .42, -.42, .42, 0, .2, .4},
            {.10, 0, 0, .1, 0, .2, .15}}},
        {"11 Трикутник", {
            {.5, 0, 0, .5, 0, 0, .33},
            {.5, 0, 0, .5, 0, 1, .33},
            {.5, 0, 0, .5, 1, 1, .34}}},
        {"12 Зигзаг", {
            {-.632407, -.614815, -.545370, .659259, 3.840822, 1.282321, .888128},
            {-.036111, .444444, .210185, .037037, 2.071081, 8.330552, .111872}}},
    };
}

class IfsWidget : public QWidget
{
public:
    explicit IfsWidget(QWidget *parent = nullptr) : QWidget(parent)
    {
        presets = makePresets();

        auto *root = new QVBoxLayout(this);

        auto *top = new QHBoxLayout;
        auto *gridHolder = new QWidget;
        grid = new QGridLayout(gridHolder);
        top->addWidget(gridHolder, 1);

        auto *btns = new QVBoxLayout;
        auto *minus = new QPushButton("-");
        auto *plus = new QPushButton("+");
        auto *drawBtn = new QPushButton("Draw");
        presetBox = new QComboBox;
        for (const auto &p : presets) presetBox->addItem(p.name);
        pointsBox = new QSpinBox;
        pointsBox->setRange(1000, 20000000);
        pointsBox->setSingleStep(50000);
        pointsBox->setValue(300000);
        pointsBox->setPrefix("N = ");
        btns->addWidget(minus);
        btns->addWidget(plus);
        btns->addWidget(drawBtn);
        btns->addWidget(presetBox);
        btns->addWidget(pointsBox);
        btns->addStretch();
        top->addLayout(btns);
        root->addLayout(top);

        canvas = new QLabel;
        canvas->setAlignment(Qt::AlignCenter);
        auto *scroll = new QScrollArea;
        scroll->setWidget(canvas);
        scroll->setWidgetResizable(true);
        root->addWidget(scroll, 1);

        connect(plus, &QPushButton::clicked, this, [this] { addRow(Row{}); });
        connect(minus, &QPushButton::clicked, this, [this] { removeRow(); });
        connect(drawBtn, &QPushButton::clicked, this, [this] { draw(); });
        connect(presetBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this](int i) { loadPreset(i); });

        presetBox->setCurrentIndex(4);
        loadPreset(4);
        resize(1100, 720);
        draw();
    }

private:
    QGridLayout *grid;
    QLabel *canvas;
    QSpinBox *pointsBox;
    QComboBox *presetBox;
    QVector<Preset> presets;
    QVector<QVector<QDoubleSpinBox *>> cells;

    void addRow(const Row &v)
    {
        int r = cells.size();
        QVector<QDoubleSpinBox *> line;
        for (int c = 0; c < 7; ++c) {
            auto *sb = new QDoubleSpinBox;
            sb->setDecimals(6);
            sb->setRange(c == 6 ? 0.0 : -1000.0, c == 6 ? 1.0 : 1000.0);
            sb->setSingleStep(c == 6 ? 0.01 : 0.05);
            sb->setValue(v[c]);
            grid->addWidget(sb, r, c);
            line.push_back(sb);
        }
        cells.push_back(line);
    }

    void removeRow()
    {
        if (cells.size() <= 1) return;
        for (auto *sb : cells.back()) {
            grid->removeWidget(sb);
            sb->deleteLater();
        }
        cells.pop_back();
    }

    void loadPreset(int idx)
    {
        if (idx < 0 || idx >= presets.size()) return;
        while (!cells.isEmpty()) {
            for (auto *sb : cells.back()) {
                grid->removeWidget(sb);
                sb->deleteLater();
            }
            cells.pop_back();
        }
        for (const Row &r : presets[idx].rows) addRow(r);
        draw();
    }

    void draw()
    {
        const int n = cells.size();
        if (n == 0) return;

        QVector<Row> T(n);
        double sumP = 0;
        for (int i = 0; i < n; ++i) {
            for (int c = 0; c < 7; ++c) T[i][c] = cells[i][c]->value();
            sumP += T[i][6];
        }
        if (sumP <= 0) {
            for (auto &t : T) t[6] = 1.0;
            sumP = n;
        }

        const int N = pointsBox->value();
        struct Pt { double x, y; int k; };
        QVector<Pt> pts;
        pts.reserve(N);
        double x = 0, y = 0;
        auto *rng = QRandomGenerator::global();
        for (int i = 0; i < N + 20; ++i) {
            double r = rng->generateDouble() * sumP, acc = 0;
            int k = n - 1;
            for (int j = 0; j < n; ++j) {
                acc += T[j][6];
                if (r < acc) { k = j; break; }
            }
            const Row &t = T[k];
            double nx = t[0] * x + t[1] * y + t[4];
            double ny = t[2] * x + t[3] * y + t[5];
            x = nx; y = ny;
            if (!std::isfinite(x) || !std::isfinite(y) ||
                std::abs(x) > 1e9 || std::abs(y) > 1e9) { x = y = 0; continue; }
            if (i >= 20) pts.push_back({x, y, k});
        }
        if (pts.isEmpty()) return;

        double minX = pts[0].x, maxX = minX, minY = pts[0].y, maxY = minY;
        for (const auto &p : pts) {
            minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
        }
        const int W = 1000, H = 700, M = 20;
        double dx = std::max(maxX - minX, 1e-9), dy = std::max(maxY - minY, 1e-9);
        double s = std::min((W - 2.0 * M) / dx, (H - 2.0 * M) / dy);
        double offX = (W - dx * s) / 2.0, offY = (H - dy * s) / 2.0;

        static const QRgb palette[] = {
            qRgb(255, 0, 0),
            qRgb(0, 128, 0),
            qRgb(0, 255, 255),
            qRgb(0, 0, 255),
            qRgb(255, 140, 0), qRgb(128, 0, 128), qRgb(0, 0, 0)};
        QImage img(W, H, QImage::Format_RGB32);
        img.fill(Qt::white);
        for (const auto &p : pts) {
            int px = int(offX + (p.x - minX) * s);
            int py = H - 1 - int(offY + (p.y - minY) * s);
            if (px >= 0 && px < W && py >= 0 && py < H)
                img.setPixel(px, py, palette[std::min(p.k, 6)]);
        }
        canvas->setPixmap(QPixmap::fromImage(img));
    }
};

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    IfsWidget w;
    w.setWindowTitle("Lab 7 - IFS fractals");
    w.show();
    return a.exec();
}

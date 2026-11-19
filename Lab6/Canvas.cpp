#include "Canvas.h"
#include "Contour.h"
#include <QPainter>
#include <QPolygonF>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kRange = 220.0;   
}

Canvas::Canvas(QWidget* parent) : QWidget(parent) {
    setMinimumSize(820, 680);
    for (int i = 0; i < 4; ++i)
        corners_[i] = {kDefCorner[i][0], kDefCorner[i][1], kDefCorner[i][2]};
    buildContour();
    connect(&timer_, &QTimer::timeout, this, [this] { tick(); });
}

void Canvas::setView(int index) { view_ = index; update(); }
void Canvas::setCorner(int i, double x, double y, double z) { corners_[i] = {x, y, z}; update(); }
void Canvas::setWeight(int i, double w) { w_[i] = std::max(0.01, w); update(); }
void Canvas::setMesh(int divisions) { mesh_ = std::max(2, divisions); update(); }

void Canvas::applyFigureTransform(const V3& pos, const V3& rotDeg) {
    pos_ = pos;
    rot_ = rotDeg;
    update();
}

void Canvas::applyContourTransform(double dUpct, double dVpct, double angleDeg, double scalePct) {
    dU_ = dUpct / 100.0;
    dV_ = dVpct / 100.0;
    angle_ = angleDeg;
    scalePct_ = std::max(1.0, scalePct);
    update();
}

void Canvas::resetTransforms() {
    pos_ = {0, 0, 0};
    rot_ = {0, 0, 0};
    dU_ = dV_ = angle_ = 0;
    scalePct_ = kDefScale;
    update();
}

void Canvas::setAnimation(double wMin, double wMax) {
    wMin_ = std::max(0.05, std::min(wMin, wMax));
    wMax_ = std::max(0.05, std::max(wMin, wMax));
}

bool Canvas::toggleAnimation() {
    animating_ = !animating_;
    if (animating_) {
        t_ = 0;
        dir_ = 1;
        useAnimW_ = true;
        animW_ = w_;
        timer_.start(30);
    } else {
        timer_.stop();
        useAnimW_ = false;    
        update();
    }
    return animating_;
}


void Canvas::tick() {
    t_ += 0.011 * dir_;
    if (t_ >= 1.0) { t_ = 1.0; dir_ = -1; }
    if (t_ <= 0.0) { t_ = 0.0; dir_ = 1; }
    const double s = t_ * t_ * (3 - 2 * t_);                 
    const double a = wMin_ + (wMax_ - wMin_) * s;
    const double b = wMin_ + (wMax_ - wMin_) * (1.0 - s);
    animW_ = {a, b, b, a};
    update();
}

void Canvas::buildContour() {
    const std::vector<QPointF> pts = contour::dolphin(12);
    double minx = 1e18, maxx = -1e18, miny = 1e18, maxy = -1e18;
    for (const QPointF& p : pts) {
        minx = std::min(minx, p.x()); maxx = std::max(maxx, p.x());
        miny = std::min(miny, p.y()); maxy = std::max(maxy, p.y());
    }
    const double s = std::max(maxx - minx, maxy - miny);
    contour0_.clear();
    for (const QPointF& p : pts)
        contour0_.push_back(QPointF((p.x() - minx) / s, (maxy - p.y()) / s));
    center0_ = QPointF((maxx - minx) / (2 * s), (maxy - miny) / (2 * s));
}

Vec4 Canvas::surfacePoint(double u, double v, const std::array<double, 4>& w) const {
    const double b[4] = {(1 - u) * (1 - v), (1 - u) * v, u * (1 - v), u * v};
    double den = 0, x = 0, y = 0, z = 0;
    for (int i = 0; i < 4; ++i) {
        const double k = w[i] * b[i];
        den += k;
        x += k * corners_[i][0];
        y += k * corners_[i][1];
        z += k * corners_[i][2];
    }
    return {x / den, y / den, z / den, 1.0};
}

std::vector<QPointF> Canvas::contourUV() const {
    const double a = angle_ * kPi / 180.0, c = std::cos(a), s = std::sin(a);
    const double k = scalePct_ / 100.0;
    std::vector<QPointF> r;
    r.reserve(contour0_.size());
    for (const QPointF& p : contour0_) {
        const double qx = p.x() - center0_.x(), qy = p.y() - center0_.y();
        r.emplace_back(0.5 + dU_ + k * (qx * c - qy * s),
                       0.5 + dV_ + k * (qx * s + qy * c));
    }
    return r;
}

Mat4 Canvas::modelMatrix() const {
    double cx = 0, cy = 0, cz = 0;
    for (const V3& c : corners_) { cx += c[0] / 4; cy += c[1] / 4; cz += c[2] / 4; }
    return translation(-cx, -cy, -cz)
         * rotX(rot_[0]) * rotY(rot_[1]) * rotZ(rot_[2])
         * translation(cx + pos_[0], cy + pos_[1], cz + pos_[2]);
}

void Canvas::drawView(QPainter& p, const QRectF& vp, int plane, const QString& title) const {
    p.save();
    p.setClipRect(vp);
    p.setPen(QPen(QColor(190, 190, 190), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRect(vp.adjusted(0.5, 0.5, -0.5, -0.5));

    const Mat4 P = (plane == 0) ? orthoX() : (plane == 1) ? orthoY() : orthoZ();

    const double k = std::min(vp.width(), vp.height()) / (2.0 * kRange);
    const QPointF c = vp.center();
    auto toScreen = [&](const Vec4& q) {
        switch (plane) {
        case 0:  return QPointF(c.x() + q.z * k, c.y() - q.y * k);
        case 1:  return QPointF(c.x() + q.x * k, c.y() + q.z * k);
        default: return QPointF(c.x() + q.x * k, c.y() - q.y * k);
        }
    };

    const double L = kRange * 0.9;
    const Vec4 O = Vec4{0, 0, 0, 1} * P;
    const std::pair<Vec4, QColor> axes[3] = {
        {Vec4{L, 0, 0, 1} * P, QColor(255, 0, 0)},
        {Vec4{0, L, 0, 1} * P, QColor(0, 200, 0)},
        {Vec4{0, 0, L, 1} * P, QColor(0, 0, 255)},
    };
    for (const auto& a : axes) {
        p.setPen(QPen(a.second, 1.5));
        p.drawLine(toScreen(O), toScreen(a.first));
    }

    const Mat4 full = modelMatrix() * P;
    const std::array<double, 4>& w = currentWeights();

    const int N = mesh_, K = 24;
    p.setPen(QPen(Qt::black, 0.8));
    for (int i = 0; i <= N; ++i) {
        const double f = double(i) / N;
        QPolygonF lu, lv;
        for (int j = 0; j <= K; ++j) {
            const double t = double(j) / K;
            lu << toScreen(surfacePoint(f, t, w) * full);
            lv << toScreen(surfacePoint(t, f, w) * full);
        }
        p.drawPolyline(lu);
        p.drawPolyline(lv);
    }

    p.setPen(QPen(QColor(255, 0, 255), 2.2));
    QPolygonF seg;
    for (const QPointF& uv : contourUV()) {
        const bool inside = uv.x() >= 0 && uv.x() <= 1 && uv.y() >= 0 && uv.y() <= 1;
        if (inside) {
            seg << toScreen(surfacePoint(uv.x(), uv.y(), w) * full);
        } else {
            if (seg.size() > 1) p.drawPolyline(seg);
            seg.clear();
        }
    }
    if (seg.size() > 1) p.drawPolyline(seg);

    p.setPen(QColor(60, 60, 60));
    p.drawText(vp.adjusted(8, 6, -8, -6), Qt::AlignLeft | Qt::AlignTop, title);
    p.restore();
}

void Canvas::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Qt::white);

    const QString titles[3] = {
        "Площина x = 0 (вигляд збоку)",
        "Площина y = 0 (вигляд зверху)",
        "Площина z = 0 (вигляд спереду)"};

    if (view_ >= 0 && view_ < 3) {
        drawView(p, QRectF(rect()).adjusted(2, 2, -2, -2), view_, titles[view_]);
        return;
    }

    const double w = width() / 2.0, h = height() / 2.0;
    drawView(p, QRectF(0, 0, w, h), 2, titles[2]);
    drawView(p, QRectF(w, 0, w, h), 0, titles[0]);
    drawView(p, QRectF(0, h, w, h), 1, titles[1]);

    p.setPen(Qt::black);
    p.drawText(QRectF(w + 12, h + 12, w - 24, h - 24), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
               "Варіант 15: білінійна порція у дробово-раціональному вигляді\n"
               "r(u,v) = SUM(wi*ri*bi) / SUM(wi*bi),  0 <= u,v <= 1\n"
               "b1=(1-u)(1-v), b2=(1-u)v, b3=u(1-v), b4=uv\n\n"
               "Контур Lab3: XY -> UV (нормалізація), далі масштаб/поворот\n"
               "навколо pivot-point та зсув по UV, потім r(u,v).\n\n"
               "Проекція (Lab5, метод 1): [x' y' z' 1] = [x y z 1] * M_OPT");
}

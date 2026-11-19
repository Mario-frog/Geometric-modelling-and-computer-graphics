#pragma once
#include <QWidget>
#include <QTimer>
#include <QPointF>
#include <array>
#include <vector>
#include "Projection.h"

class Canvas : public QWidget {
    Q_OBJECT
public:
    using V3 = std::array<double, 3>;

    static constexpr double kDefCorner[4][3] = {
        {-100, 0, -100},
        {-100, 60, 100},
        {100, 60, -100},
        {100, 0, 100}};
    static constexpr int kDefMesh = 20;
    static constexpr double kDefScale = 60;  

    explicit Canvas(QWidget* parent = nullptr);

    void setView(int index);                       
    void setCorner(int i, double x, double y, double z);
    void setWeight(int i, double w);
    void setMesh(int divisions);
    void applyFigureTransform(const V3& pos, const V3& rotDeg);
    void applyContourTransform(double dUpct, double dVpct, double angleDeg, double scalePct);
    void resetTransforms();
    void setAnimation(double wMin, double wMax);
    bool toggleAnimation();

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void tick();
    void buildContour();
    Vec4 surfacePoint(double u, double v, const std::array<double, 4>& w) const;
    std::vector<QPointF> contourUV() const;
    Mat4 modelMatrix() const;
    const std::array<double, 4>& currentWeights() const { return useAnimW_ ? animW_ : w_; }
    void drawView(QPainter& p, const QRectF& vp, int plane, const QString& title) const;

 
    std::array<V3, 4> corners_{};
    std::array<double, 4> w_{1, 1, 1, 1};
    int mesh_ = kDefMesh;
    V3 pos_{0, 0, 0}, rot_{0, 0, 0};
    std::vector<QPointF> contour0_;     
    QPointF center0_;                
    double dU_ = 0, dV_ = 0, angle_ = 0, scalePct_ = kDefScale;
    QTimer timer_;
    bool animating_ = false, useAnimW_ = false;
    double wMin_ = 0.3, wMax_ = 4.0, t_ = 0;
    int dir_ = 1;
    std::array<double, 4> animW_{1, 1, 1, 1};

    int view_ = 3;
};

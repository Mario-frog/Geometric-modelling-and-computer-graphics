#pragma once
#include <QPointF>
#include <vector>
#include <cmath>

namespace contour {

inline QPointF bezier3(const QPointF& a, const QPointF& b, const QPointF& c, const QPointF& d, double t) {
    const double u = 1.0 - t;
    return a * (u * u * u) + b * (3 * u * u * t) + c * (3 * u * t * t) + d * (t * t * t);
}

inline std::vector<QPointF> dolphin(int samplesPerSegment = 12) {
    static const QPointF raw[] = {
        {9.2, 99.0},
        {15.6, 88.0},
        {25.4, 57.5},
        {34.8, 42.2},
        {44.8, 32.4},
        {58.2, 24.5},
        {69.5, 21.1},
        {85.2, 19.7},
        {106.8, 1.8},
        {110.8, 0.1},
        {122.3, 0.2},
        {118.9, 5.0},
        {115.8, 19.0},
        {116.0, 25.5},
        {120.8, 35.0},
        {144.4, 58.8},
        {149.7, 66.2},
        {154.4, 75.8},
        {157.7, 87.8},
        {160.0, 117.8},
        {163.4, 125.5},
        {173.7, 137.2},
        {177.6, 147.2},
        {177.6, 153.1},
        {174.5, 156.0},
        {173.3, 159.9},
        {171.6, 160.1},
        {165.5, 152.4},
        {152.5, 145.7},
        {145.2, 148.7},
        {133.0, 149.2},
        {125.8, 154.5},
        {123.9, 154.1},
        {122.1, 151.2},
        {122.0, 145.2},
        {124.7, 138.0},
        {140.7, 123.2},
        {143.0, 117.2},
        {139.6, 108.8},
        {127.1, 90.0},
        {122.5, 85.4},
        {117.2, 82.9},
        {111.0, 82.2},
        {105.2, 87.8},
        {93.5, 91.7},
        {80.2, 91.6},
        {63.5, 84.9},
        {60.5, 84.9},
        {36.8, 93.1},
        {20.2, 107.3},
        {16.0, 108.7},
        {10.3, 107.4}
    };
    std::vector<QPointF> A(std::begin(raw), std::end(raw));
    const int n = static_cast<int>(A.size());

    auto norm = [](QPointF v) {
        const double l = std::hypot(v.x(), v.y());
        return l > 1e-9 ? v / l : QPointF(0, 0);
    };
    auto len = [](QPointF v) { return std::hypot(v.x(), v.y()); };

    std::vector<QPointF> dir(n);
    std::vector<bool> corner(n, false);
    for (int i = 0; i < n; ++i) {
        const QPointF a = norm(A[i] - A[(i + n - 1) % n]);
        const QPointF b = norm(A[(i + 1) % n] - A[i]);
        corner[i] = (a.x() * b.x() + a.y() * b.y()) < 0.5;
        dir[i] = norm(a + b);
    }

    std::vector<QPointF> out;
    for (int i = 0; i < n; ++i) {
        const int j = (i + 1) % n;
        const QPointF seg = A[j] - A[i];
        const double L = len(seg) / 3.0;
        const QPointF p0 = A[i];
        const QPointF p1 = corner[i] ? A[i] + seg / 3.0 : A[i] + dir[i] * L;
        const QPointF p2 = corner[j] ? A[j] - seg / 3.0 : A[j] - dir[j] * L;
        const QPointF p3 = A[j];
        for (int s = 0; s < samplesPerSegment; ++s)
            out.push_back(bezier3(p0, p1, p2, p3, double(s) / samplesPerSegment));
    }
    out.push_back(out.front());   
    return out;
}

}

#include "costmap.h"
#include "qdebug.h"
// #include "qdebug.h"
#include <QElapsedTimer>

CostMap::CostMap()
    : _scale(0.005) // pixel to meters
    , m_inscribedRadius(0.15)
    , m_inflationRadius(0.5)
    , m_costScalingFactor(8.0)
    , m_gridMap(nullptr) { }

void CostMap::updateCost() {
    // QElapsedTimer t;
    // t.start();
    if (!m_gridMap) return;

    const auto &raw = m_gridMap->data();
    const int width = m_gridMap->width();
    const int height = m_gridMap->height();
    const size_t total = raw.size();
    const double resolution = m_gridMap->resolution() * _scale;

    m_data.assign(total, FREE_SPACE);

    // 1. Инициализация поля расстояний: 0 для препятствий, INF для остальных
    std::vector<float> distField(total, std::numeric_limits<float>::max());
    for (size_t i = 0; i < total; ++i) {
        if (raw[i] == 100) {          // LETHAL_OBSTACLE
            distField[i] = 0.0f;
            m_data[i] = LETHAL_OBSTACLE;
        } else if (raw[i] == -1) {    // NO_INFORMATION
            m_data[i] = NO_INFORMATION;
        }
    }

    // 2. Distance Transform: distField[i] = квадрат расстояния в КЛЕТКАХ
    distanceTransform2D(distField, width, height);

    // 3. Пороговые значения в квадратах КЛЕТОК (переводим метры -> клетки)
    const double res2 = resolution * resolution;
    const double inscribedCells2 = (m_inscribedRadius * m_inscribedRadius) / res2;
    const double inflationCells2  = (m_inflationRadius  * m_inflationRadius)  / res2;

    // 4. Применяем экспоненциальное затухание
    for (size_t i = 0; i < total; ++i) {
        if (m_data[i] == LETHAL_OBSTACLE || m_data[i] == NO_INFORMATION) {
            continue;  // неизвестные клетки не трогаем
        }

        const double d2 = distField[i];  // квадрат расстояния в клетках

        if (d2 > inflationCells2) {
            m_data[i] = FREE_SPACE;
            continue;
        }

        if (d2 <= inscribedCells2) {
            m_data[i] = INSCRIBED_INFLATED_OBSTACLE;
            continue;
        }

        // sqrt нужен только внутри зоны инфляции
        const double dMeters = std::sqrt(d2) * resolution;

        double cost = (INSCRIBED_INFLATED_OBSTACLE - 1) *
                std::exp(-m_costScalingFactor * (dMeters - m_inscribedRadius));
        m_data[i] = static_cast<uint8_t>(cost);
    }
    // qDebug() << "transform distance:" << t.elapsed();
}

void CostMap::updateCost2() {
    QElapsedTimer t;
    t.start();
    if (!m_gridMap) return;
    m_data.resize(m_gridMap->data().size());
    std::vector<VecF> obstacles;
    for (size_t i = 0; i < m_data.size(); ++i) {
        switch (m_gridMap->data()[i]) {
        case -1:
            m_data[i] = NO_INFORMATION;
            break;
        case 100:
            m_data[i] = LETHAL_OBSTACLE;
            obstacles.push_back(m_gridMap->indexToWorld(i));
            break;
        default:
            m_data[i] = FREE_SPACE;
            break;
        }
    }
    for (size_t i = 0; i < m_data.size(); ++i) {
        switch (m_data[i]) {
        case NO_INFORMATION:
        case FREE_SPACE: {
            double d = INFINITY;
            auto cell_pos = m_gridMap->indexToWorld(i);
            for (auto &obstacle : obstacles) {
                d = std::min(d, cell_pos.distSq(obstacle));
            }
            d = sqrt(d);
            d *= _scale;
            if (d <= m_inscribedRadius) {
                m_data[i] = INSCRIBED_INFLATED_OBSTACLE;
            } else if (d > m_inflationRadius) {
                m_data[i] = FREE_SPACE;
            } else {
                m_data[i] = static_cast<uint8_t>((INSCRIBED_INFLATED_OBSTACLE - 1) *
                                                 std::exp(-m_costScalingFactor * (d - m_inscribedRadius)));
            }
            break;
        }
        default:
            break;
        }
    }
    qDebug() << "simple:" << t.elapsed();
}

void CostMap::distanceTransform1D(const float *f, float *d, int n, int *v, float *z) {
    int k = 0;
    v[0] = 0;
    z[0] = -std::numeric_limits<float>::max();
    z[1] = +std::numeric_limits<float>::max();

    for (int q = 1; q < n; ++q) {
        float s = ((f[q] + q * q) - (f[v[k]] + v[k] * v[k])) / (2.0f * q - 2.0f * v[k]);
        while (s <= z[k]) {
            --k;
            s = ((f[q] + q * q) - (f[v[k]] + v[k] * v[k])) / (2.0f * q - 2.0f * v[k]);
        }
        ++k;
        v[k] = q;
        z[k] = s;
        z[k + 1] = +std::numeric_limits<float>::max();
    }

    k = 0;
    for (int q = 0; q < n; ++q) {
        while (z[k + 1] < q) ++k;
        d[q] = (q - v[k]) * (q - v[k]) + f[v[k]];
    }
}

// Двумерное преобразование: сначала по строкам, потом по столбцам
void CostMap::distanceTransform2D(std::vector<float> &grid, int width, int height) {
    int maxDim = std::max(width, height);
    std::vector<int> v(maxDim);
    std::vector<float> z(maxDim + 1);
    std::vector<float> lineIn(maxDim);
    std::vector<float> lineOut(maxDim);

    // Проход по строкам
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            lineIn[x] = grid[y * width + x];
        }
        distanceTransform1D(lineIn.data(), lineOut.data(), width, v.data(), z.data());
        for (int x = 0; x < width; ++x) {
            grid[y * width + x] = lineOut[x];
        }
    }

    // Проход по столбцам
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            lineIn[y] = grid[y * width + x];
        }
        distanceTransform1D(lineIn.data(), lineOut.data(), height, v.data(), z.data());
        for (int y = 0; y < height; ++y) {
            grid[y * width + x] = lineOut[y];
        }
    }
}

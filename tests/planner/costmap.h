#ifndef COSTMAP_H
#define COSTMAP_H

#include "gridmap.h"
#include <memory>

class CostMap {
public:
    enum Cost: uint8_t {
        FREE_SPACE = 0,
        INSCRIBED_INFLATED_OBSTACLE = 253,
        LETHAL_OBSTACLE = 254,
        NO_INFORMATION = 255
    };
    CostMap();
    inline void setGridMap(const std::shared_ptr<GridMap> &grid_map) {
        m_gridMap = grid_map;
        updateCost();
    }
    void updateCost();
    void updateCost2();
    uint8_t getCost(uint32_t x, uint32_t y) {
        if (x >= width() || y >= height()) return NO_INFORMATION;
        return m_data[m_gridMap->getIndex(x, y)];
    }
    uint8_t getCost(Vec cell) {
        return getCost(cell.x, cell.y);
    }
    void setCost(uint32_t x, uint32_t y, uint8_t cost) { m_data[m_gridMap->getIndex(x, y)] = cost; }
    std::vector<uint8_t> &cost() { return m_data; }
    void distanceTransform1D(const float *f, float *d, int n, int *v, float *z);
    void distanceTransform2D(std::vector<float> &grid, int width, int height);

    inline uint32_t width() { return m_gridMap->width(); }
    inline uint32_t height() { return m_gridMap->height(); }

    inline Vec worldToMap(double wx, double wy) const {
        return m_gridMap->worldToMap(wx, wy);
    }
    inline Vec worldToMap(const VecF &p) const {
        return m_gridMap->worldToMap(p);
    }
    inline VecF mapToWorld(int mx, int my) const {
        return m_gridMap->mapToWorld(mx, my);
    }
    inline VecF mapToWorld(const Vec &p) const {
        return m_gridMap->mapToWorld(p);
    }
    inline std::shared_ptr<GridMap> gridMap() const { return m_gridMap; }

private:
    std::shared_ptr<GridMap> m_gridMap;
    std::vector<uint8_t> m_data;
};

#endif // COSTMAP_H

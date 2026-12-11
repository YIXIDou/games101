#pragma once

#include <numeric>
#include <vector>

#include "Vector.hpp"

// 临时 之后换PhotonMap
struct Photon
{
    Vector3f position; // 首次命中的表面位置
    Vector3f normal;   // 该表面的单位法线
    Vector3f wi;       // 从落点指向光子来处，即 -ray.direction
    Vector3f flux;     // 光子到达这里时携带的 RGB 通量
};

struct KDNode
{
    int id;
    int splitAxis;
    KDNode *left;
    KDNode *right;

    KDNode(int id, int ax) : id(id), splitAxis(ax), left(nullptr), right(nullptr) {};
};
class PhotonMap
{
private:
    std::vector<size_t> ids;
    KDNode *root = nullptr;
    size_t totalNodes = 0;
    KDNode *build(const std::vector<Photon> &photons, size_t start, size_t end, int depth);
    void destroy(KDNode *node)
    {
        if (!node)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }
    void radiusRec(const std::vector<Photon> &photons, const KDNode *node, const Vector3f &target, double radiusSq, std::vector<std::size_t> &result) const;

public:
    // 建树
    void reset(const std::vector<Photon> &photons)
    {
        destroy(root);
        totalNodes = photons.size();
        ids.resize(totalNodes);
        std::iota(ids.begin(), ids.end(), std::size_t{0});
        root = build(photons, 0, totalNodes, 0);
    };
    void clear();
    // 半径查询 返回光子下标
    std::vector<std::size_t> findInRadius(
        const std::vector<Photon> &photons, // 光子集
        const Vector3f &center,             // 查询中心
        float radiusSquared                 // 查询半径
    ) const;

    ~PhotonMap()
    {
        destroy(root);
    };
};

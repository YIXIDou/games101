#include <vector>
#include <algorithm>
#include "PhotonMap.hpp"

KDNode *PhotonMap::build(const std::vector<Photon> &photons, size_t start, size_t end, int depth)
{
    if (start >= end)
        return nullptr;
    int axis = depth % 3;
    size_t mid = start + (end - start) / 2;

    std::nth_element(ids.begin() + start, ids.begin() + mid, ids.begin() + end,
                     [&photons, axis](const size_t &a, const size_t &b)
                     { return photons[a].position[axis] < photons[b].position[axis]; });
    KDNode *node = new KDNode(ids[mid], axis);
    node->left = build(photons, start, mid, depth + 1);
    node->right = build(photons, mid + 1, end, depth + 1);
    return node;
};

std::vector<std::size_t> PhotonMap::findInRadius(const std::vector<Photon> &photons, const Vector3f &center, float radiusSquared) const
{
    std::vector<std::size_t> result;

    if (root == nullptr)
        return result;
    radiusRec(photons, root, center, radiusSquared, result);
    return result;
};

void PhotonMap::radiusRec(const std::vector<Photon> &photons, const KDNode *node, const Vector3f &target, double radiusSq, std::vector<std::size_t> &result) const
{
    if (!node)
        return;

    const Vector3f &p = photons[node->id].position;

    const Vector3f delta = target - p;

    if (dotProduct(delta, delta) <= radiusSq)
    {
        result.push_back(node->id);
    }
    
    const float diff = static_cast<float>(delta[node->splitAxis]);
    const auto &nearSide = (diff < 0) ? node->left : node->right;
    const auto &farSide = (diff < 0) ? node->right : node->left;

    radiusRec(photons, nearSide, target, radiusSq, result);
    if (diff * diff <= radiusSq)
    {
        radiusRec(photons, farSide, target, radiusSq, result);
    }
};

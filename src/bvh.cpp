#include "bvh.h"
#include <stack>
#include "interpolate.cpp"
#include <algorithm>
#include <chrono>
#include <framework/opengl_includes.h>
#include <iostream>
#include <functional>
#include <glm/gtx/component_wise.hpp>
#include <limits>
#include <numeric>
#include <type_traits>
#include "render.h"
#include "bvh_interface.h"
#include "scene.h"
#include "draw.cpp"
#include "texture.cpp"

bool intersectTriangle(const Ray& ray, const BVHInterface::Primitive& primitive, float& t, glm::vec3& barycentric)
{
    const glm::vec3& v0 = primitive.v0.position;
    const glm::vec3& v1 = primitive.v1.position;
    const glm::vec3& v2 = primitive.v2.position;
    glm::vec3 edge1 = v1 - v0;
    glm::vec3 edge2 = v2 - v0;
    glm::vec3 h = glm::cross(ray.direction, edge2);
    float a = glm::dot(edge1, h);
    if (fabs(a) < 1e-8f) {
        return false;
    }
    float f = 1.0f / a;
    glm::vec3 s = ray.origin - v0;
    float u = f * glm::dot(s, h);
    if (u < 0.0f || u > 1.0f) {
        return false;
    }
    glm::vec3 q = glm::cross(s, edge1);
    float v = f * glm::dot(ray.direction, q);
    if (v < 0.0f || u + v > 1.0f) {
        return false;
    }
    float tempT = f * glm::dot(edge2, q);
    if (tempT > 1e-8f) {
        t = tempT;
        barycentric = glm::vec3(1.0f - u - v, u, v);
        return true;
    }
    return false;
}

bool intersectAABB(const AxisAlignedBox& aabb, const Ray& ray)
{
    float tMin = (aabb.lower.x - ray.origin.x) / ray.direction.x;
    float tMax = (aabb.upper.x - ray.origin.x) / ray.direction.x;
    if (tMin > tMax)
        std::swap(tMin, tMax);
    float tyMin = (aabb.lower.y - ray.origin.y) / ray.direction.y;
    float tyMax = (aabb.upper.y - ray.origin.y) / ray.direction.y;
    if (tyMin > tyMax)
        std::swap(tyMin, tyMax);
    if ((tMin > tyMax) || (tyMin > tMax))
        return false;
    if (tyMin > tMin)
        tMin = tyMin;
    if (tyMax < tMax)
        tMax = tyMax;
    float tzMin = (aabb.lower.z - ray.origin.z) / ray.direction.z;
    float tzMax = (aabb.upper.z - ray.origin.z) / ray.direction.z;
    if (tzMin > tzMax)
        std::swap(tzMin, tzMax);
    if ((tMin > tzMax) || (tzMin > tMax))
        return false;
    return true;
}

bool rayIntersectsAABB(const Ray& ray, const AxisAlignedBox& aabb, glm::vec3& intersectionPoint)
{
    float tMin = (aabb.lower.x - ray.origin.x) / ray.direction.x;
    float tMax = (aabb.upper.x - ray.origin.x) / ray.direction.x;
    if (tMin > tMax)
        std::swap(tMin, tMax);
    float tyMin = (aabb.lower.y - ray.origin.y) / ray.direction.y;
    float tyMax = (aabb.upper.y - ray.origin.y) / ray.direction.y;
    if (tyMin > tyMax)
        std::swap(tyMin, tyMax);
    if ((tMin > tyMax) || (tyMin > tMax))
        return false;
    if (tyMin > tMin)
        tMin = tyMin;
    if (tyMax < tMax)
        tMax = tyMax;
    float tzMin = (aabb.lower.z - ray.origin.z) / ray.direction.z;
    float tzMax = (aabb.upper.z - ray.origin.z) / ray.direction.z;
    if (tzMin > tzMax)
        std::swap(tzMin, tzMax);
    if ((tMin > tzMax) || (tzMin > tMax))
        return false;
    if (tzMin > tMin)
        tMin = tzMin;
    if (tzMax < tMax)
        tMax = tzMax;
    if (tMin < 0.0f && tMax < 0.0f)
        return false; 
    float t = tMin > 0.0f ? tMin : tMax;
    intersectionPoint = ray.origin + t * ray.direction;
    return true;
}

void visualizeRayTraversal(const Ray& ray, const std::vector<BVHInterface::Node>& visitedNodes, const std::vector<glm::vec3>& intersectionPoints, const BVHInterface::Primitive& lastHitPrimitive)
{
    glBegin(GL_LINES);
    glColor3f(1.0f, 0.0f, 0.0f);
    glVertex3f(ray.origin.x, ray.origin.y, ray.origin.z);
    glVertex3f(ray.origin.x + ray.direction.x * ray.t,
        ray.origin.y + ray.direction.y * ray.t,
        ray.origin.z + ray.direction.z * ray.t);
    glEnd();
    glPointSize(8.0f);
    glBegin(GL_POINTS);
    glColor3f(1.0f, 0.0f, 0.0f); 
    for (const auto& node : visitedNodes) {
        glm::vec3 boxIntersectionPoint;
        if (rayIntersectsAABB(ray, node.aabb, boxIntersectionPoint)) {
            glVertex3f(boxIntersectionPoint.x, boxIntersectionPoint.y, boxIntersectionPoint.z);
        }
    }
    glEnd();
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    glColor3f(0.0f, 1.0f, 0.0f);
    for (const glm::vec3& point : intersectionPoints) {
        glVertex3f(point.x, point.y, point.z);
    }
    glEnd();
    glLineWidth(2);
    glColor3f(0.0f, 1.0f, 0.0f);
    for (const auto& node : visitedNodes) {
        if (intersectAABB(node.aabb, ray)) { 
            drawAABB(node.aabb, DrawMode::Wireframe, glm::vec3(0.0f, 1.0f, 0.0f), 0.5f); 
        }
    }
    if (lastHitPrimitive.v0.position != glm::vec3(0.0f) && lastHitPrimitive.v1.position != glm::vec3(0.0f) && lastHitPrimitive.v2.position != glm::vec3(0.0f)) {
        glColor3f(1.0f, 1.0f, 0.0f);
        drawTriangle(lastHitPrimitive.v0, lastHitPrimitive.v1, lastHitPrimitive.v2);
    }
}

// TODO Standard Feature
// Hierarchy traversal routine; you must implement this method and implement it carefully!
//
// The default implementation uses precompiled methods and only performs rudimentary updates to hitInfo.
// For correct normal interpolation, barycentric coordinates, etc., you have to implement this traversal yourself.
// If you have implemented the traversal method for assignment 4B, you might be able to reuse most of it.
//
// This method returns `true` if geometry was hit, and `false` otherwise. On first/closest hit, the
// distance `t` in the `ray` object is updated, and information is updated in the `hitInfo` object.
// - state;    current render state (containing scene, features, ...)
// - bvh;      the actual bvh which should be traversed for faster intersection
// - ray;      the ray intersecting the scene's geometry
// - hitInfo;  the return object, with info regarding the hit geometry
// - return;   boolean, if geometry was hit or not

bool BVH::intersect(RenderState& state, Ray& ray, HitInfo& hitInfo) const
{
    //return intersectRayWithBVH(state, *this, ray, hitInfo);
    // TODO: implement here your (probably stack-based) BVH traversal.
    // Some hints (refer to bvh_interface.h either way). BVH nodes are packed, so the
    // data is not easily extracted. Helper methods are available, however:
    // - For a given node, you can test if the node is a leaf with `node.isLeaf()`.
    // - If the node is not a leaf, you can obtain the left/right children with `node.leftChild()` etc.
    // - If the node is a leaf, you can obtain the offset to and nr. of primitives in the bvh's list
    //   of underlying primitives with `node.primitiveOffset()` and `node.primitiveCount()`
    //
    // In short, you will have to step down the bvh, node by node, and intersect your ray
    // with the node's AABB. If this intersection passes, you should:
    // - if the node is a leaf, intersect with the leaf's primitives
    // - if the node is not a leaf, test the left and right children as well!
    //
    // Note that it is entirely possible for a ray to hit a leaf node, but not its primitives,
    // and it is likewise possible for a ray to hit both children of a node.
    //
    // Make sure to update the hitInfo in case of a hit
    std::stack<uint32_t> stack;
    stack.push(0);
    bool hit = false;
    float closestT = ray.t;
    std::vector<BVHInterface::Node> visitedNodes;
    std::vector<glm::vec3> intersectionPoints;
    BVHInterface::Primitive lastHitPrimitive;
    while (!stack.empty()) {
        uint32_t currentNodeIndex = stack.top();
        stack.pop();
        const auto& node = nodes()[currentNodeIndex];
        visitedNodes.push_back(node);
        if (!intersectAABB(node.aabb, ray)) {
            continue;
        }
        if (node.isLeaf()) {
            uint32_t offset = node.primitiveOffset();
            uint32_t count = node.primitiveCount();
            for (uint32_t i = 0; i < count; i++) {
                const auto& primitive = primitives()[offset + i];
                float t;
                glm::vec3 barycentric;
                if (intersectTriangle(ray, primitive, t, barycentric) && t < closestT) {
                    closestT = t;
                    ray.t = t;
                    hit = true;
                    barycentric = computeBarycentricCoord(
                        primitive.v0.position, primitive.v1.position, primitive.v2.position,
                        ray.origin + t * ray.direction);
                    hitInfo.normal = interpolateNormal(
                        primitive.v0.normal, primitive.v1.normal, primitive.v2.normal, barycentric);
                    hitInfo.texCoord = interpolateTexCoord(
                        primitive.v0.texCoord, primitive.v1.texCoord, primitive.v2.texCoord, barycentric);
                    hitInfo.material = state.scene.meshes[primitive.meshID].material;
                    hitInfo.barycentricCoord = barycentric;
                    intersectionPoints.push_back(ray.origin + t * ray.direction);
                    lastHitPrimitive = primitive;
                }
            }
        } else {
            stack.push(node.leftChild());
            stack.push(node.rightChild());
        }
    }
    if (state.features.enableDebugDraw && state.features.enableAccelStructure) {
        visualizeRayTraversal(ray, visitedNodes, intersectionPoints, lastHitPrimitive);
    }
    return hit;
}

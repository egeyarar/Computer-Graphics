#include "interpolate.h"
#include <glm/geometric.hpp>

// TODO Standard feature
// Given three triangle vertices and a point on the triangle, compute the corresponding barycentric coordinates of the point.
// and return a vec3 with the barycentric coordinates (alpha, beta, gamma).
// - v0;     Triangle vertex 0
// - v1;     Triangle vertex 1
// - v2;     Triangle vertex 2
// - p;      Point on triangle
// - return; Corresponding barycentric coordinates for point p.
// This method is unit-tested, so do not change the function signature.
glm::vec3 computeBarycentricCoord(const glm::vec3& v0, const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& p)
{
    // TODO: implement this function.
    glm::vec3 v01 = v1 - v0;
    glm::vec3 v02 = v2 - v0;
    glm::vec3 v0p = p - v0;
    float d00 = glm::dot(v01, v01);
    float d01 = glm::dot(v01, v02);
    float d11 = glm::dot(v02, v02);
    float d20 = glm::dot(v0p, v01);
    float d21 = glm::dot(v0p, v02);
    float denom = d00 * d11 - d01 * d01;
    if (fabs(denom) < 1e-8f) {
        return glm::vec3(-1.0f);
    }
    float invDenom = 1.0f / denom;
    float beta = (d11 * d20 - d01 * d21) * invDenom;
    float gamma = (d00 * d21 - d01 * d20) * invDenom;
    float alpha = 1.0f - beta - gamma;
    return glm::vec3(alpha, beta, gamma);
}

// TODO Standard feature
// Linearly interpolate three normals using barycentric coordinates.
// - n0;     Triangle normal 0
// - n1;     Triangle normal 1
// - n2;     Triangle normal 2
// - bc;     Barycentric coordinate
// - return; The smoothly interpolated normal.
// This method is unit-tested, so do not change the function signature.
glm::vec3 interpolateNormal(const glm::vec3& n0, const glm::vec3& n1, const glm::vec3& n2, const glm::vec3 bc)
{
    // TODO: implement this function.
    glm::vec3 sol = bc.x * n0 + bc.y * n1 + bc.z * n2;
    return glm::normalize(sol);
}

// TODO Standard feature
// Linearly interpolate three texture coordinates using barycentric coordinates.
// - n0;     Triangle texture coordinate 0
// - n1;     Triangle texture coordinate 1
// - n2;     Triangle texture coordinate 2
// - bc;     Barycentric coordinate
// - return; The smoothly interpolated texturre coordinate.
// This method is unit-tested, so do not change the function signature.
glm::vec2 interpolateTexCoord(const glm::vec2& t0, const glm::vec2& t1, const glm::vec2& t2, const glm::vec3 bc)
{
// TODO: implement this function.
    glm::vec2 sol = bc.x * t0 + bc.y * t1 + bc.z * t2;
    return sol;
}

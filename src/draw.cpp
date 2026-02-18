#include "draw.h"
#include "render.cpp"
#include <framework/opengl_includes.h>
// Suppress warnings in third-party code.
#include <framework/disable_all_warnings.h>
DISABLE_WARNINGS_PUSH()
#ifdef _APPLE_
#include <OpenGL/GLU.h>
#else
#ifdef WIN32
// Windows.h includes a ton of stuff we don't need, this macro tells it to include less junk.
#define WIN32_LEAN_AND_MEAN
// Disable legacy macro of min/max which breaks completely valid C++ code (std::min/std::max won't work).
#define NOMINMAX
// GLU requires Windows.h on Windows :-(.
#include <Windows.h>
#endif
#include <GL/glu.h>
#endif
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/mat4x4.hpp>
DISABLE_WARNINGS_POP()
#include <algorithm>

static void setMaterial(const Material& material)
{
    // Set the material color of the shape.
    const glm::vec4 kd4 { material.kd, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, glm::value_ptr(kd4));

    const glm::vec4 zero { 0.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, glm::value_ptr(zero));
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, glm::value_ptr(zero));
}

void drawExampleOfCustomVisualDebug()
{
    glBegin(GL_TRIANGLES);
    glVertex3f(0.0f, 0.0f, 0.0f);
    glVertex3f(0.0f, 0.0f, 1.0f);
    glVertex3f(0.0f, 1.0f, 0.0f);
    glEnd();
}

void drawTriangle(const Vertex& v0, const Vertex& v1, const Vertex& v2)
{
    glBegin(GL_TRIANGLES);
    glNormal3fv(glm::value_ptr(v0.normal));
    glVertex3fv(glm::value_ptr(v0.position));
    glNormal3fv(glm::value_ptr(v1.normal));
    glVertex3fv(glm::value_ptr(v1.position));
    glNormal3fv(glm::value_ptr(v2.normal));
    glVertex3fv(glm::value_ptr(v2.position));
    glEnd();
}

void drawMesh(const Mesh& mesh)
{
    setMaterial(mesh.material);

    glBegin(GL_TRIANGLES);
    for (const auto& triangleIndex : mesh.triangles) {
        for (int i = 0; i < 3; i++) {
            const auto& vertex = mesh.vertices[triangleIndex[i]];
            glNormal3fv(glm::value_ptr(vertex.normal));
            glVertex3fv(glm::value_ptr(vertex.position));
        }
    }
    glEnd();
}

static void drawSphereInternal(const glm::vec3& center, float radius)
{
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    const glm::mat4 transform = glm::translate(glm::identity<glm::mat4>(), center);
    glMultMatrixf(glm::value_ptr(transform));
    auto quadric = gluNewQuadric();
    gluSphere(quadric, radius, 40, 20);
    gluDeleteQuadric(quadric);
    glPopMatrix();
}

void drawSphere(const Sphere& sphere)
{
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    setMaterial(sphere.material);
    drawSphereInternal(sphere.center, sphere.radius);
    glPopAttrib();
}

void drawSphere(const glm::vec3& center, float radius, const glm::vec3& color /*= glm::vec3(1.0f) */)
{
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glColor4f(color.r, color.g, color.b, 1.0f);
    glPolygonMode(GL_FRONT, GL_FILL);
    glPolygonMode(GL_BACK, GL_FILL);
    drawSphereInternal(center, radius);
    glPopAttrib();
}

static void drawAABBInternal(const AxisAlignedBox& box)
{
    glPushMatrix();

    // front      back
    // 3 ----- 2  7 ----- 6
    // |       |  |       |
    // |       |  |       |
    // 0 ------1  4 ------5

    glBegin(GL_QUADS);
    glNormal3f(0, 0, -1);
    glVertex3f(box.lower.x, box.upper.y, box.lower.z); // 3
    glVertex3f(box.upper.x, box.upper.y, box.lower.z); // 2
    glVertex3f(box.upper.x, box.lower.y, box.lower.z); // 1
    glVertex3f(box.lower.x, box.lower.y, box.lower.z); // 0

    glNormal3f(0, 0, 1);
    glVertex3f(box.upper.x, box.lower.y, box.upper.z); // 5
    glVertex3f(box.upper.x, box.upper.y, box.upper.z); // 6
    glVertex3f(box.lower.x, box.upper.y, box.upper.z); // 7
    glVertex3f(box.lower.x, box.lower.y, box.upper.z); // 4

    glNormal3f(1, 0, 0);
    glVertex3f(box.upper.x, box.upper.y, box.lower.z); // 2
    glVertex3f(box.upper.x, box.upper.y, box.upper.z); // 6
    glVertex3f(box.upper.x, box.lower.y, box.upper.z); // 5
    glVertex3f(box.upper.x, box.lower.y, box.lower.z); // 1

    glNormal3f(-1, 0, 0);
    glVertex3f(box.lower.x, box.lower.y, box.upper.z); // 4
    glVertex3f(box.lower.x, box.upper.y, box.upper.z); // 7
    glVertex3f(box.lower.x, box.upper.y, box.lower.z); // 3
    glVertex3f(box.lower.x, box.lower.y, box.lower.z); // 0

    glNormal3f(0, 1, 0);
    glVertex3f(box.lower.x, box.upper.y, box.upper.z); // 7
    glVertex3f(box.upper.x, box.upper.y, box.upper.z); // 6
    glVertex3f(box.upper.x, box.upper.y, box.lower.z); // 2
    glVertex3f(box.lower.x, box.upper.y, box.lower.z); // 3

    glNormal3f(0, -1, 0);
    glVertex3f(box.upper.x, box.lower.y, box.lower.z); // 1
    glVertex3f(box.upper.x, box.lower.y, box.upper.z); // 5
    glVertex3f(box.lower.x, box.lower.y, box.upper.z); // 4
    glVertex3f(box.lower.x, box.lower.y, box.lower.z); // 0
    glEnd();

    glPopMatrix();
}

void drawAABB(const AxisAlignedBox& box, DrawMode drawMode, const glm::vec3& color, float transparency)
{
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glColor4f(color.r, color.g, color.b, transparency);
    if (drawMode == DrawMode::Filled) {
        glPolygonMode(GL_FRONT, GL_FILL);
        glPolygonMode(GL_BACK, GL_FILL);
    } else {
        glPolygonMode(GL_FRONT, GL_LINE);
        glPolygonMode(GL_BACK, GL_LINE);
    }
    drawAABBInternal(box);
    glPopAttrib();
}

void drawScene(const Scene& scene)
{
    for (const auto& mesh : scene.meshes)
        drawMesh(mesh);
    for (const auto& sphere : scene.spheres)
        drawSphere(sphere);
}

void drawVisual(const std::vector<glm::vec2>& samples, const RenderState& state)
{
    if (samples.empty())
        return;

    int samp = static_cast<int>(std::round(std::sqrt(float(state.features.numPixelSamples))));
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0.0f, 1.0f, 0.0f, 1.0f);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glTranslatef(0.7f, 0.35f, 0.0f);
    glScalef(0.3f, 0.3f, 1.0f);
    glColor4f(0.3f, 0.3f, 0.3f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(0.0f, 0.0f);
    glVertex2f(1.0f, 0.0f);
    glVertex2f(1.0f, 1.0f);
    glVertex2f(0.0f, 1.0f);
    glEnd();
    glColor4f(0.6f, 0.6f, 0.6f, 0.5f);
    glBegin(GL_LINES);
    float cs = 1.0f / samp;
    for (int i = 0; i <= samp; i++) {
        float x = i * cs;
        glVertex2f(x, 0.0f);
        glVertex2f(x, 1.0f);
    }
    for (int j = 0; j <= samp; j++) {
        float y = j * cs;
        glVertex2f(0.0f, y);
        glVertex2f(1.0f, y);
    }
    glEnd();

    glPointSize(6.0f);
    glBegin(GL_POINTS);
    for (const auto& sample : samples) {
        if (state.features.enableJitteredSampling) {
            glColor3f(0.0f, 1.0f, 0.0f);
        } else {
            glColor3f(0.0f, 0.8f, 1.0f);
        }
        glVertex2f(sample.x, sample.y);
    }
    glEnd();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    glPopAttrib();
}

void spline(const Features& features)
{
    glm::vec3 v0 = features.extra.v;
    glm::vec3 v1 = features.extra.v2;
    glm::vec3 v2 = features.extra.v3;
    glm::vec3 v3 = features.extra.v4;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.0f, 0.0f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);

    const int numSegments = 100;
    for (int i = 0; i <= numSegments; ++i) {
        float t = static_cast<float>(i) / numSegments;

        float u = 1.0f - t;
        float uu = u * u;
        float uuu = uu * u;
        float tt = t * t;
        float ttt = tt * t;
        glm::vec3 point = uuu * v0;
        point += 3 * uu * t * v1;
        point += 3 * u * tt * v2;
        point += ttt * v3;
        glVertex3fv(glm::value_ptr(point));
    }
    glEnd();
    glPointSize(10.0f);
    glBegin(GL_POINTS);
    glColor3f(0.0f, 1.0f, 0.0f);
    glVertex3fv(glm::value_ptr(v0));
    glVertex3fv(glm::value_ptr(v1));
    glVertex3fv(glm::value_ptr(v2));
    glVertex3fv(glm::value_ptr(v3));
    glEnd();

    glPopAttrib();
}

void drawRay(const Ray& ray, const glm::vec3& color)
{
    const glm::vec3 hitPoint = ray.origin + std::clamp(ray.t, 0.0f, 100.0f) * ray.direction;
    const bool hit = (ray.t < std::numeric_limits<float>::max());

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);

    glColor3fv(glm::value_ptr(color));
    glVertex3fv(glm::value_ptr(ray.origin));
    glColor3fv(glm::value_ptr(color));
    glVertex3fv(glm::value_ptr(hitPoint));
    glEnd();

    if (hit)
        drawSphere(hitPoint, 0.005f, color);

    glPopAttrib();
}

void drawPlane(const glm::vec3& point, const glm::vec3& normal, const glm::vec2& size, const glm::vec3& color)
{
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);

    glPolygonMode(GL_FRONT, GL_LINE);
    glPolygonMode(GL_BACK, GL_LINE);

    glm::vec3 tangent = glm::normalize(glm::cross(normal, glm::vec3(0.0f, 1.0f, 0.0f)));
    if (glm::length(tangent) < 0.001f) {
        tangent = glm::normalize(glm::cross(normal, glm::vec3(1.0f, 0.0f, 0.0f)));
    }
    glm::vec3 bitangent = glm::normalize(glm::cross(normal, tangent));

    glm::vec3 halfTangent = tangent * (size.x * 0.5f);
    glm::vec3 halfBitangent = bitangent * (size.y * 0.5f);

    glm::vec3 p1 = point - halfTangent - halfBitangent;
    glm::vec3 p2 = point + halfTangent - halfBitangent;
    glm::vec3 p3 = point + halfTangent + halfBitangent;
    glm::vec3 p4 = point - halfTangent + halfBitangent;

    glColor4f(color.r, color.g, color.b, 1.0f);

    glBegin(GL_QUADS);

    glNormal3fv(glm::value_ptr(normal));
    glVertex3fv(glm::value_ptr(p1));
    glVertex3fv(glm::value_ptr(p2));
    glVertex3fv(glm::value_ptr(p3));
    glVertex3fv(glm::value_ptr(p4));
    glEnd();

    glPopAttrib();
}

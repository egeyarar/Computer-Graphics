#include "extra.h"
#include "bvh.h"
#include "light.h"
#include "recursive.h"
#include "shading.h"
#include <framework/trackball.h>
#include "draw.h"
#include <numeric>
#include "texture.h"
#include "intersect.h"
#include "screen.h"



// TODO; Extra feature
// Given the same input as for `renderImage()`, instead render an image with your own implementation
// of Depth of Field. Here, you generate camera rays s.t. a focus point and a thin lens camera model
// are in play, allowing objects to be in and out of focus.
// This method is not unit-tested, but we do expect to find it **exactly here**, and we'd rather
// not go on a hunting expedition for your implementation, so please keep it here!
void renderImageWithDepthOfField(const Scene& scene, const BVHInterface& bvh, const Features& features, const Trackball& camera, Screen& screen)
{
    if (!features.extra.enableDepthOfField) {
        return;
    }
    
    const float lensRadius = features.extra.lensRadius; // Hardcoded lens radius (affects blur)
    const float focalLength = features.extra.focalLength; // Hardcoded focal length (focus distance)
    const float imagePlaneDistance = features.extra.distanceToImagePlane;

    
    float offsetFactor = focalLength / imagePlaneDistance;
    // Increase the number of samples for depth of field
    const int numSamples = features.extra.depthOfFieldSampels; // Set to a higher value for more samples per pixel
    // You can also use features.numPixelSamples if you want it adjustable
    // const int numSamples = features.numPixelSamples;

    for (int y = 0; y < screen.resolution().y; y++) {
        for (int x = 0; x != screen.resolution().x; x++) {
            
            RenderState state = {
                .scene = scene,
                .features = features,
                .bvh = bvh,
                .sampler = { static_cast<uint32_t>(screen.resolution().y * x + y) }
            };

           
            auto rays = generatePixelRays(state, camera, { x, y }, screen.resolution());
            glm::vec3 colorPerRay {0.0f};

            for (Ray ray : rays) {
                glm::vec3 accumulatedColor = glm::vec3(0.0f);

                glm::vec3 cameraPosition = camera.position();
                glm::vec3 rayDirection = ray.direction;

                float t = focalLength / glm::dot(ray.direction, camera.forward());
                glm::vec3 focusPoint = ray.origin + t * ray.direction;

                //glm::vec3 focusPoint = cameraPosition + rayDirection * focalLength;
                for (int sample = 0; sample < numSamples; ++sample) {
                   
                    float lensU = (state.sampler.next_1d() - 0.5f) * 2;
                    float lensV = (state.sampler.next_1d() - 0.5f) * 2;
                    glm::vec2 UV = glm::length(glm::vec2{lensU, lensV}) > 1 ? glm::normalize(glm::vec2(lensU, lensV)) : glm::vec2{lensU, lensV}; 
                    glm::vec2 lensOffset = lensRadius * UV;
                    
                    //offset from the imageplane towards the focusPoint
                    glm::vec3 offsetCenter = cameraPosition + offsetFactor * (camera.left() * lensOffset.x + camera.up() * lensOffset.y);                   

                    Ray focusedRay(offsetCenter, glm::normalize(focusPoint - offsetCenter));

                    accumulatedColor += renderRay(state, focusedRay);
                }

                colorPerRay += accumulatedColor / float(numSamples);
            }
            glm::vec3 averageColor = colorPerRay / float(rays.size());
            screen.setPixel(x, y, averageColor);
        }
    }
}


void debugDepthOfField(const Trackball& camera, const Features& features, Screen& screen, std::vector<Ray>& ray) {
    if (!(features.enableDebugDraw && features.extra.enableDepthOfField)) {
        return;
    }
    const float lensRadius = features.extra.lensRadius; // Hardcoded lens radius (affects blur)
    const float focalLength = features.extra.focalLength; // Hardcoded focal length (focus distance)
    const float imagePlaneDistance = features.extra.distanceToImagePlane;
    
    //the focal point
    for (Ray ray : ray) {
        // lens
        drawSphere(ray.origin, lensRadius, glm::vec3(1.0f, 1.0f, 0.0f));

        glm::vec3 faceforward = camera.generateRay({ 0, 0 }).direction;

        //float t = (focalLength - glm::dot(ray.origin - ray.origin, faceforward)) / glm::dot(ray.direction, faceforward);
        float t = 1.0f * focalLength;
        glm::vec3 focusPoint = ray.origin + t * ray.direction;
        drawSphere(focusPoint, 0.05f, glm::vec3(0.0f, 1.0f, 0.0f));
        glm::vec2 size { 1.0f };
        drawPlane(focusPoint, ray.direction, size, glm::vec3 { 1.0f });
        drawPlane(ray.origin + ray.direction * imagePlaneDistance, ray.direction, size, glm::vec3 { 1.0f });

    }
}

glm::vec3 bez(glm::vec3 p1, glm::vec3 p2, glm::vec3 p3, glm::vec3 p4, float f)
{
    float u = 1.0f - f;
    float u2 = u * u;
    float u3 = u * u2;
    float t2 = f * f;
    float t3 = t2 * f;
    return u3 * p1 + 3 * u2 * f * p2 + 3 * u * t2 * p3 + t3 * p4;
}

const Scene animation(Scene scene, float f, const Features& features)
{
    if (f == 0)
        return scene;
    glm::vec3 set = bez(features.extra.v, features.extra.v2, features.extra.v3, features.extra.v4, f);

    if (scene.type == SceneType::Spheres)
        scene.spheres[1].center += set;

    for (Mesh& mesh : scene.meshes)
        for (Vertex& vertex : mesh.vertices)
            vertex.position += set;

    return scene;
}

// TODO; Extra feature
// Given the same input as for renderImage(), instead render an image with your own implementation
// of motion blur. Here, you integrate over a time domain, and not just the pixel's image domain,
// to give objects the appearance of "fast movement".
// This method is not unit-tested, but we do expect to find it *exactly here*, and we'd rather
// not go on a hunting expedition for your implementation, so please keep it here!
void renderImageWithMotionBlur(const Scene& scene, const BVHInterface& bvh, const Features& features, const Trackball& camera, Screen& screen)
{
    if (!features.extra.enableMotionBlur) {
        return;
    }
#ifdef NDEBUG
#pragma omp parallel for schedule(guided)
#endif
for (int y = 0; y < screen.resolution().y; y++) {
    for (int x = 0; x < screen.resolution().x; x++) {
        uint32_t s = static_cast<uint32_t>(screen.resolution().y * x + y);
        RenderState st = { .scene = scene, .features = features, .bvh = bvh, .sampler = { s } };
        glm::vec3 L { 0.f };
        for (int i = 0; i < features.extra.sampleMb; i++) {
            Scene aniSc = animation(scene, st.sampler.next_1d(), features);
            BVH aniBvh = { aniSc, features };
            RenderState aniSt = { .scene = aniSc, .features = st.features, .bvh = aniBvh, .sampler = st.sampler };
            auto rays = generatePixelRays(aniSt, camera, { x, y }, screen.resolution());
            L += renderRays(aniSt, rays);
        }
        screen.setPixel(x, y, L / static_cast<float>(features.extra.sampleMb));
    }
}
}

void timeSlice(const Scene& scene, const BVHInterface& bvh, const Features& features, const Trackball& camera, Screen& screen)
{

    if (!features.extra.enableMotionBlur) {
        return;
    }
    std::vector<float> timeSlices = { 0.0f, 0.25f, 0.5f, 1.0f };

    for (float t : timeSlices) {
            Scene aniSc = animation(scene, t, features);
            BVH animationdBvh(aniSc, features);

    #ifdef NDEBUG
    #pragma omp parallel for schedule(guided)
    #endif
            for (int y = 0; y < screen.resolution().y; y++) {
                for (int x = 0; x < screen.resolution().x; x++) {
                    uint32_t s = static_cast<uint32_t>(screen.resolution().y * x + y);
                    RenderState state = {
                        .scene = aniSc,
                        .features = features,
                        .bvh = animationdBvh,
                        .sampler = { s }
                    };
                    auto r = generatePixelRays(state, camera, { x, y }, screen.resolution());
                    glm::vec3 L = renderRays(state, r);

                    screen.setPixel(x, y, L);
                }
            }
            std::string fileName = "time_rendering" + std::to_string(static_cast<int>(t * 100.0f)) + ".png";
            screen.writeBitmapToFile(fileName);
            std::cout << "Rendered image at t = " << t << " saved to " << fileName << std::endl;
        }
    }









std::vector<float> gaussian1D(int size)
{
    int n = size - 1;
    std::vector<float> filter(size);
    for (int k = 0; k <= n; ++k) {
        filter[k] = static_cast<float>(std::tgamma(n + 1) / (std::tgamma(k + 1) * std::tgamma(n - k + 1)));
    }
    float sum = std::accumulate(filter.begin(), filter.end(), 0.0f);
    for (float& value : filter) {
        value /= sum;
    }
    return filter;
}

std::vector<glm::vec3> blur(const std::vector<glm::vec3>& input, const glm::ivec2& resolution, const std::vector<float>& filter, Screen& image)
{
    std::vector<glm::vec3> aux(input.size());
    std::vector<glm::vec3> sol(input.size());
    int filterRadius = static_cast<int>(filter.size() / 2);
    for (int y = 0; y < resolution.y; y++) {
        for (int x = 0; x < resolution.x; x++) {
            glm::vec3 sum(0.0f);
            for (int i = -filterRadius; i <= filterRadius; i++) {
                int sampleX = glm::clamp(x + i, 0, resolution.x - 1);
                sum += input[image.indexAt(sampleX, y)] * filter[filterRadius + i];
            }
            aux[image.indexAt(x, y)] = sum;
        }
    }
    for (int x = 0; x < resolution.x; x++) {
        for (int y = 0; y < resolution.y; y++) {
            glm::vec3 sum(0.0f);
            for (int i = -filterRadius; i <= filterRadius; i++) {
                int sampleY = glm::clamp(y + i, 0, resolution.y - 1);
                sum += aux[image.indexAt(x, sampleY)] * filter[filterRadius + i];
            }
            sol[image.indexAt(x, y)] = sum;
        }
    }
    return sol;
}

// TODO; Extra feature
// Given a rendered image, compute and apply a bloom post-processing effect to increase bright areas.
// This method is not unit-tested, but we do expect to find it **exactly here**, and we'd rather
// not go on a hunting expedition for your implementation, so please keep it here!
void postprocessImageWithBloom(const Scene& scene, const Features& features, const Trackball& camera, Screen& image)
{
    if (!features.extra.enableBloomEffect) {
        return;
    }
    glm::ivec2 res = image.resolution();
    auto& pixels = image.pixels();
    float brightnessThreshold = features.extra.brightnessThreshold;
    int filterSize = features.extra.filterSize;
    float minThreshold = features.extra.minThreshold;
    float maxThreshold = features.extra.maxThreshold;
    if (minThreshold > maxThreshold)
        minThreshold = maxThreshold;
    auto mapBrightnessBinary = [](float brightness, float threshold, float maxRange) {
        return brightness > threshold ? 1.0f : 0.0f;
    };
    auto mapBrightnessFunction = [](float brightness, float threshold, float maxRange) {
        if (brightness < threshold || brightness > maxRange)
            return 0.0f;
        float normalizedValue = (brightness - threshold) / (maxRange - threshold);
        return 1.0f / (1.0f + std::exp(-glm::clamp(normalizedValue, 0.0f, 1.0f))); 
    };
    std::vector<glm::vec3> thresholdedImage(res.x * res.y, glm::vec3(0.0f));
    for (int y = 0; y < res.y; y++) {
        for (int x = 0; x < res.x; x++) {
            int idx = image.indexAt(x, y);
            glm::vec3 color = pixels[idx];
            float brightness = glm::dot(color, glm::vec3(0.2126f, 0.7152f, 0.0722f));
            if (features.extra.enableToMap) {
                float mappedValue = mapBrightnessFunction(brightness, minThreshold, maxThreshold);
                thresholdedImage[idx] = color * mappedValue;
            } else {
                float mappedValue = mapBrightnessBinary(brightness, brightnessThreshold, 1.0f);
                thresholdedImage[idx] = color * mappedValue;
            }
        }
    }
    std::vector<float> gaussianFilter = gaussian1D(filterSize);
    std::vector<glm::vec3> blurredImage = blur(thresholdedImage, res, gaussianFilter, image);
    if (features.enableDebugDraw)
        pixels = blurredImage;
    else {
        for (int i = 0; i < pixels.size(); i++) {
            pixels[i] += blurredImage[i];
        }
    }
}

// TODO; Extra feature
// Given a camera ray (or reflected camera ray) and an intersection, evaluates the contribution of a set of
// glossy reflective rays, recursively evaluating renderRay(..., depth + 1) along each ray, and adding the
// results times material.ks to the current intersection's hit color.
// - state;    the active scene, feature config, bvh, and sampler
// - ray;      camera ray
// - hitInfo;  intersection object
// - hitColor; current color at the current intersection, which this function modifies
// - rayDepth; current recursive ray depth
// This method is not unit-tested, but we do expect to find it **exactly here**, and we'd rather
// not go on a hunting expedition for your implementation, so please keep it here!
void renderRayGlossyComponent(RenderState& state, Ray ray, const HitInfo& hitInfo, glm::vec3& hitColor, int rayDepth)
{
    // Generate an initial specular ray, and base secondary glossies on this ray
    auto numSamples = state.features.extra.numGlossySamples;
    // ...
    if (numSamples <= 0)
        return;
    const Material& material = hitInfo.material;
    if (material.shininess <= 0 || state.features.extra.numGlossySamples <= 0)
        return;
    glm::vec3 R = glm::normalize(glm::reflect(ray.direction, hitInfo.normal));
    glm::vec3 T = glm::normalize(glm::cross(R, glm::vec3(0.0f, 1.0f, 0.0f)));
    if (glm::length(T) < 1e-3f)
        T = glm::normalize(glm::cross(R, glm::vec3(1.0f, 0.0f, 0.0f)));
    glm::vec3 B = glm::cross(R, T);
    float gloss = 1.0f / material.shininess;
    glm::vec3 accColor(0.0f);
    glm::vec3 pos = ray.origin + ray.direction * ray.t;
    for (int i = 0; i < numSamples; i++) {
        float r = glm::sqrt(state.sampler.next_1d());
        float theta = 2.0f * glm::pi<float>() * state.sampler.next_1d();
        glm::vec2 disk = glm::vec2(r * glm::cos(theta), r * glm::sin(theta));
        glm::vec3 perturbation = disk.x * T * gloss + disk.y * B * gloss;
        glm::vec3 glossyDir = glm::normalize(R + perturbation);
        Ray glossyRay(pos + glossyDir * 1e-4f, glossyDir);
        accColor += renderRay(state, glossyRay, rayDepth + 1);
        drawRay(Ray(pos, glossyDir), glm::vec3(1.0f, 0.0f, 0.0f));
    }
    accColor /= static_cast<float>(numSamples);
    hitColor += material.ks * accColor;
}

// TODO; Extra feature
// Given a camera ray (or reflected camera ray) that does not intersect the scene, evaluates the contribution
// along the ray, originating from an environment map. You will have to add support for environment textures
// to the Scene object, and provide a scene with the right data to supply this.
// - state; the active scene, feature config, bvh, and sampler
// - ray;   ray object
// This method is not unit-tested, but we do expect to find it **exactly here**, and we'd rather
// not go on a hunting expedition for your implementation, so please keep it here!
glm::vec3 sampleEnvironmentMap(RenderState& state, Ray ray)
{
    if (state.features.extra.enableEnvironmentMap) {
        // Part of your implementation should go here
        Ray r;
        r.direction = glm::normalize(ray.direction);
        AxisAlignedBox cube = { glm::vec3 { -1.0f, -1.0f, -1.0f }, glm::vec3 { 1.0f, 1.0f, 1.0f } };
        intersectRayWithShape(cube, r);

        glm::vec3 p = r.direction * r.t + r.origin;

        float x = p.x;
        float y = p.y;
        float z = p.z;

        float mAxis;

        if (fabs(x) > fabs(y) && fabs(x) > fabs(z)) {
            mAxis = fabs(x);
        } else if (fabs(y) > fabs(x) && fabs(y) > fabs(z)) {
            mAxis = fabs(y);
        } else {
            mAxis = fabs(z);
        }

        if (mAxis == fabs(x) && x > 0.0f)
            return sampleTextureNearest(state.scene.collection[0], { ((-z / mAxis + 1.0f) / 2.0f), ((y / mAxis + 1.0f) / 2.0f) });
        if (mAxis == fabs(x) && !(x > 0.0f))
            return sampleTextureNearest(state.scene.collection[1], { ((z / mAxis + 1.0f) / 2.0f), ((y / mAxis + 1.0f) / 2.0f) });
        if (mAxis == fabs(y) && y > 0.0f)
            return sampleTextureNearest(state.scene.collection[2], { ((x / mAxis + 1.0f) / 2.0f), ((-z / mAxis + 1.0f) / 2.0f) });
        if (mAxis == fabs(y) && !(y > 0.0f))
            return sampleTextureNearest(state.scene.collection[3], { ((x / mAxis + 1.0f) / 2.0f), ((z / mAxis + 1.0f) / 2.0f) });
        if (mAxis == fabs(z) && z > 0.0f)
            return sampleTextureNearest(state.scene.collection[4], { ((x / mAxis + 1.0f) / 2.0f), ((y / mAxis + 1.0f) / 2.0f) });
        if (mAxis == fabs(z) && !(z > 0.0f))
            return sampleTextureNearest(state.scene.collection[5], { ((-x / mAxis + 1.0f) / 2.0f), ((y / mAxis + 1.0f) / 2.0f) });
    } else {
        return glm::vec3(0.f);
    }
}

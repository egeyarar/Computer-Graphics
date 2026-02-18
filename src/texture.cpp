#include "texture.h"
#include "render.h"
#include <algorithm>
#include <chrono>
#include <fmt/core.h>
#include <framework/image.h>
#include <framework/opengl_includes.h>
#include <glm/gtx/string_cast.hpp>
#include <iostream>

#include <functional>
#include <glm/gtx/component_wise.hpp>
#include <imgui/imgui.h>
#include <limits>
#include <numeric>
#include <type_traits>

static glm::vec2 texCoords;
static std::vector<Image> img;

// TODO: Standard feature
// Given an image, and relevant texture coordinates, sample the texture s.t.
// the nearest texel to the coordinates is acquired from the image.
// - image;    the image object to sample from.
// - texCoord; sample coordinates, generally in [0, 1]
// - return;   the nearest corresponding texel
// This method is unit-tested, so do not change the function signature.
glm::vec3 sampleTextureNearest(const Image& image, const glm::vec2& texCoord)
{
    // TODO: implement this function.
    // Note: the pixels are stored in a 1D array, row-major order. You can convert from (i, j) to
    //       an index using the method seen in the lecture.
    // Note: the center of the first pixel should be at coordinates (0.5, 0.5)
    // Given texcoords, return the corresponding pixel of the image
    // The pixel are stored in a 1D array of row major order
    // you can convert from position (i,j) to an index using the method seen in the lecture
    // Note, the center of the first pixel is at image coordinates (0.5, 0.5)
    glm::vec2 texCoordNew;
    texCoordNew.x = glm::clamp(0.0f, 1.0f, texCoord.x);
    texCoordNew.y = glm::clamp(0.0f, 1.0f, texCoord.x);
    int height;
    int width;
    int index;
    if (texCoord.x >= 0 && texCoord.x <= 1 && texCoord.y > 0 && texCoord.y <= 1) {
        height = ((1.0f - texCoord.y) * image.height) - 0.5f;
        width = texCoord.x * image.width - 0.5f;
        index = height * image.width + width;
        return image.get_pixel(index);
    } else {
        height = ((1.0f - texCoord.y) * image.height) - 0.5f;
        width = texCoord.x * image.width - 0.5f;
        index = height * image.width + width;
        return image.get_pixel(index);
    }
}

// TODO: Standard feature
// Given an image, and relevant texture coordinates, sample the texture s.t.
// a bilinearly interpolated texel is acquired from the image.
// - image;    the image object to sample from.
// - texCoord; sample coordinates, generally in [0, 1]
// - return;   the filter of the corresponding texels
// This method is unit-tested, so do not change the function signature.
glm::vec3 sampleTextureBilinear(const Image& image, const glm::vec2& texCoord)
{
    // TODO: implement this function.
    // Note: the pixels are stored in a 1D array, row-major order. You can convert from (i, j) to
    //       an index using the method seen in the lecture.
    // Note: the center of the first pixel should be at coordinates (0.5, 0.5)
    // Given texcoords, return the corresponding pixel of the image
    // The pixel are stored in a 1D array of row major order
    // you can convert from position (i,j) to an index using the method seen in the lecture
    // Note, the center of the first pixel is at image coordinates (0.5, 0.5)
    float u = texCoord.x * image.width - 0.5f;
    float v = texCoord.y * image.height - 0.5f;
    int i0 = static_cast<int>(std::floor(u));
    int j0 = static_cast<int>(std::floor(v));
    float u_ratio = u - i0;
    float v_ratio = v - j0;
    int i1 = i0 + 1;
    int j1 = j0 + 1;
    i0 = glm::clamp(i0, 0, image.width - 1);
    j0 = glm::clamp(j0, 0, image.height - 1);
    i1 = glm::clamp(i1, 0, image.width - 1);
    j1 = glm::clamp(j1, 0, image.height - 1);
    glm::vec3 c00 = image.get_pixel(j0 * image.width + i0);
    glm::vec3 c10 = image.get_pixel(j0 * image.width + i1);
    glm::vec3 c01 = image.get_pixel(j1 * image.width + i0);
    glm::vec3 c11 = image.get_pixel(j1 * image.width + i1);
    glm::vec3 c0 = glm::mix(c00, c10, u_ratio);
    glm::vec3 c1 = glm::mix(c01, c11, u_ratio);
    return glm::mix(c0, c1, v_ratio);
}

void renderTextureSpaceWithImGui()
{
    if (img.size() == 0)
        return;
    static uint32_t texture;
    static bool check = false;
    if (ImGui::Begin("Texture Space Visualization")) {
        if (!check) {
            glGenTextures(1, &texture);
            check = true;
        }
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, img[0].width, img[0].height, 0, GL_RGB, GL_UNSIGNED_BYTE, img[0].get_data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        glm::vec3 color = img[0].get_pixel(0 * img[0].width + 0);
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImVec2 size = ImGui::GetContentRegionAvail();
        ImGui::GetWindowDrawList()->AddImage((void*)texture,
            ImVec2(pos.x, pos.y), ImVec2(pos.x + size.x, pos.y + size.y),
            ImVec2(0, 1), ImVec2(1, 0));
        ImVec2 point(pos.x + texCoords.x * size.x, pos.y + (1.0f - texCoords.y) * size.y);
        ImGui::GetWindowDrawList()->AddCircleFilled(point, 5.0f, IM_COL32(255, 0, 0, 255));
    }
    ImGui::End();
}

#include "Fish.h"

#include <stb_image.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>
#include <queue>
#include <utility>

namespace
{
    constexpr float PI = 3.14159265f;

    std::unique_ptr<TexturedModel> makeFishPlane()
    {
        std::vector<glm::vec3> positions =
        {
            {-1.0f, -0.5f, 0.0f},
            { 1.0f, -0.5f, 0.0f},
            { 1.0f,  0.5f, 0.0f},

            {-1.0f, -0.5f, 0.0f},
            { 1.0f,  0.5f, 0.0f},
            {-1.0f,  0.5f, 0.0f}
        };

        std::vector<glm::vec2> uvs =
        {
            {0, 0}, {1, 0}, {1, 1},
            {0, 0}, {1, 1}, {0, 1}
        };

        std::vector<glm::vec3> normals(
            6, glm::vec3(0.0f, 0.0f, 1.0f)
        );

        return std::make_unique<TexturedModel>(
            std::move(positions),
            std::move(uvs),
            std::move(normals)
        );
    }

    // Detects the light gray/white checkerboard background
    // connected to the image borders.
    bool isCheckerBackgroundPixel(
        const unsigned char* pixel
    )
    {
        int r = pixel[0];
        int g = pixel[1];
        int b = pixel[2];

        int minimum = std::min({ r, g, b });
        int maximum = std::max({ r, g, b });

        int brightnessDifference = maximum - minimum;

        return minimum >= 205 &&
               brightnessDifference <= 18;
    }

    void removeCheckerBackground(
        unsigned char* pixels,
        int width,
        int height
    )
    {
        const int count = width * height;

        std::queue<int> pending;
        std::vector<unsigned char> visited(count, 0);

        auto addIfBackground = [&](int x, int y)
        {
            if (x < 0 || x >= width ||
                y < 0 || y >= height)
                return;

            int index = y * width + x;

            if (visited[index])
                return;

            unsigned char* pixel = &pixels[index * 4];

            if (!isCheckerBackgroundPixel(pixel))
                return;

            visited[index] = 1;
            pending.push(index);
        };

        // Start from all four image borders.
        for (int x = 0; x < width; ++x)
        {
            addIfBackground(x, 0);
            addIfBackground(x, height - 1);
        }

        for (int y = 0; y < height; ++y)
        {
            addIfBackground(0, y);
            addIfBackground(width - 1, y);
        }

        const int dx[4] = { -1, 1, 0, 0 };
        const int dy[4] = { 0, 0, -1, 1 };

        while (!pending.empty())
        {
            int current = pending.front();
            pending.pop();

            // Make this background pixel transparent.
            pixels[current * 4 + 3] = 0;

            int x = current % width;
            int y = current / width;

            for (int k = 0; k < 4; ++k)
            {
                addIfBackground(
                    x + dx[k],
                    y + dy[k]
                );
            }
        }
    }

    // Extends nearby opaque RGB colors into transparent pixels.
    // This reduces white/gray halos caused by texture filtering.
    void fixTransparentEdgeColors(
        unsigned char* pixels,
        int width,
        int height
    )
    {
        const int count = width * height;

        std::queue<int> pending;
        std::vector<unsigned char> visited(count, 0);

        // Every non-transparent pixel is a starting point.
        for (int i = 0; i < count; ++i)
        {
            if (pixels[i * 4 + 3] > 0)
            {
                visited[i] = 1;
                pending.push(i);
            }
        }

        const int dx[4] = { -1, 1, 0, 0 };
        const int dy[4] = { 0, 0, -1, 1 };

        while (!pending.empty())
        {
            int current = pending.front();
            pending.pop();

            int x = current % width;
            int y = current / width;

            for (int k = 0; k < 4; ++k)
            {
                int nx = x + dx[k];
                int ny = y + dy[k];

                if (nx < 0 || nx >= width ||
                    ny < 0 || ny >= height)
                    continue;

                int next = ny * width + nx;

                if (visited[next])
                    continue;

                // Copy RGB but preserve transparency.
                pixels[next * 4 + 0] =
                    pixels[current * 4 + 0];

                pixels[next * 4 + 1] =
                    pixels[current * 4 + 1];

                pixels[next * 4 + 2] =
                    pixels[current * 4 + 2];

                visited[next] = 1;
                pending.push(next);
            }
        }
    }
}

Fish::Fish()
{
    const char* paths[FISH_TYPES] =
    {
        "Textures/Fish/blue_fish.png",
        "Textures/Fish/yellow_fish.png",
        "Textures/Fish/butterfly_fish.png",
        "Textures/Fish/striped_fish.png",
        "Textures/Fish/purple_fish.png",
        "Textures/Fish/long_fish.png",
        "Textures/Fish/tropical_fish.png"
    };

    for (int i = 0; i < FISH_TYPES; ++i)
    {
        loadTexture(paths[i], textures[i]);
    }

    fishModel = makeFishPlane();

    generate();
}

Fish::~Fish()
{
    for (GLuint texture : textures)
    {
        if (texture != 0)
            glDeleteTextures(1, &texture);
    }
}

bool Fish::loadTexture(
    const char* path,
    GLuint& textureID
)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* image = stbi_load(
        path,
        &width,
        &height,
        &channels,
        STBI_rgb_alpha
    );

    stbi_set_flip_vertically_on_load(false);

    if (!image)
    {
        std::cerr
            << "Failed to load fish texture: "
            << path << '\n';

        return false;
    }

    // The supplied blue_fish image is RGB and contains
    // a checkerboard pattern instead of a real alpha channel.
    if (channels == 3)
    {
        removeCheckerBackground(
            image,
            width,
            height
        );
    }

    // Fix RGB colors around transparent edges.
    fixTransparentEdgeColors(
        image,
        width,
        height
    );

    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        image
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    stbi_image_free(image);

    glBindTexture(GL_TEXTURE_2D, 0);

    return true;
}

void Fish::generate()
{
    std::mt19937 rng(2026);

    std::uniform_real_distribution<float> xDist(
        -155.0f, 155.0f
    );

    std::uniform_real_distribution<float> yDist(
        -38.0f, 18.0f
    );

    std::uniform_real_distribution<float> zDist(
        -445.0f, 245.0f
    );

    std::uniform_real_distribution<float> speedDist(
        1.2f, 3.5f
    );

    std::uniform_real_distribution<float> sizeDist(
        1.2f, 3.2f
    );

    std::uniform_real_distribution<float> phaseDist(
        0.0f, 2.0f * PI
    );

    std::uniform_real_distribution<float> radiusDist(
        0.7f, 2.2f
    );

    std::uniform_int_distribution<int> typeDist(
        0, FISH_TYPES - 1
    );

    for (int i = 0; i < FISH_COUNT; ++i)
    {
        FishInstance fish;

        fish.position = glm::vec3(
            xDist(rng),
            yDist(rng),
            zDist(rng)
        );

        float angle = phaseDist(rng);

        fish.direction = glm::normalize(
            glm::vec3(
                std::cos(angle),
                0.0f,
                std::sin(angle)
            )
        );

        fish.speed = speedDist(rng);
        fish.size = sizeDist(rng);
        fish.phase = phaseDist(rng);
        fish.swimRadius = radiusDist(rng);
        fish.textureIndex = typeDist(rng);

        fishes.push_back(fish);
    }
}
void Fish::update(float deltaTime)
{
    for (auto& fish : fishes)
    {
        fish.phase += deltaTime * 2.0f;

        fish.position +=
            fish.direction *
            fish.speed *
            deltaTime;

        fish.position.y +=
            std::sin(fish.phase) *
            0.35f *
            deltaTime;

        fish.position.x +=
            std::sin(fish.phase * 0.65f) *
            fish.swimRadius *
            deltaTime;

        if (fish.position.x > 175.0f)
            fish.position.x = -175.0f;

        if (fish.position.x < -175.0f)
            fish.position.x = 175.0f;

        if (fish.position.z > 250.0f)
            fish.position.z = -445.0f;

        if (fish.position.z < -445.0f)
            fish.position.z = 250.0f;
    }
}

void Fish::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!fishModel)
        return;

    glUseProgram(shaderProgram);

    auto uniform1i = [&](const char* name, int value)
    {
        glUniform1i(
            glGetUniformLocation(shaderProgram, name),
            value
        );
    };

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "view"),
        1,
        GL_FALSE,
        &view[0][0]
    );

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "perspective"),
        1,
        GL_FALSE,
        &projection[0][0]
    );

    glUniform3fv(
        glGetUniformLocation(shaderProgram, "cameraPos"),
        1,
        &cameraPosition[0]
    );

    uniform1i("tex", 0);

    uniform1i("useObjectColor", GL_FALSE);
    uniform1i("useWhiteColor", GL_FALSE);
    uniform1i("useCliffTint", GL_FALSE);
    uniform1i("useEmission", GL_FALSE);
    uniform1i("useSeaweedSway", GL_FALSE);

    uniform1i("useUnlitTexture", GL_TRUE);
    uniform1i("useAlphaCutout", GL_FALSE);
    uniform1i("transparent", GL_FALSE);

    GLboolean wasCullEnabled =
        glIsEnabled(GL_CULL_FACE);

    GLboolean wasBlendEnabled =
        glIsEnabled(GL_BLEND);

    GLboolean oldDepthMask = GL_TRUE;

    glGetBooleanv(
        GL_DEPTH_WRITEMASK,
        &oldDepthMask
    );

    glDisable(GL_CULL_FACE);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    glActiveTexture(GL_TEXTURE0);

    // Build billboard axes from the camera orientation.
    glm::mat4 inverseView = glm::inverse(view);

    glm::vec3 cameraRight = glm::normalize(
        glm::vec3(inverseView[0])
    );

    glm::vec3 cameraUp = glm::normalize(
        glm::vec3(inverseView[1])
    );

    glm::vec3 cameraForward = glm::normalize(
        glm::vec3(inverseView[2])
    );

    for (const auto& fish : fishes)
    {
        if (textures[fish.textureIndex] == 0)
            continue;

        // Flip the image according to swimming direction.
        float facing = glm::dot(
            fish.direction,
            cameraRight
        );

        float horizontalFlip =
            (facing < 0.0f) ? -1.0f : 1.0f;

        glm::mat4 model(1.0f);

        model[0] = glm::vec4(
            cameraRight * horizontalFlip,
            0.0f
        );

        model[1] = glm::vec4(
            cameraUp,
            0.0f
        );

        model[2] = glm::vec4(
            cameraForward,
            0.0f
        );

        model[3] = glm::vec4(
            fish.position,
            1.0f
        );

        model = glm::scale(
            model,
            glm::vec3(
                fish.size * 1.5f,
                fish.size,
                1.0f
            )
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "model"),
            1,
            GL_FALSE,
            &model[0][0]
        );

        glBindTexture(
            GL_TEXTURE_2D,
            textures[fish.textureIndex]
        );

        fishModel->draw();
    }

    glBindTexture(GL_TEXTURE_2D, 0);

    glDepthMask(oldDepthMask);

    if (wasCullEnabled)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    if (wasBlendEnabled)
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND);

    uniform1i("useAlphaCutout", GL_FALSE);
    uniform1i("useUnlitTexture", GL_FALSE);
    uniform1i("useObjectColor", GL_FALSE);
    uniform1i("useEmission", GL_FALSE);
}

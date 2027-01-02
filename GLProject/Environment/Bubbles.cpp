
#include "Bubbles.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <random>
#include <vector>
#include <algorithm>
#include <utility>

namespace
{
    constexpr float PI = 3.14159265f;

    const std::vector<glm::vec3> bubbleSources =
    {
        {-28.0f, -45.0f, -350.0f},
        {-15.0f, -45.0f, -250.0f},
        {5.0f, -45.0f, -180.0f},
        {25.0f, -45.0f, -100.0f},
        {-30.0f, -45.0f, -50.0f},
        {15.0f, -45.0f, 10.0f},
        {-15.64f, -1.0f, -26.06f},
        {16.06f, -1.0f, -23.28f}
    };

    glm::vec3 randomBubblePosition(std::mt19937& rng)
    {
        std::uniform_real_distribution<float> chance(0.0f, 1.0f);
        std::uniform_real_distribution<float> xDist(-38.0f, 38.0f);
        std::uniform_real_distribution<float> zDist(-430.0f, 35.0f);
        std::uniform_real_distribution<float> yDist(-48.0f, -8.0f);
        std::uniform_real_distribution<float> offsetDist(-3.0f, 3.0f);

        if (chance(rng) < 0.95f)
        {
            std::uniform_int_distribution<int> sourceDist(
                0,
                static_cast<int>(bubbleSources.size()) - 1
            );

            glm::vec3 source = bubbleSources[sourceDist(rng)];

            return glm::vec3(
                source.x + offsetDist(rng),
                yDist(rng),
                source.z + offsetDist(rng)
            );
        }

        return glm::vec3(
            xDist(rng),
            yDist(rng),
            zDist(rng)
        );
    }
}

Bubbles::Bubbles()
{
    bubbleModel = createSphere();
    elapsedTime = 0.0f;
    generate();
}

std::unique_ptr<TexturedModel> Bubbles::createSphere()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    constexpr int rings = 12;
    constexpr int segments = 16;

    auto addTriangle = [&](
        const glm::vec3& a,
        const glm::vec3& b,
        const glm::vec3& c,
        const glm::vec2& ua,
        const glm::vec2& ub,
        const glm::vec2& uc
    )
    {
        positions.push_back(a);
        positions.push_back(b);
        positions.push_back(c);

        normals.push_back(glm::normalize(a));
        normals.push_back(glm::normalize(b));
        normals.push_back(glm::normalize(c));

        uvs.push_back(ua);
        uvs.push_back(ub);
        uvs.push_back(uc);
    };

    for (int ring = 0; ring < rings; ++ring)
    {
        float theta0 = PI * ring / rings;
        float theta1 = PI * (ring + 1) / rings;

        for (int segment = 0; segment < segments; ++segment)
        {
            float phi0 = 2.0f * PI * segment / segments;
            float phi1 = 2.0f * PI * (segment + 1) / segments;

            auto point = [](float theta, float phi)
            {
                return glm::vec3(
                    std::sin(theta) * std::cos(phi),
                    std::cos(theta),
                    std::sin(theta) * std::sin(phi)
                );
            };

            glm::vec3 a = point(theta0, phi0);
            glm::vec3 b = point(theta0, phi1);
            glm::vec3 c = point(theta1, phi0);
            glm::vec3 d = point(theta1, phi1);

            float u0 = static_cast<float>(segment) / segments;
            float u1 = static_cast<float>(segment + 1) / segments;

            float v0 = static_cast<float>(ring) / rings;
            float v1 = static_cast<float>(ring + 1) / rings;

            addTriangle(
                a, c, b,
                {u0, v0}, {u0, v1}, {u1, v0}
            );

            addTriangle(
                b, c, d,
                {u1, v0}, {u0, v1}, {u1, v1}
            );
        }
    }

    return std::make_unique<TexturedModel>(
        std::move(positions),
        std::move(uvs),
        std::move(normals)
    );
}

void Bubbles::generate()
{
    std::mt19937 rng(5000);

    std::uniform_real_distribution<float> radiusDist(0.08f, 0.8f);
    std::uniform_real_distribution<float> speedDist(1.5f, 4.0f);
    std::uniform_real_distribution<float> phaseDist(0.0f, 2.0f * PI);
    std::uniform_real_distribution<float> driftDist(0.3f, 1.0f);

    for (int i = 0; i < 600; ++i)
    {
        Bubble bubble;

        bubble.position = randomBubblePosition(rng);

        bubble.radius = radiusDist(rng);
        bubble.speed = speedDist(rng);
        bubble.phase = phaseDist(rng);
        bubble.drift = driftDist(rng);
        bubble.initialY = bubble.position.y;

        bubbles.push_back(bubble);
    }
}

void Bubbles::update(float deltaTime)
{
    elapsedTime += deltaTime;

    static std::mt19937 rng(5001);

    for (auto& bubble : bubbles)
    {
        bubble.position.y += bubble.speed * deltaTime;

        bubble.position.x +=
            std::sin(elapsedTime * 1.3f + bubble.phase)
            * bubble.drift * deltaTime;

        bubble.position.z +=
            std::cos(elapsedTime * 0.8f + bubble.phase)
            * bubble.drift * 0.35f * deltaTime;

        if (bubble.position.y > 18.0f)
        {
            bubble.position = randomBubblePosition(rng);
            bubble.initialY = bubble.position.y;
        }

        bubble.position.x = glm::clamp(
            bubble.position.x,
            -45.0f,
            45.0f
        );
    }
}

void Bubbles::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!bubbleModel)
        return;

    glUseProgram(shaderProgram);

    auto uniform1i = [&](const char* name, int value)
    {
        glUniform1i(glGetUniformLocation(shaderProgram, name), value);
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

    uniform1i("useObjectColor", GL_TRUE);
    uniform1i("useWhiteColor", GL_FALSE);
    uniform1i("useCliffTint", GL_FALSE);
    uniform1i("useEmission", GL_FALSE);
    uniform1i("useSeaweedSway", GL_FALSE);
    uniform1i("useUnlitTexture", GL_FALSE);
    uniform1i("useAlphaCutout", GL_FALSE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDepthMask(GL_FALSE);

    GLint objectColorLocation =
        glGetUniformLocation(shaderProgram, "objectColor");

    GLint modelLocation =
        glGetUniformLocation(shaderProgram, "model");

    for (const auto& bubble : bubbles)
    {
        float fadeIn = glm::clamp(
            (bubble.position.y - bubble.initialY) / 8.0f,
            0.0f,
            1.0f
        );

        float fadeOut = glm::clamp(
            (18.0f - bubble.position.y) / 8.0f,
            1.0f,
            1.0f
        );

        float alpha = 0.38f * fadeIn * fadeOut;

        glUniform4f(
            objectColorLocation,
            0.55f,
            0.90f,
            1.0f,
            alpha
        );

        glm::mat4 model = glm::translate(
            glm::mat4(1.0f),
            bubble.position
        );

        float pulse =
            1.0f + 0.08f * std::sin(
                elapsedTime * 2.0f + bubble.phase
            );

        model = glm::scale(
            model,
            glm::vec3(bubble.radius * pulse)
        );

        glUniformMatrix4fv(
            modelLocation,
            1,
            GL_FALSE,
            &model[0][0]
        );

        bubbleModel->draw();
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    uniform1i("useObjectColor", GL_FALSE);
}

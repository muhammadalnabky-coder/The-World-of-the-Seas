
#include "Currents.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <random>
#include <vector>
#include <algorithm>
#include <utility>

namespace
{
    constexpr float PI = 3.14159265f;

    void addVertex(
        std::vector<glm::vec3>& positions,
        std::vector<glm::vec2>& uvs,
        std::vector<glm::vec3>& normals,
        const glm::vec3& position,
        const glm::vec2& uv,
        const glm::vec3& normal
    )
    {
        positions.push_back(position);
        uvs.push_back(uv);
        normals.push_back(normal);
    }

    std::unique_ptr<TexturedModel> makeSphere()
    {
        std::vector<glm::vec3> positions;
        std::vector<glm::vec3> normals;
        std::vector<glm::vec2> uvs;

        constexpr int rings = 10;
        constexpr int segments = 12;

        for (int y = 0; y < rings; ++y)
        {
            float t0 = PI * y / rings;
            float t1 = PI * (y + 1) / rings;

            for (int x = 0; x < segments; ++x)
            {
                float a0 = 2.0f * PI * x / segments;
                float a1 = 2.0f * PI * (x + 1) / segments;

                auto point = [](float t, float a)
                {
                    return glm::vec3(
                        std::sin(t) * std::cos(a),
                        std::cos(t),
                        std::sin(t) * std::sin(a)
                    );
                };

                glm::vec3 a = point(t0, a0);
                glm::vec3 b = point(t0, a1);
                glm::vec3 c = point(t1, a0);
                glm::vec3 d = point(t1, a1);

                auto addTriangle =
                    [&](const glm::vec3& p1,
                        const glm::vec3& p2,
                        const glm::vec3& p3,
                        const glm::vec2& uv1,
                        const glm::vec2& uv2,
                        const glm::vec2& uv3)
                {
                    positions.push_back(p1);
                    positions.push_back(p2);
                    positions.push_back(p3);

                    normals.push_back(glm::normalize(p1));
                    normals.push_back(glm::normalize(p2));
                    normals.push_back(glm::normalize(p3));

                    uvs.push_back(uv1);
                    uvs.push_back(uv2);
                    uvs.push_back(uv3);
                };

                float u0 = static_cast<float>(x) / segments;
                float u1 = static_cast<float>(x + 1) / segments;

                float v0 = static_cast<float>(y) / rings;
                float v1 = static_cast<float>(y + 1) / rings;

                addTriangle(
                    a, c, b,
                    {u0, v0},
                    {u0, v1},
                    {u1, v0}
                );

                addTriangle(
                    b, c, d,
                    {u1, v0},
                    {u0, v1},
                    {u1, v1}
                );
            }
        }

        return std::make_unique<TexturedModel>(
            std::move(positions),
            std::move(uvs),
            std::move(normals)
        );
    }
}

Currents::Currents()
{
    generate();

    particleModel = makeSphere();

    std::mt19937 rng(2026);

    std::uniform_real_distribution<float> pathDist(
        0.0f, 1.0f
    );

    std::uniform_real_distribution<float> speedDist(
        0.12f, 0.30f
    );

    std::uniform_real_distribution<float> offsetDist(
        -1.5f, 1.5f
    );

    std::uniform_real_distribution<float> phaseDist(
        0.0f, 2.0f * PI
    );

    std::uniform_real_distribution<float> sizeDist(
        0.055f, 0.13f
    );

    for (int i = 0; i < 130; ++i)
    {
        particles.push_back({
            pathDist(rng),
            speedDist(rng),
            offsetDist(rng),
            phaseDist(rng),
            sizeDist(rng)
        });
    }
}

void Currents::generate()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::vec2> uvs;

    constexpr int STREAM_COUNT = 5;
    constexpr int SEGMENTS = 90;

    constexpr float HALF_WIDTH = 0.58f;

    for (int stream = 0; stream < STREAM_COUNT; ++stream)
    {
        float baseZ = -65.0f - stream * 65.0f;

        float baseX =
            (stream % 2 == 0) ? -5.0f : 5.0f;

        auto center = [&](float t)
        {
            return glm::vec3(
                baseX +
                    2.0f *
                    std::sin(t * PI * 2.0f + stream),

                -25.0f +
                    2.5f *
                    std::sin(t * PI * 3.0f),

                baseZ - t * 48.0f
            );
        };

        for (int i = 0; i < SEGMENTS; ++i)
        {
            float t0 =
                static_cast<float>(i) / SEGMENTS;

            float t1 =
                static_cast<float>(i + 1) / SEGMENTS;

            glm::vec3 a = center(t0);
            glm::vec3 b = center(t1);

            glm::vec3 tangent =
                glm::normalize(b - a);

            glm::vec3 up(0.0f, 1.0f, 0.0f);

            glm::vec3 side =
                glm::cross(tangent, up);

            if (glm::length(side) < 0.001f)
                side = glm::vec3(1.0f, 0.0f, 0.0f);
            else
                side = glm::normalize(side);

            side *= HALF_WIDTH;

            glm::vec3 aLeft = a - side;
            glm::vec3 aRight = a + side;

            glm::vec3 bLeft = b - side;
            glm::vec3 bRight = b + side;

            glm::vec3 normal =
                glm::normalize(
                    glm::cross(tangent, side)
                );

            if (normal.y < 0.0f)
                normal = -normal;

            addVertex(
                positions, uvs, normals,
                aLeft, {0.0f, t0}, normal
            );

            addVertex(
                positions, uvs, normals,
                aRight, {1.0f, t0}, normal
            );

            addVertex(
                positions, uvs, normals,
                bLeft, {0.0f, t1}, normal
            );

            addVertex(
                positions, uvs, normals,
                bLeft, {0.0f, t1}, normal
            );

            addVertex(
                positions, uvs, normals,
                aRight, {1.0f, t0}, normal
            );

            addVertex(
                positions, uvs, normals,
                bRight, {1.0f, t1}, normal
            );
        }
    }

    ribbonModel = std::make_unique<TexturedModel>(
        std::move(positions),
        std::move(uvs),
        std::move(normals)
    );
}

glm::vec3 Currents::getCurrentPosition(
    float path,
    float offset
) const
{
    int streamIndex = static_cast<int>(
        std::floor(
            (offset + 1.5f) / 3.0f * 5.0f
        )
    );

    streamIndex = std::clamp(
        streamIndex,
        0,
        4
    );

    float stream =
        static_cast<float>(streamIndex);

    float baseZ =
        -65.0f - stream * 65.0f;

    float baseX =
        (streamIndex % 2 == 0) ? -5.0f : 5.0f;

    float t = path;

    return glm::vec3(
        baseX
            + 2.0f *
            std::sin(t * PI * 2.0f + stream)
            + offset * 0.25f,

        -25.0f
            + 2.5f *
            std::sin(t * PI * 3.0f)
            + 0.5f *
            std::sin(time + offset),

        baseZ - t * 48.0f
    );
}

void Currents::update(float deltaTime)
{
    time += deltaTime;

    for (auto& particle : particles)
    {
        particle.path +=
            particle.speed * deltaTime;

        if (particle.path > 1.0f)
            particle.path -= 1.0f;

        particle.phase += deltaTime * 2.0f;
    }
}

void Currents::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!ribbonModel || !particleModel)
        return;

    glUseProgram(shaderProgram);

    auto uniform1i = [&](const char* name, int value)
    {
        glUniform1i(
            glGetUniformLocation(shaderProgram, name),
            value
        );
    };

    auto uniform4 = [&](const char* name,
                        const glm::vec4& value)
    {
        glUniform4fv(
            glGetUniformLocation(shaderProgram, name),
            1,
            &value[0]
        );
    };

    auto uniform1f = [&](const char* name, float value)
    {
        glUniform1f(
            glGetUniformLocation(shaderProgram, name),
            value
        );
    };

    glm::mat4 identity(1.0f);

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

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"),
        1,
        GL_FALSE,
        &identity[0][0]
    );

    uniform1i("useSeaweedSway", GL_FALSE);
    uniform1i("useCliffTint", GL_FALSE);
    uniform1i("useUnlitTexture", GL_FALSE);
    uniform1i("useAlphaCutout", GL_FALSE);
    uniform1i("useWhiteColor", GL_FALSE);
    uniform1i("useObjectColor", GL_TRUE);
    uniform1i("useEmission", GL_TRUE);

    uniform1f("emissionStrength", 0.65f);

    uniform4(
        "emissionColor",
        glm::vec4(
            0.10f,
            0.75f,
            1.0f,
            1.0f
        )
    );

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

    // Draw the current ribbons.
    uniform4(
        "objectColor",
        glm::vec4(
            0.05f,
            0.65f,
            1.0f,
            0.82f
        )
    );

    ribbonModel->draw();

    // Draw the moving luminous particles.
    for (const auto& particle : particles)
    {
        glm::vec3 position =
            getCurrentPosition(
                particle.path,
                particle.offset
            );

        float pulse =
            0.85f +
            0.15f * std::sin(particle.phase);

        glm::mat4 model =
            glm::translate(
                glm::mat4(1.0f),
                position
            );

        model = glm::scale(
            model,
            glm::vec3(
                particle.size * pulse
            )
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "model"),
            1,
            GL_FALSE,
            &model[0][0]
        );

        uniform4(
            "objectColor",
            glm::vec4(
                0.45f,
                0.92f,
                1.0f,
                1.0f
            )
        );

        particleModel->draw();
    }

    glDepthMask(oldDepthMask);

    if (wasCullEnabled)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);

    if (wasBlendEnabled)
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND);

    uniform1i("useObjectColor", GL_FALSE);
    uniform1i("useEmission", GL_FALSE);
}

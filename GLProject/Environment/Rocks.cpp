
#include "Rocks.h"

#include <vector>
#include <cmath>
#include <utility>
#include <iostream>
#include <memory>

#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

// Same terrain height formula used by Terrain.cpp
static float getRockGroundHeight(float x, float z)
{
    return
        0.8f * std::sin(0.12f * x) *
        std::cos(0.12f * z)
        +
        0.3f * std::sin(0.25f * z);
}


// Load rock texture
bool Rocks::loadRockTexture(const char* path)
{
    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(
        path,
        &width,
        &height,
        &channels,
        STBI_rgb_alpha
    );

    // Restore the skybox image loading setting.
    stbi_set_flip_vertically_on_load(false);

    if (!data)
    {
        std::cerr
            << "Failed to load rock texture: "
            << path << "\n"
            << "Reason: "
            << stbi_failure_reason() << "\n";

        return false;
    }

    glGenTextures(1, &rockTexture);

    glBindTexture(GL_TEXTURE_2D, rockTexture);

    GLint previousAlignment = 4;
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousAlignment);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        width,
        height,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        data
    );

    glGenerateMipmap(GL_TEXTURE_2D);

    glPixelStorei(GL_UNPACK_ALIGNMENT, previousAlignment);

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR_MIPMAP_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    stbi_image_free(data);

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout
        << "Rock texture loaded successfully: "
        << path << "\n";

    return true;
}


// Generate rocks
void Rocks::generateRocks()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;


    // Add triangle with flat normal and suitable UV projection.
    auto addTriangle = [&](
        glm::vec3 a,
        glm::vec3 b,
        glm::vec3 c,
        const glm::vec3& center)
    {
        glm::vec3 normal =
            glm::cross(b - a, c - a);

        if (glm::length(normal) < 0.0001f)
            return;

        normal = glm::normalize(normal);

        glm::vec3 triangleCenter = (a + b + c) / 3.0f;

        // Make normal point outward.
        if (glm::dot(normal, triangleCenter - center) < 0.0f)
        {
            std::swap(b, c);
            normal = -normal;
        }

        // Choose UV projection according to triangle orientation.
        glm::vec2 uvA;
        glm::vec2 uvB;
        glm::vec2 uvC;

        if (std::abs(normal.y) >= std::abs(normal.x) &&
            std::abs(normal.y) >= std::abs(normal.z))
        {
            // Top / bottom faces: use X and Z.
            uvA = glm::vec2(a.x, a.z) * 0.5f;
            uvB = glm::vec2(b.x, b.z) * 0.5f;
            uvC = glm::vec2(c.x, c.z) * 0.5f;
        }
        else if (std::abs(normal.x) >= std::abs(normal.z))
        {
            // Side faces: use Z and Y.
            uvA = glm::vec2(a.z, a.y) * 0.5f;
            uvB = glm::vec2(b.z, b.y) * 0.5f;
            uvC = glm::vec2(c.z, c.y) * 0.5f;
        }
        else
        {
            // Other side faces: use X and Y.
            uvA = glm::vec2(a.x, a.y) * 0.5f;
            uvB = glm::vec2(b.x, b.y) * 0.5f;
            uvC = glm::vec2(c.x, c.y) * 0.5f;
        }

        positions.push_back(a);
        positions.push_back(b);
        positions.push_back(c);

        uvs.push_back(uvA);
        uvs.push_back(uvB);
        uvs.push_back(uvC);

        // Flat shading.
        normals.push_back(normal);
        normals.push_back(normal);
        normals.push_back(normal);
    };


    // Create one irregular rock.
    auto addRock = [&](
        float cx,
        float cz,
        float radius,
        float height,
        float seed)
    {
        const int SEGMENTS = 8;

        float groundY =
            getRockGroundHeight(cx, cz) - 0.12f;

        glm::vec3 center(
            cx,
            groundY + height * 0.45f,
            cz
        );

        glm::vec3 bottomCenter(
            cx,
            groundY,
            cz
        );

        glm::vec3 topCenter(
            cx + 0.08f * radius,
            groundY + height,
            cz - 0.05f * radius
        );

        std::vector<glm::vec3> lowerRing;
        std::vector<glm::vec3> upperRing;

        for (int i = 0; i < SEGMENTS; i++)
        {
            float angle =
                2.0f * 3.14159265f * i / SEGMENTS;

            float variation =
                1.0f + 0.16f *
                std::sin(i * 2.7f + seed);

            float lowerRadius =
                radius * 0.85f * variation;

            float upperRadius =
                radius * (
                    0.58f +
                    0.12f * std::cos(i * 2.1f + seed)
                );

            float lowerY =
                groundY + height * 0.12f;

            float upperY =
                groundY + height *
                (
                    0.58f +
                    0.08f * std::sin(i * 1.8f + seed)
                );

            lowerRing.push_back(glm::vec3(
                cx + std::cos(angle) * lowerRadius,
                lowerY,
                cz + std::sin(angle) * lowerRadius
            ));

            upperRing.push_back(glm::vec3(
                cx + std::cos(angle) * upperRadius,
                upperY,
                cz + std::sin(angle) * upperRadius
            ));
        }


        // Connect rock surfaces.
        for (int i = 0; i < SEGMENTS; i++)
        {
            int next = (i + 1) % SEGMENTS;

            // Bottom surface.
            addTriangle(
                bottomCenter,
                lowerRing[next],
                lowerRing[i],
                center
            );

            // First side triangle.
            addTriangle(
                lowerRing[i],
                lowerRing[next],
                upperRing[i],
                center
            );

            // Second side triangle.
            addTriangle(
                lowerRing[next],
                upperRing[next],
                upperRing[i],
                center
            );

            // Top surface.
            addTriangle(
                upperRing[i],
                upperRing[next],
                topCenter,
                center
            );
        }
    };


    // Small rocks.
    addRock(-12.0f, -5.0f, 1.0f, 1.2f, 1.0f);
    addRock(-7.0f, -12.0f, 0.8f, 0.9f, 2.0f);
    addRock(9.0f, -8.0f, 1.1f, 1.3f, 3.0f);
    addRock(14.0f, -17.0f, 0.9f, 1.0f, 4.0f);
    addRock(-16.0f, -20.0f, 1.3f, 1.6f, 5.0f);

    // Medium rocks.
    addRock(-9.0f, -27.0f, 2.0f, 2.6f, 6.0f);
    addRock(-3.0f, -29.0f, 1.6f, 2.0f, 7.0f);
    addRock(5.0f, -28.0f, 2.1f, 2.8f, 8.0f);
    addRock(12.0f, -26.0f, 1.8f, 2.3f, 9.0f);

    // Large rocks near the future cliff.
    addRock(-17.0f, -32.0f, 3.0f, 3.5f, 10.0f);
    addRock(-11.0f, -34.0f, 2.5f, 3.0f, 11.0f);
    addRock(0.0f, -33.0f, 3.2f, 4.0f, 12.0f);
    addRock(10.0f, -34.0f, 2.8f, 3.4f, 13.0f);
    addRock(18.0f, -32.0f, 3.0f, 3.8f, 14.0f);


    // Create one combined mesh for all rocks.
    rockModel = std::make_unique<TexturedModel>(
        std::move(positions),
        std::move(uvs),
        std::move(normals)
    );
}


// Constructor
Rocks::Rocks()
{
    generateRocks();

    loadRockTexture("Textures/rock.jpg");
}


// Destructor
Rocks::~Rocks()
{
    if (rockTexture != 0)
    {
        glDeleteTextures(1, &rockTexture);
        rockTexture = 0;
    }
}


// Draw all rocks
void Rocks::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!rockModel || shaderProgram == 0)
        return;

    glUseProgram(shaderProgram);

    glm::mat4 model = glm::mat4(1.0f);

    GLint modelLoc =
        glGetUniformLocation(shaderProgram, "model");

    GLint viewLoc =
        glGetUniformLocation(shaderProgram, "view");

    GLint projectionLoc =
        glGetUniformLocation(shaderProgram, "perspective");

    GLint cameraLoc =
        glGetUniformLocation(shaderProgram, "cameraPos");

    GLint textureLoc =
        glGetUniformLocation(shaderProgram, "tex");

    GLint useColorLoc =
        glGetUniformLocation(shaderProgram, "useObjectColor");

    GLint useTextureLoc =
        glGetUniformLocation(shaderProgram, "useUnlitTexture");


    glUniformMatrix4fv(
        modelLoc,
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    glUniformMatrix4fv(
        viewLoc,
        1,
        GL_FALSE,
        glm::value_ptr(view)
    );

    glUniformMatrix4fv(
        projectionLoc,
        1,
        GL_FALSE,
        glm::value_ptr(projection)
    );

    glUniform3fv(
        cameraLoc,
        1,
        glm::value_ptr(cameraPosition)
    );


    if (rockTexture != 0)
    {
        // Use real rock texture.
        glUniform1i(useColorLoc, GL_FALSE);
        glUniform1i(useTextureLoc, GL_TRUE);

        glActiveTexture(GL_TEXTURE0);

        glBindTexture(
            GL_TEXTURE_2D,
            rockTexture
        );

        glUniform1i(textureLoc, 0);
    }
    else
    {
        // Fallback color if texture loading fails.
        glUniform1i(useColorLoc, GL_TRUE);
        glUniform1i(useTextureLoc, GL_FALSE);

        GLint colorLoc =
            glGetUniformLocation(shaderProgram, "objectColor");

        glUniform4f(
            colorLoc,
            0.20f,
            0.27f,
            0.32f,
            1.0f
        );
    }


    rockModel->draw();

    glBindTexture(GL_TEXTURE_2D, 0);
}

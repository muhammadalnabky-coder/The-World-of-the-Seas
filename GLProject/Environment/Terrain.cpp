
#include "Terrain.h"

#include <vector>
#include <cmath>
#include <iostream>
#include <memory>
#include <utility>

#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Calculate terrain height
static float getTerrainHeight(float x, float z)
{
    return
        0.8f * std::sin(0.12f * x) *
        std::cos(0.12f * z)
        +
        0.3f * std::sin(0.25f * z);
}

// Calculate terrain normal
static glm::vec3 getTerrainNormal(float x, float z)
{
    float dx =
        0.096f * std::cos(0.12f * x) *
        std::cos(0.12f * z);

    float dz =
        -0.096f * std::sin(0.12f * x) *
        std::sin(0.12f * z)
        +
        0.075f * std::cos(0.25f * z);

    return glm::normalize(glm::vec3(-dx, 1.0f, -dz));
}

// Constructor
Terrain::Terrain()
{
    generateMesh();
    generateAbyssFloor();

    loadSandTexture("Textures/Terrain/sand.png");
}

// Destructor
Terrain::~Terrain()
{
    if (sandTexture != 0)
        glDeleteTextures(1, &sandTexture);
}

// Load sand texture
bool Terrain::loadSandTexture(const char* path)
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

    stbi_set_flip_vertically_on_load(false);

    if (!data)
    {
        std::cerr
            << "Failed to load sand texture: "
            << path << "\n"
            << "Reason: "
            << stbi_failure_reason() << "\n";

        return false;
    }

    glGenTextures(1, &sandTexture);
    glBindTexture(GL_TEXTURE_2D, sandTexture);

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
        << "Sand texture loaded successfully: "
        << path << "\n";

    return true;
}

// Generate normal terrain mesh
void Terrain::generateMesh()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    const int GRID_SIZE = 101;
    const float HALF_SIZE = 50.0f;
    const float STEP = 1.0f;

    const int cells = GRID_SIZE - 1;

    positions.reserve(cells * cells * 6);
    uvs.reserve(cells * cells * 6);
    normals.reserve(cells * cells * 6);

    auto addVertex = [&](float x, float z)
    {
        float y = getTerrainHeight(x, z);

        positions.push_back(glm::vec3(x, y, z));

        uvs.push_back(glm::vec2(
            (x + HALF_SIZE) / 10.0f,
            (z + HALF_SIZE) / 10.0f
        ));

        normals.push_back(getTerrainNormal(x, z));
    };

    for (int z = 0; z < GRID_SIZE - 1; z++)
    {
        for (int x = 0; x < GRID_SIZE - 1; x++)
        {
            float x0 = -HALF_SIZE + x * STEP;
            float z0 = -HALF_SIZE + z * STEP;

            float x1 = x0 + STEP;
            float z1 = z0 + STEP;

            const float CLIFF_EDGE_Z = -35.0f;
            const float CLIFF_OVERLAP = 0.8f;

            if (z0 < CLIFF_EDGE_Z - CLIFF_OVERLAP)
                continue;

            // Triangle 1
            addVertex(x0, z0);
            addVertex(x0, z1);
            addVertex(x1, z0);

            // Triangle 2
            addVertex(x1, z0);
            addVertex(x0, z1);
            addVertex(x1, z1);
        }
    }

    terrainModel = std::make_unique<TexturedModel>(
        std::move(positions),
        std::move(uvs),
        std::move(normals)
    );
}

// Generate abyss floor
void Terrain::generateAbyssFloor()
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec2> uvs;
    std::vector<glm::vec3> normals;

    const int columns = 220;
    const int rows = 24;

    const float startZ = -35.0f;
    const float endZ = -450.0f;

    const float margin = 0.15f;

    // Calculate the same irregular wall boundary used by Cliff.cpp.
    auto getWallX = [](int side, float t, float z)
    {
        const float sideSign =
            (side == 0) ? -1.0f : 1.0f;

        const float width = getAbyssWidth(t);

        const float roughness =
            std::sin(3.14159265f * t);

        const float noise =
            roughness *
            (
                1.25f * std::sin(z * 0.105f + side * 1.7f)
                + 0.55f * std::sin(z * 0.27f + side * 2.4f)
                + 0.30f * std::sin(z * 0.51f + side)
            );

        return sideSign * width + noise;
    };

    // Calculate the normal of the wavy abyss floor.
    auto getFloorNormal = [](float x, float z)
    {
        const float dx =
            0.0288f *
            std::cos(x * 0.16f) *
            std::cos(z * 0.09f);

        const float dz =
            -0.0162f *
            std::sin(x * 0.16f) *
            std::sin(z * 0.09f)
            +
            0.0184f * std::cos(z * 0.23f);

        return glm::normalize(
            glm::vec3(-dx, 1.0f, -dz)
        );
    };

    // Add one vertex to the mesh.
    auto addVertex = [&](float x, float z)
    {
        const float y = getAbyssFloorHeight(x, z);

        positions.emplace_back(x, y, z);

        uvs.emplace_back(
            x * 0.15f,
            z * 0.08f
        );

        normals.push_back(getFloorNormal(x, z));
    };

    // Generate the floor grid.
    for (int i = 0; i < columns; i++)
    {
        const float t0 =
            static_cast<float>(i) / columns;

        const float t1 =
            static_cast<float>(i + 1) / columns;

        const float z0 =
            startZ + (endZ - startZ) * t0;

        const float z1 =
            startZ + (endZ - startZ) * t1;

        const float left0 =
            getWallX(0, t0, z0) + margin;

        const float right0 =
            getWallX(1, t0, z0) - margin;

        const float left1 =
            getWallX(0, t1, z1) + margin;

        const float right1 =
            getWallX(1, t1, z1) - margin;

        for (int j = 0; j < rows; j++)
        {
            const float s0 =
                static_cast<float>(j) / rows;

            const float s1 =
                static_cast<float>(j + 1) / rows;

            // Four corners of the current floor quad.
            const float x00 =
                left0 + (right0 - left0) * s0;

            const float x01 =
                left0 + (right0 - left0) * s1;

            const float x10 =
                left1 + (right1 - left1) * s0;

            const float x11 =
                left1 + (right1 - left1) * s1;

            // First triangle.
            // All vertices are ordered to face upward.
            addVertex(x00, z0);
            addVertex(x01, z0);
            addVertex(x10, z1);

            // Second triangle.
            // This completes the same rectangular quad.
            addVertex(x01, z0);
            addVertex(x11, z1);
            addVertex(x10, z1);
        }
    }

    abyssFloorModel = std::make_unique<TexturedModel>(
        std::move(positions),
        std::move(uvs),
        std::move(normals)
    );
}

// Draw terrain and abyss floor
void Terrain::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (shaderProgram == 0 || sandTexture == 0)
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

    glUniform1i(useColorLoc, GL_FALSE);
    glUniform1i(useTextureLoc, GL_TRUE);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sandTexture);

    glUniform1i(textureLoc, 0);

    // Draw normal terrain only once.
    if (terrainModel)
    {
        terrainModel->draw();
    }

    // Draw the complete independent abyss floor.
    if (abyssFloorModel)
    {
        glUniformMatrix4fv(
            modelLoc,
            1,
            GL_FALSE,
            glm::value_ptr(model)
        );

        abyssFloorModel->draw();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
}

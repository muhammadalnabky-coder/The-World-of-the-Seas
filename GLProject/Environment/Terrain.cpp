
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

    loadSandTexture("Textures/Terrain/sand1.jpg");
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

    // Flip the image vertically for terrain UV coordinates.
    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(
        path,
        &width,
        &height,
        &channels,
        STBI_rgb_alpha
    );

    // Restore the setting used by the skybox.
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

// Generate terrain mesh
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

            // Extend the sand slightly into the cliff edge.
            if (z0 < CLIFF_EDGE_Z - CLIFF_OVERLAP)
                continue;

            // Triangle 1: A, C, B
            addVertex(x0, z0);
            addVertex(x0, z1);
            addVertex(x1, z0);

            // Triangle 2: B, C, D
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

// Draw terrain
void Terrain::draw(
    GLuint shaderProgram,
    const glm::mat4& view,
    const glm::mat4& projection,
    const glm::vec3& cameraPosition
)
{
    if (!terrainModel || shaderProgram == 0 || sandTexture == 0)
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

    // Use the sand texture instead of object color.
    glUniform1i(useColorLoc, GL_FALSE);
    glUniform1i(useTextureLoc, GL_TRUE);

    // Bind sand texture to texture unit 0.
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sandTexture);

    glUniform1i(textureLoc, 0);
    
    terrainModel->draw();

    // Draw the same terrain again as the abyss floor.
    glm::mat4 abyssModel = glm::translate(
        glm::mat4(1.0f),
        glm::vec3(0.0f, -32.0f, -40.5f)
    );

    // Flip it along Z and reduce its vertical variation.
    abyssModel = glm::scale(
        abyssModel,
        glm::vec3(1.0f, 0.20f, -1.0f)
    );

    // Update the model matrix.
    glUniformMatrix4fv(
        modelLoc,
        1,
        GL_FALSE,
        glm::value_ptr(abyssModel)
    );

    // Negative Z scale reverses triangle winding.
    GLint previousFrontFace;
    glGetIntegerv(GL_FRONT_FACE, &previousFrontFace);

    glFrontFace(GL_CW);

    terrainModel->draw();

    // Restore the previous winding mode.
    glFrontFace(previousFrontFace);

    glBindTexture(GL_TEXTURE_2D, 0);
}

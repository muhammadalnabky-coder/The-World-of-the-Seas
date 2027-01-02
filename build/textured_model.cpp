
#include "textured_model.h"

#include <iostream>
#include <utility>


// --------------------------------------------------
// Constructor
// --------------------------------------------------

TexturedModel::TexturedModel(
    vector<vec3> positions,
    vector<vec2> uvs,
    vector<vec3> normals
)
{
    // All attributes must contain the same number of vertices.
    if (positions.empty() ||
        positions.size() != uvs.size() ||
        positions.size() != normals.size())
    {
        cerr << "Invalid TexturedModel data!" << endl;
        return;
    }

    verticesCount = static_cast<GLsizei>(positions.size());

    vector<float> vertices;

    vertices.reserve(
        positions.size() * 3 +
        uvs.size() * 2 +
        normals.size() * 3
    );

    // Positions
    for (const auto& position : positions)
    {
        vertices.push_back(position.x);
        vertices.push_back(position.y);
        vertices.push_back(position.z);
    }

    // Texture coordinates
    for (const auto& uv : uvs)
    {
        vertices.push_back(uv.x);
        vertices.push_back(uv.y);
    }

    // Normals
    for (const auto& normal : normals)
    {
        vertices.push_back(normal.x);
        vertices.push_back(normal.y);
        vertices.push_back(normal.z);
    }

    // Create VAO
    glGenVertexArrays(1, &VAO);

    if (VAO == 0)
    {
        cerr << "Failed to create TexturedModel VAO!" << endl;
        verticesCount = 0;
        return;
    }

    glBindVertexArray(VAO);

    // Create VBO
    glGenBuffers(1, &VBO);

    if (VBO == 0)
    {
        cerr << "Failed to create TexturedModel VBO!" << endl;

        glDeleteVertexArrays(1, &VAO);

        VAO = 0;
        verticesCount = 0;

        glBindVertexArray(0);
        return;
    }

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Upload all vertex data.
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(
            vertices.size() * sizeof(float)
        ),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // Position attribute: location 0
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        0,
        (void*)0
    );

    glEnableVertexAttribArray(0);

    // UV attribute: location 1
    size_t uvOffset =
        positions.size() * 3 * sizeof(float);

    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        0,
        (void*)uvOffset
    );

    glEnableVertexAttribArray(1);

    // Normal attribute: location 2
    size_t normalOffset =
        positions.size() * 3 * sizeof(float) +
        uvs.size() * 2 * sizeof(float);

    glVertexAttribPointer(
        2,
        3,
        GL_FLOAT,
        GL_FALSE,
        0,
        (void*)normalOffset
    );

    glEnableVertexAttribArray(2);

    // Unbind.
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}


// --------------------------------------------------
// Destructor
// --------------------------------------------------

TexturedModel::~TexturedModel()
{
    if (VBO != 0)
    {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }

    if (VAO != 0)
    {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }
}


// --------------------------------------------------
// Move constructor
// --------------------------------------------------

TexturedModel::TexturedModel(TexturedModel&& other) noexcept
{
    VAO = other.VAO;
    VBO = other.VBO;
    verticesCount = other.verticesCount;

    other.VAO = 0;
    other.VBO = 0;
    other.verticesCount = 0;
}


// --------------------------------------------------
// Move assignment
// --------------------------------------------------

TexturedModel& TexturedModel::operator=(TexturedModel&& other) noexcept
{
    if (this != &other)
    {
        // Release current resources.
        if (VBO != 0)
        {
            glDeleteBuffers(1, &VBO);
        }

        if (VAO != 0)
        {
            glDeleteVertexArrays(1, &VAO);
        }

        // Take ownership of the other resources.
        VAO = other.VAO;
        VBO = other.VBO;
        verticesCount = other.verticesCount;

        // Clear the other object.
        other.VAO = 0;
        other.VBO = 0;
        other.verticesCount = 0;
    }

    return *this;
}


// --------------------------------------------------
// Draw
// --------------------------------------------------

void TexturedModel::draw()
{
    if (VAO == 0 || verticesCount == 0)
    {
        return;
    }

    glBindVertexArray(VAO);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        verticesCount
    );
}

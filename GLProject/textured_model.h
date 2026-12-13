
#pragma once

#include <glm/glm.hpp>
#include <vector>
#include <utility>

#include "libs/glad_loader_docs.h"

using namespace glm;
using namespace std;

class TexturedModel
{
public:
    TexturedModel(
        vector<vec3> positions,
        vector<vec2> uvs,
        vector<vec3> normals
    );

    ~TexturedModel();

    // Prevent copying OpenGL resources.
    TexturedModel(const TexturedModel&) = delete;
    TexturedModel& operator=(const TexturedModel&) = delete;

    // Allow safe movement of OpenGL resources.
    TexturedModel(TexturedModel&& other) noexcept;
    TexturedModel& operator=(TexturedModel&& other) noexcept;

    void draw();

private:
    GLuint VAO = 0;
    GLuint VBO = 0;

    GLsizei verticesCount = 0;
};

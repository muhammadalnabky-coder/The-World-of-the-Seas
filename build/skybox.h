#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

class Skybox
{
public:
    Skybox(
        const std::vector<std::string>& faces,
        GLuint shaderProgram
    );

    ~Skybox();

    // Prevent copying OpenGL resources
    Skybox(const Skybox&) = delete;
    Skybox& operator=(const Skybox&) = delete;

    void draw(
        const glm::mat4& view,
        const glm::mat4& projection
    );

private:
    GLuint VAO = 0;
    GLuint VBO = 0;
    GLuint cubemapTexture = 0;
    GLuint shaderProgram = 0;

    void setupCube();

    GLuint loadCubemap(
        const std::vector<std::string>& faces
    );
};
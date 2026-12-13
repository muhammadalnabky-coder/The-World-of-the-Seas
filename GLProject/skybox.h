
#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <string>
#include <vector>

class Skybox
{
private:
    // OpenGL objects
    GLuint VAO;
    GLuint VBO;
    GLuint cubemapTexture;

    // Shader program
    GLuint shaderProgram;

    // Functions
    void setupCube();
    GLuint loadCubemap(const std::vector<std::string>& faces);

public:
    // Constructor
    Skybox(
        const std::vector<std::string>& faces,
        GLuint shaderProgram
    );

    // Draw function
    void draw(const glm::mat4& view,
              const glm::mat4& projection);

    // Destructor
    ~Skybox();
};

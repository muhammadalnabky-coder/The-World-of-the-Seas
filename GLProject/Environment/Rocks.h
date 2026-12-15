
#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <memory>
#include "../textured_model.h"

class Rocks
{
public:
    Rocks();
    ~Rocks();

    Rocks(const Rocks&) = delete;
    Rocks& operator=(const Rocks&) = delete;

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

private:
    std::unique_ptr<TexturedModel> rockModel;

    GLuint rockTexture = 0;

    void generateRocks();

    bool loadRockTexture(const char* path);
};

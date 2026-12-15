
#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <memory>
#include "../textured_model.h"

class Terrain
{
public:
    Terrain();
    ~Terrain();

    Terrain(const Terrain&) = delete;
    Terrain& operator=(const Terrain&) = delete;

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

private:
    std::unique_ptr<TexturedModel> terrainModel;

    GLuint sandTexture = 0;

    void generateMesh();
    bool loadSandTexture(const char* path);
};

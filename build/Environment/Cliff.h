
#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <memory>
#include "../textured_model.h"

class Cliff {
public:
    Cliff();
    ~Cliff();

    Cliff(const Cliff&) = delete;
    Cliff& operator=(const Cliff&) = delete;

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );
 float getCliffGroundHeight(float x, float z);

private:
    std::unique_ptr<TexturedModel> cliffModel;
    std::unique_ptr<TexturedModel> secondCliffModel;
    
    GLuint cliffTexture = 0;
    void generateCliff();

    void generateSecondCliff();
    bool loadRockTexture(const char* path);
};


#pragma once

#include "textured_model.h"
#include <glm/glm.hpp>

class Obstacle
{
private:
    // Obstacle models
    TexturedModel barrierModel;
    TexturedModel crateModel;
    TexturedModel coneModel;
    TexturedModel overheadModel;

    // Position and dimensions
    glm::vec3 position;
    glm::vec3 dimensions;

    // 0 = Barrier
    // 1 = Crate
    // 2 = Cone
    // 3 = Overhead Barrier
    int obstacleType;

public:
    Obstacle(glm::vec3 startPosition, glm::vec3 size);

    void draw(GLint modelLocation);

    void setPosition(glm::vec3 newPosition);
    glm::vec3 getPosition();

    void setType(int newType);
    int getType();
};

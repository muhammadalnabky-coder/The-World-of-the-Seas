
#pragma once

#include "libs/glad_loader_docs.h"
#include "../textured_model.h"

#include <glm/glm.hpp>
#include <memory>
#include <vector>

class Bubbles
{
public:
    Bubbles();
    ~Bubbles() = default;

    void update(float deltaTime);

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

private:
    struct Bubble
    {
        glm::vec3 position;

        float radius;
        float speed;
        float phase;
        float drift;
        float initialY;
    };

    std::unique_ptr<TexturedModel> bubbleModel;

    std::vector<Bubble> bubbles;

    float elapsedTime = 0.0f;

    void generate();

    std::unique_ptr<TexturedModel> createSphere();
};

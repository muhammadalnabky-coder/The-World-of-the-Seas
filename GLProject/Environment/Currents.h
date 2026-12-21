#pragma once

#include "libs/glad_loader_docs.h"
#include "../textured_model.h"

#include <glm/glm.hpp>
#include <memory>
#include <vector>

class Currents
{
public:
    Currents();
    ~Currents() = default;

    void update(float deltaTime);

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

private:
    struct Particle
    {
        float path;
        float speed;
        float offset;
        float phase;
        float size;
    };

    std::unique_ptr<TexturedModel> ribbonModel;
    std::unique_ptr<TexturedModel> particleModel;

    std::vector<Particle> particles;

    float time = 0.0f;

    glm::vec3 getCurrentPosition(
        float path,
        float offset
    ) const;

    void generate();
};
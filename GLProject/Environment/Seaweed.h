
#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>

#include <array>
#include <memory>

#include "../textured_model.h"

class Seaweed
{
public:
    Seaweed();
    ~Seaweed();

    Seaweed(const Seaweed&) = delete;
    Seaweed& operator=(const Seaweed&) = delete;

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

private:
    // أربعة أنواع مختلفة من الأعشاب البحرية.
    static constexpr int SPECIES_COUNT = 4;

    std::array<
        std::unique_ptr<TexturedModel>,
        SPECIES_COUNT
    > seaweedModels;

    std::array<GLuint, SPECIES_COUNT> seaweedTextures{};

    bool loadTexture(
        const char* path,
        GLuint& textureID
    );

    void generateSeaweed();
};

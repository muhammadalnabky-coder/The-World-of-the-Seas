#pragma once

#include "libs/glad_loader_docs.h"
#include "../textured_model.h"

#include <glm/glm.hpp>
#include <array>
#include <memory>
#include <vector>

class Fish
{
public:
    Fish();
    ~Fish();

    void update(float deltaTime);

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

private:
    static constexpr int FISH_TYPES = 7;
    static constexpr int FISH_COUNT = 65;

    struct FishInstance
    {
        glm::vec3 position;
        glm::vec3 direction;

        float speed;
        float size;
        float phase;
        float swimRadius;

        int textureIndex;
    };

    std::unique_ptr<TexturedModel> fishModel;

    std::array<GLuint, FISH_TYPES> textures{};

    std::vector<FishInstance> fishes;

    bool loadTexture(
        const char* path,
        GLuint& textureID
    );

    void generate();
};
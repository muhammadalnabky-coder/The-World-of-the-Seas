#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include "../textured_model.h"

#include "bsphere.h"

class Submarine
{
public:
bsphere b ;


    Submarine();
    ~Submarine();

    Submarine(const Submarine&) = delete;
    Submarine& operator=(const Submarine&) = delete;

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );

    bool propellerOn = true;

private:
    std::unique_ptr<TexturedModel> hull, box, cylinder, sphere, ring;

    // ألوان الغواصة على شكل خامات يولدها الكود
    enum Paint { Steel, Dark, Brass, Red, Green, Blue, Light, Glass, PaintCount };
    GLuint textures[PaintCount] = {};

    void generateModels();
    void generateTextures();
};

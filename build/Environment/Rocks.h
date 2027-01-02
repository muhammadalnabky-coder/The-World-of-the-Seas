
#pragma once

#include "libs/glad_loader_docs.h"
#include <glm/glm.hpp>
#include <memory>
#include "../textured_model.h"
#include "../bsphere.h"
class Rocks
{
public:
    Rocks();
    ~Rocks();
     std::vector<bsphere> b ;
   
    Rocks(const Rocks&) = delete;
    Rocks& operator=(const Rocks&) = delete;

    void draw(
        GLuint shaderProgram,
        const glm::mat4& view,
        const glm::mat4& projection,
        const glm::vec3& cameraPosition
    );
    void assinge_coll(std :: vector<bsphere> &bb );

private:
    std::unique_ptr<TexturedModel> rockModel;

    GLuint rockTexture = 0;

    void generateRocks();

    bool loadRockTexture(const char* path);
};

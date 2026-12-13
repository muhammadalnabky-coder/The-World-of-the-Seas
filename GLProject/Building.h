#pragma once

#include "textured_model.h"

class Building
{
private:
    TexturedModel facadeModel;
    TexturedModel roofModel;

    GLuint facadeTexture;
    GLuint roofTexture;

public:
    Building(
        float width,
        float depth,
        float height,
        GLuint facadeTexture,
        GLuint roofTexture
    );

    void draw(
        float x,
        float y,
        float z,
        GLint modelLocation
    );
};

#pragma once

#include "textured_model.h"

class StreetLights
{
private:
    TexturedModel cylinderModel;

public:
    StreetLights();

    void draw(
        float playerZ,
        GLint modelLocation,
        GLuint metalTexture
    );
};

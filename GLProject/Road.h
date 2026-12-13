
#pragma once

#include "textured_model.h"

class Road
{
private:
    TexturedModel roadModel;
    TexturedModel linesModel;

    // Sidewalks and raised curbs
    TexturedModel sidewalkModel;
    TexturedModel curbModel;

public:
    Road();

    void drawRoad(float playerZ, GLint modelLocation);
    void drawLines(float playerZ, GLint modelLocation);

    // Draw both sidewalks
    void drawSidewalks(float playerZ, GLint modelLocation);

    // Draw the raised edges beside the road
    void drawCurbs(float playerZ, GLint modelLocation);
};

#pragma once

#include "Building.h"

#include <vector>

using namespace std;

class City
{
private:

    vector<Building> buildings;

    vector<float> buildingX;
    vector<float> buildingZ;

    vector<int> buildingSegment;

public:

    City(
        GLuint warmWindowsTexture,
        GLuint blueGlassTexture,
        GLuint darkConcreteTexture,
        GLuint brickTexture,
        GLuint roofTexture
    );

    void draw(float playerZ, GLint modelLocation);
}; 
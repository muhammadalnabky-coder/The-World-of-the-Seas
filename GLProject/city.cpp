#include "City.h"

#include <glm/gtc/matrix_transform.hpp>

#include <vector>
#include <random>
#include <cmath>

using namespace std;


// --------------------------------------------------
// City constructor
// --------------------------------------------------

City::City(
    GLuint warmWindowsTexture,
    GLuint blueGlassTexture,
    GLuint darkConcreteTexture,
    GLuint brickTexture,
    GLuint roofTexture
)
{
    vector<GLuint> facadeTextures;

    facadeTextures.push_back(warmWindowsTexture);
    facadeTextures.push_back(blueGlassTexture);
    facadeTextures.push_back(darkConcreteTexture);
    facadeTextures.push_back(brickTexture);

    random_device randomDevice;
    mt19937 generator(randomDevice());

    uniform_real_distribution<float> widthDistribution(6.0f, 9.0f);
    uniform_real_distribution<float> depthDistribution(8.0f, 13.0f);
    uniform_real_distribution<float> heightDistribution(12.0f, 34.0f);
    uniform_real_distribution<float> distanceDistribution(12.0f, 18.0f);
    uniform_real_distribution<float> sideDistribution(12.0f, 16.0f);

    uniform_int_distribution<int> textureDistribution(0, 3);

    // Create two different city segments
    for (int segment = 0; segment < 2; segment++)
    {
        float currentZ = -8.0f;

        // Six buildings on each side
        for (int i = 0; i < 3; i++)
        {
            float width = widthDistribution(generator);
            float depth = depthDistribution(generator);
            float height = heightDistribution(generator);

            float distance = sideDistribution(generator);

            int textureIndex = textureDistribution(generator);

            GLuint selectedTexture =
                facadeTextures[textureIndex];

            // Left building
            buildings.emplace_back(
                width,
                depth,
                height,
                selectedTexture,
                roofTexture
            );

            buildingX.push_back(-distance);
            buildingZ.push_back(currentZ);
            buildingSegment.push_back(segment);


            // Right building
            width = widthDistribution(generator);
            depth = depthDistribution(generator);
            height = heightDistribution(generator);

            textureIndex = textureDistribution(generator);

            selectedTexture = facadeTextures[textureIndex];

            buildings.emplace_back(
                width,
                depth,
                height,
                selectedTexture,
                roofTexture
            );

            buildingX.push_back(distance);
            buildingZ.push_back(currentZ);
            buildingSegment.push_back(segment);

            currentZ -= distanceDistribution(generator);
        }
    }
}


// --------------------------------------------------
// Draw repeating city
// --------------------------------------------------

void City::draw(float playerZ, GLint modelLocation)
{
    const float segmentLength = 105.0f;

    float offset =
        -floor((5.0f - playerZ) / segmentLength)
        * segmentLength;

    for (int i = 0; i < buildings.size(); i++)
    {
        float buildingOffset =
            offset - buildingSegment[i] * segmentLength;

        buildings[i].draw(
            buildingX[i],
            -2.82f,
            buildingZ[i] + buildingOffset,
            modelLocation
        );
    }
}
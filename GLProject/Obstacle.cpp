
#include "Obstacle.h"

#include <vector>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace std;
using namespace glm;

const float PI = 3.14159265359f;


// --------------------------------------------------
// Add one rectangular face
// --------------------------------------------------

static void addFace(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals,
    vec3 a,
    vec3 b,
    vec3 c,
    vec3 d,
    vec3 normal)
{
    vec3 vertices[6] =
    {
        a, b, c,
        a, c, d
    };

    vec2 faceUVs[6] =
    {
        vec2(0, 0), vec2(1, 0), vec2(1, 1),
        vec2(0, 0), vec2(1, 1), vec2(0, 1)
    };

    for (int i = 0; i < 6; i++)
    {
        positions.push_back(vertices[i]);
        uvs.push_back(faceUVs[i]);
        normals.push_back(normal);
    }
}


// --------------------------------------------------
// Create a box
// --------------------------------------------------

static void addBox(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals,
    vec3 center,
    vec3 size)
{
    float x = size.x * 0.5f;
    float y = size.y * 0.5f;
    float z = size.z * 0.5f;

    vec3 p000 = center + vec3(-x, -y, -z);
    vec3 p001 = center + vec3(-x, -y, z);
    vec3 p010 = center + vec3(-x, y, -z);
    vec3 p011 = center + vec3(-x, y, z);

    vec3 p100 = center + vec3(x, -y, -z);
    vec3 p101 = center + vec3(x, -y, z);
    vec3 p110 = center + vec3(x, y, -z);
    vec3 p111 = center + vec3(x, y, z);

    addFace(positions, uvs, normals,
        p001, p101, p111, p011, vec3(0, 0, 1));

    addFace(positions, uvs, normals,
        p100, p000, p010, p110, vec3(0, 0, -1));

    addFace(positions, uvs, normals,
        p101, p100, p110, p111, vec3(1, 0, 0));

    addFace(positions, uvs, normals,
        p000, p001, p011, p010, vec3(-1, 0, 0));

    addFace(positions, uvs, normals,
        p011, p111, p110, p010, vec3(0, 1, 0));

    addFace(positions, uvs, normals,
        p000, p100, p101, p001, vec3(0, -1, 0));
}


// --------------------------------------------------
// Barrier geometry
// --------------------------------------------------

static void createBarrier(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals)
{
    addBox(
        positions, uvs, normals,
        vec3(0, 0.08f, 0),
        vec3(1.0f, 0.55f, 0.32f)
    );

    addBox(
        positions, uvs, normals,
        vec3(-0.32f, -0.20f, 0),
        vec3(0.18f, 0.40f, 0.38f)
    );

    addBox(
        positions, uvs, normals,
        vec3(0.32f, -0.20f, 0),
        vec3(0.18f, 0.40f, 0.38f)
    );
}


// --------------------------------------------------
// Crate geometry
// --------------------------------------------------

static void createCrate(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals)
{
    addBox(
        positions, uvs, normals,
        vec3(0, 0, 0),
        vec3(1, 1, 1)
    );
}


// --------------------------------------------------
// Cone geometry
// --------------------------------------------------

static void createCone(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals)
{
    const int segments = 24;

    const float radius = 0.5f;
    const float bottomY = -0.5f;
    const float topY = 0.5f;

    vec3 apex(0, topY, 0);

    for (int i = 0; i < segments; i++)
    {
        float angle1 = 2.0f * PI * i / segments;
        float angle2 = 2.0f * PI * (i + 1) / segments;

        vec3 a(
            radius * cos(angle1),
            bottomY,
            radius * sin(angle1)
        );

        vec3 b(
            radius * cos(angle2),
            bottomY,
            radius * sin(angle2)
        );

        vec3 normal = normalize(
            cross(apex - a, b - a)
        );

        positions.push_back(a);
        positions.push_back(apex);
        positions.push_back(b);

        uvs.push_back(vec2((float)i / segments, 0));
        uvs.push_back(vec2((float)i / segments + 0.5f, 1));
        uvs.push_back(vec2((float)(i + 1) / segments, 0));

        normals.push_back(normal);
        normals.push_back(normal);
        normals.push_back(normal);
    }

    vec3 center(0, bottomY, 0);

    for (int i = 0; i < segments; i++)
    {
        float angle1 = 2.0f * PI * i / segments;
        float angle2 = 2.0f * PI * (i + 1) / segments;

        vec3 a(
            radius * cos(angle1),
            bottomY,
            radius * sin(angle1)
        );

        vec3 b(
            radius * cos(angle2),
            bottomY,
            radius * sin(angle2)
        );

        positions.push_back(center);
        positions.push_back(a);
        positions.push_back(b);

        uvs.push_back(vec2(0.5f, 0.5f));
        uvs.push_back(vec2(0, 0));
        uvs.push_back(vec2(1, 0));

        normals.push_back(vec3(0, -1, 0));
        normals.push_back(vec3(0, -1, 0));
        normals.push_back(vec3(0, -1, 0));
    }
}


// --------------------------------------------------
// Overhead Barrier geometry
// --------------------------------------------------

static void createOverhead(
    vector<vec3>& positions,
    vector<vec2>& uvs,
    vector<vec3>& normals)
{
    // Left vertical support
    addBox(
        positions, uvs, normals,
        vec3(-0.42f, 0.0f, 0.0f),
        vec3(0.16f, 0.8f, 0.30f)
    );

    // Right vertical support
    addBox(
        positions, uvs, normals,
        vec3(0.42f, 0.0f, 0.0f),
        vec3(0.16f, 0.8f, 0.30f)
    );

    // Horizontal top beam
    addBox(
        positions, uvs, normals,
        vec3(0.0f, 0.65f, 0.0f),
        vec3(1.0f, 0.30f, 0.35f)
    );
}


// --------------------------------------------------
// Geometry helper functions
// --------------------------------------------------

#define CREATE_MODEL_HELPERS(Name, Function)                  \
static vector<vec3> make##Name##Positions()                    \
{                                                              \
    vector<vec3> p; vector<vec2> uv; vector<vec3> n;           \
    Function(p, uv, n); return p;                              \
}                                                              \
static vector<vec2> make##Name##UVs()                          \
{                                                              \
    vector<vec3> p; vector<vec2> uv; vector<vec3> n;           \
    Function(p, uv, n); return uv;                             \
}                                                              \
static vector<vec3> make##Name##Normals()                      \
{                                                              \
    vector<vec3> p; vector<vec2> uv; vector<vec3> n;           \
    Function(p, uv, n); return n;                              \
}

CREATE_MODEL_HELPERS(Barrier, createBarrier)
CREATE_MODEL_HELPERS(Crate, createCrate)
CREATE_MODEL_HELPERS(Cone, createCone)
CREATE_MODEL_HELPERS(Overhead, createOverhead)

#undef CREATE_MODEL_HELPERS


// --------------------------------------------------
// Constructor
// --------------------------------------------------

Obstacle::Obstacle(vec3 startPosition, vec3 size)
    : barrierModel(
        makeBarrierPositions(),
        makeBarrierUVs(),
        makeBarrierNormals()
    ),
    crateModel(
        makeCratePositions(),
        makeCrateUVs(),
        makeCrateNormals()
    ),
    coneModel(
        makeConePositions(),
        makeConeUVs(),
        makeConeNormals()
    ),
    overheadModel(
        makeOverheadPositions(),
        makeOverheadUVs(),
        makeOverheadNormals()
    ),
    position(startPosition),
    dimensions(size),
    obstacleType(0)
{
}


// --------------------------------------------------
// Draw obstacle
// --------------------------------------------------

void Obstacle::draw(GLint modelLocation)
{
    mat4 model = mat4(1.0f);

    model = translate(model, position);
    model = scale(model, dimensions);

    glUniformMatrix4fv(
        modelLocation,
        1,
        GL_FALSE,
        value_ptr(model)
    );

    switch (obstacleType)
    {
        case 0:
            barrierModel.draw();
            break;

        case 1:
            crateModel.draw();
            break;

        case 2:
            coneModel.draw();
            break;

        case 3:
            overheadModel.draw();
            break;

        default:
            barrierModel.draw();
            break;
    }
}


// --------------------------------------------------
// Position functions
// --------------------------------------------------

void Obstacle::setPosition(vec3 newPosition)
{
    position = newPosition;
}

vec3 Obstacle::getPosition()
{
    return position;
}


// --------------------------------------------------
// Type functions
// --------------------------------------------------

void Obstacle::setType(int newType)
{
    if (newType >= 0 && newType <= 3)
    {
        obstacleType = newType;
    }
}

int Obstacle::getType()
{
    return obstacleType;
}

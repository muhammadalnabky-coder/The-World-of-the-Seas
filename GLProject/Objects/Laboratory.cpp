#include "Laboratory.h"

#include <glad/glad.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <cstddef>

Laboratory::Laboratory() = default;

Laboratory::~Laboratory() {
    cleanup();
}

void Laboratory::addBox(Group g, glm::vec3 pos, glm::vec3 size) {
    addRotBox(g, pos, size, 0.0f, 0.0f);
}

void Laboratory::addRotBox(Group g, glm::vec3 pos, glm::vec3 size, float angleY, float angleZ) {
    glm::vec3 h = size * 0.5f;

    glm::vec3 v[6][4] = {
        {{-h.x,-h.y, h.z}, { h.x,-h.y, h.z}, { h.x, h.y, h.z}, {-h.x, h.y, h.z}},
        {{ h.x,-h.y,-h.z}, {-h.x,-h.y,-h.z}, {-h.x, h.y,-h.z}, { h.x, h.y,-h.z}},
        {{ h.x,-h.y, h.z}, { h.x,-h.y,-h.z}, { h.x, h.y,-h.z}, { h.x, h.y, h.z}},
        {{-h.x,-h.y,-h.z}, {-h.x,-h.y, h.z}, {-h.x, h.y, h.z}, {-h.x, h.y,-h.z}},
        {{-h.x, h.y, h.z}, { h.x, h.y, h.z}, { h.x, h.y,-h.z}, {-h.x, h.y,-h.z}},
        {{-h.x,-h.y,-h.z}, { h.x,-h.y,-h.z}, { h.x,-h.y, h.z}, {-h.x,-h.y, h.z}}
    };

    glm::vec3 n[6] = {
        {0, 0, 1}, {0, 0,-1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0,-1, 0}
    };

    glm::vec2 uv[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    int idx[6] = {0, 1, 2, 2, 3, 0};

    glm::mat4 rot(1.0f);
    rot = glm::rotate(rot, angleY, glm::vec3(0, 1, 0));
    rot = glm::rotate(rot, angleZ, glm::vec3(0, 0, 1));
    glm::mat3 r3(rot);

    for (int f = 0; f < 6; f++) {
        glm::vec3 wn = glm::normalize(r3 * n[f]);
        for (int k = 0; k < 6; k++) {
            int i = idx[k];
            LabVertex vert;
            vert.position = pos + r3 * v[f][i];
            vert.texCoord = uv[i];
            vert.normal = wn;
            m_verts[g].push_back(vert);
        }
    }
}

void Laboratory::addCylinder(Group g, glm::vec3 base, float r, float h, int seg) {
    float pi2 = glm::two_pi<float>();
    for (int i = 0; i < seg; i++) {
        float a0 = pi2 * i / seg;
        float a1 = pi2 * (i + 1) / seg;

        glm::vec3 b0 = base + glm::vec3(cos(a0) * r, 0, sin(a0) * r);
        glm::vec3 b1 = base + glm::vec3(cos(a1) * r, 0, sin(a1) * r);
        glm::vec3 t0 = base + glm::vec3(cos(a0) * r, h, sin(a0) * r);
        glm::vec3 t1 = base + glm::vec3(cos(a1) * r, h, sin(a1) * r);
        glm::vec3 n0(cos(a0), 0, sin(a0));
        glm::vec3 n1(cos(a1), 0, sin(a1));

        m_verts[g].push_back({b0, {0, 0}, n0});
        m_verts[g].push_back({t0, {0, 1}, n0});
        m_verts[g].push_back({t1, {1, 1}, n1});

        m_verts[g].push_back({b0, {0, 0}, n0});
        m_verts[g].push_back({t1, {1, 1}, n1});
        m_verts[g].push_back({b1, {1, 0}, n1});

        glm::vec3 tc = base + glm::vec3(0, h, 0);
        m_verts[g].push_back({tc, {0.5f, 0.5f}, {0, 1, 0}});
        m_verts[g].push_back({t1, {1, 0}, {0, 1, 0}});
        m_verts[g].push_back({t0, {0, 0}, {0, 1, 0}});

        m_verts[g].push_back({base, {0.5f, 0.5f}, {0,-1, 0}});
        m_verts[g].push_back({b0, {0, 0}, {0,-1, 0}});
        m_verts[g].push_back({b1, {1, 0}, {0,-1, 0}});
    }
}

void Laboratory::addRing(Group g, glm::vec3 center, float outerR, float innerR, float h, int seg) {
    float pi2 = glm::two_pi<float>();
    float hy = h * 0.5f;
    for (int i = 0; i < seg; i++) {
        float a0 = pi2 * i / seg;
        float a1 = pi2 * (i + 1) / seg;
        float c0 = cos(a0), s0 = sin(a0);
        float c1 = cos(a1), s1 = sin(a1);

        glm::vec3 oB0 = center + glm::vec3(c0 * outerR, -hy, s0 * outerR);
        glm::vec3 oB1 = center + glm::vec3(c1 * outerR, -hy, s1 * outerR);
        glm::vec3 oT0 = center + glm::vec3(c0 * outerR,  hy, s0 * outerR);
        glm::vec3 oT1 = center + glm::vec3(c1 * outerR,  hy, s1 * outerR);

        glm::vec3 iB0 = center + glm::vec3(c0 * innerR, -hy, s0 * innerR);
        glm::vec3 iB1 = center + glm::vec3(c1 * innerR, -hy, s1 * innerR);
        glm::vec3 iT0 = center + glm::vec3(c0 * innerR,  hy, s0 * innerR);
        glm::vec3 iT1 = center + glm::vec3(c1 * innerR,  hy, s1 * innerR);

        glm::vec3 n0(c0, 0, s0), n1(c1, 0, s1);
        m_verts[g].push_back({oB0, {0, 0}, n0}); m_verts[g].push_back({oT0, {0, 1}, n0}); m_verts[g].push_back({oT1, {1, 1}, n1});
        m_verts[g].push_back({oB0, {0, 0}, n0}); m_verts[g].push_back({oT1, {1, 1}, n1}); m_verts[g].push_back({oB1, {1, 0}, n1});

        m_verts[g].push_back({iB0, {0, 0}, -n0}); m_verts[g].push_back({iT1, {1, 1}, -n1}); m_verts[g].push_back({iT0, {0, 1}, -n0});
        m_verts[g].push_back({iB0, {0, 0}, -n0}); m_verts[g].push_back({iB1, {1, 0}, -n1}); m_verts[g].push_back({iT1, {1, 1}, -n1});

        m_verts[g].push_back({iT0, {0, 0}, {0, 1, 0}}); m_verts[g].push_back({iT1, {1, 0}, {0, 1, 0}}); m_verts[g].push_back({oT0, {0, 1}, {0, 1, 0}});
        m_verts[g].push_back({iT1, {1, 0}, {0, 1, 0}}); m_verts[g].push_back({oT1, {1, 1}, {0, 1, 0}}); m_verts[g].push_back({oT0, {0, 1}, {0, 1, 0}});

        m_verts[g].push_back({iB0, {0, 0}, {0,-1, 0}}); m_verts[g].push_back({oB0, {0, 1}, {0,-1, 0}}); m_verts[g].push_back({iB1, {1, 0}, {0,-1, 0}});
        m_verts[g].push_back({iB1, {1, 0}, {0,-1, 0}}); m_verts[g].push_back({oB0, {0, 1}, {0,-1, 0}}); m_verts[g].push_back({oB1, {1, 1}, {0,-1, 0}});
    }
}

void Laboratory::addDome(Group g, glm::vec3 center, float r) {
    int rings = 10;
    int seg = 22;
    float halfPi = glm::half_pi<float>();
    float pi2 = glm::two_pi<float>();

    for (int i = 0; i < rings; i++) {
        float p0 = halfPi * i / rings;
        float p1 = halfPi * (i + 1) / rings;

        for (int j = 0; j < seg; j++) {
            float t0 = pi2 * j / seg;
            float t1 = pi2 * (j + 1) / seg;

            glm::vec3 n00(cos(p0) * cos(t0), sin(p0), cos(p0) * sin(t0));
            glm::vec3 n01(cos(p0) * cos(t1), sin(p0), cos(p0) * sin(t1));
            glm::vec3 n10(cos(p1) * cos(t0), sin(p1), cos(p1) * sin(t0));
            glm::vec3 n11(cos(p1) * cos(t1), sin(p1), cos(p1) * sin(t1));

            glm::vec3 v00 = center + n00 * r;
            glm::vec3 v01 = center + n01 * r;
            glm::vec3 v10 = center + n10 * r;
            glm::vec3 v11 = center + n11 * r;

            m_verts[g].push_back({v00, {0, 0}, n00});
            m_verts[g].push_back({v11, {1, 1}, n11});
            m_verts[g].push_back({v10, {0, 1}, n10});

            m_verts[g].push_back({v00, {0, 0}, n00});
            m_verts[g].push_back({v01, {1, 0}, n01});
            m_verts[g].push_back({v11, {1, 1}, n11});
        }
    }
}

void Laboratory::addTable(glm::vec3 pos, float w, float d) {
    float h = 0.8f;
    addBox(WOOD, pos + glm::vec3(0, h - 0.04f, 0), {w, 0.08f, d});

    float lx = w * 0.5f - 0.12f;
    float lz = d * 0.5f - 0.12f;
    addBox(DARK, pos + glm::vec3(-lx, 0.36f, -lz), {0.08f, 0.72f, 0.08f});
    addBox(DARK, pos + glm::vec3( lx, 0.36f, -lz), {0.08f, 0.72f, 0.08f});
    addBox(DARK, pos + glm::vec3(-lx, 0.36f,  lz), {0.08f, 0.72f, 0.08f});
    addBox(DARK, pos + glm::vec3( lx, 0.36f,  lz), {0.08f, 0.72f, 0.08f});
}

void Laboratory::addChair(glm::vec3 pos, float angleY) {
    glm::mat3 r(glm::rotate(glm::mat4(1.0f), angleY, {0, 1, 0}));

    addRotBox(CHAIR, pos + r * glm::vec3(0, 0.48f, 0),     {0.50f, 0.08f, 0.50f}, angleY);
    addRotBox(CHAIR, pos + r * glm::vec3(0, 0.80f, -0.22f), {0.50f, 0.56f, 0.07f}, angleY);

    addRotBox(DARK, pos + r * glm::vec3(-0.2f, 0.22f, -0.2f), {0.06f, 0.44f, 0.06f}, angleY);
    addRotBox(DARK, pos + r * glm::vec3( 0.2f, 0.22f, -0.2f), {0.06f, 0.44f, 0.06f}, angleY);
    addRotBox(DARK, pos + r * glm::vec3(-0.2f, 0.22f,  0.2f), {0.06f, 0.44f, 0.06f}, angleY);
    addRotBox(DARK, pos + r * glm::vec3( 0.2f, 0.22f,  0.2f), {0.06f, 0.44f, 0.06f}, angleY);
}

void Laboratory::addConsole(glm::vec3 pos, float angleY, int screens) {
    glm::mat3 r(glm::rotate(glm::mat4(1.0f), angleY, {0, 1, 0}));
    float w = screens * 1.0f + 0.5f;

    addRotBox(DARK,   pos + r * glm::vec3(0, 0.42f, 0),     {w, 0.84f, 0.9f}, angleY);
    addRotBox(LIGHT,  pos + r * glm::vec3(0, 0.88f, 0.04f), {w + 0.1f, 0.08f, 1.0f}, angleY);
    addRotBox(ALERT,  pos + r * glm::vec3(-0.4f, 0.94f, 0.22f), {0.14f, 0.04f, 0.1f}, angleY);
    addRotBox(SCREEN, pos + r * glm::vec3( 0.4f, 0.94f, 0.22f), {0.22f, 0.04f, 0.1f}, angleY);

    for (int i = 0; i < screens; i++) {
        float x = (i - (screens - 1) * 0.5f) * 0.95f;
        addRotBox(DARK,   pos + r * glm::vec3(x, 1.10f, -0.30f), {0.10f, 0.36f, 0.08f}, angleY);
        addRotBox(DARK,   pos + r * glm::vec3(x, 1.48f, -0.28f), {0.82f, 0.52f, 0.06f}, angleY);
        addRotBox(SCREEN, pos + r * glm::vec3(x, 1.48f, -0.24f), {0.72f, 0.42f, 0.02f}, angleY);
    }
}

void Laboratory::addWallScreen(glm::vec3 pos, float w, float h) {
    addBox(DARK,   pos, {w + 0.2f, h + 0.2f, 0.1f});
    addBox(SCREEN, pos + glm::vec3(0, 0, 0.06f), {w, h, 0.02f});
    addBox(ALERT,  pos + glm::vec3(-w * 0.3f, -h * 0.3f, 0.08f), {0.45f, 0.18f, 0.01f});
}

void Laboratory::addGauge(glm::vec3 pos, float angleY) {
    glm::mat3 r(glm::rotate(glm::mat4(1.0f), angleY, {0, 1, 0}));

    addRotBox(LIGHT,  pos + r * glm::vec3(0, 1.0f, 0),       {0.9f, 2.0f, 0.55f}, angleY);
    addRotBox(DARK,   pos + r * glm::vec3(0, 2.04f, 0),      {0.96f, 0.08f, 0.6f}, angleY);
    addRotBox(SCREEN, pos + r * glm::vec3(0, 1.25f, 0.29f),  {0.62f, 0.26f, 0.02f}, angleY);
    addRotBox(ALERT,  pos + r * glm::vec3(-0.22f, 1.66f, 0.29f), {0.22f, 0.22f, 0.03f}, angleY);
    addRotBox(ALERT,  pos + r * glm::vec3( 0.22f, 1.66f, 0.29f), {0.22f, 0.22f, 0.03f}, angleY);
    addRotBox(DARK,   pos + r * glm::vec3(0, 0.55f, 0.29f),  {0.60f, 0.30f, 0.02f}, angleY);
}

void Laboratory::addCabinet(glm::vec3 pos, float w, float h, float d, float angleY) {
    glm::mat3 r(glm::rotate(glm::mat4(1.0f), angleY, {0, 1, 0}));

    addRotBox(LIGHT, pos + r * glm::vec3(0, h * 0.5f, 0), {w, h, d}, angleY);
    addRotBox(DARK,  pos + r * glm::vec3(-0.08f, h * 0.5f, d * 0.5f + 0.02f), {0.04f, 0.22f, 0.04f}, angleY);
    addRotBox(DARK,  pos + r * glm::vec3( 0.08f, h * 0.5f, d * 0.5f + 0.02f), {0.04f, 0.22f, 0.04f}, angleY);
}

void Laboratory::addOxygen(glm::vec3 pos) {
    addCylinder(CHAIR, pos, 0.20f, 1.45f, 12);
    addCylinder(LIGHT, pos + glm::vec3(0, 1.45f, 0), 0.08f, 0.16f, 10);
}

void Laboratory::addLight(glm::vec3 pos, float w, float d) {
    addBox(SCREEN, pos - glm::vec3(0, 0.05f, 0), {w, 0.05f, d});
}

void Laboratory::addTank(glm::vec3 pos, float r, float h) {
    addCylinder(DARK,  pos, r + 0.15f, 0.4f, 16);
    addCylinder(PLANT, pos + glm::vec3(0, 0.4f, 0), 0.18f, h * 0.55f, 10);
    addCylinder(DARK,  pos + glm::vec3(0, h + 0.4f, 0), r + 0.15f, 0.25f, 16);
    addCylinder(GLASS, pos + glm::vec3(0, 0.4f, 0), r, h, 18);
}

void Laboratory::addGlassDome(glm::vec3 center, float r) {
    addRing(DARK, center + glm::vec3(0, 0.14f, 0), r + 0.35f, 5.55f, 0.60f, 32);

    for (int i = 0; i < 4; i++) {
        float theta = glm::two_pi<float>() * i / 4.0f;
        for (int s = 0; s < 8; s++) {
            float phi0 = glm::half_pi<float>() * s / 8.0f;
            float phi1 = glm::half_pi<float>() * (s + 1) / 8.0f;
            float phi = 0.5f * (phi0 + phi1);
            float segLen = r * (phi1 - phi0) + 0.08f;

            glm::vec3 p = center + glm::vec3(
                r * cos(phi) * cos(theta),
                r * sin(phi),
                r * cos(phi) * sin(theta)
            );
            addRotBox(DARK, p, {0.22f, segLen, 0.22f}, -theta, phi);
        }
    }

    addCylinder(DARK, center + glm::vec3(0, r - 0.18f, 0), 0.85f, 0.3f, 14);
    addDome(GLASS, center, r - 0.02f);
}

void Laboratory::buildControlRoom(const RoomBounds& r) {
    float floorY = r.center.y - r.size.y * 0.5f + 0.3f;
    float ceilY  = r.center.y + r.size.y * 0.5f - 0.3f;
    float cx = r.center.x, cz = r.center.z;

    addConsole({cx - 4.6f, floorY, cz - 4.2f}, 0.0f, 3);
    addChair({cx - 4.6f, floorY, cz - 2.9f}, glm::pi<float>());
    addWallScreen({cx - 4.6f, floorY + 3.4f, cz - 6.55f}, 3.2f, 1.6f);

    addConsole({cx + 4.6f, floorY, cz - 4.2f}, 0.0f, 2);
    addChair({cx + 4.6f, floorY, cz - 2.9f}, glm::pi<float>());

    addTable({cx - 4.6f, floorY, cz + 4.0f}, 2.4f, 1.2f);
    addChair({cx - 4.6f, floorY, cz + 2.9f}, 0.0f);
    addChair({cx - 4.6f, floorY, cz + 5.1f}, glm::pi<float>());
    addCabinet({cx - 7.1f, floorY, cz + 4.0f}, 1.8f, 2.2f, 0.6f, glm::half_pi<float>());

    addGauge({cx + 6.9f, floorY, cz + 3.2f}, -glm::half_pi<float>());
    addGauge({cx + 6.9f, floorY, cz + 4.4f}, -glm::half_pi<float>());
    addTable({cx + 4.6f, floorY, cz + 4.2f}, 2.0f, 1.0f);

    addLight({cx, ceilY, cz}, 3.5f, 0.35f);
}

void Laboratory::buildBioDome(const RoomBounds& r) {
    float floorY = r.center.y - r.size.y * 0.5f + 0.3f;
    float ceilY  = r.center.y + r.size.y * 0.5f - 0.3f;
    float roofY  = r.center.y + r.size.y * 0.5f + 0.3f;
    float cx = r.center.x, cz = r.center.z;

    addGlassDome({cx, roofY, cz}, 6.0f);
    addTank({cx, floorY, cz}, 1.4f, 3.0f);

    addTable({cx - 3.6f, floorY, cz - 4.5f}, 2.2f, 0.9f);
    addChair({cx - 3.6f, floorY, cz - 3.5f}, glm::pi<float>());
    addTable({cx + 3.6f, floorY, cz - 4.5f}, 2.2f, 0.9f);
    addChair({cx + 3.6f, floorY, cz - 3.5f}, glm::pi<float>());

    addConsole({cx - 3.6f, floorY, cz + 4.5f}, glm::pi<float>(), 2);
    addGauge({cx + 5.6f, floorY, cz + 4.5f}, glm::pi<float>());

    addLight({cx, ceilY, cz - 6.1f}, 3.0f, 0.28f);
}

void Laboratory::buildSubBay(const RoomBounds& r) {
    float floorY = r.center.y - r.size.y * 0.5f + 0.3f;
    float ceilY  = r.center.y + r.size.y * 0.5f - 0.3f;
    float cx = r.center.x, cz = r.center.z;

    addConsole({cx - 5.8f, floorY, cz - 5.2f}, 0.0f, 2);
    addChair({cx - 5.8f, floorY, cz - 3.9f}, glm::pi<float>());
    addGauge({cx + 7.6f, floorY, cz - 4.8f}, -glm::half_pi<float>());
    addCabinet({cx + 7.6f, floorY, cz + 4.2f}, 2.0f, 2.2f, 0.6f, -glm::half_pi<float>());
    addOxygen({cx - 7.6f, floorY, cz + 4.0f});

    addLight({cx, ceilY, cz}, 4.0f, 0.35f);
}

void Laboratory::buildLaunchPlatform(const RoomBounds& r) {
    float floorY = r.center.y - r.size.y * 0.5f + 0.3f;
    float ceilY  = r.center.y + r.size.y * 0.5f - 0.3f;
    float cx = r.center.x, cz = r.center.z;

    addConsole({cx - 4.2f, floorY, cz - 4.8f}, 0.0f, 2);
    addChair({cx - 4.2f, floorY, cz - 3.5f}, glm::pi<float>());
    addGauge({cx + 6.9f, floorY, cz - 4.8f}, -glm::half_pi<float>());
    addCabinet({cx - 6.9f, floorY, cz + 3.8f}, 2.0f, 2.2f, 0.6f, glm::half_pi<float>());
    addOxygen({cx - 6.9f, floorY, cz - 3.5f});
    addTable({cx + 4.4f, floorY, cz + 4.2f}, 2.0f, 1.0f);
    addChair({cx + 4.4f, floorY, cz + 3.1f}, 0.0f);

    addLight({cx, ceilY, cz}, 4.0f, 0.35f);
}

void Laboratory::build(const MarineLab& lab) {
    cleanup();

    for (const auto& r : lab.rooms()) {
        if (r.name == "ControlRoom")    buildControlRoom(r);
        if (r.name == "BioDomeBase")    buildBioDome(r);
        if (r.name == "SubBay")         buildSubBay(r);
        if (r.name == "LaunchPlatform") buildLaunchPlatform(r);
    }

    for (int i = 0; i < COUNT; i++) {
        upload((Group)i);
    }
}

void Laboratory::upload(Group g) {
    m_vertCount[g] = (int)m_verts[g].size();
    if (m_vertCount[g] == 0) return;

    glGenVertexArrays(1, &m_vao[g]);
    glGenBuffers(1, &m_vbo[g]);
    glBindVertexArray(m_vao[g]);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo[g]);
    glBufferData(GL_ARRAY_BUFFER, m_verts[g].size() * sizeof(LabVertex), m_verts[g].data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LabVertex), (void*)offsetof(LabVertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(LabVertex), (void*)offsetof(LabVertex, texCoord));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(LabVertex), (void*)offsetof(LabVertex, normal));

    glBindVertexArray(0);
    m_verts[g].clear();
}

void Laboratory::drawGroup(unsigned int shader, Group g) const {
    if (m_vao[g] == 0 || m_vertCount[g] == 0) return;

    // ألوان كل مجموعة: (أحمر R، أخضر G، أزرق B، شفافية A)
    glm::vec4 colors[COUNT] = {
        {0.18f, 0.24f, 0.30f, 1.0f}, // DARK   - أزرق رمادي داكن (الأرجل، الإطارات، أقواس وقاعدة القبة)
        {0.55f, 0.62f, 0.68f, 1.0f}, // LIGHT  - رمادي فاتح (الخزائن، أجهزة القياس، سطح منصة التحكم)
        {0.16f, 0.42f, 0.50f, 1.0f}, // CHAIR  - أزرق مخضر (مقاعد وظهر الكراسي وأسطوانات الأكسجين)
        {0.48f, 0.34f, 0.24f, 1.0f}, // WOOD   - بني خشبي (أسطح الطاولات)
        {0.18f, 0.60f, 0.36f, 1.0f}, // PLANT  - أخضر (النبات داخل حوض العينات)
        {0.15f, 0.80f, 0.94f, 1.0f}, // SCREEN - سماوي مضيء (شاشات التحكم والإضاءات السقفية)
        {0.92f, 0.55f, 0.16f, 1.0f}, // ALERT  - برتقالي مضيء (أزرار التحذير وعدادات أجهزة القياس)
        {0.45f, 0.85f, 0.95f, 0.28f} // GLASS  - سماوي شفاف (القبة الزجاجية وحوض العينات)
    };

    glm::vec4 c = colors[g];
    glUniform4f(glGetUniformLocation(shader, "objectColor"), c.r, c.g, c.b, c.a);

    if (g == SCREEN || g == ALERT) {
        glUniform1i(glGetUniformLocation(shader, "useEmission"), GL_TRUE);
        glUniform3f(glGetUniformLocation(shader, "emissionColor"), c.r, c.g, c.b);
        glUniform1f(glGetUniformLocation(shader, "emissionStrength"), 0.38f); // قوة إضاءة الشاشات
    } else {
        glUniform1i(glGetUniformLocation(shader, "useEmission"), GL_FALSE);
    }

    glBindVertexArray(m_vao[g]);
    glDrawArrays(GL_TRIANGLES, 0, m_vertCount[g]);
}

void Laboratory::drawOpaque(unsigned int shaderProgramID) const {
    glUseProgram(shaderProgramID);
    glm::mat4 model(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgramID, "model"), 1, GL_FALSE, &model[0][0]);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useSeaweedSway"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useAlphaCutout"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useUnlitTexture"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useCliffTint"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useObjectColor"), GL_TRUE);

    for (int i = 0; i < GLASS; i++) {
        drawGroup(shaderProgramID, (Group)i);
    }

    glBindVertexArray(0);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useEmission"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useObjectColor"), GL_FALSE);
}

void Laboratory::drawTransparent(unsigned int shaderProgramID) const {
    glUseProgram(shaderProgramID);
    glm::mat4 model(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgramID, "model"), 1, GL_FALSE, &model[0][0]);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useSeaweedSway"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useAlphaCutout"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useUnlitTexture"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useCliffTint"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useObjectColor"), GL_TRUE);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);

    drawGroup(shaderProgramID, GLASS);

    glBindVertexArray(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useEmission"), GL_FALSE);
    glUniform1i(glGetUniformLocation(shaderProgramID, "useObjectColor"), GL_FALSE);
}

void Laboratory::cleanup() {
    for (int i = 0; i < COUNT; i++) {
        if (m_vbo[i] != 0) { glDeleteBuffers(1, &m_vbo[i]); m_vbo[i] = 0; }
        if (m_vao[i] != 0) { glDeleteVertexArrays(1, &m_vao[i]); m_vao[i] = 0; }
        m_vertCount[i] = 0;
        m_verts[i].clear();
    }
}

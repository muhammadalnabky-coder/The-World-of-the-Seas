#pragma once

#include "../MarineLab/MarineLab.h"
#include <glm/glm.hpp>
#include <vector>

class Laboratory {
public:
    Laboratory();
    ~Laboratory();

    void build(const MarineLab& lab);
    void drawOpaque(unsigned int shaderProgramID) const;
    void drawTransparent(unsigned int shaderProgramID) const;
    void cleanup();

private:
    enum Group {
        DARK = 0,   // أزرق رمادي داكن: الأرجل، الإطارات، أقواس وقاعدة القبة
        LIGHT,      // رمادي فاتح: الخزائن، أجهزة القياس، سطح منصة التحكم
        CHAIR,      // أزرق مخضر: مقاعد وظهر الكراسي وأسطوانات الأكسجين
        WOOD,       // بني خشبي: أسطح الطاولات
        PLANT,      // أخضر: النبات داخل حوض العينات
        SCREEN,     // سماوي مضيء: شاشات التحكم والإضاءات السقفية
        ALERT,      // برتقالي مضيء: أزرار التحذير وعدادات أجهزة القياس
        GLASS,      // سماوي شفاف: القبة الزجاجية وحوض العينات
        COUNT
    };

    void addBox(Group g, glm::vec3 pos, glm::vec3 size);
    void addRotBox(Group g, glm::vec3 pos, glm::vec3 size, float angleY, float angleZ = 0.0f);
    void addCylinder(Group g, glm::vec3 base, float r, float h, int seg = 14);
    void addRing(Group g, glm::vec3 center, float outerR, float innerR, float h, int seg = 28);
    void addDome(Group g, glm::vec3 center, float r);

    void addTable(glm::vec3 pos, float w, float d);
    void addChair(glm::vec3 pos, float angleY);
    void addConsole(glm::vec3 pos, float angleY, int screens);
    void addWallScreen(glm::vec3 pos, float w, float h);
    void addGauge(glm::vec3 pos, float angleY);
    void addCabinet(glm::vec3 pos, float w, float h, float d, float angleY);
    void addTank(glm::vec3 pos, float r, float h);
    void addOxygen(glm::vec3 pos);
    void addLight(glm::vec3 pos, float w, float d);
    void addGlassDome(glm::vec3 center, float r);

    void buildControlRoom(const RoomBounds& r);
    void buildBioDome(const RoomBounds& r);
    void buildSubBay(const RoomBounds& r);
    void buildLaunchPlatform(const RoomBounds& r);

    void upload(Group g);
    void drawGroup(unsigned int shader, Group g) const;

    std::vector<LabVertex> m_verts[COUNT];
    unsigned int m_vao[COUNT] = {};
    unsigned int m_vbo[COUNT] = {};
    int m_vertCount[COUNT] = {};
};

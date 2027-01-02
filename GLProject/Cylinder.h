#pragma once 

#ifndef CYLINDER_H
#define CYLINDER_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>

class Cylinder {
public:
float height;
glm::vec3 position;
glm::vec3 rotation;
glm::vec3 size;   
glm::vec4 color;    
GLuint textureID;   
bool alphaCutout;   
glm::mat4 parentMatrix;

Cylinder(float topRadius = 1.0f, float bottomRadius = 1.0f, float height = 2.0f, int sectors = 36)
    : position(0.0f), rotation(0.0f), size(1.0f),
      color(1.0f, 1.0f, 1.0f, 1.0f), textureID(0), alphaCutout(false),  parentMatrix(1.0f), 
      m_topRadius(topRadius), m_bottomRadius(bottomRadius), m_height(height), m_sectors(sectors),
      VAO(0), VBO(0), EBO(0), indexCount(0),height(height) {
    
    if (m_sectors < 3) m_sectors = 3;
    generateMesh();
}

~Cylinder() {
    cleanup();
}
glm::vec3 getpos(){
    return this->position;
}
void setPosition(glm::vec3 pos) { position = pos; }
void setRotation(glm::vec3 rot) { rotation = rot; }
void setSize(glm::vec3 s)       { size = s; }
glm::mat4 getTransformMatrix() const {
    glm::mat4 model = parentMatrix; 
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, size);
    return model;
}
void setColor(glm::vec4 col) {
    color = col;
    textureID = 0;
}

void setTexture(GLuint texID, bool cutout = false) {
    textureID = texID;
    alphaCutout = cutout;
}

void setSectors(int sectors) {
    if (sectors < 3) sectors = 3;
    if (m_sectors != sectors) {
        m_sectors = sectors;
        cleanup();
        generateMesh();
    }
}

void setRadii(float topRadius, float bottomRadius) {
    if (m_topRadius != topRadius || m_bottomRadius != bottomRadius) {
        m_topRadius = topRadius;
        m_bottomRadius = bottomRadius;
        cleanup();
        generateMesh();
    }
}

void draw(GLuint shaderProgram) {
    glUseProgram(shaderProgram);

     glm::mat4 model = getTransformMatrix();


    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform1i(glGetUniformLocation(shaderProgram, "useWhiteColor"), 0);

    if (textureID != 0) {
        glUniform1i(glGetUniformLocation(shaderProgram, "useObjectColor"), 0);
        glUniform1i(glGetUniformLocation(shaderProgram, "useUnlitTexture"), 1);
        glUniform1i(glGetUniformLocation(shaderProgram, "useAlphaCutout"), alphaCutout ? 1 : 0);
        glUniform1f(glGetUniformLocation(shaderProgram, "alphaCutoff"), 0.1f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(glGetUniformLocation(shaderProgram, "tex"), 0);
    } else {
        glUniform1i(glGetUniformLocation(shaderProgram, "useObjectColor"), 1);
        glUniform4fv(glGetUniformLocation(shaderProgram, "objectColor"), 1, glm::value_ptr(color));
    }

    if (color.a < 1.0f && textureID == 0) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glDisable(GL_CULL_FACE);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);

    if (color.a < 1.0f && textureID == 0) {
        glDisable(GL_BLEND);
    }
    glUniform1i(glGetUniformLocation(shaderProgram, "useObjectColor"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "useUnlitTexture"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "useAlphaCutout"), 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}
private:
GLuint VAO, VBO, EBO;
GLuint indexCount;
float m_topRadius, m_bottomRadius, m_height;
int m_sectors;

void cleanup() {
    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        glDeleteBuffers(1, &VBO);
        glDeleteBuffers(1, &EBO);
        VAO = VBO = EBO = 0;
    }
}

void generateMesh() {
    const float PI = 3.14159265359f;
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    float halfHeight = m_height / 2.0f;
    float sectorStep = 2.0f * PI / m_sectors;

    for (int i = 0; i <= m_sectors; ++i) {
        float angle = i * sectorStep;
        float cosA = cosf(angle);
        float sinA = sinf(angle);
        float u = (float)i / m_sectors;

        vertices.push_back(m_topRadius * cosA);
        vertices.push_back(halfHeight);
        vertices.push_back(m_topRadius * sinA);
        vertices.push_back(u);
        vertices.push_back(1.0f);

        vertices.push_back(m_bottomRadius * cosA);
        vertices.push_back(-halfHeight);
        vertices.push_back(m_bottomRadius * sinA);
        vertices.push_back(u);
        vertices.push_back(0.0f);
    }

    for (int i = 0; i < m_sectors; ++i) {
        int top1 = i * 2;
        int bottom1 = top1 + 1;
        int top2 = (i + 1) * 2;
        int bottom2 = top2 + 1;

        indices.push_back(top1); indices.push_back(bottom1); indices.push_back(top2);
        indices.push_back(top2); indices.push_back(bottom1); indices.push_back(bottom2);
    }

    if (m_topRadius > 0.0f) {
        unsigned int topCenterIndex = vertices.size() / 5;
        vertices.push_back(0.0f); vertices.push_back(halfHeight); vertices.push_back(0.0f);
        vertices.push_back(0.5f); vertices.push_back(0.5f);

        unsigned int topCapStart = vertices.size() / 5;
        for (int i = 0; i <= m_sectors; ++i) {
            float angle = i * sectorStep;
            float u = 0.5f + 0.5f * cosf(angle);
            float v = 0.5f + 0.5f * sinf(angle);

            vertices.push_back(m_topRadius * cosf(angle));
            vertices.push_back(halfHeight);
            vertices.push_back(m_topRadius * sinf(angle));
            vertices.push_back(u);
            vertices.push_back(v);
        }

        for (int i = 0; i < m_sectors; ++i) {
            indices.push_back(topCenterIndex);
            indices.push_back(topCapStart + i);
            indices.push_back(topCapStart + i + 1);
        }
    }

    if (m_bottomRadius > 0.0f) {
        unsigned int bottomCenterIndex = vertices.size() / 5;
        vertices.push_back(0.0f); vertices.push_back(-halfHeight); vertices.push_back(0.0f);
        vertices.push_back(0.5f); vertices.push_back(0.5f);

        unsigned int bottomCapStart = vertices.size() / 5;
        for (int i = 0; i <= m_sectors; ++i) {
            float angle = i * sectorStep;
            float u = 0.5f + 0.5f * cosf(angle);
            float v = 0.5f + 0.5f * sinf(angle);

            vertices.push_back(m_bottomRadius * cosf(angle));
            vertices.push_back(-halfHeight);
            vertices.push_back(m_bottomRadius * sinf(angle));
            vertices.push_back(u);
            vertices.push_back(v);
        }

        for (int i = 0; i < m_sectors; ++i) {
            indices.push_back(bottomCenterIndex);
            indices.push_back(bottomCapStart + i + 1);
            indices.push_back(bottomCapStart + i);
        }
    }

    indexCount = indices.size();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}
};

#endif
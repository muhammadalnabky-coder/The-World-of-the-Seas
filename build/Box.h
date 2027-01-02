#pragma once
#include <glad/glad.h> 
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stb_image.h> 
#include <iostream>

class Box {
private:
GLuint VAO, VBO;
glm::vec3 position;
glm::vec3 size;
glm::vec3 rotation; 
glm::vec4 color;
GLuint textureID;   

void set_cut(bool b){
alphaCutout = b ; 
}
void setupMesh() {
    float vertices[] = {
        // الخلف (Normal: 0, 0, -1)
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  
glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
glEnableVertexAttribArray(0);

glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
glEnableVertexAttribArray(1);
glDisableVertexAttribArray(2);
glVertexAttrib3f(2, 0.0f, 1.0f, 0.0f);


    glBindVertexArray(0);
}
public:
glm::mat4 parentMatrix;
bool alphaCutout = false;

Box(glm::vec3 pos = glm::vec3(0.0f), glm::vec3 sz = glm::vec3(1.0f), glm::vec4 col = glm::vec4(1.0f)) {
this->position = pos;
this->size = sz;
this->rotation = glm::vec3(0.0f);
this->color = col;
this->textureID = 0; 
this->parentMatrix=glm::mat4(1.0f);
setupMesh();
}
void setPosition(glm::vec3 newPos) { position = newPos; }
void setPosition(float x, float y, float z) { position = glm::vec3(x, y, z); }

glm::vec3 getpos(){

return position;
}

glm::mat4 getTransformMatrix() const {
    glm::mat4 model = parentMatrix; 
    model = glm::translate(model, position);
    model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, size);
    return model;
}

void move(glm::vec3 offset) { position += offset; }

void setSize(glm::vec3 newSize) { size = newSize; }
void setSize(float w, float h, float d) { size = glm::vec3(w, h, d); }

void setRotation(glm::vec3 rotDegrees) { rotation = rotDegrees; }
void setRotation(float xDeg, float yDeg, float zDeg) { rotation = glm::vec3(xDeg, yDeg, zDeg); }
void rotate(glm::vec3 offsetDegrees) { rotation += offsetDegrees; } // تدوير إضافي

void setColor(glm::vec4 newColor) {
    color = newColor;
    textureID = 0; 
}
void setColor(float r, float g, float b, float alpha = 1.0f) {
    color = glm::vec4(r, g, b, alpha);
    textureID = 0;
}

void setTexture(GLuint texID) {
    textureID = texID;
}

static GLuint loadTexture(const char* path) {
GLuint textureID;
glGenTextures(1, &textureID);

int width, height, nrComponents;
stbi_set_flip_vertically_on_load(true); 
unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);

if (data) {
    GLenum format = GL_RGB;
    if (nrComponents == 1)
        format = GL_RED;
    else if (nrComponents == 3)
        format = GL_RGB;
    else if (nrComponents == 4)
        format = GL_RGBA;

    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
} else {
    std::cout << "Failed to load texture at path: " << path << std::endl;
    stbi_image_free(data);
}

return textureID;
}
void draw(GLuint shaderProgram) {
    glUseProgram(shaderProgram);

  glm::mat4 model = getTransformMatrix();



    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform1i(glGetUniformLocation(shaderProgram, "useWhiteColor"), 0);

    if (textureID != 0) {
        glUniform1i(glGetUniformLocation(shaderProgram, "useObjectColor"), 0);
                glUniform1i(glGetUniformLocation(shaderProgram, "useUnlitTexture"), 1);

         
                glUniform4f(
                    glGetUniformLocation(
                        shaderProgram,
                        "light1_ambient"
                    ),
                    1.0f, 1.0f,1.0f, 1.0f
                );
        glUniform1i(glGetUniformLocation(

   shaderProgram, "useAlphaCutout"), alphaCutout ? 1 : 0); 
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
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
glEnable(GL_CULL_FACE);
    if (color.a < 1.0f && textureID == 0) {
        glDisable(GL_BLEND);
    }
    glUniform1i(glGetUniformLocation(shaderProgram, "useObjectColor"), 0);
    glUniform1i(glGetUniformLocation(shaderProgram, "useUnlitTexture"), 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glUniform1i(glGetUniformLocation(shaderProgram, "useAlphaCutout"), 0);
}

~Box() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}
};
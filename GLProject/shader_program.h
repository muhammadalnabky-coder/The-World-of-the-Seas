
#pragma once

#include "libs/glad_loader_docs.h"

class ShaderProgram
{
public:
    ShaderProgram(
        const char* vertexShaderPath,
        const char* fragmentShaderPath
    );

    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    bool getError() const;
    GLuint getProgram() const;

private:
    GLuint program = 0;
    bool error = false;
};

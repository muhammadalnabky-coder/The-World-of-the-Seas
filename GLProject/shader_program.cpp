
#include "shader_program.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// --------------------------------------------------
// Read shader file
// --------------------------------------------------

static bool readShaderFile(
    const char* path,
    string& source
)
{
    ifstream file(path);

    if (!file.is_open())
    {
        cerr << "\nERROR: Cannot open shader file: "
             << path << endl;

        return false;
    }

    stringstream stream;
    stream << file.rdbuf();

    source = stream.str();

    file.close();

    if (source.empty())
    {
        cerr << "\nERROR: Shader file is empty: "
             << path << endl;

        return false;
    }

    cout << "[SHADER LOADED] " << path << endl;

    return true;
}

// --------------------------------------------------
// Compile shader
// --------------------------------------------------

static GLuint compileShader(
    GLenum shaderType,
    const string& source,
    const char* shaderName
)
{
    GLuint shader = glCreateShader(shaderType);

    if (shader == 0)
    {
        cerr << "ERROR: glCreateShader failed for "
             << shaderName << endl;

        return 0;
    }

    const char* sourcePointer = source.c_str();

    glShaderSource(
        shader,
        1,
        &sourcePointer,
        nullptr
    );

    glCompileShader(shader);

    GLint success = GL_FALSE;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        GLint logLength = 0;

        glGetShaderiv(
            shader,
            GL_INFO_LOG_LENGTH,
            &logLength
        );

        vector<char> infoLog(
            static_cast<size_t>(logLength) + 1,
            '\0'
        );

        glGetShaderInfoLog(
            shader,
            static_cast<GLsizei>(infoLog.size()),
            nullptr,
            infoLog.data()
        );

        cerr << "\n====================================\n";
        cerr << shaderName << " COMPILATION FAILED\n";
        cerr << "====================================\n";
        cerr << infoLog.data() << endl;

        glDeleteShader(shader);

        return 0;
    }

    cout << "[SHADER COMPILED] "
         << shaderName << endl;

    return shader;
}

// --------------------------------------------------
// ShaderProgram constructor
// --------------------------------------------------

ShaderProgram::ShaderProgram(
    const char* vertexShaderPath,
    const char* fragmentShaderPath
)
{
    string vertexSource;
    string fragmentSource;

    // Read vertex shader
    if (!readShaderFile(vertexShaderPath, vertexSource))
    {
        error = true;
        return;
    }

    // Read fragment shader
    if (!readShaderFile(fragmentShaderPath, fragmentSource))
    {
        error = true;
        return;
    }

    // Compile vertex shader
    GLuint vertexShader = compileShader(
        GL_VERTEX_SHADER,
        vertexSource,
        "VERTEX SHADER"
    );

    if (vertexShader == 0)
    {
        error = true;
        return;
    }

    // Compile fragment shader
    GLuint fragmentShader = compileShader(
        GL_FRAGMENT_SHADER,
        fragmentSource,
        "FRAGMENT SHADER"
    );

    if (fragmentShader == 0)
    {
        error = true;

        glDeleteShader(vertexShader);

        return;
    }

    // Create program
    program = glCreateProgram();

    if (program == 0)
    {
        cerr << "ERROR: Failed to create shader program."
             << endl;

        error = true;

        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);

        return;
    }

    // Attach shaders
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    // Link program
    glLinkProgram(program);

    GLint success = GL_FALSE;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        GLint logLength = 0;

        glGetProgramiv(
            program,
            GL_INFO_LOG_LENGTH,
            &logLength
        );

        vector<char> infoLog(
            static_cast<size_t>(logLength) + 1,
            '\0'
        );

        glGetProgramInfoLog(
            program,
            static_cast<GLsizei>(infoLog.size()),
            nullptr,
            infoLog.data()
        );

        cerr << "\n====================================\n";
        cerr << "SHADER PROGRAM LINK FAILED\n";
        cerr << "====================================\n";
        cerr << infoLog.data() << endl;

        error = true;
    }
    else
    {
        cout << "[PROGRAM LINKED SUCCESSFULLY]"
             << endl;
    }

    // Delete shader objects after linking
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (error && program != 0)
    {
        glDeleteProgram(program);
        program = 0;
    }
}

// --------------------------------------------------
// Destructor
// --------------------------------------------------

ShaderProgram::~ShaderProgram()
{
    if (program != 0)
    {
        glDeleteProgram(program);
        program = 0;
    }
}

// --------------------------------------------------
// Get error state
// --------------------------------------------------

bool ShaderProgram::getError() const
{
    return error;
}

// --------------------------------------------------
// Get program ID
// --------------------------------------------------

GLuint ShaderProgram::getProgram() const
{
    return program;
}

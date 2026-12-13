#include "Shader.hpp"

#include <glm/gtc/type_ptr.hpp>

#include <stdexcept>
#include <string>

Shader::Shader(
    const char* vertexSource,
    const char* fragmentSource
)
{
    GLuint vertex = compile(
        GL_VERTEX_SHADER,
        vertexSource
    );

    GLuint fragment;

    try
    {
        fragment = compile(
            GL_FRAGMENT_SHADER,
            fragmentSource
        );
    }
    catch (...)
    {
        glDeleteShader(vertex);
        throw;
    }

    program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);

    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success;

    glGetProgramiv(
        program,
        GL_LINK_STATUS,
        &success
    );

    if (!success)
    {
        char log[2048] = {};

        glGetProgramInfoLog(
            program,
            sizeof(log),
            nullptr,
            log
        );

        glDeleteProgram(program);

        program = 0;

        throw std::runtime_error(
            std::string("Shader linking error: ")
            + log
        );
    }
}

Shader::~Shader()
{
    if (program != 0)
    {
        glDeleteProgram(program);
    }
}

GLuint Shader::compile(
    GLenum type,
    const char* source
)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(
        shader,
        1,
        &source,
        nullptr
    );

    glCompileShader(shader);

    GLint success;

    glGetShaderiv(
        shader,
        GL_COMPILE_STATUS,
        &success
    );

    if (!success)
    {
        char log[2048] = {};

        glGetShaderInfoLog(
            shader,
            sizeof(log),
            nullptr,
            log
        );

        glDeleteShader(shader);

        throw std::runtime_error(
            std::string("Shader compilation error: ")
            + log
        );
    }

    return shader;
}

void Shader::use() const
{
    glUseProgram(program);
}

void Shader::setMat4(
    const char* name,
    const glm::mat4& matrix
) const
{
    glUniformMatrix4fv(
        glGetUniformLocation(program, name),
        1,
        GL_FALSE,
        glm::value_ptr(matrix)
    );
}

void Shader::setVec3(
    const char* name,
    const glm::vec3& value
) const
{
    glUniform3fv(
        glGetUniformLocation(program, name),
        1,
        glm::value_ptr(value)
    );
}

void Shader::setFloat(
    const char* name,
    float value
) const
{
    glUniform1f(
        glGetUniformLocation(program, name),
        value
    );
}
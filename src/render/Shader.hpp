#pragma once

#include <filesystem>
#include <string>
#include <glad/gl.h>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>


class Shader {
public:
    // constructor reads and builds the shader
    Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragPath);
    ~Shader();

    // use/activate the shader
    void use() const;

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // utility uniform functions
    void setBool(const std::string &name, bool value) const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;

private:
    // the program ID
    GLuint programId = 0;
};

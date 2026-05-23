#ifndef COMPUTE_SHADER_H
#define COMPUTE_SHADER_H

#include <glad/glad.h>

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class ComputeShader
{
     public:
          unsigned int ID;
		
          ComputeShader(const char* computePath)
          {
               std::string shaderCode;
               std::ifstream shaderFile;
               shaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
               try
               {
                    shaderFile.open(computePath);
                    std::stringstream shaderStream;
                    shaderStream << shaderFile.rdbuf();
                    shaderFile.close();
                    shaderCode = shaderStream.str();
               }
               catch (std::ifstream::failure e)
               {
                    std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ" << std::endl;
               }
               const char* cShaderCode = shaderCode.c_str();
               
               unsigned int compute;
               // compute shader
               compute = glCreateShader(GL_COMPUTE_SHADER);
               glShaderSource(compute, 1, &cShaderCode, NULL);
               glCompileShader(compute);
               checkCompileErrors(compute, "COMPUTE");

               // shader Program
               ID = glCreateProgram();
               glAttachShader(ID, compute);
               glLinkProgram(ID);
               checkCompileErrors(ID, "PROGRAM");
          }

          ~ComputeShader()
          {
               glDeleteProgram(ID);
          }

          // use/activate the shader
          void use()
          {
               glUseProgram(ID);
          }

          // utility uniform functions
          void setBool(const std::string &name, const bool value) const
          {
               glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
          }
          void setInt(const std::string &name, const int value) const
          {
               glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
          }
          void setFloat(const std::string &name, const float value) const
          {
               glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
          }
          void setMat4(const std::string &name, const glm::mat4 &matrix) const
          {
               glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &matrix[0][0]);
          }

     private:
          void checkCompileErrors(unsigned int shader, const char* type)
          {
               int success;
               char infoLog[1024];
               
               if (type != "PROGRAM")
               {
                    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
                    if (!success)
                    {
                         glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                         std::cout << "Shader compilation error (" << type << "):\n" << infoLog << std::endl;
                    }
               }
               else
               {
                    glGetProgramiv(shader, GL_LINK_STATUS, &success);
                    if (!success)
                    {
                         glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                         std::cout << "Program linking error (" << type << "):\n" << infoLog << std::endl;
                    }
               }
          }
};

#endif
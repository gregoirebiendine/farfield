#ifndef FARFIELD_VBO_H
#define FARFIELD_VBO_H

#define GLM_ENABLE_EXPERIMENTAL

#include <vector>
#include <glad/glad.h>

class VBO {
    GLuint ID{};

    public:
        VBO()
        {
            glGenBuffers(1, &this->ID);
        }

        ~VBO()
        {
            glDeleteBuffers(1, &this->ID);
        }

        template<typename T>
        void addData(const std::vector<T> &v) const
        {
            this->bind();
            const auto sizeBytes = static_cast<GLsizeiptr>(v.size() * sizeof(T));
            glBufferData(GL_ARRAY_BUFFER, sizeBytes, nullptr, GL_STATIC_DRAW);
            glBufferData(GL_ARRAY_BUFFER ,sizeBytes, v.data(), GL_STATIC_DRAW);
        }

        void bind() const
        {
            glBindBuffer(GL_ARRAY_BUFFER, this->ID);
        }

        void unbind() const
        {
            glBindBuffer(GL_ARRAY_BUFFER, 0);
        }

};

#endif

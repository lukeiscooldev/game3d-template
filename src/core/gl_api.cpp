#include "core/gl_api.hpp"

#include <SDL.h>
#include <cstdio>

namespace gl {

void(GL_API_CALL* Viewport)(GLint, GLint, GLsizei, GLsizei) = nullptr;
void(GL_API_CALL* ClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
void(GL_API_CALL* Clear)(GLbitfield) = nullptr;
void(GL_API_CALL* Enable)(GLenum) = nullptr;
void(GL_API_CALL* Disable)(GLenum) = nullptr;
void(GL_API_CALL* BlendFunc)(GLenum, GLenum) = nullptr;
void(GL_API_CALL* CullFace)(GLenum) = nullptr;
void(GL_API_CALL* FrontFace)(GLenum) = nullptr;
void(GL_API_CALL* DepthFunc)(GLenum) = nullptr;
const GLubyte*(GL_API_CALL* GetString)(GLenum) = nullptr;

void(GL_API_CALL* GenVertexArrays)(GLsizei, GLuint*) = nullptr;
void(GL_API_CALL* BindVertexArray)(GLuint) = nullptr;
void(GL_API_CALL* DeleteVertexArrays)(GLsizei, const GLuint*) = nullptr;

void(GL_API_CALL* GenBuffers)(GLsizei, GLuint*) = nullptr;
void(GL_API_CALL* BindBuffer)(GLenum, GLuint) = nullptr;
void(GL_API_CALL* BufferData)(GLenum, GLsizeiptr, const void*, GLenum) = nullptr;
void(GL_API_CALL* BufferSubData)(GLenum, GLintptr, GLsizeiptr, const void*) = nullptr;
void(GL_API_CALL* DeleteBuffers)(GLsizei, const GLuint*) = nullptr;

void(GL_API_CALL* VertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) = nullptr;
void(GL_API_CALL* EnableVertexAttribArray)(GLuint) = nullptr;

void(GL_API_CALL* DrawArrays)(GLenum, GLint, GLsizei) = nullptr;
void(GL_API_CALL* DrawElements)(GLenum, GLsizei, GLenum, const void*) = nullptr;

GLuint(GL_API_CALL* CreateShader)(GLenum) = nullptr;
void(GL_API_CALL* ShaderSource)(GLuint, GLsizei, const GLchar* const*, const GLint*) = nullptr;
void(GL_API_CALL* CompileShader)(GLuint) = nullptr;
void(GL_API_CALL* GetShaderiv)(GLuint, GLenum, GLint*) = nullptr;
void(GL_API_CALL* GetShaderInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*) = nullptr;
void(GL_API_CALL* DeleteShader)(GLuint) = nullptr;

GLuint(GL_API_CALL* CreateProgram)() = nullptr;
void(GL_API_CALL* AttachShader)(GLuint, GLuint) = nullptr;
void(GL_API_CALL* LinkProgram)(GLuint) = nullptr;
void(GL_API_CALL* GetProgramiv)(GLuint, GLenum, GLint*) = nullptr;
void(GL_API_CALL* GetProgramInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*) = nullptr;
void(GL_API_CALL* DeleteProgram)(GLuint) = nullptr;
void(GL_API_CALL* UseProgram)(GLuint) = nullptr;

GLint(GL_API_CALL* GetUniformLocation)(GLuint, const GLchar*) = nullptr;
void(GL_API_CALL* Uniform1i)(GLint, GLint) = nullptr;
void(GL_API_CALL* Uniform1f)(GLint, GLfloat) = nullptr;
void(GL_API_CALL* Uniform2f)(GLint, GLfloat, GLfloat) = nullptr;
void(GL_API_CALL* Uniform3f)(GLint, GLfloat, GLfloat, GLfloat) = nullptr;
void(GL_API_CALL* Uniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
void(GL_API_CALL* UniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*) = nullptr;

void(GL_API_CALL* GenTextures)(GLsizei, GLuint*) = nullptr;
void(GL_API_CALL* BindTexture)(GLenum, GLuint) = nullptr;
void(GL_API_CALL* TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) = nullptr;
void(GL_API_CALL* TexParameteri)(GLenum, GLenum, GLint) = nullptr;
void(GL_API_CALL* GenerateMipmap)(GLenum) = nullptr;
void(GL_API_CALL* ActiveTexture)(GLenum) = nullptr;
void(GL_API_CALL* DeleteTextures)(GLsizei, const GLuint*) = nullptr;

namespace {

template <typename Fn>
bool load_sym(Fn& target, const char* name) {
    target = reinterpret_cast<Fn>(SDL_GL_GetProcAddress(name));
    if (!target) {
        std::fprintf(stderr, "[GL] Failed to load symbol: %s\n", name);
        return false;
    }
    return true;
}

} // namespace

bool load_api() {
    bool ok = true;
    ok &= load_sym(Viewport, "glViewport");
    ok &= load_sym(ClearColor, "glClearColor");
    ok &= load_sym(Clear, "glClear");
    ok &= load_sym(Enable, "glEnable");
    ok &= load_sym(Disable, "glDisable");
    ok &= load_sym(BlendFunc, "glBlendFunc");
    ok &= load_sym(CullFace, "glCullFace");
    ok &= load_sym(FrontFace, "glFrontFace");
    ok &= load_sym(DepthFunc, "glDepthFunc");
    ok &= load_sym(GetString, "glGetString");

    ok &= load_sym(GenVertexArrays, "glGenVertexArrays");
    ok &= load_sym(BindVertexArray, "glBindVertexArray");
    ok &= load_sym(DeleteVertexArrays, "glDeleteVertexArrays");

    ok &= load_sym(GenBuffers, "glGenBuffers");
    ok &= load_sym(BindBuffer, "glBindBuffer");
    ok &= load_sym(BufferData, "glBufferData");
    ok &= load_sym(BufferSubData, "glBufferSubData");
    ok &= load_sym(DeleteBuffers, "glDeleteBuffers");

    ok &= load_sym(VertexAttribPointer, "glVertexAttribPointer");
    ok &= load_sym(EnableVertexAttribArray, "glEnableVertexAttribArray");

    ok &= load_sym(DrawArrays, "glDrawArrays");
    ok &= load_sym(DrawElements, "glDrawElements");

    ok &= load_sym(CreateShader, "glCreateShader");
    ok &= load_sym(ShaderSource, "glShaderSource");
    ok &= load_sym(CompileShader, "glCompileShader");
    ok &= load_sym(GetShaderiv, "glGetShaderiv");
    ok &= load_sym(GetShaderInfoLog, "glGetShaderInfoLog");
    ok &= load_sym(DeleteShader, "glDeleteShader");

    ok &= load_sym(CreateProgram, "glCreateProgram");
    ok &= load_sym(AttachShader, "glAttachShader");
    ok &= load_sym(LinkProgram, "glLinkProgram");
    ok &= load_sym(GetProgramiv, "glGetProgramiv");
    ok &= load_sym(GetProgramInfoLog, "glGetProgramInfoLog");
    ok &= load_sym(DeleteProgram, "glDeleteProgram");
    ok &= load_sym(UseProgram, "glUseProgram");

    ok &= load_sym(GetUniformLocation, "glGetUniformLocation");
    ok &= load_sym(Uniform1i, "glUniform1i");
    ok &= load_sym(Uniform1f, "glUniform1f");
    ok &= load_sym(Uniform2f, "glUniform2f");
    ok &= load_sym(Uniform3f, "glUniform3f");
    ok &= load_sym(Uniform4f, "glUniform4f");
    ok &= load_sym(UniformMatrix4fv, "glUniformMatrix4fv");

    ok &= load_sym(GenTextures, "glGenTextures");
    ok &= load_sym(BindTexture, "glBindTexture");
    ok &= load_sym(TexImage2D, "glTexImage2D");
    ok &= load_sym(TexParameteri, "glTexParameteri");
    ok &= load_sym(GenerateMipmap, "glGenerateMipmap");
    ok &= load_sym(ActiveTexture, "glActiveTexture");
    ok &= load_sym(DeleteTextures, "glDeleteTextures");
    return ok;
}

} // namespace gl

#pragma once

#include <cstddef>
#include <cstdint>

#if defined(_WIN32)
#define GL_API_CALL __stdcall
#else
#define GL_API_CALL
#endif

// Standard OpenGL / OpenGL ES 3.0 scalar types
using GLenum = unsigned int;
using GLboolean = unsigned char;
using GLbitfield = unsigned int;
using GLbyte = signed char;
using GLshort = short;
using GLint = int;
using GLsizei = int;
using GLubyte = unsigned char;
using GLushort = unsigned short;
using GLuint = unsigned int;
using GLfloat = float;
using GLclampf = float;
using GLchar = char;
using GLsizeiptr = std::ptrdiff_t;
using GLintptr = std::ptrdiff_t;

// Standard constants shared by OpenGL 3.3 Core and OpenGL ES 3.0
constexpr GLboolean GL_FALSE = 0;
constexpr GLboolean GL_TRUE = 1;

constexpr GLbitfield GL_DEPTH_BUFFER_BIT = 0x00000100;
constexpr GLbitfield GL_COLOR_BUFFER_BIT = 0x00004000;

constexpr GLenum GL_TRIANGLES = 0x0004;
constexpr GLenum GL_TRIANGLE_FAN = 0x0006;
constexpr GLenum GL_LINES = 0x0001;

constexpr GLenum GL_LESS = 0x0201;
constexpr GLenum GL_LEQUAL = 0x0203;
constexpr GLenum GL_SRC_ALPHA = 0x0302;
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;

constexpr GLenum GL_BACK = 0x0405;
constexpr GLenum GL_CULL_FACE = 0x0B44;
constexpr GLenum GL_DEPTH_TEST = 0x0B71;
constexpr GLenum GL_BLEND = 0x0BE2;
constexpr GLenum GL_CCW = 0x0901;

constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
constexpr GLenum GL_UNSIGNED_INT = 0x1405;
constexpr GLenum GL_FLOAT = 0x1406;

constexpr GLenum GL_TEXTURE_2D = 0x0DE1;
constexpr GLenum GL_RGB = 0x1907;
constexpr GLenum GL_RGBA = 0x1908;
constexpr GLenum GL_NEAREST = 0x2600;
constexpr GLenum GL_LINEAR = 0x2601;
constexpr GLenum GL_NEAREST_MIPMAP_NEAREST = 0x2700;
constexpr GLenum GL_LINEAR_MIPMAP_LINEAR = 0x2703;
constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
constexpr GLenum GL_REPEAT = 0x2901;
constexpr GLenum GL_CLAMP_TO_EDGE = 0x812F;

constexpr GLenum GL_TEXTURE0 = 0x84C0;

constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
constexpr GLenum GL_ELEMENT_ARRAY_BUFFER = 0x8893;
constexpr GLenum GL_STATIC_DRAW = 0x88E4;
constexpr GLenum GL_DYNAMIC_DRAW = 0x88E8;

constexpr GLenum GL_FRAGMENT_SHADER = 0x8B30;
constexpr GLenum GL_VERTEX_SHADER = 0x8B31;
constexpr GLenum GL_COMPILE_STATUS = 0x8B81;
constexpr GLenum GL_LINK_STATUS = 0x8B82;
constexpr GLenum GL_INFO_LOG_LENGTH = 0x8B84;

constexpr GLenum GL_VENDOR = 0x1F00;
constexpr GLenum GL_RENDERER = 0x1F01;
constexpr GLenum GL_VERSION = 0x1F02;

namespace gl {

// Function pointers loaded dynamically at runtime via SDL_GL_GetProcAddress
extern void(GL_API_CALL* Viewport)(GLint x, GLint y, GLsizei width, GLsizei height);
extern void(GL_API_CALL* ClearColor)(GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha);
extern void(GL_API_CALL* Clear)(GLbitfield mask);
extern void(GL_API_CALL* Enable)(GLenum cap);
extern void(GL_API_CALL* Disable)(GLenum cap);
extern void(GL_API_CALL* BlendFunc)(GLenum sfactor, GLenum dfactor);
extern void(GL_API_CALL* CullFace)(GLenum mode);
extern void(GL_API_CALL* FrontFace)(GLenum mode);
extern void(GL_API_CALL* DepthFunc)(GLenum func);
extern const GLubyte*(GL_API_CALL* GetString)(GLenum name);

extern void(GL_API_CALL* GenVertexArrays)(GLsizei n, GLuint* arrays);
extern void(GL_API_CALL* BindVertexArray)(GLuint array);
extern void(GL_API_CALL* DeleteVertexArrays)(GLsizei n, const GLuint* arrays);

extern void(GL_API_CALL* GenBuffers)(GLsizei n, GLuint* buffers);
extern void(GL_API_CALL* BindBuffer)(GLenum target, GLuint buffer);
extern void(GL_API_CALL* BufferData)(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
extern void(GL_API_CALL* BufferSubData)(GLenum target, GLintptr offset, GLsizeiptr size, const void* data);
extern void(GL_API_CALL* DeleteBuffers)(GLsizei n, const GLuint* buffers);

extern void(GL_API_CALL* VertexAttribPointer)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer);
extern void(GL_API_CALL* EnableVertexAttribArray)(GLuint index);

extern void(GL_API_CALL* DrawArrays)(GLenum mode, GLint first, GLsizei count);
extern void(GL_API_CALL* DrawElements)(GLenum mode, GLsizei count, GLenum type, const void* indices);

extern GLuint(GL_API_CALL* CreateShader)(GLenum type);
extern void(GL_API_CALL* ShaderSource)(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length);
extern void(GL_API_CALL* CompileShader)(GLuint shader);
extern void(GL_API_CALL* GetShaderiv)(GLuint shader, GLenum pname, GLint* params);
extern void(GL_API_CALL* GetShaderInfoLog)(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
extern void(GL_API_CALL* DeleteShader)(GLuint shader);

extern GLuint(GL_API_CALL* CreateProgram)();
extern void(GL_API_CALL* AttachShader)(GLuint program, GLuint shader);
extern void(GL_API_CALL* LinkProgram)(GLuint program);
extern void(GL_API_CALL* GetProgramiv)(GLuint program, GLenum pname, GLint* params);
extern void(GL_API_CALL* GetProgramInfoLog)(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
extern void(GL_API_CALL* DeleteProgram)(GLuint program);
extern void(GL_API_CALL* UseProgram)(GLuint program);

extern GLint(GL_API_CALL* GetUniformLocation)(GLuint program, const GLchar* name);
extern void(GL_API_CALL* Uniform1i)(GLint location, GLint v0);
extern void(GL_API_CALL* Uniform1f)(GLint location, GLfloat v0);
extern void(GL_API_CALL* Uniform2f)(GLint location, GLfloat v0, GLfloat v1);
extern void(GL_API_CALL* Uniform3f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2);
extern void(GL_API_CALL* Uniform4f)(GLint location, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3);
extern void(GL_API_CALL* UniformMatrix4fv)(GLint location, GLsizei count, GLboolean transpose, const GLfloat* value);

extern void(GL_API_CALL* GenTextures)(GLsizei n, GLuint* textures);
extern void(GL_API_CALL* BindTexture)(GLenum target, GLuint texture);
extern void(GL_API_CALL* TexImage2D)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void* pixels);
extern void(GL_API_CALL* TexParameteri)(GLenum target, GLenum pname, GLint param);
extern void(GL_API_CALL* GenerateMipmap)(GLenum target);
extern void(GL_API_CALL* ActiveTexture)(GLenum texture);
extern void(GL_API_CALL* DeleteTextures)(GLsizei n, const GLuint* textures);

/// Loads all required OpenGL / OpenGL ES 3.0 functions via SDL_GL_GetProcAddress.
bool load_api();

} // namespace gl

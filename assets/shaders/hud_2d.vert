// 2D HUD vertex shader (supports textured bitmap font and white-tex shapes)
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;

uniform mat4 uOrtho;

out vec2 vUV;

void main() {
    vUV = aUV;
    gl_Position = uOrtho * vec4(aPos, 0.0, 1.0);
}

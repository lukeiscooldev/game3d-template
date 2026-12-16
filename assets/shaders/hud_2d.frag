// 2D HUD fragment shader
in vec2 vUV;

uniform sampler2D uTexture;
uniform vec4 uColor;

out vec4 FragColor;

void main() {
    FragColor = texture(uTexture, vUV) * uColor;
}

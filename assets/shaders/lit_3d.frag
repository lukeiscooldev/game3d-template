// Fragment shader (version header + precision injected at load time)
in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vTexCoord;

uniform sampler2D uTexture;
uniform vec3 uColor;
uniform vec3 uCameraPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uGroundColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

out vec4 FragColor;

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(-uSunDir);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 H = normalize(L + V);

    vec4 texSample = texture(uTexture, vTexCoord);
    vec3 albedo = texSample.rgb * uColor;

    // Hemisphere ambient lighting (sky above, warm ground bounce below)
    float hemi = 0.5 * N.y + 0.5;
    vec3 ambient = mix(uGroundColor, uSkyColor, hemi) * 0.45;

    // Directional diffuse + Blinn-Phong specular
    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * uSunColor * 0.85;

    float spec = pow(max(dot(N, H), 0.0), 32.0);
    vec3 specular = spec * uSunColor * 0.20 * step(0.001, diff);

    vec3 lit = albedo * (ambient + diffuse) + specular;

    // Distance atmospheric fog
    float dist = length(uCameraPos - vWorldPos);
    float fogFactor = clamp((dist - uFogStart) / max(uFogEnd - uFogStart, 0.001), 0.0, 1.0);
    vec3 finalColor = mix(lit, uFogColor, fogFactor);

    FragColor = vec4(finalColor, texSample.a);
}

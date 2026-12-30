// LOVE3D — built-in GLSL ES 3.00 shader sources.
// Zlib license.
#pragma once

namespace love3d
{
namespace shaders
{

// PBR (Cook-Torrance, metallic-roughness) vertex + fragment shaders.
inline const char *pbrVertex = R"GLSL(#version 300 es
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;
uniform mat4 uInstance;

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vUV;

void main()
{
    mat4 model = uInstance * uModel;
    vec4 worldPos = model * vec4(aPosition, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = mat3(transpose(inverse(model))) * aNormal;
    vUV = aUV;
    gl_Position = uProj * uView * worldPos;
}
)GLSL";

inline const char *pbrFragment = R"GLSL(#version 300 es
precision highp float;

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;

uniform vec4 uBaseColor;
uniform float uMetallic;
uniform float uRoughness;
uniform vec3 uEmissive;
uniform vec3 uCameraPos;
uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform float uLightIntensity;

uniform sampler2D uShadowMap;
uniform mat4 uShadowMatrix;

out vec4 fragColor;

const float PI = 3.14159265;

float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return nom / denom;
}

float geometrySchlickGGX(float NdotV, float roughness)
{
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    float nom = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    return nom / denom;
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    return geometrySchlickGGX(NdotV, roughness) * geometrySchlickGGX(NdotL, roughness);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

void main()
{
    vec3 N = normalize(vNormal);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L = normalize(uLightDir);
    vec3 H = normalize(V + L);

    vec3 baseColor = uBaseColor.rgb;
    float metallic = uMetallic;
    float roughness = uRoughness;

    vec3 F0 = vec3(0.04);
    F0 = mix(F0, baseColor, metallic);

    // Direct lighting (Cook-Torrance).
    float NDF = distributionGGX(N, H, roughness);
    float G = geometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    vec3 numerator = NDF * G * F;
    float denom = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denom;

    float NdotL = max(dot(N, L), 0.0);
    vec3 radiance = uLightColor * uLightIntensity;
    vec3 direct = (kD * baseColor / PI + specular) * radiance * NdotL;

    // Simple shadow factor (PCF-free single tap; the backend can upgrade).
    vec4 shadowCoord = uShadowMatrix * vec4(vWorldPos, 1.0);
    shadowCoord.xyz = shadowCoord.xyz / shadowCoord.w * 0.5 + 0.5;
    float shadow = 1.0;
    if (shadowCoord.x >= 0.0 && shadowCoord.x <= 1.0 &&
        shadowCoord.y >= 0.0 && shadowCoord.y <= 1.0 &&
        shadowCoord.z >= 0.0 && shadowCoord.z <= 1.0)
    {
        float depth = texture(uShadowMap, shadowCoord.xy).r;
        shadow = depth >= shadowCoord.z ? 1.0 : 0.2;
    }

    vec3 color = (direct * shadow + uEmissive) * uBaseColor.a;
    // Simple ambient.
    color += baseColor * 0.03;

    // Reinhard tone mapping + gamma.
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));

    fragColor = vec4(color, uBaseColor.a);
}
)GLSL";

inline const char *skyVertex = R"GLSL(#version 300 es
layout(location = 0) in vec3 aPosition;
uniform mat4 uView;
uniform mat4 uProj;
out vec3 vDir;
void main()
{
    vDir = aPosition;
    gl_Position = uProj * mat4(mat3(uView)) * vec4(aPosition, 1.0);
}
)GLSL";

inline const char *skyFragment = R"GLSL(#version 300 es
precision highp float;
in vec3 vDir;
uniform vec3 uZenith;
uniform vec3 uHorizon;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
out vec4 fragColor;
void main()
{
    vec3 d = normalize(vDir);
    float t = smoothstep(-0.1, 0.6, clamp(d.y, -1.0, 1.0));
    vec3 color = mix(uHorizon, uZenith, t);
    float sun = max(dot(d, normalize(uSunDir)), 0.0);
    color += uSunColor * pow(sun, 64.0) * 0.5;
    fragColor = vec4(pow(color, vec3(1.0/2.2)), 1.0);
}
)GLSL";

} // namespace shaders
} // namespace love3d

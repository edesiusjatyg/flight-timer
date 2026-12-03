#version 330 core

in vec3 vWorldPosition;
in vec3 vWorldNormal;
in vec2 vUv;

uniform sampler2D uEarthTexture;
uniform bool uUseTexture;
uniform vec3 uBaseColor;
uniform vec3 uLightDirection;
uniform vec3 uLightColor;
uniform float uAmbient;
uniform float uEmissive;
uniform float uAlpha;

out vec4 fragmentColor;

void main()
{
    vec4 base = uUseTexture ? texture(uEarthTexture, vUv) : vec4(uBaseColor, 1.0);
    vec3 normal = normalize(vWorldNormal);
    float diffuse = max(dot(normal, normalize(uLightDirection)), 0.0);
    vec3 lighting = vec3(uAmbient) + uLightColor * diffuse * (1.0 - uAmbient);
    vec3 litColor = base.rgb * lighting;
    vec3 finalColor = mix(litColor, base.rgb, clamp(uEmissive, 0.0, 1.0));
    fragmentColor = vec4(finalColor, base.a * uAlpha);
}

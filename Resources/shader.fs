#version 330 core

#define MAX_LIGHTS 16

#define LIGHT_POINT       0
#define LIGHT_DIRECTIONAL 1
#define LIGHT_SPOT        2

struct Light
{
    int   type;
    vec3  position;
    vec3  direction;
    vec3  color;
    float intensity;
    float range;
    float innerCutoff;
    float outerCutoff;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColor;

uniform vec3  objectColor;
uniform vec3  viewPos;
uniform float shininess;
uniform float specularStrength;

uniform vec3  ambientColor;
uniform int   lightCount;
uniform Light lights[MAX_LIGHTS];

uniform sampler2D texture1;
uniform bool      useTexture;

vec3 EvaluateLight(Light light, vec3 norm, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir;
    float attenuation = 1.0;

    if (light.type == LIGHT_DIRECTIONAL)
    {
        lightDir = normalize(-light.direction);
    }
    else
    {
        vec3 toLight = light.position - fragPos;
        float dist   = length(toLight);
        lightDir     = (dist > 0.0001) ? (toLight / dist) : vec3(0.0, 1.0, 0.0);

        float r = max(light.range, 0.001);
        float window = clamp(1.0 - pow(dist / r, 4.0), 0.0, 1.0);
        attenuation  = (window * window) / (1.0 + 0.14 * dist + 0.07 * dist * dist);

        if (light.type == LIGHT_SPOT)
        {
            float theta   = dot(lightDir, normalize(-light.direction));
            float epsilon = max(light.innerCutoff - light.outerCutoff, 0.0001);
            float cone    = clamp((theta - light.outerCutoff) / epsilon, 0.0, 1.0);
            attenuation  *= cone;
        }
    }

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = (diff > 0.0) ? pow(max(dot(norm, halfwayDir), 0.0), max(shininess, 1.0)) : 0.0;

    vec3 radiance = light.color * light.intensity * attenuation;
    vec3 diffuse  = diff * radiance;
    vec3 specular = specularStrength * spec * radiance;

    return diffuse + specular;
}

void main()
{
    vec3 baseColor = useTexture
        ? texture(texture1, TexCoord).rgb * objectColor
        : objectColor;

    float normalLen = length(Normal);
    vec3 norm    = (normalLen > 0.0001) ? (Normal / normalLen) : vec3(0.0, 1.0, 0.0);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 lighting = ambientColor;

    int count = min(lightCount, MAX_LIGHTS);
    for (int i = 0; i < count; ++i)
    {
        lighting += EvaluateLight(lights[i], norm, FragPos, viewDir);
    }

    vec3 color = lighting * baseColor;
    // Soft rolloff keeps overlapping colored lights rich instead of clipping flat white
    color = color / (color + vec3(1.0)) * 1.6;
    color = clamp(color, 0.0, 1.0);

    FragColor = vec4(color, 1.0);
}

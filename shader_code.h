#pragma once
const char* quad_vertex_shader = R"(#version 330 core

layout(location = 0) in vec3 aPos; // only vertex positions
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = vec3(worldPos);
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    TexCoords = aTexCoord;
    mat3 normalMatrix = transpose(inverse(mat3(model)));
	Normal = normalize(normalMatrix * aNormal);
}
)";

const char* quad_fragment_shader = R"(#version 330 core

out vec4 FragColor;

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;
uniform sampler2D tex;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

void main()
{
    // diffuse lighting
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    // ambient
    float ambientStrength = 0.1;
    vec3 ambient = ambientStrength * lightColor;

    // specular
    float specularStrength = 1.0;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = specularStrength * spec * lightColor;
float cosTheta = dot(viewDir, Normal);
float fresnel = pow(1.0 - cosTheta, 5.0); // sharper increase at glancing angles

specular *= fresnel;

    // final color
    vec3 objectColor = texture(tex,TexCoords).rgb;
    vec3 result = (ambient + diffuse) * objectColor + specular;
    FragColor = vec4(result, 1.0);
}
)";
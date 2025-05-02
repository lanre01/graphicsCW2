#version 450 core

layout (location = 0) in vec3 vPos;
layout (location = 1) in vec3 vNor;
layout (location = 2) in vec2 vTex;
layout (location = 3) in vec3 vTangent;
layout (location = 4) in vec3 vBitangent;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec3 TangentLightDir;
out vec3 TangentViewPos;
out vec3 TangentFragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 camPos;

void main()
{
    FragPos = vec3(model * vec4(vPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * vNor;
    TexCoords = vTex;
    
    // Calculate TBN matrix for normal mapping
    vec3 T = normalize(mat3(model) * vTangent);
    vec3 B = normalize(mat3(model) * vBitangent);
    vec3 N = normalize(mat3(model) * vNor);
    mat3 TBN = transpose(mat3(T, B, N));
    
    TangentViewPos = TBN * camPos;
    TangentFragPos = TBN * FragPos;
    
    gl_Position = projection * view * model * vec4(vPos, 1.0);
}
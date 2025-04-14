#version 450 core

layout (location = 0) in vec4 vPos;
layout (location = 1) in vec3 vCol;
layout (location = 2) in vec3 vNor;
layout (location = 3) in vec2 vText;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 projectedLightSpaceMatrix;

out vec3 FragPosWorldSpace;
out vec3 nor;
out vec2 TextCoord;
out vec3 col;
//out vec4 FragPosProjectedLightSpaceMatrix;

void main()
{
    FragPosWorldSpace = vec3(model * vPos);
    nor = mat3(transpose(inverse(model))) * vNor;
    FragPosProjectedLightSpaceMatrix = projectedLightSpaceMatrix * model * vPos;
    gl_Position = projection * view * model * vPos;
    TextCoord = vText;
    col = vCol;
}
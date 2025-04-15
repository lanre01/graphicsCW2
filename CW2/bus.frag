#version 450 core

layout(location = 0) out vec4 fColor;

in vec3 FragPosWorldSpace;
in vec3 nor;
in vec3 col;
in vec2 TextCoord;
in vec4 FragPosProjectedLightSpaceMatrix;

uniform sampler2D shadowMap;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;


uniform sampler2D diffuseTexture;

void main()
{
    vec4 texColor = texture(diffuseTexture, TextCoord).rgba;
    
    fColor = texColor;
}
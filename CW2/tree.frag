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

uniform vec3 ambient;
uniform vec3 diffuse;
uniform vec3 specular;
float shininess;
float opacity;


void main()
{
    vec4 texColor = texture(diffuseTexture, TextCoord).rgba;
    
    if (length(texColor.rgb - vec3(1.0)) < 0.01) {
        texColor = vec4(diffuse * specular, 1.0);
    }

    fColor = texColor;
}
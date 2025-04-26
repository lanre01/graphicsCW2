#version 450 core

layout(location = 0) out vec4 fColor;

in vec3 FragPosWorldSpace;
in vec3 nor;
in vec3 col;
in vec2 texCoord;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;
uniform sampler2D diffuseTexture;



void main()
{
    vec3 normal = normalize(nor);                         
    vec3 lightDir = normalize(-lightDirection);           

    float diff = max(dot(normal, lightDir), 0.0);         

    vec3 texColor = texture(diffuseTexture, texCoord).rgb;
    vec3 ambient = 0.05 * texColor;                       
    vec3 diffuse = diff * lightColor * texColor;

    //float spec = pow(max(dot(NcamDirection, NrefLight), 0.0), 128.0);

    fColor = vec4(ambient + diffuse, 1.0);
    //fColor = vec4(diff * lightColor * texColor, 1.0);

}
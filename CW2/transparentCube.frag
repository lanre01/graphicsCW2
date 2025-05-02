#version 450 core

layout (location = 0) out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
in vec3 TangentLightDir;
in vec3 TangentViewPos;
in vec3 TangentFragPos;



uniform sampler2D crossTexture;
uniform vec3 camPos;

void main()
{
    // Sample texture color
    vec4 texColor = texture(crossTexture, TexCoords);
    
    // Basic lighting calculation for some subtle highlights
    vec3 normal = normalize(Normal);
    vec3 viewDir = normalize(camPos - FragPos);
    
    // Ambient lighting
    float ambientStrength = 0.3;
    vec3 ambient = ambientStrength * texColor.rgb;
    
    // Basic diffuse lighting (using an upward light direction as default)
    vec3 lightDir = normalize(vec3(0.0, 1.0, 0.0));
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuse = diff * texColor.rgb;
    
    // Specular highlights
    float specularStrength = 0.3;
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * vec3(1.0);
    
    // Final color calculation
    vec3 result = ambient + diffuse + specular;
    
    // We keep the alpha from the texture for transparency
    FragColor = vec4(result, texColor.a);
}
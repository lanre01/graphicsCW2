#version 450 core

layout(location = 0) out vec4 fColor;

in vec3 FragPosWorldSpace;
in vec3 nor;
in vec3 col;
in vec2 TextCoord;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;
uniform sampler2D diffuseTexture;

// Common lighting calculations
struct LightingComponents {
    float ambient;
    float diffuse;
    float specular;
    float attenuation;
};

LightingComponents CalculateDirectionalLight()
{
    LightingComponents l;
    l.ambient = 0.1;
    
    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(-lightDirection);
    l.diffuse = max(0.0, dot(Nnor, Nto_light));

    vec3 Nfrom_light = normalize(lightDirection); 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = camPos - FragPosWorldSpace;
    vec3 NcamDirection = normalize(camDirection);
    
    l.specular = pow(max(dot(NcamDirection, NrefLight), 0.0), 128.0);
    l.attenuation = 1.0; // No attenuation for directional light
    
    return l;
}

LightingComponents CalculatePositionalLight() 
{
    LightingComponents l;
    l.ambient = 0.1;
    
    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(lightPos - FragPosWorldSpace);
    l.diffuse = max(0.0, dot(Nnor, Nto_light));
    
    vec3 Nfrom_light = -Nto_light; 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = camPos - FragPosWorldSpace;
    vec3 NcamDirection = normalize(camDirection);
    
    l.specular = pow(max(dot(NcamDirection, NrefLight), 0.0), 128.0);
    float d = length(lightPos - FragPosWorldSpace);
    l.attenuation = 1.0 / (1.0 + (0.05 * d) + (0.002 * pow(d, 2)));
    
    return l;
}

LightingComponents CalculateSpotLight()
{
    LightingComponents l;
    l.ambient = 0.1;
    
    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(lightPos - FragPosWorldSpace);
    l.diffuse = max(0.0, dot(Nnor, Nto_light));
    
    vec3 Nfrom_light = -Nto_light; 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = camPos - FragPosWorldSpace;
    vec3 NcamDirection = normalize(camDirection);
    
    l.specular = pow(max(dot(NcamDirection, NrefLight), 0.0), 128.0);
    float d = length(lightPos - FragPosWorldSpace);
    l.attenuation = 1.0 / (1.0 + (0.05 * d) + (0.002 * pow(d, 2)));

    float phi = cos(radians(45.0));
    vec3 NSpotDir = normalize(lightDirection);
    float theta = dot(Nfrom_light, NSpotDir);
    
    // Apply spotlight cone effect
    if(theta <= phi) {
        l.diffuse = 0.0;
        l.specular = 0.0;
    }
    
    return l;
}

void main()
{
    // Sample the texture
    vec4 texColor = texture(diffuseTexture, TextCoord);
    
    // Calculate lighting (choose one method)
    LightingComponents light;
    
    // Uncomment the lighting type you want to use:
    light = CalculateDirectionalLight();     // Directional light
    //light = CalculatePositionalLight();      // Point light
    //light = CalculateSpotLight();             // Spotlight
    
    // Combine texture with lighting
    vec3 ambient = light.ambient * texColor.rgb;
    vec3 diffuse = light.diffuse * texColor.rgb * lightColor;
    vec3 specular = light.specular * lightColor;
    
    // Apply attenuation
    vec3 result = (ambient + diffuse + specular) * light.attenuation;
    
    // Optionally include vertex color
    // result *= col;
    
    fColor = vec4(result, texColor.a);
}
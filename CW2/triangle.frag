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

// Common lighting calculations
struct LightingComponents {
    float ambient;
    float diffuse;
    float specular;
    float attenuation;
};

float shadowOnFragment(vec4 FragPosProjectedLightSpaceMatrix)
{
    vec3 ndc = FragPosProjectedLightSpaceMatrix.xyz / FragPosProjectedLightSpaceMatrix.w;
    vec3 ss = (ndc + 1) * 0.5;

    float fragDepth = ss.z;
    
    float litDepth = texture(shadowMap, ss.xy).r;

    vec3 Nnor = normalize(nor);
    vec3 NtoLight = normalize(-lightDirection);
    float bias = max(0.05 * (1.0 - dot(Nnor, NtoLight)), 0.005);

    float shadow = 0.0f;
    shadow = fragDepth > (litDepth + bias) ? 1.0 : 0.0;

    //if(fragDepth > 1)
        //shadow = 0.0f;

    return shadow;
}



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
    //l.attenuation = 1.0 / (1.0 + (0.05 * d) + (0.002 * pow(d, 2)));
    l.attenuation = 1.0 / (0.001 + 0.0001 * d);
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
    //l.attenuation = 1.0 / (1.0 + (0.05 * d) + (0.002 * pow(d, 2)));
    l.attenuation = 1.0 / (0.001 + 0.0001 * d);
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
    vec4 texColor = texture(diffuseTexture, TextCoord).rgba;
    
    LightingComponents light;

    light = CalculateDirectionalLight();     
    //light = CalculatePositionalLight();      
    //light = CalculateSpotLight();            
    
    
    vec3 ambient = light.ambient * texColor.rgb;
    vec3 diffuse = light.diffuse * texColor.rgb * lightColor;
    vec3 specular = light.specular * lightColor;
    
   
    //vec3 result = (ambient + diffuse + specular) * light.attenuation;
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    vec3 result = ambient + ((1-shadow)*(diffuse + specular));

    
    
    //vec3 result = texColor.rgb * (0.1 + 0.9 * (1.0 - shadow)); // Simple ambient + shadow
   

    fColor = vec4(result, texColor.a);
}
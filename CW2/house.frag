#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 col;
in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;
in vec2 texCoord;

uniform sampler2D shadowMap;
uniform sampler2D diffuseTexture;
uniform samplerCube cubeMap;

uniform float far_plane;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;

uniform vec3 ambient;
uniform vec3 diffuse;
uniform vec3 specular;
uniform float shininess;
uniform float opacity;

uniform vec3 bulbColor;
uniform vec3 bulbPos;
uniform float bulbLightRadius;
uniform float bulbPower;
uniform float bulbEfficiency; 

float PI = 3.142;


float bulbShadowOnFragment(vec3 fragPos)
{
    vec3 fragToLight = fragPos - bulbPos; 
    float currentDepth = length(fragToLight);  
    float shadow  = 0.0;
    float bias    = 2.0; 
    float samples = 4.0;
    float offset  = 0.1;
    for(float x = -offset; x < offset; x += offset / (samples * 0.5))
    {
        for(float y = -offset; y < offset; y += offset / (samples * 0.5))
        {
            for(float z = -offset; z < offset; z += offset / (samples * 0.5))
            {
                float closestDepth = texture(cubeMap, fragToLight + vec3(x, y, z)).r; 
                closestDepth *= far_plane;   // undo mapping [0;1]
                if(currentDepth - bias > closestDepth)
                    shadow += 1.0;
            }
        }
    }
    shadow /= (samples * samples * samples);

    /*vec3 fragToLight = fragPos - bulbPos; 
    float closestDepth = texture(cubeMap, fragToLight).r;
    closestDepth *= far_plane;  
    float currentDepth = length(fragToLight);  
    vec3 normal = normalize(nor);
    vec3 lightDir = normalize(bulbPos - fragPos);
    float bias = max(0.05 * (1.0 - dot(normal, lightDir)), 0.005);
    float shadow = currentDepth -  bias > closestDepth ? 1.0 : 0.0; */

    return shadow;
}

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

    if(fragDepth > 1)
        shadow = 0.0f;

    return shadow;
}

vec3 CalculateDirectionalIllumination()
{
    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(-lightDirection);

    float diffuseStrength = max(0.0, dot(Nnor, Nto_light));
   

    vec3 Nfrom_light = normalize(lightDirection); 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = normalize(camPos - FragPosWorldSpace);
    vec3 NcamDirection = normalize(camDirection);

    float specularStrength = pow(max(dot(NcamDirection, NrefLight), 0.0), shininess);
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);

    vec3 finalIllumination = ambient + ((1 - shadow) * (diffuseStrength * diffuse) + (specularStrength * specular));
    
    return finalIllumination;
}


vec3 CalculatePositionalIllumination() {
    vec3 Nnor = -normalize(nor);  
    vec3 Nto_light = normalize(bulbPos - FragPosWorldSpace);
    float diffuseStrength = max(0.0, dot(Nnor, Nto_light));

    vec3 Nfrom_light = -Nto_light; 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = camPos - FragPosWorldSpace;

    vec3 NcamDirection = normalize(camDirection);

    float specularStrength = pow(max(dot(NcamDirection, NrefLight), 0.0), shininess);
    float d = length(bulbPos - FragPosWorldSpace);

    vec3 lightDir = normalize((bulbPos + 0.01*Nnor) - FragPosWorldSpace);
    float distance = length(bulbPos - FragPosWorldSpace);
    
    if (distance > bulbLightRadius) return vec3(0.0);

    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    vec3 phong = (ambient + (diffuseStrength * diffuse) + (specularStrength * specular)) * attenuation * bulbColor; 

    return phong;
}




vec4 calculateColorBulb()
{
    vec3 lightVec = bulbPos - FragPosWorldSpace;
    float distance = length(lightVec);
    vec3 lightDir = lightVec / distance; // Normalized direction
    
    if(distance > bulbLightRadius) {
        return vec4(0.1 * texture(diffuseTexture, texCoord).rgb, 1.0); // Ambient only
    }
    
    vec3 color = texture(diffuseTexture, texCoord).rgb;
    vec3 normal = normalize(nor);
    
    vec3 ambientVec = 0.1 * color;
    
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuseVec = diff * bulbColor * color;
    
    vec3 viewDir = normalize(camPos - FragPosWorldSpace);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);
    vec3 specularVec = spec * bulbColor * specular;
    
    float shadow = bulbShadowOnFragment(FragPosWorldSpace);

    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;
    attenuation = clamp(attenuation, 0.0, 1.0);

    vec3 lighting = ambientVec + attenuation * ((1 - shadow) * (diffuseVec + specularVec));
    
    return vec4(lighting, opacity);
}


void main()
{

    fColour = calculateColorBulb();
}
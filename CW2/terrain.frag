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

uniform vec3 bulbColor;
uniform vec3 bulbPos;
uniform float bulbLightRadius;
uniform float bulbPower;
uniform float bulbEfficiency; 

float PI = 3.142;
float ambient = 0.3;
float shininess = 30;

float bulbShadowOnFragment(vec3 fragPos)
{
    vec3 fragToLight = fragPos - bulbPos; 
    float closestDepth = texture(cubeMap, fragToLight).r;
    closestDepth *= far_plane;  
    float currentDepth = length(fragToLight);  
    float bias = 0.05; 
    float shadow = currentDepth -  bias > closestDepth ? 1.0 : 0.0; 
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
    vec3 color = texture(diffuseTexture, texCoord).rgb;
    vec3 Nnor = normalize(nor);
    vec3 ambientVec = ambient * color; 

    vec3 Nto_light = normalize(-lightDirection);

    float diffuseStrength = max(0.0, dot(Nnor, Nto_light));
    
    

    vec3 Nfrom_light = normalize(lightDirection); 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = normalize(camPos - FragPosWorldSpace);
    vec3 NcamDirection = normalize(camDirection);

    float specularStrength = pow(max(dot(NcamDirection, NrefLight), 0.0), shininess);
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);

    float finalIllumination = ambient + ((1 - shadow) * (diffuseStrength + specularStrength));
    
    return vec3(finalIllumination);
}


vec3 CalculatePositionalIllumination() {

    float distance = length(bulbPos - FragPosWorldSpace);
    
    if (distance > bulbLightRadius) {
            return vec3(0.0);
        }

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
    

    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    vec3 phong = (ambient + diffuseStrength + specularStrength) * attenuation * bulbColor; 

    return phong;
}

/*vec4 calculateColorBulb()
{
    float distance = length(bulbPos - FragPosWorldSpace);
    vec3 color = texture(diffuseTexture, texCoord).rgb;
    vec3 normal = normalize(nor);
    vec3 ambientVec = ambient * color;

    vec3 lightDir = normalize(lightPos - FragPosWorldSpace);
    //diffuse
    float diff = max(dot(lightDir, normal), 0.0);
    vec3 diffuseVec = diff * bulbColor;

    vec3 viewDir = normalize(camPos - FragPosWorldSpace);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = 0.0f;
    vec3 halfwayDir = normalize(lightDir + viewDir);  
    spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);
    vec3 specularVec = spec * bulbColor; 

    float shadow = bulbShadowOnFragment(FragPosWorldSpace);
    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;
    vec3 lighting = ((ambientVec + (1.0 - shadow) * (diffuseVec + specularVec)) * attenuation) * color;

    return vec4(lighting, 1.0);
}
*/

vec4 calculateColorBulb()
{
    vec3 lightVec = bulbPos - FragPosWorldSpace;
    float distance = length(lightVec);
    vec3 lightDir = lightVec / distance; 
    
    vec3 color = texture(diffuseTexture, texCoord).rgb;

    if(distance > bulbLightRadius) {
        return vec4(color, 1.f);
    }
    
    // Surface properties
    
    vec3 normal = normalize(nor);
    
    // Ambient component
    vec3 ambientVec = 0.1 * color;
    
    // Diffuse component - only affects surfaces facing the light
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuseVec = diff * bulbColor * color;
    
    // Specular component
    vec3 viewDir = normalize(camPos - FragPosWorldSpace);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);
    vec3 specularVec = spec * bulbColor;
    
    float shadow = bulbShadowOnFragment(FragPosWorldSpace);

    // Physical light attenuation
    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    attenuation = clamp(attenuation, 0.0, 1.0);
    float falloff = 1.0 - smoothstep(bulbLightRadius*0.8, bulbLightRadius, distance);
    attenuation *= falloff;
    // Combine lighting
    vec3 lighting = ambientVec + attenuation * (1 - shadow) * (diffuseVec + specularVec);
    
    return vec4(lighting, 1.f);
}


float CalculateSpotIllumination()
{
    float ambient = 0.1;

    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(lightPos - FragPosWorldSpace);
    float diffuse = max(0.0, dot(Nnor, Nto_light));

    vec3 Nfrom_light = -Nto_light; 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = camPos - FragPosWorldSpace;
    
    vec3 NcamDirection = normalize(camDirection);


    
    float specular = pow(max(dot(NcamDirection, NrefLight), 0.0), 128.0);
    float d = length(lightPos - FragPosWorldSpace);
    
    float attenuation = 1.0 / (1.0 + (0.05 * d) + (0.002 * pow(d, 2)));

    float phi = cos(radians(15.f));
    vec3 NSpotDir =  normalize(lightDirection);
    float theta = dot(Nfrom_light, NSpotDir);
    float phong;
    if (theta > phi)
    {
        phong =  (ambient + diffuse + specular) * attenuation;
    }
    else 
    {
        phong = ambient * attenuation;
    }

    return phong;

}



void main()
{
    
    // Calculate both lighting contributions
    vec3 directionalLight = CalculateDirectionalIllumination();
    vec3 pointLight = CalculatePositionalIllumination();
   
    vec4 dtexture = texture(diffuseTexture, texCoord);

    vec3 totalLight = (directionalLight + pointLight) * lightColor;
    vec3 finalColor = dtexture.rgb * totalLight; 

    //fColour = vec4(finalColor, dtexture.a);
    fColour = calculateColorBulb();
}
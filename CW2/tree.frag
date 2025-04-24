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


uniform vec3 ambient;
uniform vec3 diffuse;
uniform vec3 specular;
uniform float shininess;
uniform float opacity;

float PI = 3.142;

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
    // --- Normalize vectors ---
    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(-lightDirection); // Direction TO light
    
    // --- Sample texture ---
    vec4 texColor = texture(diffuseTexture, texCoord);
    
    // --- Ambient (texture * ambient uniform) ---
    vec3 ambientTerm = ambient * texColor.rgb;
    
    // --- Diffuse (Lambertian) ---
    float diffuseFactor = max(0.0, dot(Nnor, Nto_light));
    vec3 diffuseTerm = diffuse * diffuseFactor * texColor.rgb;
    
    // --- Specular (Blinn-Phong) ---
    vec3 viewDir = normalize(camPos - FragPosWorldSpace);
    vec3 halfwayDir = normalize(Nto_light + viewDir);
    float specularFactor = pow(max(dot(Nnor, halfwayDir), 0.0), shininess);
    vec3 specularTerm = specular * specularFactor;
    
    // --- Shadow Calculation ---
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    
    // --- Final Lighting ---
    vec3 lighting = ambientTerm + (1.0 - shadow) * (diffuseTerm + specularTerm);
    
    return lighting;
}



vec4 calculateColorBulb()
{
    // Calculate distance and direction to light
    vec3 lightVec = bulbPos - FragPosWorldSpace;
    float distance = length(lightVec);
    vec3 lightDir = lightVec / distance; // Normalized direction
    
    // Early exit if beyond light radius
    if(distance > bulbLightRadius) {
        return vec4(0.1 * texture(diffuseTexture, texCoord).rgb, 1.0); // Ambient only
    }
    
    // Surface properties
    vec3 color = texture(diffuseTexture, texCoord).rgb;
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
    vec3 specularVec = spec * bulbColor * specular;
    
    // Physical light attenuation
    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    attenuation = clamp(attenuation, 0.0, 1.0);
    float falloff = 1.0 - smoothstep(bulbLightRadius*0.8, bulbLightRadius, distance);
    attenuation *= falloff;
    float shadow = bulbShadowOnFragment(FragPosWorldSpace);

    // Combine lighting
    vec3 lighting = (ambientVec + (diffuseVec + specularVec))* attenuation;
    //vec3 lighting = (ambientVec + (1.0 - shadow) * (diffuseVec + specularVec)) * attenuation; 
    return vec4(lighting, opacity);
}



void main()
{
    
    fColour = calculateColorBulb();
}






 
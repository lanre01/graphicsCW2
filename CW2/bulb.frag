#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 col;
in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;


uniform sampler2D shadowMap;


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
    
   
    
    // --- Ambient (texture * ambient uniform) ---
    vec3 ambientTerm = ambient; 
    
    // --- Diffuse (Lambertian) ---
    float diffuseFactor = max(0.0, dot(Nnor, Nto_light));
    vec3 diffuseTerm = diffuse * diffuseFactor;
    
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

vec3 CalculatePositionalIllumination() {
    vec3 Nnor = -normalize(nor);  // Flip normals for bulb
    vec3 lightDir = normalize((bulbPos + 0.01*Nnor) - FragPosWorldSpace);
    float distance = length(bulbPos - FragPosWorldSpace);
    
    if (distance > bulbLightRadius) return vec3(0.0);

    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    // Lighting terms
    vec3 ambientTerm = ambient * bulbColor;
    
    float diffuseFactor = max(0.0, dot(Nnor, lightDir));
    vec3 diffuseTerm = diffuse * bulbColor * diffuseFactor;
    
    vec3 viewDir = normalize(camPos - FragPosWorldSpace);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float specularFactor = pow(max(0.0, dot(Nnor, halfwayDir)), shininess*shininess);
    vec3 specularTerm = specular * bulbColor * specularFactor;

    // Combine with attenuation
    return (ambientTerm + diffuseTerm + specularTerm) * attenuation;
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
    //vec3 lighting = CalculateDirectionalIllumination();
    vec3 lighting = CalculatePositionalIllumination();
    vec3 finalColor = lighting;
    
    fColour = vec4(finalColor, opacity);
    //fColour = vec4(bulbColor, 1.0); 
}

/*
vec3 tonemapped = lighting / (lighting + vec3(1.0));
fColour = vec4(tonemapped, 1.0);
*/




 
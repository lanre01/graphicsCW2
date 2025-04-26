#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;
in vec2 texCoord;


uniform sampler2D shadowMap;
uniform samplerCube cubeMap;
uniform sampler2D diffuseTexture;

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

float PI = 3.14159265359;
float ambient = 0.5;
float shininess = 10;

float metallic = 1.0;
float roughness = 0.5;
float ao = 1.0;
float moonIntensity = 20;

void pbr();
vec3 calculateBulbIllum();
vec3 calculateMoonLight();


float shadowOnFragment(vec4 FragPosProjectedLightSpaceMatrix)
{
    vec3 ndc = FragPosProjectedLightSpaceMatrix.xyz / FragPosProjectedLightSpaceMatrix.w;
    vec3 ss = (ndc + 1) * 0.5;

    float fragDepth = ss.z;
    
    float litDepth = texture(shadowMap, ss.xy).r;

    vec3 Nnor = normalize(nor);
    vec3 NtoLight = normalize(-lightDirection);
    float bias = max(0.05 * (1.0 - dot(Nnor, NtoLight)), 0.05);

    float shadow = 0.0f;
    shadow = fragDepth > (litDepth + bias) ? 1.0 : 0.0;

    if(fragDepth > 1)
        shadow = 0.0f;

    return shadow;
}

float bulbShadowOnFragment(vec3 fragPos)
{
    vec3 fragToLight = fragPos - bulbPos; 
    float currentDepth = length(fragToLight);  
    float shadow  = 0.0;
    float bias    = 5.0; 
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
    float bias = max(0.05 * (1.0 - dot(normal, lightDir)), 0.05);
    float shadow = currentDepth -  bias > closestDepth ? 1.0 : 0.0; */

    return shadow;
}

vec3 calculateColorBulb()
{
    vec3 lightVec = bulbPos - FragPosWorldSpace;
    float distance = length(lightVec);
    vec3 lightDir = lightVec / distance; 
    
    vec3 color = texture(diffuseTexture, texCoord).rgb;

    if(distance > bulbLightRadius) {
        return color;
    }
    
   
    
    vec3 normal = normalize(nor);
    
    
    vec3 ambientVec = ambient * color;
    
   
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 diffuseVec = diff * bulbColor * color;
    
    
    vec3 viewDir = normalize(camPos - FragPosWorldSpace);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);
    vec3 specularVec = spec * bulbColor;
    
    float shadow = bulbShadowOnFragment(FragPosWorldSpace);

    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    attenuation = clamp(attenuation, 0.0, 1.0);
    float falloff = 1.0 - smoothstep(bulbLightRadius*0.8, bulbLightRadius, distance);
    attenuation *= falloff;
    
    vec3 lighting = (ambientVec + (1.0 - shadow) * (diffuseVec + specularVec)) * attenuation; 
    
    return lighting;
}

/*vec3 CalculateDirectionalIllumination()
{
    vec3 color = texture(diffuseTexture, texCoord).rgb;
    vec3 Nnor = normalize(nor);
    vec3 ambientVec = ambient * color; 

    vec3 Nto_light = normalize(-lightDirection);

    float diffuseStrength = max(0.0, dot(Nnor, Nto_light));
    
    //if (diffuseStrength <= 0.0)
        //return vec3(0.f);

    vec3 diffuse = diffuseStrength * lightColor * color;

    vec3 Nfrom_light = normalize(lightDirection); 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = normalize(camPos - FragPosWorldSpace);
    vec3 NcamDirection = normalize(camDirection);

    float specularStrength = pow(max(dot(NcamDirection, NrefLight), 0.0), shininess);

    vec3 specular = specularStrength * lightColor;
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);

    if(shadow > 0.0f)
        return vec3(0.f);

    //float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    float bulbShadow = bulbShadowOnFragment(FragPosWorldSpace);

    // Factor in both shadows
    float totalShadowFactor = max(shadow, bulbShadow); // Ensures both affect shading

    vec3 finalIllumination = ambientVec + (1.0 - totalShadowFactor) * (diffuse + specular);
    
    return finalIllumination;
}*/

vec3 CalculateDirectionalIllumination()
{
    vec3 color = texture(diffuseTexture, texCoord).rgb;
    vec3 Nnor = normalize(nor);
    vec3 ambientVec = ambient * color; 

    vec3 Nto_light = normalize(-lightDirection);
    float diffuseStrength = max(dot(Nnor, Nto_light), 0.0);
    vec3 diffuse = diffuseStrength * lightColor * color;

    vec3 NrefLight = reflect(normalize(lightDirection), Nnor);
    vec3 camDirection = normalize(camPos - FragPosWorldSpace);
    float specularStrength = pow(max(dot(camDirection, NrefLight), 0.0), shininess);
    vec3 specular = specularStrength * lightColor;

    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);

    // Combine ambient with shadow-adjusted diffuse and specular
    vec3 finalIllumination = ambientVec + (1.0 - shadow) * (diffuse + specular);
    return finalIllumination;
}



void main()
{
    //vec3 bc = calculateColorBulb();
    //vec3 di = CalculateDirectionalIllumination();

    //fColour = vec4(bc+di, 1.f); 
    //pbr();
    vec3 mc = calculateMoonLight();
    vec3 bc = calculateBulbIllum();

    fColour = vec4(mc+bc, 1.f);
}


vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float DistributionGGX(vec3 N, vec3 H, float a)
{
    float a2     = a*a;
    float NdotH  = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;
	
    float nom    = a2;
    float denom  = (NdotH2 * (a2 - 1.0) + 1.0);
    denom        = PI * denom * denom;
	
    return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float k)
{
    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;
	
    return nom / denom;
}
  
float GeometrySmith(vec3 N, vec3 V, vec3 L, float k)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx1 = GeometrySchlickGGX(NdotV, k);
    float ggx2 = GeometrySchlickGGX(NdotL, k);
	
    return ggx1 * ggx2;
}


void pbr()
{
    
    vec3 F0 = vec3(0.04);
    vec3 albedo = texture(diffuseTexture, texCoord).rgb;
    vec3 N = normalize(nor); 
    vec3 V = normalize(camPos - FragPosWorldSpace);
    F0 = mix(F0, albedo, metallic);

    vec3 Lo = vec3(0.0);

    // loop
    // direcitional light
    vec3 L = normalize(lightPos - FragPosWorldSpace);
    vec3 H = normalize(V + L);
    float distance    = length(lightPos - FragPosWorldSpace);
    float attenuation = 1.0 / (distance * distance);
    vec3 radiance     = lightColor ;//* attenuation;

    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    float NDF = DistributionGGX(N, H, roughness);       
    float G   = GeometrySmith(N, V, L, roughness);   
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0)  + 0.0001;
    vec3 specular = numerator / denominator;  
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
  
    kD *= 1.0 - metallic;	
    float NdotL = max(dot(N, L), 0.0);        
    vec3 lightContribution = (kD * albedo / PI + specular) * radiance * NdotL;
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    lightContribution *= (1.0-shadow);
    Lo += lightContribution;

  
    vec3 ambient = vec3(0.03) * albedo * ao;
    vec3 color   = ambient + Lo; 
    fColour = vec4(color, 1.0f);
    
}

vec3 calculateMoonLight()
{
    vec3 F0 = vec3(0.04);
    vec3 albedo = texture(diffuseTexture, texCoord).rgb;
    vec3 N = normalize(nor); 
    vec3 V = normalize(camPos - FragPosWorldSpace);
    F0 = mix(F0, albedo, metallic);


    vec3 L = normalize(lightPos - FragPosWorldSpace);
    vec3 H = normalize(V + L);
    float distance    = length(lightPos - FragPosWorldSpace);
    vec3 radiance     = lightColor * moonIntensity;

    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    float NDF = DistributionGGX(N, H, roughness);       
    float G   = GeometrySmith(N, V, L, roughness);   
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0)  + 0.0001;
    vec3 specular = numerator / denominator;  
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
  
    kD *= 1.0 - metallic;	
    float NdotL = max(dot(N, L), 0.0);        
    vec3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    Lo *= (1.0-shadow);


    vec3 ambient = vec3(0.1) * albedo * ao;
    vec3 color   = ambient + Lo; 
    return color;
}

vec3 calculateBulbIllum()
{
    vec3 F0 = vec3(0.04);
    vec3 albedo = texture(diffuseTexture, texCoord).rgb;
    vec3 N = normalize(nor); 
    vec3 V = normalize(camPos - FragPosWorldSpace);
    F0 = mix(F0, albedo, metallic);

    vec3 L = normalize(lightPos - FragPosWorldSpace);
    vec3 H = normalize(V + L);
    float distance    = length(bulbPos - FragPosWorldSpace);
    float attenuation = bulbPower / (4.0 * PI * distance * distance) * bulbEfficiency;

    attenuation = clamp(attenuation, 0.0, 1.0);
    float falloff = 1.0 - smoothstep(bulbLightRadius*0.8, bulbLightRadius, distance);
    attenuation *= falloff;

    vec3 radiance = bulbColor * attenuation;

    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    float NDF = DistributionGGX(N, H, roughness);       
    float G   = GeometrySmith(N, V, L, roughness);   
    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0)  + 0.0001;
    vec3 specular = numerator / denominator;  
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;	
    float NdotL = max(dot(N, L), 0.0);        
    vec3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;
    float shadow = bulbShadowOnFragment(FragPosWorldSpace);
    Lo *= (1.0-shadow);

    vec3 ambient = vec3(0.1) * albedo * ao;
    vec3 color   = ambient + Lo; 

    return color;
}


#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 col;
in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;
in vec2 texCoord;
in mat3 TBN;

uniform sampler2D shadowMap;
uniform sampler2D diffuseTexture;
uniform samplerCube cubeMap;
uniform sampler2D normalMap;


uniform float far_plane;
uniform float camera_far_plane;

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


float metallic = 0.2;
float roughness = 1.0;
float ao = .80;
float moonIntensity = 20;
float PI = 3.14159265359;


vec3 calculateBulbIllum(vec3 normal);
vec3 calculateMoonLight(vec3 normal);
float shadowOnFragment(vec4 FragPosProjectedLightSpaceMatrix, vec3 normal);
float bulbShadowOnFragment(vec3 fragPos);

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

void main()
{
    vec3 normal = texture(normalMap, texCoord).rgb;
    normal = normalize(normal * 2.0 - 1.0);
    vec3 worldNormal = normalize(TBN * normal);

    vec3 mc = calculateMoonLight(worldNormal);
    vec3 bc = calculateBulbIllum(worldNormal);

    fColour = vec4(mc+bc, 1.f);
}



vec3 calculateMoonLight(vec3 normal)
{
    vec3 F0 = vec3(0.04);
    vec3 albedo = texture(diffuseTexture, texCoord).rgb;
    vec3 N = normal; 
    vec3 V = normalize(camPos - FragPosWorldSpace);
    F0 = mix(F0, albedo, metallic);


    vec3 L = normalize(lightPos - FragPosWorldSpace);
    vec3 H = normalize(V + L);
    float distance    = length(lightPos - FragPosWorldSpace);
    vec3 radiance     = lightColor;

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
    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix, N);
    Lo *= (1.0-shadow);


    vec3 ambient = vec3(0.3) * albedo * ao;
    vec3 color   = ambient + Lo; 
    return color;
}

vec3 calculateBulbIllum(vec3 normal)
{
    vec3 F0 = vec3(0.04);
    vec3 albedo = texture(diffuseTexture, texCoord).rgb;
    vec3 N = normal; 
    vec3 V = normalize(camPos - FragPosWorldSpace);
    F0 = mix(F0, albedo, metallic);

    vec3 L = normalize(bulbPos - FragPosWorldSpace);
    vec3 H = normalize(V + L);
    float distance = length(bulbPos - FragPosWorldSpace);
    float attenuation = (bulbPower / (PI * distance * distance)) * bulbEfficiency;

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

    vec3 ambient = vec3(0.03) * albedo * ao;
    vec3 color   = ambient + Lo; 

    return color;
}


float shadowOnFragment(vec4 FragPosProjectedLightSpaceMatrix, vec3 normal)
{
    vec3 ndc = FragPosProjectedLightSpaceMatrix.xyz / FragPosProjectedLightSpaceMatrix.w;
    vec3 ss = (ndc + 1) * 0.5;

    float fragDepth = ss.z;
    
    float litDepth = texture(shadowMap, ss.xy).r;

    vec3 Nnor = normal;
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








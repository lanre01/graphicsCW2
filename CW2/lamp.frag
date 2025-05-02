#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;
in vec2 texCoord;
in vec3 col;
in mat3 TBN;

uniform sampler2D metallicMap;
uniform sampler2D normalMap;
uniform sampler2D albedoMap;
uniform sampler2D roughnessMap;
uniform sampler2DArray cascadeMap;
uniform samplerCube cubeMap;
uniform sampler2D AO;
uniform sampler2D emissiveMap;
uniform sampler2D opacityMap;


uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;

uniform vec3 bulbColor;
uniform vec3 bulbPos;
uniform float bulbLightRadius;
uniform float bulbPower;
uniform float bulbEfficiency; 
uniform float camera_far_plane;
uniform float far_plane;


//uniform vec3 lightPositions[3];

float PI = 3.14159265359;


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

    vec3 albedo = texture(albedoMap, texCoord).rgb;
    albedo = pow(albedo, vec3(2.2));
    float metallic = texture(metallicMap, texCoord).r;
    float roughness = texture(roughnessMap, texCoord).r;
    float opacity = texture(opacityMap, texCoord).r;
    float emissive = texture(emissiveMap, texCoord).r;
    float ao = texture(AO, texCoord).r;

    vec3 V = normalize(camPos - FragPosWorldSpace);
    vec3 F0 = vec3(0.04);
    F0 = mix(F0, albedo, metallic);
    vec3 Lo = vec3(0.0);

   
    vec3 L = normalize(bulbPos - FragPosWorldSpace);
    vec3 H = normalize(V + L);
    float distance = length(bulbPos - FragPosWorldSpace);
    float attenuation = (bulbPower / (distance * distance)) * bulbEfficiency;
    attenuation = clamp(attenuation, 0.0, 1.0);
    float falloff = 1.0 - smoothstep(bulbLightRadius*0.8, bulbLightRadius, distance);
    attenuation *= falloff;
    vec3 radiance = bulbColor * attenuation * 60.f;
    float NDF = DistributionGGX(worldNormal, H, roughness);
    float G   = GeometrySmith(worldNormal, V, L, roughness);
    vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);
    vec3 numerator    = NDF * G * F;
    float denominator = 4.0 * max(dot(worldNormal, V), 0.0) * max(dot(worldNormal, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;
    float NdotL = max(dot(worldNormal, L), 0.0);
    Lo += (kD * albedo / PI + specular) * radiance * NdotL;


    vec3 ambient = vec3(0.03) * albedo * ao;
    vec3 color = ambient + Lo + (bulbColor * emissive);

    

    fColour = vec4(color, opacity);
}




#version 450 core

layout (location = 0) out vec4 fColour;

in vec4 col;
in vec3 nor;
in vec3 FragPosWorldSpace;
in vec4 FragPosProjectedLightSpaceMatrix;

uniform sampler2D shadowMap;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;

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

float CalculateDirectionalIllumination()
{
    float ambient = 0.1;

    vec3 Nnor = normalize(nor);
    vec3 Nto_light = normalize(-lightDirection);
    float diffuse = max(0.0, dot(Nnor, Nto_light));

    vec3 Nfrom_light = normalize(lightDirection); 
    vec3 NrefLight = reflect(-Nfrom_light, Nnor);
    vec3 camDirection = camPos - FragPosWorldSpace;

    vec3 NcamDirection = normalize(camDirection);

    float specular = pow(max(dot(NcamDirection, NrefLight), 0.0), 128.0);

    float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    float phong = ambient + ((1.f-shadow)*(diffuse + specular));

    return phong;

}

float CalculatePositionalIllumination() 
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
    float phong = (ambient + diffuse + specular) * attenuation;
    /**/
    return phong;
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
    
    //float phong = CalculateDirectionalIllumination();

    //fColour = vec4(phong * col.rgb * lightColor, col.a);
    //fColour = vec4(1.f, 0.f, 0.f, 1.f);
    fColour = vec4(1.f, 1.f, 0.f, 1.f);
}
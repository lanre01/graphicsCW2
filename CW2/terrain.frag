#version 450 core

layout (location = 0) out vec4 fColour;

in vec3 col;
in vec3 nor;
in vec3 FragPosWorldSpace;
in vec2 TextCoord;
in vec4 FragPosProjectedLightSpaceMatrix;

uniform vec3 lightDirection;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 camPos;

uniform sampler2D diffuseTexture;
uniform sampler2D shadowMap;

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

    //fColour = vec4(phong * lightColor, 1.0);

    vec4 texColor = texture(diffuseTexture, TextCoord);
    //float phong = CalculateSpotIllumination();
    //float ambient = 0.1;
    //float specular; 
    //float diffuse;
    //CalculateDirectionalIllumination(specular, diffuse);

    //fColour = vec4(lightColor * texColor.rgb, 1.0);
    //vec3 texColor = texture(diffuseTexture, TextCoord).rgb;
    //float shadow = shadowOnFragment(FragPosProjectedLightSpaceMatrix);
    //vec3 lighting = ambient * texColor + (1.0 - shadow) * (diffuse + specular) * texColor;
    //fColour = vec4(lighting, 1.0);

    float phong = CalculateDirectionalIllumination();
    //if (phong == 0.1)
    //{
    //    fColour = vec4(phong * lightColor, 1.0);
    //}
    //else 
    fColour = vec4((phong * lightColor) * texColor.rgb, 1.0);

}
#version 450 core

in vec3 Normal;
in vec3 Position;
in vec2 TexCoords;
in vec3 FragPos;

out vec4 FragColor;

uniform sampler2D reflectionTexture;  // The planar reflection render texture
uniform vec3 viewPos;
uniform int isReflective;

void main()
{
    if (isReflective == 1) {
        // Calculate planar reflection UV coordinates
        // Use reflection texture directly with adjusted coordinates
        vec2 reflectionCoord = vec2(TexCoords.x, 1.0 - TexCoords.y);
        vec4 reflectionColor = texture(reflectionTexture, reflectionCoord);
        
        // Add some specular highlights for better looking reflections
        vec3 normal = normalize(Normal);
        vec3 viewDir = normalize(viewPos - FragPos);
        vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0)); // Direction to light
        
        // Calculate specular highlight
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 64.0);
        vec3 specular = vec3(1.0) * spec * 0.5;
        
        // Add a slight metallic tint to the reflection
        vec3 metalColor = vec3(0.8, 0.85, 0.9); // Slightly bluish silver
        
        // Combine all lighting components
        vec3 result = reflectionColor.rgb * 0.9 + specular + metalColor * 0.1;
        
        FragColor = vec4(result, 1.0);
    } else {
        // Black non-reflective sides
        FragColor = vec4(0.0, 0.0, 0.0, 1.0); // Pure black
    }
}
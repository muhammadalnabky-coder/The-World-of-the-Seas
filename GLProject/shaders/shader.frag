
#version 330 core

in vec2 uvOut;
in vec3 normalOut;
in vec3 posOut;

out vec4 FragColor;

uniform sampler2D tex;

// Lighting GLProject
uniform vec4 light1_ambient = vec4(1.0);
uniform vec4 light1_diffuse = vec4(1.0);
uniform vec4 light1_specular = vec4(1.0);
uniform vec3 light1_direction = vec3(-1.0);

uniform vec4 light2_ambient = vec4(1.0);
uniform vec4 light2_diffuse = vec4(1.0);
uniform vec4 light2_specular = vec4(1.0);
uniform vec3 light2_position = vec3(-2.0, -2.0, -7.0);

// Object color
uniform bool useObjectColor = false;
uniform vec4 objectColor = vec4(1.0);

// Material
uniform vec4 material_ambient = vec4(1.0);
uniform vec4 material_diffuse = vec4(1.0);
uniform vec4 material_specular = vec4(1.0);

uniform float shininess = 64.0;
uniform vec3 cameraPos = vec3(0.0);

// Rendering options
uniform bool transparent = false;
uniform bool useWhiteColor = false;
uniform bool useUnlitTexture = false;

// Self-emission
uniform bool useEmission = false;
uniform vec3 emissionColor = vec3(1.0);
uniform float emissionStrength = 1.0;

// Ambient intensity
const float ambientFactor = 0.15;

void main()
{
    // White color mode for lane markings
    if (useWhiteColor)
    {
        FragColor = vec4(1.0);
        return;
    }

    // Read texture
    vec4 texColor = texture(tex, uvOut);

    // Draw texture directly without lighting
    if (useUnlitTexture)
    {
        FragColor = texColor;
        return;
    }

    // Draw objects using a solid custom color
    if (useObjectColor)
    {
        FragColor = objectColor;
        return;
    }

    // Surface normal
    vec3 normal = normalize(normalOut);

    // Correct normal direction for the back face
    if (!gl_FrontFacing)
    {
        normal = -normal;
    }

    vec3 viewDirection = normalize(cameraPos - posOut);

    // Ambient lighting
    vec3 ambient =
        ambientFactor *
        0.5 *
        (light1_ambient.rgb + light2_ambient.rgb) *
        material_ambient.rgb *
        texColor.rgb;

    // Directional light
    vec3 light1Direction = normalize(-light1_direction);

    float diffuse1 = max(
        dot(normal, light1Direction),
        0.0
    );

    vec3 halfway1 = normalize(
        light1Direction + viewDirection
    );

    float specular1 = pow(
        max(dot(normal, halfway1), 0.0),
        shininess
    );

    vec3 light1Result =
        0.5 * diffuse1 *
        light1_diffuse.rgb *
        material_diffuse.rgb *
        texColor.rgb;

    vec3 light1Specular =
        0.12 * specular1 *
        light1_specular.rgb *
        material_specular.rgb;

    // Point light
    vec3 light2Direction = normalize(
        light2_position - posOut
    );

    float diffuse2 = max(
        dot(normal, light2Direction),
        0.0
    );

    vec3 halfway2 = normalize(
        light2Direction + viewDirection
    );

    float specular2 = pow(
        max(dot(normal, halfway2), 0.0),
        shininess
    );

    vec3 light2Result =
        0.5 * diffuse2 *
        light2_diffuse.rgb *
        material_diffuse.rgb *
        texColor.rgb;

    vec3 light2Specular =
        0.12 * specular2 *
        light2_specular.rgb *
        material_specular.rgb;

    // Final lighting color
    vec3 finalColor =
        ambient +
        light1Result +
        light1Specular +
        light2Result +
        light2Specular;

    // Add self-emission while preserving the texture colors
    if (useEmission)
    {
        finalColor +=
            texColor.rgb *
            emissionColor *
            emissionStrength;
    }

    // Prevent colors from exceeding the display range
    finalColor = clamp(finalColor, 0.0, 1.0);

    // Final pixel color
    FragColor = vec4(
        finalColor,
        transparent ? 0.7 : texColor.a
    );
}

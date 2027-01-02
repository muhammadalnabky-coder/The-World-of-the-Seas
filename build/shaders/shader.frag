
#version 330 core

in vec2 uvOut;
in vec3 normalOut;
in vec3 posOut;

out vec4 FragColor;

uniform bool useCliffTint;
uniform vec3 cliffTint;
uniform float cliffBrightness;

uniform sampler2D tex;

uniform vec4 light1_ambient;
uniform vec4 light1_diffuse;
uniform vec4 light1_specular;
uniform vec3 light1_direction;

uniform vec4 light2_ambient;
uniform vec4 light2_diffuse;
uniform vec4 light2_specular;
uniform vec3 light2_position;

uniform bool useObjectColor;
uniform vec4 objectColor;

uniform vec4 material_ambient;
uniform vec4 material_diffuse;
uniform vec4 material_specular;

uniform float shininess;
uniform vec3 cameraPos;

uniform bool transparent;
uniform bool useWhiteColor;
uniform bool useUnlitTexture;

uniform bool useEmission;
uniform vec3 emissionColor;
uniform float emissionStrength;

uniform bool useAlphaCutout;
uniform float alphaCutoff;

const float ambientFactor = 0.15;

void main()
{
    if (useWhiteColor)
    {
        FragColor = vec4(1.0);
        return;
    }

    // Object color path.
    // Emission is now applied before returning.
    if (useObjectColor)
    {
        vec3 finalObjectColor = objectColor.rgb;

        if (useEmission)
        {
            finalObjectColor +=
                emissionColor * emissionStrength;
        }

        finalObjectColor = clamp(
            finalObjectColor,
            0.0,
            1.0
        );

        FragColor = vec4(
            finalObjectColor,
            objectColor.a
        );

        return;
    }

    vec2 textureUV = uvOut;

    vec4 texColor = texture(
        tex,
        textureUV
    );

    if (useAlphaCutout)
    {
        if (texColor.a < alphaCutoff)
            discard;
    }

    if (useCliffTint)
    {
        texColor.rgb = clamp(
            texColor.rgb *
            cliffTint *
            cliffBrightness,
            0.0,
            1.0
        );
    }

    // Draw texture without lighting.
    if (useUnlitTexture)
    {
        FragColor = texColor;
        return;
    }

    vec3 normal = normalize(normalOut);

    if (!gl_FrontFacing)
        normal = -normal;

    vec3 viewDirection = normalize(
        cameraPos - posOut
    );

    vec3 ambient =
        ambientFactor * 0.5 *
        (light1_ambient.rgb + light2_ambient.rgb) *
        material_ambient.rgb *
        texColor.rgb;

    vec3 light1Direction = normalize(
        -light1_direction
    );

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

    vec3 finalColor =
        ambient +
        light1Result +
        light1Specular +
        light2Result +
        light2Specular;

    if (useEmission)
    {
        finalColor +=
            texColor.rgb *
            emissionColor *
            emissionStrength;
    }

    finalColor = clamp(
        finalColor,
        0.0,
        1.0
    );

    float finalAlpha =
        transparent ? 0.7 : texColor.a;

    FragColor = vec4(
        finalColor,
        finalAlpha
    );
}

#version 330 core

layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 perspective;

uniform bool useSeaweedSway;
uniform float seaweedTime;

out vec2 uvOut;
out vec3 normalOut;
out vec3 posOut;

void main()
{
    uvOut = uv;

    vec3 animatedPosition = pos;

    if (useSeaweedSway)
    {
        // Calculate the ground height.
        float groundHeight;

        if (pos.z < -35.0)
        {
            // Abyss floor height.
            groundHeight =
                -55.0
                + 0.18 * sin(pos.x * 0.16)
                * cos(pos.z * 0.09)
                + 0.08 * sin(pos.z * 0.23);
        }
        else
        {
            // Normal terrain height.
            groundHeight =
                0.8 * sin(0.12 * pos.x)
                * cos(0.12 * pos.z)
                + 0.3 * sin(0.25 * pos.z);
        }

        // Calculate height above the ground.
        float heightAboveGround =
            max(pos.y - groundHeight, 0.0);

        // Movement increases toward the seaweed top.
        float heightFactor =
            clamp(heightAboveGround / 2.5, 0.0, 1.5);

        // Main water current.
        float currentWave = sin(
            seaweedTime * 0.85
            + pos.x * 0.045
            + pos.z * 0.035
        );

        // Secondary slower current.
        float slowWave = sin(
            seaweedTime * 0.48
            + pos.x * 0.025
            - pos.z * 0.035
            + 1.2
        );

        // Slight variation in current direction.
        float sideWave = cos(
            seaweedTime * 0.65
            + pos.x * 0.035
            + pos.z * 0.055
        );

        // Combine currents.
        float sway =
            currentWave * 2.72
            + slowWave * 0.518;

        // Horizontal movement.
        animatedPosition.x +=
            sway * 0.32 * heightFactor;

        animatedPosition.z +=
            sideWave * 0.10 * heightFactor;

        // Very slight vertical movement.
        animatedPosition.y +=
            abs(sway) * 0.25 * heightFactor;
    }

    // Transform animated position to world space.
    vec4 worldPosition =
        model * vec4(animatedPosition, 1.0);

    // Transform to clip space.
    gl_Position =
        perspective * view * worldPosition;

    posOut = worldPosition.xyz;

    // Transform normal to world space.
    normalOut = normalize(
        mat3(transpose(inverse(model))) * normal
    );
}
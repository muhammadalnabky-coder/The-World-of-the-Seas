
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
        // ارتفاع قاعدة العشب عن سطح الرمل.
        float groundHeight =
            0.8 * sin(0.12 * pos.x) * cos(0.12 * pos.z)
            + 0.3 * sin(0.25 * pos.z);

        float heightAboveGround =
            max(pos.y - groundHeight, 0.0);

        // الحركة تزداد تدريجياً باتجاه قمة العشب.
        float heightFactor =
            clamp(heightAboveGround / 2.5, 0.0, 1.5);

        // اتجاه التيار الرئيسي.
        float currentWave = sin(
            seaweedTime * 0.85
            + pos.x * 0.045
            + pos.z * 0.035
        );

        // تيار ثانوي أبطأ يضيف حركة طبيعية.
        float slowWave = sin(
            seaweedTime * 0.48
            + pos.x * 0.025
            - pos.z * 0.035
            + 1.2
        );

        // تغير خفيف في اتجاه التيار.
        float sideWave = cos(
            seaweedTime * 0.65
            + pos.x * 0.035
            + pos.z * 0.055
        );

        // دمج التيارات.
        float sway =
            currentWave * 0.72
            + slowWave * 0.18;

        // الحركة الأفقية.
        animatedPosition.x +=
            sway * 0.32 * heightFactor;

        animatedPosition.z +=
            sideWave * 0.010 * heightFactor;

        // حركة رأس العشب العمودية خفيفة جداً.
        animatedPosition.y +=
            abs(sway) * 0.025 * heightFactor;
    }

    vec4 worldPosition =
        model * vec4(animatedPosition, 1.0);

    gl_Position =
        perspective * view * worldPosition;

    posOut = worldPosition.xyz;

    normalOut = normalize(
        mat3(transpose(inverse(model))) * normal
    );
}

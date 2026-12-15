#version 330 core

layout(location = 0) in vec3 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 normal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 perspective;

out vec2 uvOut;
out vec3 normalOut;
out vec3 posOut;

void main()
{
    uvOut = uv;

    vec4 worldPosition = model * vec4(pos, 1.0);

    gl_Position = perspective * view * worldPosition;

    posOut = worldPosition.xyz;

    normalOut = normalize(
        mat3(transpose(inverse(model))) * normal
    );
}
#version 330 core

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inCol;
out vec4 chCol;

uniform vec2 uPos;
uniform float uScale;

void main()
{
    gl_Position = vec4(inPos.x * uScale + uPos.x, inPos.y * uScale + uPos.y, 0.0, 1.0);
    chCol = inCol;
}

#version 330 core

out vec4 outCol;

uniform vec4 uColor;
uniform float uAlpha;

void main()
{
    outCol = vec4(uColor.rgb, uColor.a * uAlpha);
}
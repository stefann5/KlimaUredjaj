#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aCol;

uniform float uX;
uniform float uY;
uniform float uScaleX;
uniform float uScaleY;
uniform float uAngle;

void main()
{
    float rad = radians(uAngle);
    float c = cos(rad);
    float s = sin(rad);
    
    mat2 rotation = mat2(c, -s, s, c);
    
    vec2 scaledPos = aPos * vec2(uScaleX, uScaleY);
    
    vec2 rotatedPos = rotation * scaledPos;
    
    vec2 finalPos = rotatedPos + vec2(uX, uY);

    gl_Position = vec4(finalPos, 0.0, 1.0);
}
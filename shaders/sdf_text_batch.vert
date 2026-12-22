#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec4 aColor;
layout (location = 3) in float aSdfSmoothing;
layout (location = 4) in float aAtlasSlot;

out vec2 vTexCoord;
out vec4 vColor;
flat out float vSdfSmoothing;
flat out int vAtlasSlot;

void main() {
    gl_Position = vec4(aPos, 1.0);
    vTexCoord = aTexCoord;
    vColor = aColor;
    vSdfSmoothing = aSdfSmoothing;
    vAtlasSlot = int(aAtlasSlot);
}

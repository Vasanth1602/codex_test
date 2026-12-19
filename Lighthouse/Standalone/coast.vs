#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
in vec2 vertexTexCoord;
uniform mat4 mvp;
uniform mat4 matModel;
uniform float clockTime;
out vec3 P;
out vec3 N;
out vec2 uv;
out vec4 base;
void main() {
    vec3 p=vertexPosition;
    if(abs(vertexColor.a*255.-5.)<.25) {
        p.y+=sin(p.x*1.55+clockTime*1.21)*.086+sin(p.z*2.4+p.x*.52-clockTime*1.88)*.13;
    }
    gl_Position=mvp*vec4(p,1.);
    P=(matModel*vec4(p,1.)).xyz;
    N=mat3(matModel)*vertexNormal;
    uv=vertexTexCoord;
    base=vertexColor;
}

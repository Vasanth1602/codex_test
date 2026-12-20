#version 330
in vec3 P;
in vec3 N;
in vec2 uv;
in vec4 base;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec3 eye;
uniform vec3 gaze;
uniform vec4 lamps[24];
uniform int count;
uniform vec4 state; // time, lightning, flashlight, power
uniform vec3 beam;
uniform vec2 screen;
float contact(vec2 offset,vec2 size){
    vec2 d=max(abs(offset)-size,0.);
    return 1.-.74*exp(-4.9*length(d));
}
const vec3 moon=vec3(-.482,.395,-.782);
const vec3 fog=vec3(.25,.395,.49);
const vec3 lens=vec3(0.,10.58,0.);
float sat(float k){return clamp(k,0.,1.);}
float cloud(vec2 p){
    vec4 g=texture(texture0,p);
    return g.a+.15*g.g+.049*g.b;
}
vec3 sky(vec3 ray){
    vec2 u=ray.xz/(.14+abs(ray.y))*.087+vec2(.312+state.x*.0014,.6);
    float f=cloud(u)*.72+.3*cloud(u*3.9);
    float m=max(0.,dot(moon,ray));
    vec3 blue=mix(vec3(.035,.081,.154),vec3(.355,.52,.64),exp(-4.*abs(ray.y)));
    vec3 silver=vec3(.78,.925,1.);
    blue+=silver*(.36*pow(m,12.)+.54*pow(m,135.)+.88*smoothstep(.9978,.9985,m));
    float cover=smoothstep(.46,.88,f);
    float rim=1.-smoothstep(.39,.79,f);
    vec3 shade=mix(vec3(.055,.105,.161),vec3(.22,.31,.39),rim+.28*pow(m,5.));
    vec3 clouds=mix(blue,shade,cover*.92)+rim*pow(m,15.)*vec3(.21,.27,.3);
    return mix(fog,clouds,smoothstep(-.03,.21,ray.y))+state.y*(.4+f*.4);
}
vec3 sea(vec3 ray,float dist){
    vec2 p=P.xz*.045;
    vec2 a=vec2(state.x*.021,-state.x*.033);
    vec2 slope=texture(texture0,p+a).ga+texture(texture0,p*2.2-a*.6).ag-1.;
    vec3 norm=normalize(vec3(slope.x*.73,1.,slope.y*.82));
    vec3 reflected=reflect(ray,norm);
    float moonPath=pow(max(0.,dot(reflected,moon)),70.);
    vec3 col=mix(vec3(.033,.134,.17),sky(reflected),.19+.45*pow(1.-abs(ray.y),4.));
    col+=moonPath*.79;
    col+=vec3(.43,.55,.59)*smoothstep(.48,.8,length(slope)+.1*sin(7.*P.z+state.x));
    return col;
}
float cone(vec3 to,float limit){
    float t=dot(to,gaze);
    return smoothstep(.818,.961,t)*(1.-smoothstep(.974,1.,t)*.1)*limit;
}
vec3 surface(vec3 ray,float dist,int kind){
    vec3 n=normalize(N);
    if(dot(n,ray)>0.)n=-n;
    vec4 grain=texture(texture0,uv*.42);
    float texel=kind==0?grain.r:kind==1?grain.g:grain.b;
    float height=.3*grain.g+texel;
    float rough=kind==2?.17:kind==0?.39:.65;
    vec3 dp1=dFdx(P),dp2=dFdy(P);
    vec3 r1=cross(dp2,n),r2=cross(n,dp1);
    float det=dot(dp1,r1);
    vec3 norm=normalize(n-sign(det)*(r1*dFdx(height)+r2*dFdy(height))*(kind==1?.013:.004)/max(abs(det),.000003));
    vec3 albedo=base.rgb*clamp(.51+texel*.83+.12*grain.b,.39,1.33);
    float roof=step(10.,P.z)+step(13.,P.y)+step(4.3,abs(P.x))*step(P.z,3.6);
    float outside=sat(roof+step(9.,P.y)*.42);
    if(P.z>24.5){
        bool insideRoom=(P.x< -17.&&P.z<34.)||(P.x>15.&&P.z>31.)||P.z>45.;
        if(insideRoom)outside=.14;
    }
    float ndl=max(0.,dot(norm,moon));
    vec3 skyLight=vec3(.54,.745,.96)*(.28+.16*norm.y+outside*(.27+.54*ndl)+state.y*(.16+outside));
    if(P.x< -5.&&P.y<1.&&P.z<10.)skyLight*=.48;
    vec3 color=albedo*skyLight;
    color+=outside*pow(max(0.,dot(reflect(ray,norm),moon)),31.)*vec3(.19,.27,.39)*(.8-rough);
    for(int i=0;i<count;i++){
        vec3 d=lamps[i].xyz-P;
        float distance2=dot(d,d);
        float rad=lamps[i].w;
        if(distance2>=rad*rad)continue;
        vec3 l=normalize(d);
        float att=pow(1.-distance2/(rad*rad),2.)/(.42+distance2*.72);
        float nl=max(0.,dot(norm,l));
        vec3 halfDir=normalize(l-ray);
        float shine=pow(max(0.,dot(norm,halfDir)),105.-rough*112.);
        vec3 lit=albedo*(nl+.09)*2.06+shine*(.8-rough)*1.7;
        color+=(rad<0.?vec3(.21,.72,1.):vec3(1.,.61,.273))*lit*att;
    }
    float spot=state.z*cone(ray,1.)*max(0.,dot(norm,-ray))*5.6/(1.+dist*dist*.177);
    color+=vec3(1.,.94,.84)*spot*(albedo+.035);
    vec3 beamRay=P-lens;
    if(state.w>.5)color+=vec3(1.,.87,.62)*smoothstep(.983,.999,dot(normalize(beamRay),beam))*1.37;
    float foot=P.y<0.?1.:.79+.21*smoothstep(0.,.69,mod(P.y,4.5));
    if(abs(P.y)<.06&&P.z>3.5&&P.z<24.7){
        vec2 a=P.xz;
        foot*=contact(a-vec2(2.87,4.24),vec2(1.53,.54));
        foot*=contact(a-vec2(-3.7,4.6),vec2(.56));
        foot*=contact(a-vec2(-2.81,16.6),vec2(.27));
        foot*=contact(vec2(abs(a.x)-4.1,a.y-11.),vec2(.88,.4));
        if(a.y>12.8)foot*=contact(vec2(abs(a.x)-3.56,mod(a.y-13.1+1.16,2.32)-1.16),vec2(.13));
        if(a.y>10.)foot*=.49+.51*smoothstep(10.,10.85,a.y);
        if(a.y<10.)foot*=.52+.48*smoothstep(3.55,4.1,a.y);
    }
    if(P.z>9.89&&P.z<10.22&&P.y<4.)foot*=.47+.53*smoothstep(0.,.73,3.99-P.y);
    if(P.y>9.8&&P.y<12.7)foot*=.85;
    return color*foot;
}
void main(){
    vec3 ray=normalize(P-eye);
    float dist=length(P-eye);
    int kind=int(base.a*255.+.5);
    vec3 col;
    if(kind==6) col=sky(ray);
    else {
        if(kind==5)col=sea(ray,dist);
        else if(kind==4){
            col=base.rgb*1.255;
            if(P.z>9.4&&P.z<10.23&&P.y>1.&&P.y<3.){
                vec4 g=texture(texture0,uv*.67);
                float edge=(1.-smoothstep(.35,.76,abs(abs(P.x)-3.)))*(.45+.55*smoothstep(1.,2.6,P.y));
                if(P.x< -5.)edge=.26;
                col*=.34+.41*edge+.32*g.a+.17*g.b;
                col.b*=.7;
            }
        }
        else col=surface(ray,dist,kind);
        float mist=1.-exp(-max(0.,dist-4.)*.013);
        col=mix(col,fog+state.y*.32,mist*.9);
    }
    if(state.w>.5){
        float v=dot(ray,beam);
        float distOnRay=clamp(dot(lens-eye,ray-beam*v)/max(.00001,1.-v*v),0.,min(105.,dist));
        vec3 d=eye+ray*distOnRay-lens;
        float along=dot(d,beam);
        float scatter=length(d-along*beam)/(.46+abs(along)*.07);
        if(along>0.) col+=vec3(.86,.735,.46)*(.11+.28*(1.-abs(v)))*exp(-scatter*scatter)*exp(-along*.016);
        col+=vec3(.98,.85,.66)*.085*smoothstep(.99,.998,v);
    }
    vec2 q=gl_FragCoord.xy/screen-.5;
    float dust=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5453);
    col=col/(1.+max(col-.69,0.)*.79);
    col*=1.-dot(q,q)*.7;
    finalColor=vec4(col+(dust-.5)*.018,1.);
}

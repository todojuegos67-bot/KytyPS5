#version 450
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 oColor;
layout(set = 2, binding = 0) uniform sampler2D uScene;
layout(set = 2, binding = 1) uniform sampler2D uMatte;
layout(set = 2, binding = 2) uniform sampler3D uNoise;
layout(set = 3, binding = 0, std140) uniform Params { vec4 viewportTime; vec4 lightning; vec4 imageRect; } u;
float density(vec3 p) { float a=texture(uNoise,p).r; float b=texture(uNoise,p*2.13+vec3(.17,.31,.11)).r; return smoothstep(.38,.76,a*.68+b*.32); }
float hash1(float x){return fract(sin(x*127.1+u.lightning.w*311.7)*43758.5453);}
float segDist(vec2 p,vec2 a,vec2 b){vec2 v=b-a;float h=clamp(dot(p-a,v)/max(dot(v,v),.000001),0,1);return length(p-a-v*h);}
float bolt(vec2 p){float nearest=1.0;float x=u.lightning.x;vec2 a=vec2(x,-.02);for(int i=1;i<=18;i++){float y1=float(i)/18.0;float nx=clamp(x+(hash1(float(i))-.5)*.11,.02,.98);vec2 b=vec2(nx,y1);float w=.0007+.0012*hash1(float(800+i));nearest=min(nearest,segDist(p,a,b)-w);if(i%3==0&&hash1(float(400+i))<.32+.52*hash1(float(500+i))){float bx=nx,by=y1;int branchLen=2+int(hash1(float(600+i))*4.0);for(int j=1;j<=5;j++){if(j>branchLen)break;float yy=by+.025+.012*hash1(float(700+i*7+j));float xx=clamp(bx+(hash1(float(i*17+j))-.52)*.085,.01,.99);vec2 c=vec2(xx,yy);nearest=min(nearest,segDist(p,vec2(bx,by),c)-w*.68);bx=xx;by=yy;}}a=b;x=nx;}return nearest;}
float waterHash(vec2 p) {
    vec3 v=fract(p.xyx*vec3(.1031,.1030,.0973));
    v+=dot(v,v.yzx+33.33);
    return fract((v.x+v.y)*v.z);
}
float titleMask(vec2 uv,vec3 rgb){
    float region=step(.039,uv.x)*(1.0-step(.391,uv.x))*step(.068,uv.y)*(1.0-step(.216,uv.y));
    float l=dot(rgb,vec3(.2126,.7152,.0722));
    float chroma=max(rgb.r,max(rgb.g,rgb.b))-min(rgb.r,min(rgb.g,rgb.b));
    return region*smoothstep(.24,.43,l)*(1.0-smoothstep(.20,.42,chroma));
}
// Coordinates refer to the 3840 x 2160 portrait, before menu cropping.
float oval(vec2 p,vec2 center,vec2 radii){
    return 1.0-smoothstep(.64,1.0,length((p-center)/radii));
}
// Rig in source pixels: one rigid head, a thorax and two articulated arms.
// The broad blend around each limb keeps hand and blades on the same transform.
const vec2 portraitSize=vec2(3840.,2160.);
float capsule(vec2 p,vec2 a,vec2 b,float radius,float feather){
    vec2 axis=b-a;
    vec2 delta=p-a-axis*clamp(dot(p-a,axis)/dot(axis,axis),0.,1.);
    return 1.-smoothstep(radius,radius+feather,length(delta));
}
vec2 turn(vec2 r,float angle){
    return vec2(-r.y,r.x)*angle-r*(.5*angle*angle);
}
float settle(float t,float seed){
    float cycle=floor(t/9.);
    float age=mod(t,9.)-.65-3.3*waterHash(vec2(cycle,seed));
    float reach=.72+.48*waterHash(vec2(seed,cycle+2.));
    float pull=smoothstep(0.,reach,age)-smoothstep(reach+.24,reach+2.35,age);
    return pull*(.63+.37*waterHash(vec2(cycle+8.,seed)));
}
vec2 pose(vec2 uv,float t){
    vec2 p=uv*portraitSize;
    float phase=1.54*t+.18*sin(.57*t)+.16*sin(.26*t);
    float inhale=(sin(phase)+.115*sin(2.*phase+.5))*(.91+.09*sin(.67*t));
    float head=oval(p,vec2(1989,358),vec2(354,477));
    float chest=oval(p,vec2(1788,795),vec2(714,670));
    float chestLift=inhale*(1.-smoothstep(800.,1410.,p.y));
    vec2 torso=vec2((p.x-1788.)*.008,-7.5)*chestLift;
    vec2 motion=torso*chest;
    if(p.y>340.){
        bool left=p.x<1740.;
        float side=left?-1.:1.;
        vec2 shoulder=left?vec2(1390,691):vec2(2162,808);
        vec2 elbow=left?vec2(1100,1064):vec2(2302,1118);
        vec2 fist=left?vec2(832,1444):vec2(2556,1436);
        float upper=capsule(p,shoulder,elbow,left?190.:127.,135.);
        float lower=capsule(p,elbow,fist,154.,116.);
        float blades=capsule(p,fist,left?vec2(586,1985):vec2(2889,1793),180.,144.);
        float arm=max(upper,max(lower,blades));
        if(arm>.001){
            float flex=settle(t+(left?0.:4.4),left?2.3:8.1);
            float late=settle(t+(left?-.17:4.23),left?2.3:8.1);
            float angle=side*(.012*flex+.0025*sin(phase-.45));
            float bend=side*(.011*late+.0016*sin(phase-.78));
            float lever=smoothstep(-120.,115.,dot(p-elbow,normalize(fist-elbow)));
            vec2 shift=vec2(side*3.1*inhale,-6.8*inhale-3.1*flex);
            shift+=turn(p-shoulder,angle)+turn(p-elbow,bend)*lever;
            motion=mix(motion,shift,arm);
        }
    }
    float neck=sin(phase-.34);
    vec2 nod=vec2(1.35*sin(.75*t),-4.1*neck)+turn(p-vec2(1932,594),.0032*neck+.0016*sin(.83*t));
    return uv-mix(motion,nod,head)/portraitSize;
}

// Use a shared gaze target and short saccades. Keep the eyelid edges and brow fixed.
vec2 gaze(vec2 uv,float t){
    vec2 p=uv*portraitSize;
    if(p.x<1940.||p.x>2160.||p.y<359.||p.y>422.)return uv;
    bool nearEye=p.x<2060.;
    vec2 center=nearEye?vec2(1991,383):vec2(2124,402);
    vec2 r=p-center;
    r.y-=r.x*(nearEye?.135:.065);
    float eye=1.-smoothstep(.59,1.05,length(r/(nearEye?vec2(34,12):vec2(24,10))));
    float cycle=floor(t/5.8);
    float age=mod(t,5.8)-.8-1.82*waterHash(vec2(cycle,9.3));
    float duration=.57+1.23*waterHash(vec2(cycle,5.4));
    float look=smoothstep(0.,.115,age)-smoothstep(duration,duration+.15,age);
    float direction=waterHash(vec2(cycle,3.8))>.5?1.:-1.;
    vec2 offset=vec2(direction*4.4,1.8*sin(1.7*cycle+.5))*look;
    offset+=vec2(.55,-.24)*(smoothstep(.22,.31,age)-smoothstep(.46,.59,age));
    return uv-eye*offset*(nearEye?1.:.82)/portraitSize;
}
// Comb groups are anchored at the scalp. A slow gust travels across the
// crown, then settles; the fringe follows a little later than the top.
vec2 windHair(vec2 uv,float t){
    vec2 p=uv*portraitSize;
    if(p.x<1710.||p.x>2290.||p.y>378.)return uv;
    float crown=oval(p,vec2(1989,144),vec2(216,99));
    float temple=oval(p,vec2(2172,211),vec2(80,100));
    float back=oval(p,vec2(1821,203),vec2(90,132));
    float lock=oval(p,vec2(2076,242),vec2(89,70));
    float travel=t+.0016*(p.x-1980.);
    float gust=.5-.5*cos(1.09*travel+.37*sin(.71*travel));
    float breeze=.20+.80*gust*gust;
    float sway=sin(2.23*travel+.52*sin(.84*t));
    float lag=sin(2.23*(travel-.26)+.52*sin(.84*t));
    float tip=1.-smoothstep(102.,221.,p.y);
    float response=.7*gust+.3*sway*breeze;
    vec2 delta=crown*tip*vec2(-5.3*response,-2.25*response);
    delta+=back*(1.-smoothstep(186.,302.,p.y))*vec2(-3.25*response,-1.7*lag*breeze);
    delta+=temple*smoothstep(2136.,2212.,p.x)*vec2(-3.7*response,-1.45*sway*breeze);
    delta+=lock*smoothstep(202.,278.,p.y)*vec2(-2.2*lag*breeze,-.54*response);
    return uv-delta/portraitSize;
}
vec3 titleWater(vec2 uv,float time,vec3 original,float salt){
    float x=uv.x*(salt<1.0?84.0:137.0)+salt;
    float lane=waterHash(vec2(floor(x),salt));
    float clock=time*(.105+.39*lane)+lane*11.0;
    float y=uv.y*17.0-clock+.123*sin(clock*6.283)+lane*8.0;
    vec2 id=floor(vec2(x,y));
    float seed=waterHash(id+salt);
    vec2 local=fract(vec2(x,y))-vec2(.2+.6*seed,.68);
    local.x+=.048*sin(uv.y*124.0+seed*28.0);
    float radius=.056+.098*waterHash(id+12.0);
    vec2 q=local*vec2(1.0,salt<1.0?2.16:3.5)/radius;
    float r=length(q);
    float trail=exp(-q.x*q.x*8.0)*smoothstep(-.64,-.05,local.y)*(1.0-smoothstep(-.04,.0,local.y));
    float coverage=1.0-smoothstep(.72,1.1,r);
    vec3 refracted=textureLod(uScene,uv-q*vec2(.0013,.002),0.0).rgb;
    vec2 glint=q+vec2(.32,.44);
    float highlight=exp(-dot(glint,glint)*12.0)+.42*smoothstep(.2,.94,q.y);
    return coverage*(refracted*.71-original+vec3(.86,.95,1)*highlight)+trail*vec3(.055,.078,.09);
}
float rainLayer(vec2 uv,float t,vec2 grid,float speed,float width,float salt){
    float wind=.083+.015*sin(t*.73+salt);
    float x=(uv.x+wind*uv.y+.005*sin(t*.93+salt))*grid.x;
    float lane=waterHash(vec2(floor(x),salt));
    float y=(uv.y-speed*t*(.82+.36*lane))*grid.y+lane*11.0;
    vec2 id=floor(vec2(x,y));
    float seed=waterHash(id+salt);
    float dx=abs(fract(x)-.14-.72*waterHash(id+salt+22.0));
    float dy=(fract(y)-.52)/(.52+.48*seed);
    float w=max(.7,width)*grid.x/u.viewportTime.x;
    float tail=smoothstep(-.49,.18,dy)*(1.0-smoothstep(.18,.28,dy));
    return (1.0-smoothstep(.0,w,dx))*tail*smoothstep(.54,.96,seed);
}
void main() {
    vec2 screenUV=vUV; vec2 uv=(screenUV-u.imageRect.xy)/max(u.imageRect.zw,vec2(.0001)); float t=u.viewportTime.z; if(any(lessThan(uv,vec2(0)))||any(greaterThan(uv,vec2(1)))){oColor=vec4(.008,.012,.02,1);gl_FragDepth=1;return;} if(u.viewportTime.w<.5){oColor=texture(uScene,uv);gl_FragDepth=1.0;return;}
    vec2 body=pose(uv,t);
    vec2 windUV=windHair(gaze(body,t),t);
    vec4 base=texture(uScene,windUV);
    // Feather the proxy silhouette so lit fog never reveals its polygon edges.
    vec2 feather=vec2(16.0)/portraitSize;
    float subject=.28*texture(uMatte,windUV).r;
    subject+=.18*texture(uMatte,windUV+feather).r;
    subject+=.18*texture(uMatte,windUV-feather).r;
    subject+=.18*texture(uMatte,windUV+vec2(feather.x,-feather.y)).r;
    subject+=.18*texture(uMatte,windUV+vec2(-feather.x,feather.y)).r;
    float face=1.0-smoothstep(.64,1.18,length((body-vec2(.515,.179))/vec2(.075,.15)));
    subject=max(subject,face);
    bool high=u.viewportTime.w>1.5;
    float logo=titleMask(uv,base.rgb);
    float height=smoothstep(.04,.90,uv.y);
    float endDepth=mix(.96,.24,smoothstep(.05,.94,subject))*(1.0-.76*face);
    vec2 plane=(uv-.5)*vec2(1.778,1);
    // Let a broad bank roll across several rays together. Long depth correlation
    // keeps its scalloped outline instead of averaging the noise into a flat wash.
    vec2 wind=vec2(.0095,.0018)*t;
    vec3 warp=vec3(plane*vec2(.102,.156)+wind,t*.004);
    vec2 curl=vec2(texture(uNoise,warp).r,texture(uNoise,warp.yzx+.43).r)-.5;
    vec2 flow=plane+curl*vec2(.086,.145);
    float bankY=uv.y+.21*curl.y+.038*sin(plane.x*5.2+t*.56);
    float floorBank=smoothstep(.50,.97,bankY);
    float shoulderBank=1.0-smoothstep(.025,.24,abs(bankY-.40));
    float billow=density(vec3(flow*vec2(.12,.21)+wind*.77,t*.007));
    float thickness=(.39+.74*shoulderBank+1.23*floorBank)*(.33+1.26*billow);
    // A cold light enters from camera left; the second, narrower shaft lifts
    // the opposite shoulder without brightening the whole night sky.
    vec2 key=(uv-vec2(.258,.39))*vec2(3.2,2.1);
    vec2 rim=(uv-vec2(.634,.29))*vec2(7.5,3.8);
    float side=exp(-dot(key,key))+.72*exp(-dot(rim,rim));
    vec2 ld=(uv-u.lightning.xy)*vec2(1.4,1);
    float flashFog=exp(-dot(ld,ld)*9.0)*u.lightning.z;
    vec3 ambient=mix(vec3(.115,.19,.28),vec3(.32,.425,.515),height);
    vec3 source=vec3(.49,.59,.65)*side+vec3(.69,.86,1.08)*flashFog;
    float trans=1.0;
    vec3 scatter=vec3(0);
    float jitter=waterHash(floor(screenUV*u.viewportTime.xy));
    int steps=high?26:13;
    float stepLen=endDepth/float(steps);
    float extinction=stepLen*thickness*(high?6.3:5.1);
    for(int i=0;i<26;++i){
        if(i>=steps)break;
        float z=(float(i)+.21+jitter*.58)*stepLen;
        // Faster wisps close to the camera slide across the slower rear layer.
        vec2 st=flow*vec2(.28,.47)*(1.0+.27*z)+wind*(1.65-.95*z);
        vec3 q=vec3(st+z*vec2(.056,-.028),z*.139+t*.009);
        float cloud=density(q);
        float bodyDensity=smoothstep(.13,.83,cloud);
        float profile=smoothstep(.095,.46,z)+.16*floorBank;
        float opacity=1.0-exp(-extinction*profile*(.034+.96*bodyDensity));
        float illumination=(.56+.61*z)*(1.20-.61*bodyDensity);
        vec3 light=ambient*(.65+.43*z)+source*illumination;
        scatter+=trans*opacity*light;
        trans*=1.0-opacity;
    }
    // Leave detail in the shadows of the portrait and keep letters legible.
    float veil=(1.0-.94*logo)*(1.0-.85*face)*(.88-.45*subject);
    scatter*=veil;
    trans=mix(1.0,trans,veil);
 // Lightning coordinates are wallpaper-local, so changing the menu crop never moves a strike over Logan.
 // The bolt and its halo stay behind the silhouette; a broad reflected flash lights the face matte.
 float boltGlow=0.0,boltCore=0.0,faceFlash=0.0;
 if(u.lightning.z>.001){
   float boltD=bolt(uv);
   float bgMask=1.0-smoothstep(.18,.62,subject);
   boltGlow=exp(-max(0.0,boltD)*90.0)*u.lightning.z*bgMask;
   boltCore=exp(-max(0.0,boltD)*1500.0)*u.lightning.z*bgMask;
   vec2 faceDelta=(body-vec2(.54,.18))*vec2(4.0,6.0);
   float faceShape=exp(-dot(faceDelta,faceDelta)*1.25);
   float strikeNearFace=exp(-abs(u.lightning.x-.54)*2.8);
   faceFlash=u.lightning.z*subject*faceShape*(.18+.82*strikeNearFace);
 }
 vec2 lightDelta=uv-u.lightning.xy;
 float flash=u.lightning.z*exp(-dot(lightDelta*vec2(1.15,.62),lightDelta*vec2(1.15,.62)))*.32;
 vec3 color=base.rgb*trans+scatter+base.rgb*(flash+faceFlash*1.35)+vec3(.45,.58,.82)*boltGlow+vec3(.84,.91,1.0)*boltCore;
 if(logo>.001){
     vec3 wet=titleWater(uv,t,base.rgb,.14);
     if(high) wet+=.68*titleWater(uv,t*.67,base.rgb,3.8);
     color+=wet*logo;
 }
 float rain=rainLayer(screenUV,t,vec2(134,35),.52,.88,1.0)*.20*(1.0-subject);
 rain+=rainLayer(screenUV,t,vec2(83,21),.89,1.23,2.0)*.31*(1.0-.86*subject);
 if(u.viewportTime.w>1.5)
     rain+=rainLayer(screenUV,t,vec2(41,12),1.32,1.85,3.0)*.26*(1.0-.74*face);
 color+=vec3(.59,.74,.92)*rain*(1.0+.76*u.lightning.z);
 oColor=vec4(color,1); gl_FragDepth=endDepth;
}

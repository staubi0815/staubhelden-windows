#include "view.h"
#include "../platform/raylib_kern.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <raymath.h>
#include <rlgl.h>
#include <utility>
using namespace sim;
int viewDreiecke = 0, viewAufrufe = 0;
static const Color SPF[4] = {{240, 92, 88, 255}, {84, 150, 250, 255}, {250, 200, 70, 255}, {186, 120, 240, 255}};
static const char* HN[HELDEN] = {"Runa", "Pimm", "Finn", "Tamo", "Klapper"};
static const char* BERUF[HELDEN] = {"Ritterin", "Magier", "Schütze", "Hexer", "Knochling"};

// ---------- Schattierer ----------
// gold: goldene Rüstung. Alle Helden stehen in derselben Haltung im Modell, darum reicht der Ort der Ecke: Füße sind unten und hängen an den letzten Knochen, Hände sind weit außen
static const char* V_FIG = R"(#version 330
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aU; layout(location=3) in vec4 aB; layout(location=4) in vec4 aW;
uniform mat4 vp; uniform vec4 ort; uniform float skal; uniform vec4 form; uniform vec2 rand; uniform vec4 kn[72]; uniform vec4 gold; uniform vec2 goldw; uniform mat4 lvp; out vec3 ls; out vec2 u; out vec3 n; out vec3 p; out vec4 c; out float st;
void main(){ st=0.; vec4 v=vec4(aP,1.); vec3 q=vec3(0.),m=vec3(0.);
 for(int i=0;i<4;i++){ int b=int(aB[i]+.5)*3; vec4 x=kn[b],y=kn[b+1],z=kn[b+2]; q+=aW[i]*vec3(dot(x,v),dot(y,v),dot(z,v)); m+=aW[i]*vec3(dot(x.xyz,aN),dot(y.xyz,aN),dot(z.xyz,aN)); }
 q*=form.xyz; m/=form.xyz; float s=sin(ort.w),k=cos(ort.w); q=vec3(k*q.x+s*q.z,q.y,-s*q.x+k*q.z)*skal+ort.xyz; n=vec3(k*m.x+s*m.z,m.y,-s*m.x+k*m.z); p=q; ls=(lvp*vec4(q,1.)).xyz*.5+.5; u=aU; c=vec4(1.,1.,1.,gold.x*step(12.5,aB.x)*(1.-smoothstep(.17,.25,aP.y))+gold.z*step(.5,aB.x)*step(aB.x,8.5)*step(abs(aP.x),.47)*step(abs(aP.z),.42)*smoothstep(.55,.62,aP.y)+gold.y*step(2.5,aB.x)*step(aB.x,11.5)*step(.7,abs(aP.x))*step(abs(aP.x),.99)*step(abs(aP.z),.15)*step(.94,aP.y)*step(aP.y,1.27)+gold.w*step(abs(aP.x),.6)*smoothstep(1.72,1.78,aP.y)+step(abs(aB.x-goldw.x),.5)+step(abs(aB.x-goldw.y),.5)); gl_Position=vp*vec4(q,1.); gl_Position.xy+=rand*gl_Position.w; })";
// Teile mit eigener Lage: ort = Platz und Drehung, kipp = Neigung nach vorn (Truhendeckel: negativ), form = Streckung
// je Achse und Neigung zur Seite. st = Staubschleier
static const char* V_FEST = R"(#version 330
layout(location=0) in vec3 aP; layout(location=1) in vec3 aN; layout(location=2) in vec2 aU; layout(location=3) in vec4 aC;
uniform mat4 vp; uniform vec4 ort; uniform float skal; uniform float kipp; uniform vec4 form; uniform vec4 staub[6]; uniform mat4 lvp; out vec3 ls; out vec2 u; out vec3 n; out vec3 p; out vec4 c; out float st;
void main(){ float s=sin(form.w),k=cos(form.w); vec3 v=aP*form.xyz,h=normalize(aN/form.xyz); v=vec3(k*v.x-s*v.y,s*v.x+k*v.y,v.z); h=vec3(k*h.x-s*h.y,s*h.x+k*h.y,h.z);
 s=sin(kipp); k=cos(kipp); vec3 q=vec3(v.x,k*v.y-s*v.z,s*v.y+k*v.z),m=vec3(h.x,k*h.y-s*h.z,s*h.y+k*h.z);
 s=sin(ort.w); k=cos(ort.w); q=vec3(k*q.x+s*q.z,q.y,-s*q.x+k*q.z)*skal+ort.xyz; n=vec3(k*m.x+s*m.z,m.y,-s*m.x+k*m.z);
 st=0.; for(int i=0;i<6;i++) if(staub[i].z>0.){ float l=distance(q.xz,staub[i].xy); st=max(st,(1.-smoothstep(staub[i].z*.74,staub[i].z,l))*smoothstep(staub[i].w-4.,staub[i].w,l)); }
 u=aU; p=q; ls=(lvp*vec4(q,1.)).xyz*.5+.5; c=aC; gl_Position=vp*vec4(q,1.); })";
#define F_KOPF                                                                                                         \
    "#version 330\n"                                                                                                   \
    "in vec2 u; in vec3 n; in vec3 p; in vec3 ls; in vec4 c; in float st; out vec4 o; uniform sampler2D bild; uniform "  \
    "sampler2DShadow schatten; uniform vec3 auge; uniform vec4 ton; uniform int mitSchatten; uniform float durch; "    \
    "uniform float dunkel; uniform sampler2D lichter; uniform vec3 lampe;\n" /* Nachts wird Sonne zu Mondlicht, dazu kommt \
                                          warmes Licht aus Laternen. Es liegt fertig in der Lichtkarte, siehe lichtkarte() */ \
    "float wl=0.; vec3 nachts(vec3 l){ float w=texture(lichter,(p.xz-lampe.xy)*lampe.z).r; wl=min(w*1.6,1.); return "  \
    "l*mix(vec3(1.),vec3(.03,.055,.15),dunkel)+vec3(2.5,1.5,.6)*min(w,1.3)*dunkel; }\n"                                \
    "float hell(){ if(mitSchatten!=1) return 1.; vec3 q=ls; q.z-=.0022; float d=.8/2048.; "                            \
    "return (texture(schatten,q+vec3(d,d,0.))+texture(schatten,q-vec3(d,d,0.))+texture(schatten,q+vec3(d,-d,0.))+"     \
    "texture(schatten,q+vec3(-d,d,0.)))*.25; }\n"                                                                      \
    "vec3 fertig(vec3 e){ e=e/(e+.95)*1.55; e=sqrt(e); float y=dot(e,vec3(.35,.5,.15)); y-=.55*max(y-.6,0.); vec3 "    \
    "g=y*mix(vec3(.94,.80,1.12),vec3(.62,.56,1.12),dunkel)+vec3(.05,"                                                  \
    ".02,.08); return mix(e,g,st*.8*(1.-.75*wl)); }\n"
static const char* F_LICHT = F_KOPF R"(
void main(){ if(durch>0.){ vec2 q=floor(gl_FragCoord.xy); if(fract((q.x+2.*q.y)*.2)<durch) discard; } vec3 L=vec3(-.3939,.8053,.4431); vec3 N=normalize(n); vec3 f=texture(bild,u).rgb*c.rgb; f*=f; float s=hell();
 float l=max(dot(N,L),0.)*s; vec3 V=normalize(auge-p); vec3 H=normalize(L+V); float g=dot(N,H); g*=g; g*=g; g*=g; g*=g; g*=g; float r=1.-max(dot(N,V),0.); r*=r*r;
 vec3 a=mix(vec3(.34,.30,.38),vec3(.56,.62,.78),N.y*.5+.5); vec3 e=f*nachts(a+l*vec3(1.7,1.5,1.2)+r*.4)+g*.22*s*(1.-dunkel*.8); o=vec4(mix(fertig(e),ton.rgb,ton.a),1.); })";
// Figuren: dasselbe, dazu Gold, wo c.a es sagt
static const char* F_FIGUR = F_KOPF R"(
void main(){ if(durch>0.){ vec2 q=floor(gl_FragCoord.xy); if(fract((q.x+2.*q.y)*.2)<durch) discard; } vec3 L=vec3(-.3939,.8053,.4431); vec3 N=normalize(n); vec3 f=texture(bild,u).rgb; f=mix(f,vec3(1.,.74,.17)*(.72+.4*dot(f,vec3(.35,.5,.15))),c.a); f*=f; float s=hell();
 float l=max(dot(N,L),0.)*s; vec3 V=normalize(auge-p); vec3 H=normalize(L+V); float g=dot(N,H); g*=g; g*=g; g*=g; g*=g; g*=g; float r=1.-max(dot(N,V),0.); r*=r*r;
 vec3 a=mix(vec3(.34,.30,.38),vec3(.56,.62,.78),N.y*.5+.5); vec3 e=f*nachts(a+l*vec3(1.7,1.5,1.2)+r*.4)+g*(vec3(.22)+vec3(1.1,.8,.3)*c.a)*s*(1.-dunkel*.8); o=vec4(mix(fertig(e),ton.rgb,ton.a),1.); })";
// Boden: zwei Kacheln, dazwischen eine grobe Wegkarte mit ausgefranstem Rand
// Umriss der Helden in Spielerfarbe. k = 0: als volle Fläche auch dort, wo etwas davorsteht
static const char* F_RAND = R"(#version 330
out vec4 o; uniform vec4 ton; uniform float durch; void main(){ if(durch>0.){ vec2 q=floor(gl_FragCoord.xy*.5); if(mod(q.x+q.y,2.)<1.) discard; } o=vec4(ton.rgb,1.); })";
static const char* F_BODEN = F_KOPF R"(
uniform sampler2D weg; uniform sampler2D karte;
void main(){ vec4 g=texture(bild,p.xz/8.); float m=texture(karte,u).r+(g.a-.5)*.3; vec3 f=mix(g.rgb*mix(vec3(1.),vec3(.80,.84,.70),smoothstep(.36,.49,m)),texture(weg,p.xz/8.).rgb,smoothstep(.49,.53,m))*c.rgb;
 if(c.a<1.){ float h=dot(g.rgb,vec3(.4,.5,.1)); float d=sin(p.x*.42+1.7*sin(p.z*.31)+p.z*.5)*.5+.5;
  vec3 w=mix(vec3(.70,.78,.90),vec3(.82,.88,.965),smoothstep(.3,.75,h)*.45+.55*smoothstep(.15,.95,d))-.11*smoothstep(.40,.56,m)*vec3(1.,.80,.50);
  float e=texture(karte,u).a+(g.a-.5)*.09; w=mix(w,vec3(.95,.98,1.),smoothstep(.36,.47,e));
  float q=p.x*.8+p.z*.55+.5*sin(p.z*.7)+.4*sin(p.x*.33),r=fract(q*.21); vec3 k=mix(vec3(.50,.76,.93),vec3(.62,.85,.97),smoothstep(.5,.95,e))+vec3(.24,.13,.04)*(smoothstep(.02,.05,r)*smoothstep(.17,.13,r)+.7*smoothstep(.22,.24,r)*smoothstep(.29,.27,r));
  f=mix(mix(w,k,smoothstep(.49,.52,e)),f,c.a); }
 f*=f;
 o=vec4(fertig(f*nachts(vec3(.56,.62,.78)+.8053*hell()*vec3(1.7,1.5,1.2))),1.); })";
// Boden der Burg: Steinplatten mit Teppich, links von „burg“ Wiese wie sonst. Ohne Abzweigung und ohne return: Beides
// zusammen mit Bildzugriffen hat eine Konsole beim Start zum Absturz gebracht (0.36.1). Erst alle Bilder lesen, dann mischen.
static const char* F_BURG = F_KOPF R"(
uniform sampler2D weg; uniform sampler2D karte; uniform float burg;
void main(){ vec4 g=texture(bild,p.xz/8.); float w=texture(bild,p.xz/5.).a-.5; vec4 ka=texture(karte,u); vec3 we=texture(weg,p.xz/8.).rgb;
 float m=ka.r+(g.a-.5)*.3; vec3 f=mix(g.rgb*mix(vec3(1.),vec3(.80,.84,.70),smoothstep(.36,.49,m)),we,smoothstep(.49,.53,m))*c.rgb;
 { float h=dot(g.rgb,vec3(.4,.5,.1)); float d=sin(p.x*.42+1.7*sin(p.z*.31)+p.z*.5)*.5+.5;
  vec3 w=mix(vec3(.70,.78,.90),vec3(.82,.88,.965),smoothstep(.3,.75,h)*.45+.55*smoothstep(.15,.95,d))-.11*smoothstep(.40,.56,m)*vec3(1.,.80,.50);
  float e=ka.a+(g.a-.5)*.09; w=mix(w,vec3(.95,.98,1.),smoothstep(.36,.47,e));
  float q=p.x*.8+p.z*.55+.5*sin(p.z*.7)+.4*sin(p.x*.33),r=fract(q*.21); vec3 k=mix(vec3(.50,.76,.93),vec3(.62,.85,.97),smoothstep(.5,.95,e))+vec3(.24,.13,.04)*(smoothstep(.02,.05,r)*smoothstep(.17,.13,r)+.7*smoothstep(.22,.24,r)*smoothstep(.29,.27,r));
  f=mix(mix(w,k,smoothstep(.49,.52,e)),f,c.a); }  // Schnee, ohne ihn ist c.a 1
 vec2 q=p.xz/vec2(2.2,1.5); q.x+=.5*mod(floor(q.y),2.); vec2 k=floor(q); q=abs(fract(q)-.5); float d=max((q.x-.5)*2.2,(q.y-.5)*1.5); float r=fract(sin(dot(k,vec2(12.9,78.2)))*43758.5);
 vec3 s=mix(vec3(.25,.26,.38),vec3(.32,.32,.44),r)+w*.06; s*=mix(.60,1.,smoothstep(-.015,-.075,d)); s+=.07*smoothstep(-.06,-.09,d)*smoothstep(-.16,-.10,d);
 vec3 t=mix(vec3(.66,.17,.20),vec3(.72,.22,.23),step(.5,fract(p.x*1.4+p.z*1.4)))+w*.05; t=mix(t,vec3(.93,.72,.30),smoothstep(.635,.645,ka.r)*smoothstep(.70,.69,ka.r));
 s=mix(s,t,smoothstep(.605,.615,ka.r)); s=mix(vec3(.13,.11,.19),s,smoothstep(.45,.55,ka.a));
 f=mix(f,s,step(burg,p.x)*max(step(burg,-1e8),step(.5,ka.a))); f*=f;
 o=vec4(fertig(f*nachts(vec3(.56,.62,.78)+.8053*hell()*vec3(1.7,1.5,1.2))),1.); })";
// Sandstrand und Meer: Karte.r sagt im nassen Sand, ab wann die Welle dort ist, Karte.a den Abstand zum Ufer, die Eckfarbe
// auf der Levelkarte, wo noch Gras wächst. Auch hier ohne Abzweigung
static const char* F_STRAND = F_KOPF R"(
uniform sampler2D karte; uniform vec4 flut; uniform vec3 zeit;
void main(){ vec4 g=texture(bild,p.xz/8.); float k=texture(bild,p.xz/3.1).a-.5; vec4 ka=texture(karte,u); float n=ka.r;
 float ti=max(-flut.y,0.),d=(ka.a-.5)*8.+9.*ti+flut.z+.11*sin(p.x*1.7+p.z*1.3+zeit.x)+.10*k;
 float na=1.-smoothstep(.84,.97,n);
 vec3 s=mix(vec3(.93,.82,.60),vec3(.985,.91,.72),smoothstep(-.6,.7,sin(p.x*.5+1.3*sin(p.z*.4))+1.4*k))+k*.09;
 s-=.035*smoothstep(.5,.95,sin(p.z*4.6+1.5*sin(p.x*.8)+2.*k)); const float wu=WUESTE; s=mix(s,vec3(.78,.66,.47)+k*.05,.72*mix(max(na,1.-smoothstep(.1,1.1,d)),.5*na,wu)); s*=mix(vec3(1.),vec3(1.01,.955,.86),wu); s=mix(g.rgb,s,smoothstep(.3,.7,c.a+(g.a-.5)*.5));
 float t=clamp(-d*.25,0.,1.); vec3 m=mix(mix(vec3(.60,.92,.86),vec3(.17,.66,.80),smoothstep(0.,.42,t)),vec3(.11,.50,.74),smoothstep(.42,1.,t));
 float zx=p.x+zeit.y,zz=p.z+zeit.z,q=sin(zx*1.25+1.6*sin(zz*.9+zeit.x)+zeit.x*.4)+sin(zz*1.45+1.5*sin(zx*.7-zeit.x*.7)-zeit.x*.3); float li=smoothstep(.16,.02,abs(q)); m+=vec3(.15,.13,.09)*li*(1.-.45*t);
 s=mix(s,s*vec3(.80,.90,.96),ti); s+=vec3(.13,.15,.12)*li*ti;   float dw=sin(zx*.9+1.7*sin(zz*.35)+zz*.6); vec3 du=mix(vec3(.90,.64,.37),vec3(.98,.79,.51),smoothstep(-.9,1.,dw+1.3*k)); du-=.05*smoothstep(.45,.95,sin(zz*3.4+1.3*sin(zx*.7)+2.*k)); m=mix(m,du,wu);
  float f=max(flut.y,0.)*smoothstep(.0,.03,flut.x-n)*step(n,.985); s=mix(s,vec3(.50,.86,.85)+.12*li,f*.8);
 s=mix(s,vec3(1.),max(flut.w,0.)*na*smoothstep(.09,.01,abs(flut.x-n-.05))*(.75+.5*k)); s=mix(s,vec3(.97,1.,1.),f*.35*smoothstep(.25,.0,abs(q-.7)));
 float ufer=max(smoothstep(.30,.05,abs(d+.16+.10*sin(zeit.x+p.x*.6))),.6*smoothstep(.16,.02,abs(d+1.05+.35*sin(zeit.x*.5+p.x*.4+p.z*.3)+.6*k)));
 vec3 e=mix(s,m,mix(smoothstep(.05,-.05,d),smoothstep(.45,-.35,d),wu)); e=mix(e,vec3(1.),.85*ufer*(1.-wu)); e*=1.-.13*wu*smoothstep(.55,0.,abs(d+.35)); e*=e;
 o=vec4(fertig(e*nachts(vec3(.56,.62,.78)+.8053*hell()*vec3(1.7,1.5,1.2))),1.); })";
// Der Strand der Muschelbucht hat sein eigenes Programm: warmer Sand mit Rippeln, Muschelbruch und Kieseln, nasser Saum, darunter
// ein Meer, in dem man erst den Grund sieht und das dann tief wird, mit Lichtnetz, anrollenden Wellen und Schaum. Ohne Abzweigung
static const char* F_MEER = F_KOPF R"(
uniform sampler2D karte; uniform vec4 flut; uniform vec3 zeit;
float los(vec2 q){ return fract(sin(dot(q,vec2(12.9898,78.233)))*43758.5453); }
float netz(vec2 q,float t){ return 1.-.5*abs(sin(q.x+1.7*sin(q.y*.73+t))+sin(q.y*1.13+1.7*sin(q.x*.81-t))); }
void main(){ vec4 g=texture(bild,p.xz/8.); float k=texture(bild,p.xz/3.1).a-.5,fein=texture(bild,p.xz/1.3).a-.5; vec4 ka=texture(karte,u); float n=ka.r;
 float ti=max(-flut.y,0.),d=(ka.a-.5)*8.+9.*ti+flut.z+.11*sin(p.x*1.7+p.z*1.3+zeit.x)+.10*k;
 float na=1.-smoothstep(.84,.97,n),welle=sin(zeit.x*.6+p.z*.45+.8*sin(p.x*.3));
 vec3 s=mix(vec3(.75,.55,.31),vec3(.85,.67,.41),smoothstep(-.8,.9,sin(p.x*.38+1.6*sin(p.z*.29))+sin(p.z*.51+1.1*sin(p.x*.23))*.6+1.6*k));
 float ri=p.z*5.2+1.9*sin(p.x*.9)+.8*sin(p.x*2.3+p.z)+2.5*k,wo=smoothstep(-.3,.7,sin(p.x*.44+1.3)+sin(p.z*.37+p.x*.21));
 s+=wo*(1.-na)*(.085*vec3(1.,.93,.72)*smoothstep(.1,1.,sin(ri))-.11*vec3(.75,.85,.9)*smoothstep(.25,1.,sin(ri-1.4)));
 s+=.045*fein+.05*smoothstep(.24,.38,fein)-.06*smoothstep(-.22,-.38,fein);
 s=mix(s,vec3(.70,.49,.28)+.07*fein+k*.05,.85*na);
 vec2 z=p.xz*1.15, zk=floor(z), v=fract(z)-.5-(vec2(los(zk),los(zk+7.3))-.5)*.62; float art=los(zk+3.1),dreh=6.2832*los(zk+9.7),gr=.12+.08*los(zk+5.9);
 vec2 w=mat2(cos(dreh),sin(dreh),-sin(dreh),cos(dreh))*v; float muschel=step(art,.13),kiesel=step(.13,art)*step(art,.25),da=(muschel+kiesel)*smoothstep(.55,1.1,d)*(1.-na);
 float form=smoothstep(gr,gr-.022,length(w*vec2(1.,1.28+.25*kiesel))),hof=smoothstep(gr+.035,gr-.04,length((v-vec2(.035,-.04))*vec2(1.,1.25)));
 vec3 ding=mix(vec3(.47,.43,.43),vec3(.70,.64,.58),los(zk+1.7));
 ding=mix(ding,mix(vec3(.96,.72,.60),vec3(.97,.92,.82),los(zk+1.7))*(.86+.14*sin(atan(w.y,w.x+gr*.8)*11.)),muschel);
 ding+=.13*smoothstep(gr*.8,0.,length(v-vec2(-.025,.03)));
 s*=1.-.30*da*hof*(1.-form); s=mix(s,ding,da*form);
 float nass=1.-smoothstep(.25,.95+.30*welle,d); s=mix(s,s*vec3(.70,.68,.70),nass); s+=nass*vec3(.015,.045,.085)*smoothstep(.2,.75,1.-d*.6+k);
 s=mix(g.rgb,s,smoothstep(.3,.7,c.a+(g.a-.5)*.5));
 float zx=p.x+zeit.y,zz=p.z+zeit.z,tief=-d+.10*welle;
 vec3 grund=mix(vec3(.62,.52,.33),vec3(.70,.60,.38),smoothstep(-.6,.6,sin(ri*.7)+k*2.));
 vec3 m=mix(grund,vec3(.25,.70,.62),smoothstep(-.1,.75,tief)); m=mix(m,vec3(.06,.48,.59),smoothstep(.5,1.9,tief)); m=mix(m,vec3(.035,.27,.47),smoothstep(1.6,3.7,tief));
 vec2 nq=vec2(zx,zz); float li=netz(nq*2.3,zeit.x*.5),li2=netz(nq*1.4+3.1,-zeit.x*.3); li*=li; li*=li*li; li2*=li2; li2*=li2;
 m+=vec3(.17,.20,.13)*(li*.8+li2*.35)*(1.-smoothstep(.4,2.6,tief));
 float dg=sin(zx*.55+1.5*sin(zz*.38)+zeit.x*.5)*sin(zz*.72+1.2*sin(zx*.31)-zeit.x*.4); m*=1.+.16*dg*smoothstep(.8,2.4,tief); float st1=sin(zx*1.9+zz*.5+2.2*sin(zz*.47+.6*sin(zx*.23))-zeit.x*.8); m+=vec3(.05,.12,.14)*smoothstep(.93,1.,st1)*smoothstep(-.1,.7,sin(zz*.8+1.9*sin(zx*.41)+zeit.x*.3))*smoothstep(1.2,2.6,tief);
 float ph=d*2.5-zeit.x+1.1*sin(zz*.55+.7*sin(zx*.31))+.5*sin(zz*1.7),kamm=smoothstep(.72,1.,sin(ph)),nah=smoothstep(3.4,.5,tief)*smoothstep(.05,.45,tief);
 m*=1.-.16*smoothstep(.4,1.,sin(ph+1.4))*nah; m=mix(m,vec3(.80,.93,.94),kamm*nah*smoothstep(-.22,.28,k+fein*.8+.25*sin(zz*.9-zeit.x*.2))*.85);
 vec2 gz=nq*3., gk=floor(gz); float gl=los(gk+4.2); m+=vec3(.75)*step(.90,gl)*smoothstep(.18,.04,length(fract(gz)-.5))*smoothstep(.6,1.,sin(zeit.x*1.6+gl*190.))*smoothstep(1.,2.,tief);
 s=mix(s,s*vec3(.80,.90,.96),ti); s+=vec3(.13,.15,.12)*li*ti;
 float f=max(flut.y,0.)*smoothstep(.0,.03,flut.x-n)*step(n,.985); s=mix(s,vec3(.36,.72,.70)+.14*li2,f*.8);
 s=mix(s,vec3(1.),max(flut.w,0.)*na*smoothstep(.09,.01,abs(flut.x-n-.05))*(.75+.5*k)); s=mix(s,vec3(.97,1.,1.),f*.4*smoothstep(.45,.9,li2));
 float rand=d+.13*sin(zeit.x+p.z*.9+.5*sin(p.x*1.3))+.05*sin(p.z*3.1-zeit.x*1.3);
 float saum=smoothstep(.27,.02,abs(rand+.10)-.06*sin(p.z*2.2+zeit.x*.4))*smoothstep(-.34,.02,fein+k*.6),zwei=smoothstep(.10,.01,abs(d-.22-.30*welle+.5*k))*smoothstep(-.05,.2,fein)*smoothstep(-.2,.4,-welle);
 vec3 e=mix(s,m,smoothstep(.03,-.07,rand)); e=mix(e,vec3(.97,.99,.99),max(.92*saum,.6*zwei)); e*=e;
 o=vec4(fertig(e*nachts(vec3(.56,.62,.78)+.8053*hell()*vec3(1.7,1.5,1.2))),1.); })";
// Pyramide: derselbe Boden wie in der Burg, nur aus hellem Sandstein und mit einem türkisen Band statt des Teppichs
static std::string pyramidenProgramm() {
    std::string s = F_BURG;
    for (auto [alt, neu] : {std::pair{"vec3(.25,.26,.38),vec3(.32,.32,.44)", "vec3(.80,.66,.45),vec3(.91,.78,.56)"}, {"vec3(.66,.17,.20),vec3(.72,.22,.23)", "vec3(.24,.56,.58),vec3(.30,.63,.63)"}, {"vec3(.13,.11,.19)", "vec3(.12,.08,.13)"}})
        s.replace(s.find(alt), strlen(alt), neu);
    return s;
}
// Dasselbe Programm zweimal: Am Strand soll die Konsole nicht je Bildpunkt Dünen ausrechnen, die keiner sieht
static std::string strandProgramm(bool wueste) {
    std::string s = F_STRAND;
    return s.replace(s.find("WUESTE"), 6, wueste ? "1." : "0.");
}
// Blubbermoor: Moos statt Sand, Matsch auf dem Weg, dunkles Wasser mit Teppichen aus Wasserlinsen
static std::string moorProgramm() {
    std::string s = strandProgramm(false);
    for (auto [alt, neu] : {std::pair{"vec3(.93,.82,.60),vec3(.985,.91,.72)", "vec3(.31,.50,.29),vec3(.47,.64,.34)"}, {"vec3(.78,.66,.47)", "vec3(.53,.46,.31)"},
                            {"s-=.035*smoothstep(.5,.95,sin(p.z*4.6+1.5*sin(p.x*.8)+2.*k));",  // Schlammstellen, in der Mitte feucht
                             "float sl=sin(p.x*.33+1.6*sin(p.z*.41))+sin(p.z*.47+1.4*sin(p.x*.27))+.9*k; s=mix(s,vec3(.40,.38,.25)+.10*k,.75*smoothstep(.85,1.15,sl)); s+=.09*vec3(.7,.9,.8)*smoothstep(1.45,1.6,sl)*smoothstep(.2,.5,k+.4*sin(p.x*2.3+p.z));"},
                            {"vec3(.60,.92,.86),vec3(.17,.66,.80)", "vec3(.44,.64,.45),vec3(.22,.47,.41)"}, {"vec3(.11,.50,.74)", "vec3(.13,.36,.37)"}, {"vec3(.15,.13,.09)*li", "vec3(.05,.09,.06)*li"},
                            {"m=mix(m,du,wu);", "m=mix(m,vec3(.52,.71,.33)+.22*k,.8*smoothstep(.55,.95,sin(p.x*.55+1.7*sin(p.z*.4))+sin(p.z*.7+1.3*sin(p.x*.35))+.9*k)*smoothstep(-.3,-.9,d));"},
                            {"s=mix(g.rgb,s,", "s=mix(vec3(.95,.83,.56)+k*.09,s,"},  // auf der Karte beginnt das Moor hinter der Wüste
                            {"e=mix(e,vec3(1.),.85*ufer*(1.-wu));", "e=mix(e,vec3(.70,.86,.50),.5*ufer);"}}) {
        const size_t wo = s.find(alt);
        if (wo == s.npos) TraceLog(LOG_WARNING, "Moorboden: %s fehlt", alt);
        else s.replace(wo, strlen(alt), neu);
    }
    return s;
}
// Funkelhöhle: violetter Fels mit Rissen und Kristallglitzer, dazwischen ein klarer See, der von unten leuchtet
static std::string hoehlenProgramm() {
    std::string s = strandProgramm(false);
    for (auto [alt, neu] : {std::pair{"vec3(.93,.82,.60),vec3(.985,.91,.72)", "vec3(.47,.43,.62),vec3(.60,.55,.74)"}, {"vec3(.78,.66,.47)", "vec3(.72,.66,.78)"},
                            {"s-=.035*smoothstep(.5,.95,sin(p.z*4.6+1.5*sin(p.x*.8)+2.*k));",
                             "float sl=sin(p.x*.62+1.7*sin(p.z*.5+.3))+sin(p.z*.8+1.5*sin(p.x*.43)); s*=1.-.17*smoothstep(.10,.02,abs(sl)); s+=vec3(.30,.42,.50)*smoothstep(.95,.995,sin(p.x*6.7+2.6*sin(p.z*3.1))*sin(p.z*6.1+2.2*sin(p.x*2.7)))*(.55+.45*sin(zeit.x*1.6+p.x*2.+p.z));"},
                            {"vec3(.60,.92,.86),vec3(.17,.66,.80)", "vec3(.44,.76,.90),vec3(.17,.46,.72)"}, {"vec3(.11,.50,.74)", "vec3(.11,.27,.56)"}, {"vec3(.15,.13,.09)*li", "vec3(.10,.19,.22)*li"},
                            {"m=mix(m,du,wu);", "m+=vec3(.05,.16,.20)*smoothstep(.5,1.6,sin(p.x*.31+1.5*sin(p.z*.27))+sin(p.z*.44+1.2*sin(p.x*.22)));"},
                            {"s=mix(g.rgb,s,", "s=mix(vec3(.42,.59,.33)+k*.09,s,"},  // auf der Karte beginnt die Höhle hinter dem Moor
                            {"e=mix(e,vec3(1.),.85*ufer*(1.-wu));", "e=mix(e,vec3(.66,.90,1.),.55*ufer);"}}) {
        const size_t wo = s.find(alt);
        if (wo == s.npos) TraceLog(LOG_WARNING, "Höhlenboden: %s fehlt", alt);
        else s.replace(wo, strlen(alt), neu);
    }
    return s;
}
// Wolken (W-1 bis W-6): Watte statt Sand, statt des Meeres schaut man hinunter. tf ist die Stelle, die der Blick weit unten trifft, darum wandern Felder und Schleier langsamer mit
static std::string himmelProgramm() {
    std::string s = strandProgramm(false);
    for (auto [alt, neu] : {std::pair{"vec3(.93,.82,.60),vec3(.985,.91,.72)", "vec3(.80,.85,.96),vec3(.95,.96,1.)"}, {"vec3(.78,.66,.47)", "vec3(1.,.92,.78)"},
                            {"+.11*sin(p.x*1.7+p.z*1.3+zeit.x)+.10*k;", "+.34*abs(sin(p.x*1.15+.7*sin(p.z*.9)))+.30*abs(sin(p.z*1.3+.8*sin(p.x*.7)))-.12+.12*k;"},
                            {"s-=.035*smoothstep(.5,.95,sin(p.z*4.6+1.5*sin(p.x*.8)+2.*k));", "s-=vec3(.085,.065,.02)*smoothstep(.1,1.5,sin(p.x*.8+1.4*sin(p.z*.7))+sin(p.z*1.05+1.2*sin(p.x*.6))+.9*k);"},
                            {"vec3(.60,.92,.86),vec3(.17,.66,.80)", "vec3(.50,.73,.95),vec3(.42,.67,.93)"}, {"vec3(.11,.50,.74)", "vec3(.36,.61,.91)"}, {"vec3(.15,.13,.09)*li", "vec3(0.)*li"},
                            {"m=mix(m,du,wu);",
                             "vec2 tf=(auge.xz+(p.xz-auge.xz)*(1.+34./max(auge.y,1.))+vec2(zeit.y,0.))*.30; float la=sin(tf.x*.31+1.9*sin(tf.y*.23))+sin(tf.y*.37+1.6*sin(tf.x*.19)); vec3 fe=mix(vec3(.45,.70,.55),vec3(.66,.78,.52),smoothstep(-.2,.6,sin(tf.x*1.9)*sin(tf.y*2.3)));"
                             " m=mix(m,vec3(.62,.84,.93),.6*smoothstep(.10,.45,la)); m=mix(m,fe,.62*smoothstep(.40,.55,la)); vec2 th=(auge.xz+(p.xz-auge.xz)*(1.+13./max(auge.y,1.))+vec2(zeit.y*1.6,0.))*.42+vec2(zeit.x*.35,0.);"
                             " float wo=sin(th.x*.55+1.8*sin(th.y*.6))+sin(th.y*.9+1.5*sin(th.x*.4))+.35*sin(th.x*2.1+1.2*sin(th.y*1.7)); m=mix(m,vec3(.90,.94,1.),.78*smoothstep(.55,1.5,wo));"},
                            {"s=mix(g.rgb,s,", "s=mix(vec3(.92,.94,1.)+k*.06,s,"},
                            {"e=mix(e,vec3(1.),.85*ufer*(1.-wu));", "e=mix(e,vec3(.66,.72,.93),.62*smoothstep(.50,.02,d)*smoothstep(-.05,.03,d));"}}) {
        const size_t wo = s.find(alt);
        if (wo == s.npos) TraceLog(LOG_WARNING, "Himmel: %s fehlt", alt);
        else s.replace(wo, strlen(alt), neu);
    }
    return s;
}
// Glutberg: dunkle Felsplatten mit Aschepfad statt Sand, Lava statt Meer: treibende Krustenschollen mit glühenden Fugen und Blasen.
// Fels und Lava teilen sich dieselben Zellen, gerechnet wird also nur einmal. flut.x: Lavafront der Flucht, flut.y: ihr Anfang links,
// flut.z wie oben
static const char* F_GLUT = F_KOPF R"(
uniform sampler2D karte; uniform vec4 flut; uniform vec3 zeit;
float los(vec2 q){ return fract(sin(dot(q,vec2(12.9898,78.233)))*43758.5453); }
void main(){ vec4 g=texture(bild,p.xz/8.); float k=texture(bild,p.xz/3.1).a-.5,fein=texture(bild,p.xz/1.3).a-.5; vec4 ka=texture(karte,u);
 float d=(ka.a-.5)*8.+flut.z+.13*sin(p.x*1.9+p.z*1.5)+.24*k; d=min(d,max(p.x-flut.x+.34*sin(p.z*1.3+zeit.x)+.2*sin(p.z*3.1-zeit.x*1.7),flut.y-p.x));
 float nassl=step(d,0.);
 vec2 q=(p.xz+nassl*(zeit.yz+vec2(.45*sin(zeit.x*.1),.45*cos(zeit.x*.2))))*mix(.52,.78,nassl); q+=.20*sin(q.yx*2.3)+.09*k;
 vec2 b0=floor(q-.5);
 vec2 c0=b0,c1=b0+vec2(1.,0.),c2=b0+vec2(0.,1.),c3=b0+vec2(1.,1.);
 float a0=length(q-c0-.18-.64*vec2(los(c0),los(c0+17.3))),a1=length(q-c1-.18-.64*vec2(los(c1),los(c1+17.3))),a2=length(q-c2-.18-.64*vec2(los(c2),los(c2+17.3))),a3=length(q-c3-.18-.64*vec2(los(c3),los(c3+17.3)));
 float f1=min(a0,a1),f2=max(a0,a1),wer=mix(los(c0+3.7),los(c1+3.7),step(a1,a0));
 wer=mix(wer,los(c2+3.7),step(a2,f1)); f2=min(f2,max(f1,a2)); f1=min(f1,a2);
 wer=mix(wer,los(c3+3.7),step(a3,f1)); f2=min(f2,max(f1,a3)); f1=min(f1,a3);
 float fuge=f2-f1;
 vec3 s=mix(vec3(.27,.20,.23),vec3(.38,.29,.29),wer*.7+.3*smoothstep(-.7,.8,sin(p.x*.45+1.2*sin(p.z*.5))))+k*.10+fein*.07;
 s+=.07*vec3(1.,.85,.75)*smoothstep(.06,.12,fuge)*smoothstep(.24,.13,fuge);
 float rille=smoothstep(.065,.015,fuge)*(1.-nassl*.0); s*=1.-.40*rille*smoothstep(-.35,.25,sin(p.x*1.7+2.*k)+sin(p.z*1.4+p.x*.8)+1.);
 float gl=rille*smoothstep(.2,1.1,sin(p.x*.21+1.3)+sin(p.z*.33-p.x*.12))*(.7+.3*sin(zeit.x*.7+p.x*.4));
 float na=(1.-smoothstep(.84,.97,ka.r))*smoothstep(.62,.74,ka.r); s=mix(s,vec3(.55,.45,.41)+k*.08+fein*.02+.05*smoothstep(.24,.36,fein),.85*na); s=mix(vec3(.96,.87,.67)+k*.08,s,smoothstep(.3,.7,c.a+(g.a-.5)*.5));
 float ei=smoothstep(.62,.05,ka.r),ri=smoothstep(.10,.0,abs(sin(p.x*2.1+1.3*sin(p.z*1.7))+sin(p.z*2.4+p.x*.6)-.2)); s=mix(s,vec3(.70,.88,.97)+.14*k+.12*ri,ei*.92);
 float frei=1.-smoothstep(.0,.2,ei); gl=max(gl,rille*smoothstep(1.9,.2,d))*frei*smoothstep(.3,.8,c.a);
 s=mix(s,mix(vec3(.17,.09,.11),vec3(.93,.99,1.),ei),.9*smoothstep(.62,.10,d));
 vec3 glimm=vec3(1.,.40,.05)*smoothstep(.30,.02,d)*frei;
 vec2 weit=p.xz+zeit.yz; float strom=smoothstep(.55,1.25,sin(weit.x*.31+2.1*sin(weit.y*.23+zeit.x*.1))+sin(weit.y*.43+1.4*sin(weit.x*.17))+.6*k);  // breite Ströme, die die Schollen auftauen
 float t=fract(zeit.x*.1591549+wer*7.),tief=smoothstep(-.12,-.75,d),scholle=smoothstep(.07,.19,fuge+.05*fein+.16*strom)*tief*step(.10,wer)*(1.-.75*strom);
 vec3 m=mix(vec3(1.,.74,.20),vec3(.98,.40,.06),smoothstep(.0,.16,fuge)); m=mix(m,vec3(.80,.20,.07),smoothstep(.16,.45,fuge)*tief);
 vec3 kr=mix(vec3(.25,.09,.11),vec3(.40,.13,.11),smoothstep(.2,.9,wer))+.10*k+.09*fein; kr=mix(kr,vec3(.74,.22,.07),smoothstep(.30,.07,fuge)*.75);
 kr+=.07*smoothstep(.62,.20,f1)*vec3(1.,.5,.4); kr=mix(kr,vec3(.84,.27,.06),step(.82,wer)*(.55+.45*sin(zeit.x*1.1+wer*40.))*smoothstep(.55,.05,f1));
 kr*=1.-.22*smoothstep(-.2,-1.2,sin(weit.x*.27+1.8*sin(weit.y*.31))+sin(weit.y*.22));  // und dunkle, erkaltete Felder
 m=mix(m,vec3(1.,.58,.09)+.10*k,.75*strom*tief); m=mix(m,kr,scholle);
 float blase=step(wer,.24),ring=smoothstep(.04,.01,abs(f1-.04-.17*t))*(1.-t)*blase*tief;
 m=mix(m,vec3(1.,.66,.13),max(ring,smoothstep(.09,.04,f1)*blase*tief*smoothstep(.0,.35,t)*(1.-t)));
 m=mix(m,vec3(1.,.93,.55),smoothstep(-.34,-.05,d+.08*sin(zeit.x*.8+p.x*.9+p.z*.7)));
 m*=.94+.06*sin(zeit.x*1.3+p.x*.8+p.z*1.1);
 s*=s; m*=m; vec3 l=nachts(vec3(.56,.62,.78)+.8053*hell()*vec3(1.7,1.5,1.2));
 o=vec4(fertig(mix(s*l+vec3(1.,.30,.04)*gl*(1.-na)+glimm,m*1.75,smoothstep(.04,-.04,d))),1.); })";
static const char* F_LEER = "#version 330\nvoid main(){}";
static const char* F_WEICH = R"(#version 330
in vec2 fragTexCoord; out vec4 o; uniform sampler2D texture0; uniform vec2 dir;
void main(){ vec3 c=texture(texture0,fragTexCoord).rgb*.227; c+=(texture(texture0,fragTexCoord+dir*1.385).rgb+texture(texture0,fragTexCoord-dir*1.385).rgb)*.316; c+=(texture(texture0,fragTexCoord+dir*3.231).rgb+texture(texture0,fragTexCoord-dir*3.231).rgb)*.0703; o=vec4(c,1.); })";
static const char* F_ENDE = R"(#version 330
in vec2 fragTexCoord; out vec4 o; uniform sampler2D texture0; uniform sampler2D weich; uniform float staerke; uniform float nacht; uniform float grau;
void main(){ vec2 q=fragTexCoord-.5; vec3 c=texture(texture0,fragTexCoord).rgb; c=mix(c,texture(weich,fragTexCoord).rgb,smoothstep(.33,.5,abs(q.y))*staerke); c=mix(vec3(dot(c,vec3(.3,.59,.11))),c,1.16); float l=dot(c,vec3(.3,.59,.11)); c=mix(c,vec3(l*.94+.02)*vec3(1.,.98,1.04),grau*(1.-smoothstep(.34,.62,max(c.r,max(c.g,c.b))-min(c.r,min(c.g,c.b))))); c=mix(c,(c*.8+l*.35)*vec3(.50,.57,.88),max(nacht,0.)); c=mix(c,(c*.80+l*.16)*vec3(.34,.84,1.12),max(-nacht,0.)); o=vec4(c*(1.04-dot(q,q)*.38),1.); })";

static unsigned pFig, pFest, pBoden, pBurg, pPyr, pStrand, pGlut, pWueste, pMoor, pHoehle, pHimmel, pFigS, pFestS;
static Shader sWeich, sEnde;
static int uDir, uWeich, uStark, uNacht, uGrau, uWeg[2], uKarte[8], uBurg, uPyr[3], uFlut[6], uZeit[6];
struct Orte {
    int vp, ort, skal, kn, lvp, auge, ton, ms, bild, sch, kipp, form, staub, dunkel, lichter, lampe, durch;
};
static int uGold = -1, uGoldW = -1;
static Orte oFig, oFest, oBoden, oBurg, oPyr, oStrand, oGlut, oWueste, oMoor, oHoehle, oHimmel, oFigS, oFestS;
static Orte orte(unsigned p) {
    auto g = [&](const char* n) { return rlGetLocationUniform(p, n); };
    return {g("vp"),    g("ort"),         g("skal"),   g("kn"),       g("lvp"),  g("auge"),
            g("ton"),   g("mitSchatten"), g("bild"),   g("schatten"), g("kipp"), g("form"),
            g("staub"), g("dunkel"),      g("lichter"), g("lampe"),    g("durch")};
}

// ---------- Modelle ----------
struct Anim {
    char name[32];
    int n;
    std::vector<float> m;
};
struct Punktort {  // Stelle an einem Knochen, an der etwas Eigenes sitzt: Kopf oder Schild des Knochenritters
    int knochen = 0;
    Vector3 o{}, r{0, 0, 1};
};
struct Figur {
    unsigned vao = 0;
    int indizes = 0, alle = 0, knochen = 0, hand = -1;  // hand: Knochen der Klinge
    float waffe[2] = {-9, -9};                          // Knochen, an denen eine Waffe hängt
    Vector3 k0{}, k1{};                       // Klingenanfang und -spitze
    Texture2D bild{}, kleid[KOSTUEME]{};      // kleid: Farbbilder der Kostüme
    uint32_t grenze[KOSTUEME + 1]{};          // Ende der Grundfigur, dann je Kostüm das Ende seiner eigenen Teile
    std::vector<Anim> a;
    std::vector<Punktort> punkte;
    int finde(const char* n) const {
        for (size_t i = 0; i < a.size(); i++)
            if (!strncmp(a[i].name, n, 31)) return int(i);
        if (!strcmp(n, "Spellcast_Raise")) return finde("Blocking");  // Runa zaubert nicht, sie hält den Schild fest
        TraceLog(LOG_WARNING, "Animation fehlt: %s", n);
        return 0;
    }
};
struct Fest {
    unsigned vao = 0, vbo = 0;
    int n = 0;
    Texture2D bild{};
};
struct FV {
    float p[3], n[3], u[2];
    unsigned char c[4];
};
static Figur fig[10];  // 6 und 7: Ritter mit Hammer und Speer, 8: Tamo, 9: Klapper
static Figur& figurVon(int held) { return fig[held >= int(Held::Schnitzer) ? held + 5 : held]; }
struct Block {  // Kulisse in Kacheln, damit nur gezeichnet wird, was im Bild ist
    Fest f;
    V2 a, b;
};
static std::vector<Block> kulisse;
static Fest boden, bStrand, bGlut, bWueste, bMoor, bHoehle, bHimmel;  // bStrand: das Stück Küste auf der Levelkarte
enum {
    T_HAUFEN,
    T_KRUG,
    T_KISTE,
    T_FASS,
    T_STRAUCH,
    T_KRUG_SCHNEE,
    T_KISTE_SCHNEE,
    T_FASS_SCHNEE,
    T_STRAUCH_SCHNEE,
    T_SCHERBE,
    T_LATTE,
    T_BLATT,
    T_HERZCHEN,
    T_PODEST1,
    T_PODEST2,
    T_PODEST1_SCHNEE,
    T_PODEST2_SCHNEE,
    T_SCHILD,
    T_PLATTE,
    T_PLATTE_AN,
    T_UHR,
    T_LATERNE,
    T_LATERNE_AN,
    T_LOCH,
    T_LOCH_ZU,
    T_KEKS,
    T_M_HAMMER, T_M_KUGEL, T_M_GLIED, T_M_GLIED2, T_M_GRIFF, T_M_BUMERANG, T_M_SCHWERT, T_M_HELM, T_M_KLUNKER,
    T_APFELBAUM,
    T_APFELBAUM_STAUB,
    T_APFEL,
    T_SB_STAMM,
    T_SB_FUSS,
    T_SB_KRONE,
    T_SB_KAHL,
    T_SB_FREI,
    T_OMA,
    T_SCHLEIM,
    T_SCHLEIM_FREI,
    T_SK,
    T_SK_SCHWINDLIG,
    T_SK_FREI,
    T_KRONE,
    T_KUCHEN,
    T_KARREN,
    T_RAD,
    T_BUSCHAUGEN,
    T_BRUNNEN,
    T_KOBOLD,
    T_KOBOLD_FROH,
    T_GLOCKE,
    T_KAEFER,
    T_BLUME_ZU,
    T_BLUME_AUF,
    T_FAHNE,
    T_WIMPEL,
    T_MASTPLATZ,
    T_ZELT,
    T_BEWOHNER,
    T_BEWOHNER2,
    T_BEWOHNER3,
    T_BURGTOR,
    T_TORFLUEGEL,
    T_TORFLUEGEL_KAPUTT,
    T_BRETT,
    T_AK_KOERPER,
    T_AK_FREI,
    T_AK_EIMER,
    T_AK_ARM,
    T_AK_FUSS,
    T_AK_STAMM,
    T_BR_SCHLAF,
    T_BR_WACH,
    T_BR_WILD,
    T_BR_FREI,
    T_BR_KRONE,
    T_BR_KRONE_HERBST,
    T_BR_KRONE_FREI,
    T_BR_ARM,
    T_BR_STUMPF,
    T_WURZELHUEGEL,
    T_WURZEL_AUF,
    T_WURZELSPITZE,
    T_ZEIGER,
    T_KNOTEN,
    T_TROMMEL,
    T_PFAHL,
    T_ZAUBERKUGEL,
    T_LICHTPFEIL,
    T_TOPFLING,
    T_TOPFLING_DECKEL,
    T_GUCKGUCK,
    T_GUCKGUCK_VISIER,
    T_KRABBE, T_KRABBE_SCHERE, T_BUDDLER, T_SANDHUEGEL, T_SANDLOCH, T_GLUEH_MUSCHEL, T_PLANKE, T_TREIBFASS, T_FLOSS, T_FLOSS_MAST, T_FLOSS_WIMPEL, T_SEEFELS, T_BOJE, T_BOJENGLOCKE, T_SCHAUMWALZE, T_FIETE, T_MOEWE, T_FLASCHENPOST,
    T_SG_0, T_SG_1, T_SG_2, T_SG_3, T_SG_4, T_SG_5, T_SG_KARREN, T_TA_MUSCHEL, T_TA_DECKEL, T_TA_S0, T_TA_S1, T_TA_S2, T_TA_S3, T_TA_KORB, T_TA_QUALLE, T_TA_LOCH, T_KORALLE, T_KORALLE2, T_SEEGRAS, T_LINSE,
    T_LT_LATERNE, T_LT_SPIEGEL, T_LT_DOPPEL, T_LT_SCHIENE, T_LT_GLAS, T_LT_KRISTALL, T_LT_MOTTE, T_LT_FLUEGEL, T_LT_TURM, T_LT_PLATTFORM, T_LT_LAMPE, T_LT_KRANZ, T_LT_SCHIFF, T_LT_BOOT,
    T_KB_SCHIFF, T_KB_BOCK, T_KB_RAD, T_KB_LAFETTE, T_KB_ROHR, T_KB_KISTE, T_KB_KUGEL, T_KB_BOMBE, T_KB_LECK, T_KB_FLICKEN, T_KB_TURM, T_KB_STAUBROHR, T_KB_FASS, T_KB_FESTUNG, T_GO_0, T_GO_1, T_GO_2, T_GO_ROHR, T_GO_LIDER, T_GO_BRAUEN,
    T_ES_KREBS, T_ES_BRAUEN, T_ES_LIDER, T_ES_BEINE_0, T_ES_BEINE_1, T_ES_SCHERE, T_ES_ZANGE, T_ES_SCHWANZ, T_ES_KANNE, T_ES_TRUHE, T_ES_DECKEL, T_ES_SCHIFF, T_ES_ANKER, T_ES_GLIED, T_ES_SCHLOSS, T_ES_RISSE_1, T_ES_RISSE_2, T_ES_LOCH_1, T_ES_LOCH_2, T_ES_KIND, T_ES_NEST, T_ES_BURG, T_ES_AKKORDEON,
    T_WL_1, T_WL_2, T_WL_3, T_WL_BAND, T_WL_REST, T_WL_HAUFEN, T_WL_EIMER,
    T_GL_SCHLOT, T_GL_MURMEL, T_GL_KAEFER, T_GL_KAEFER_HEISS, T_GL_MAUS, T_GL_GEROELL1, T_GL_GEROELL2, T_GL_BROCKEN, T_GL_FELS, T_GL_STEIN, T_GL_TURMFELS, T_GL_KRISTALL, T_GL_LATERNE, T_GL_PODEST1, T_GL_PODEST2, T_GL_PODEST3, T_LR_LORE, T_LR_GLEIS, T_LR_LANG, T_LR_BOCK, T_LR_ENDE, T_LR_FELS, T_LR_BALKEN, T_LR_STEIN, T_LR_FLEDER, T_LR_FLUEGEL, T_LR_TOR, T_EI_EIMER, T_EI_VOLL, T_EI_HAHN, T_EI_ASCHE, T_EI_BLASE, T_FR_GEIST, T_FR_STARR, T_FR_SCHLAF, T_FW_HAUS, T_FW_HAUS_AUS, T_FW_FUNKE, T_FW_BROCKEN, T_FW_RIESE, T_FW_RAKETE, T_ZG_EIS, T_ZG_EISSTAPEL, T_ZG_BOGEN, T_ZG_FELS0, T_ZG_FELS1, T_ZG_FELS2, T_DR_AUGEN, T_DR_KOPF, T_DR_KOPF_ZU, T_DR_KOPF_FROH, T_DR_NASE, T_DR_GLIED, T_DR_SCHAL, T_DR_SPITZE, T_DR_RUMPF, T_DR_FLUEGEL_R, T_DR_FLUEGEL_L, T_DR_FELS, T_DR_FELS_RISS, T_DR_TUCH, T_DR_KNUELL, T_DR_RUECKEN, T_DR_WELLE, T_DF_FLUSE, T_DF_WOLKE, T_DF_WOLKCHEN, T_DF_SCHLOSS, T_DF_GEIGE, T_STK_MANTEL, T_STK_MANTEL_ZU, T_STK_HAND, T_STK_RIESE, T_STK_JUNGE, T_STK_JUNGE_FROH, T_STK_FLOETE, T_STK_UHR, T_STK_SPIEGEL, T_PORTAL, T_PORTAL_LICHT, T_STARKKRONE, T_WL_TRAEGER, T_WL_BOMBE, T_WL_KIPP, T_WL_GOLEM, T_WL_KERN, T_WL_ARM, T_WL_FELS, T_GR_TROLL, T_GR_TROLLARM, T_GR_TROLLKEULE, T_GR_KEKS, T_GR_MAGUS, T_GR_HUT, T_GR_STAB, T_GR_SCHUETZ, T_GR_BOGEN, T_GR_PFEIL, T_GR_HEXE, T_GR_LOEFFEL, T_GR_KESSEL, T_GR_FLASCHE, T_GR_SCHATZ, T_JU_TORTE, T_JU_SAHNE, T_JU_KLECKS, T_JU_VASE, T_JU_KNALL, T_JU_RIESE, T_JU_RISS1, T_JU_RISS2, T_JU_RISS3, T_JU_VIEL_AUF, T_JU_VIEL_ZU, T_JU_VIEL_SATT, T_JU_BALLON, T_JU_BALLON_GOLD, T_JU_BALLON_BUNT, T_JU_PINATA, T_JU_SEIL, T_JU_BONBON, T_JU_BONBON2, T_JU_BONBON3, T_JU_WULST, T_JU_TURM, T_JU_BUDE, T_JU_MAST, T_JU_FAEHNCHEN, T_SP_TANNE, T_SP_BAUM, T_SP_HAUS1, T_SP_HAUS2, T_SP_HAUS3,
    T_TROMMELMAUS,
    T_FLATTERLING,
    T_FLATTERLING_FLUEGEL,
    T_PUSTEPILZ,
    T_FEDERPILZ,
    T_TEICH,
    T_KATAPULT,
    T_KATAPULT_ARM,
    T_WURFSTEIN,
    T_STEINE,
    T_RAMMWAGEN,
    T_TURM_WAGEN,
    T_TURM_STOCK,
    T_TURM_DACH,
    T_SEILPFOSTEN,
    T_SEIL,
    T_HEU,
    T_FELS,
    T_STAMMQUER,
    T_STERNGROSS,
    T_RAMPE,
    T_SEE,
    T_INSEL,
    T_SEEROSE,
    T_MOOR,
    T_KRAKE_ZU,
    T_KRAKE_AUF,
    T_KRAKE_FREI,
    T_GLIED,
    T_GLIED_FREI,
    T_PFEFFER,
    T_SAECKE,
    T_GEBUESCH,
    T_AUGENPAAR,
    T_EULE,
    T_EULE_KOPF,
    T_EULE_KOPF_AUF,
    T_STUMPF,
    T_ZWEIG,
    T_BACHUFER,
    T_BACHWASSER,
    T_SCHAUM,
    T_TRITTPLATTE,
    T_TRITTPLATTE_BREIT,
    T_UMRISS,
    T_UMRISS_BREIT,
    T_ROLLFELS,
    T_FROSCH,
    T_FROSCH_SPRUNG,
    T_WURZELSEIL,
    T_SEILTUCH,
    T_SCHNEEMANN,
    T_SCHNEEHAUFEN,
    T_EISFELS,
    T_FUNKEL,
    T_FUNKEL_MATT,
    T_FLAMME,
    T_FEUERSCHALE,
    T_FEUERSTELLE,
    T_EISWAND,
    T_GLOCKENBOGEN,
    T_GLOECKCHEN,
    T_EISBLOCK,
    T_BEIN,
    T_ROBBE,
    T_ROBBE_FREI,
    T_WICHT_ROT,
    T_WICHT_BLAU,
    T_WICHT_GELB,
    T_WICHT_FREI,
    T_WICHT_FREI_BLAU,
    T_WICHT_FREI_GELB,
    T_SCHNEEBALL,
    T_RIESENKUGEL,
    T_ROLLKUGEL,
    T_MAUER_LAGE,
    T_MAUER_LAGE2,
    T_MAUER_ZINNE,
    T_MUETZE,
    T_OBERWICHT,
    T_OBERWICHT_FREI,
    T_SCHNEEBROCKEN,
    T_SCHLUCHT,
    T_SCHLUCHT_L,
    T_SCHLUCHT_R,
    T_EISTOR,
    T_ZIELSCHEIBE,
    T_ZIELPFAHL,
    T_SCHNEEBURG,
    T_SCHNEEHELD,
    T_SCHAL,
    T_FLOCKE,
    T_YETI_RUMPF,
    T_YETI_FROH,
    T_YETI_ARM,
    T_YETI_FUSS,
    T_YETI_SCHNEE,
    T_YETI_KUGEL,
    T_ZAPFEN,
    T_KLANGRAND,
    T_KLANGPLATTE,
    T_GLOCKE_GROSS,
    T_GLOCKENSTUHL,
    T_FUSSTOR,
    T_KREIDE,
    T_WUERMCHEN,
    T_SCHEIBE_AUSSEN,
    T_SCHEIBE_INNEN,
    T_SCHEIBE_RAND,
    T_ROLLFASS,
    T_GLOCKENSPIEL,
    T_TORSTANGE,
    T_SCHANZE,
    T_SCHLITTEN_RUNA,
    T_SCHLITTEN_PIMM,
    T_SCHLITTEN_FINN,
    T_SCHLITTEN_TAMO,
    T_SCHLITTEN_KLAPPER,
    T_SOCKE_ROT,
    T_SOCKE_BLAU,
    T_VOGEL,
    T_PIEKSER,
    T_STACHELN,
    T_MAUL,
    T_ROLLSTEIN,
    T_SK_KUGEL,
    T_SK_LOCH,
    T_SK_SCHILD,
    T_SK_HELM,
    T_SK_HELLEBARDEN,
    T_SK_SAEULE,
    T_SK_NOTE,
    T_KR_SOCKEL,
    T_KR_0,
    T_KR_1,
    T_KR_2,
    T_KR_3,
    T_OG_TASTE,
    T_OG_GITTER,
    T_OG_ROHR,
    T_OG_MUND,
    T_OG_HAUS,
    T_OG_TOR,
    T_OG_MUSIKER,
    T_OG_ARM,
    T_OG_KNOCHLING,
    T_OG_HUT,
    T_OG_BLATT,
    T_OG_PULT,
    T_HF_TISCH,
    T_HF_STUECK,
    T_HF_PLATZ,
    T_HF_KISTE_0,
    T_HF_KISTE_1,
    T_HF_KISTE_2,
    T_HF_KISTE_3,
    T_HF_TURM_0,
    T_HF_TURM_1,
    T_HF_TURM_2,
    T_HF_TURM_3,
    T_HF_ARMBRUST,
    T_HF_MOERSER,
    T_HF_KUGEL,
    T_HF_EIS,
    T_HF_FEUER,
    T_HF_KRONE,
    T_HF_BOLZEN,
    T_HF_TOR,
    T_HF_PFLASTER,
    T_HF_LAMPION,
    T_HF_KARREN,
    T_AB_FUSS,
    T_AB_BOGEN,
    T_AB_ARME,
    T_AB_SEHNE,
    T_AB_BOLZEN,
    T_AB_SOCKEL,
    T_AB_STEIN,
    T_AB_SCHILD,
    T_AB_WAGEN,
    T_AB_STOCK,
    T_AB_DACH,
    T_AB_ZIEL,
    T_AB_AUF,
    T_AB_WOLKE,
    T_GW_MAUER,
    T_GW_KLEIN,
    T_GW_FLUEGEL,
    T_GW_HEU,
    T_GW_STAUB,
    T_LO_KAESE,
    T_LO_HUHN,
    T_MB_STEIN,
    T_MB_HART,
    T_MB_DRIN,
    T_MB_KUGEL,
    T_KU_KESSEL,
    T_KU_SUPPE,
    T_KU_LOEFFEL,
    T_KU_Z0,
    T_KU_Z1,
    T_KU_Z2,
    T_KU_Z3,
    T_KU_Z4,
    T_KU_Z5,
    T_KU_REGAL,
    T_KU_TUCH,
    T_KU_MAUS,
    T_TE_TELLER,
    T_TE_RIESE,
    T_TE_KARTOFFEL,
    T_TE_TORTE,
    T_TE_KOCH,
    T_TE_KOPF,
    T_TE_KOPF_FROH,
    T_TE_MUETZE,
    T_TE_ARM,
    T_RI_KOPF,
    T_RI_SCHWERT,
    T_RI_SCHILD,
    T_RI_TROMPETE,
    T_LEUCHTERKERZE,
    T_KL_KOPF0, T_KL_KOPF1, T_KL_KOPF2, T_KL_KOPF3, T_KL_KOPF4, T_KL_KOPF5, T_KL_KOPF6, T_KL_KOPF7, T_KL_KOPF8, T_KL_KOPF9, T_KL_KOPF10, T_KL_ARM,
    T_LZ_PONY,
    T_LZ_MAEHNE,
    T_LZ_SCHWEIF,
    T_LZ_BEIN,
    T_LZ_GAUL,
    T_LZ_GAULBEIN,
    T_PJ_MOEHRE,
    T_PJ_HAMMER,
    T_PJ_MAUER,
    T_LZ_SCHRANKE,
    T_LZ_HUERDE,
    T_LZ_TRIBUENE,
    T_LZ_FAN,
    T_LZ_BRUST,
    T_LZ_SCHULTER,
    T_GA_GEIST,
    T_GA_FRECH,
    T_GA_BANG,
    T_GA_WIRR,
    T_GA_FROH,
    T_GA_DING0,
    T_GA_DING1,
    T_GA_DING2,
    T_GA_DING3,
    T_GA_HECKE0,
    T_GA_HECKE1,
    T_GA_HECKE2,
    T_GA_BODEN,
    T_GA_LAUBE,
    T_GA_SOCKEL,
    T_GA_GLOCKE,
    T_SCHRANK,
    T_RK_ZELT,
    T_RK_STAENDER,
    T_RK_PUPPE,
    T_BALL,
    T_KLANGSTEIN,
    T_TOR,
    T_TRUHE,
    T_DECKEL,
    T_GOLD,
    T_GOLDDECKEL,
    T_FLASCHE,
    T_STAUBKRISTALL, T_STAUBGOLD,
    T_WU_BAHN1, T_WU_BAHN2, T_WU_BLITZ, T_WU_DUENE1, T_WU_DUENE2, T_WU_DUENE3, T_WU_FELS1, T_WU_FELS2, T_WU_FELS3, T_WU_FLUEGEL, T_WU_GEIER, T_WU_GRAS, T_WU_KAKTUS1, T_WU_KAKTUS2, T_WU_KAKTUS3, T_WU_KAMEL, T_WU_MAUS, T_WU_NADEL, T_WU_PALME, T_WU_RAD, T_WU_RING, T_WU_SAND, T_WU_SANDRING, T_WU_SAUM, T_WU_SCHWANZ, T_WU_SKORPION, T_WU_TEICH, T_WU_WAGEN, T_WU_WOLKE, T_WU_ZAPFEN, T_WU_ZELT, T_WU_PODEST1, T_WU_PODEST2, T_WU_PODEST3,
    T_OA_BALL, T_OA_DATTEL, T_OA_FUCHS, T_OA_KISSEN, T_OA_KRUG, T_OA_LOEWE, T_OA_MAST, T_OA_STAND1, T_OA_STAND2, T_OA_STIEL, T_OA_TEPPICH, T_OA_TRICHTER, T_OA_ZANGE1, T_OA_ZANGE2,
    T_ED_BLAU, T_ED_FASSUNG, T_ED_GITTER, T_ED_GRUEN, T_ED_ROT, T_ED_STEIN, T_ED_STERN, T_ED_TOR,
    T_RU_GLIED, T_RU_HUEGEL, T_RU_KERN, T_RU_KIEFER, T_RU_KOPF, T_RU_MUETZE, T_RU_SCHWANZ, T_RU_WACH, T_RU_WIRR, T_RU_ZU, T_ST_LAEUFER, T_ST_MELONE, T_ST_PFOSTEN, T_ST_PLATTE, T_ST_PYRAMIDE, T_ST_RAHMEN, T_ST_SONNE, T_ST_SONNENSCHILD,
    T_PY_ARM, T_PY_BAND, T_PY_BRUECKE, T_PY_DICKE, T_PY_HAND, T_PY_KATZE, T_PY_KLEIN, T_PY_KOPF, T_PY_KUGEL, T_PY_KURBEL, T_PY_MUMIE, T_PY_RAD, T_PY_SAEULE, T_PY_SARG, T_PY_SPHINX, T_PY_SX_AUF, T_PY_SX_GAEHNT, T_PY_SX_MUND, T_PY_SX_WACH, T_PY_SX_ZU, T_PY_TAFEL, T_PY_TOR, T_PY_TREPPE, T_PY_TROMMEL, T_PY_Z_AUGE, T_PY_Z_MOND, T_PY_Z_SONNE, T_PY_Z_STERN, T_PY_Z_WELLE,
    T_KG_DECKEL, T_KG_FLOETE, T_KG_GLIED, T_KG_KISSEN, T_KG_KOPF, T_KG_KORB, T_KG_WACH, T_KG_WIRR, T_KG_ZU, T_RK_BEIN, T_RK_GLIED, T_RK_KIND, T_RK_KRONE, T_RK_KUGEL, T_RK_KWACH, T_RK_KZU, T_RK_LEIB, T_RK_MOBILE, T_RK_MUEDE, T_RK_NEST, T_RK_RASSEL, T_RK_SCHERE_AUF, T_RK_SCHERE_ZU, T_RK_WACH, T_RK_WIRR, T_RK_ZU,
    T_GM_BACKZAHN, T_GM_BALKEN, T_GM_BOESE, T_GM_BUERSTE, T_GM_DRECK, T_GM_LEIB, T_GM_MAUL, T_GM_MUEDE, T_GM_OBER, T_GM_PRANKE, T_GM_ROLLKOPF, T_GM_SCHWANZ, T_GM_STAMM, T_GM_STIEFEL, T_GM_STRAHL, T_GM_TUBA, T_GM_UNTER, T_GM_VOGEL, T_GM_WACH, T_GM_WANNE, T_GM_WECKER, T_GM_WEH, T_GM_WELLE, T_GM_ZAHN, T_GM_ZAPF, T_GM_ZU,
    T_BU_1, T_BU_2, T_BU_3, T_BU_4, T_BU_GEM, T_BU_HINTEN, T_BU_PLATTE, T_BU_RAND, T_BU_RISS, T_BU_STEIN, T_HL_DRUSE1, T_HL_DRUSE2, T_HL_DRUSE3, T_HL_FLUEGEL, T_HL_KRISTALL, T_HL_MAUS, T_HL_MAUSWEG, T_HL_OLLI, T_HL_SOCKEL, T_HL_STEIN, T_HL_STUMPF,
    T_PG_DICK, T_PG_GROSS1, T_PG_GROSS2, T_PG_HUT1, T_PG_HUT2, T_PG_HUT3, T_PG_HUT4, T_PG_HUTPLATT, T_PG_KIND, T_PG_KINDERHAUS, T_PG_KINDFLIEGT, T_PG_KINDSCHLAF, T_PG_MOOS, T_PG_MORCHEL, T_PG_RIESENHUT, T_PG_RIESENSTIEL, T_PG_BETT, T_PG_SCH_AUF, T_PG_SCH_ZU, T_PG_SCHIRM, T_PG_SN_HAUS, T_PG_SN_LEIB, T_PG_SN_WACH, T_PG_SN_WIRR, T_PG_STEG, T_PG_STIEL, T_PG_TRAGHUT,
    T_PS_AUGEAUF, T_PS_AUGEBLINZELT, T_PS_AUGEZU, T_PS_EIS, T_PS_FLICKEN1, T_PS_FLICKEN2, T_PS_FLICKEN3, T_PS_FLICKEN4, T_PS_GESICHT, T_PS_HAND, T_PS_HASE, T_PS_IGEL, T_PS_IGELKLEID, T_PS_IGELKUGEL, T_PS_IGELNACKT, T_PS_KOPFKISSEN, T_PS_MOOS, T_PS_MUNDAUF, T_PS_MUNDZU, T_PS_SAUM, T_PS_SCHAF, T_PS_SCHAFSEE, T_PS_STACHEL, T_PS_TEDDY, T_PS_WAERMFLASCHE, T_PS_Z, T_PS_ZIPFEL,
    T_VZ_DRACHE, T_VZ_FLUEGEL, T_VZ_GANS, T_VZ_GUSTAV, T_VZ_HELM, T_VZ_PAPIER, T_VZ_SCHAL, T_VZ_SCHLEIFE, T_VZ_STEHT, T_WI_HOSE, T_WI_HUSCH, T_WI_HUSCH_M, T_WI_PUSTA, T_WI_PUSTA_M, T_WI_WIRBEL, T_WI_WIRBEL_M, T_WI_KISSEN, T_WI_MAST, T_WI_MUND_AUF, T_WI_MUND_ZU, T_WI_SACK, T_WI_WAFFEN, T_NI_AUGE, T_NI_AUGE_WIRR, T_NI_AUGE_FROH, T_NI_AUGE_ENG, T_NI_BAUCH, T_NI_BLAS, T_NI_BOOT, T_NI_FLOSSE, T_NI_GANZ, T_NI_GANZ_M, T_NI_HAUT, T_NI_KOPF, T_NI_MAUL_AUF, T_NI_MAUL_ZU, T_NI_PFROPF, T_NI_REGEN, T_NI_RIPPE, T_NI_SCHWALL, T_NI_SCHWANZ, T_NI_TAU, T_NI_URSTAUB, T_LO_FLUEGEL, T_LO_SOCKEL, T_HG_ARM, T_HG_BRUECKE, T_HG_FAHNE, T_HG_GRAF, T_HG_GRAFARM, T_HG_KLAPPE, T_HG_KORN, T_HG_LAFETTE, T_HG_LUKE, T_HG_MAUER, T_HG_NACKT, T_HG_RISS, T_HG_RITTER, T_HG_ROHR, T_HG_RUESTUNG, T_HG_TURM, T_HG_ZIEL, T_DO_ARM, T_DO_BLITZ, T_DO_GABEL, T_DO_KUGEL, T_DO_NOTE, T_DO_RUMMS, T_DO_SCHLAEGEL, T_DO_TASTE, T_DO_TASTE2, T_DO_WOLKE, T_WO_BALLON, T_WO_FADEN, T_WO_FEDER, T_WO_FLITZ, T_WO_FLUEGEL, T_WO_SPINNE, T_WO_WATTE1, T_WO_WATTE2, T_GT_ARM, T_GT_FAUST, T_GT_FLACH, T_GT_KIESEL, T_GT_KOPF, T_GT_MOOS, T_GT_MOOSPLATT, T_GT_PFROPF, T_GT_PLATTE, T_GT_RUMPF, T_GT_TRIANGEL, T_GT_HAUS1, T_GT_HAUS2, T_GT_HAUS3,
    T_GB_BOHRER, T_GB_BROCKEN, T_GB_BRUMMEL, T_GB_BRUMMELBRILLE, T_GB_BT_BOESE, T_GB_BT_KLAPPE, T_GB_BT_LEIB, T_GB_BT_WACH, T_GB_BT_WIRR, T_GB_BT_ZU, T_GB_FELS, T_GB_FUHRE, T_GB_GLOCKE, T_GB_GLOCKEPLATT, T_GB_HEBELFUSS, T_GB_HEBELGRIFF, T_GB_HEU, T_GB_HUEGEL, T_GB_KARRE, T_GB_KARRELEER, T_GB_MW_LEIB, T_GB_MW_WIRR, T_GB_MW_ZU, T_GB_PFEIL, T_GB_RAHMEN, T_GB_SCHILD, T_GB_TOR, T_GB_TRUEMMER,
    T_QK_ARM, T_QK_BACKE, T_QK_BOESE, T_QK_GROSS, T_QK_HALM, T_QK_LEIB, T_QK_MAUL, T_QK_OMA, T_QK_PULT, T_QK_RIESE, T_QK_RUND, T_QK_SCHILD, T_QK_STEIN, T_QK_TON, T_QK_UNKE, T_QK_WACH, T_QK_WIRR, T_QK_ZU,
    T_HB_AUSLEGER, T_HB_FUSS, T_HB_GAEHN, T_HB_KNIE, T_HB_LEIB, T_HB_QUASTE, T_HB_SCHNUR, T_HB_SESSEL, T_HB_SOCKE, T_HB_SPUR, T_HB_STUBE, T_HB_WACH, T_HB_ZU, T_RP_FROH, T_RP_HAMMER, T_RP_LEIB, T_RP_SPITZE, T_RP_WACH, T_RP_WIRR, T_RP_ZEIGER, T_KN_BOESE, T_KN_GLIED, T_KN_KNOTEN, T_KN_KOPF, T_KN_MAUL, T_KN_RING, T_KN_SCHWANZ, T_KN_WACH, T_KN_WIRR, T_KN_ZU, T_KN_ZUNGE, T_NB_BLAU, T_NB_G_AUGEN, T_NB_G_BUH, T_NB_G_SCHRECK, T_NB_G_WACH, T_NB_GEIST, T_NB_GLUT, T_NB_GRUEN, T_NB_LATERNE, T_NB_MUHME, T_NB_ROSA,
    T_MO_ALT, T_MO_AST, T_MO_BBLATT, T_MO_BLATT, T_MO_BLUETE, T_MO_BRUECKE, T_MO_BRUMMER, T_MO_FARN, T_MO_FLIEGE, T_MO_FLUEGEL, T_MO_FROSCH, T_MO_GOLD, T_MO_GRAS, T_MO_K_BEIN, T_MO_K_GROSS, T_MO_K_LEIB, T_MO_K_OBER, T_MO_K_SCHWANZ, T_MO_K_UNTER, T_MO_K_WACH, T_MO_K_WIRR, T_MO_K_ZU, T_MO_LIBELLE, T_MO_LINSE, T_MO_MAUL, T_MO_REIT, T_MO_SCHILF, T_MO_SEIL, T_MO_STEIN, T_MO_STUMPF, T_MO_W_BOCK, T_MO_W_BRETT, T_MO_WEIDE, T_MO_ZSPITZE, T_MO_ZUNGE,
    T_LA_BAUM, T_LA_BUSCH, T_LA_ZAUN, T_LA_HAUS1, T_LA_HAUS2, T_LA_HAUS3, T_LA_BRUNNEN, T_LA_BLUMEN, T_LA_TURM,
    T_ZAHL
};
static Fest ding[T_ZAHL];
static float dingWeit[T_ZAHL];  // so weit reicht es höchstens von seinem Ort weg
static Texture2D tWeiss, tBurg, tGras, tWeg, tKarte, tWelt, tBuch;
static LevelPlan bPlan;          // Level, das gerade aufgebaut ist
static bool bLevel = false;      // sonst die Arena
static std::vector<V2> bSpuren;  // Fußspuren entlang des Wegs
static V2 bLicht;                // Mitte der vorbereiteten Schattenkarte
static float dunkel = 0;         // Nacht im Level, 0 = Tag
static float lampen[12][4];      // Lichter der Nacht: Ort, Reichweite, Stärke
static int lampenZahl = 0;
constexpr int SCHLEIER = 6;               // so viele Staubwolken kann der Schatten zugleich zeichnen
static float front[SCHLEIER], nacht = 0;  // front: so weit ist der Staub schon weggeflogen
static Texture2D tStaub, tZeichen, tSymbol;
static Font schrift;
static std::string ordner;
static RenderTexture2D rBild, rA, rB;
static unsigned fbS, tS, fbF, tF;
static Matrix mLicht;
float viewFein = 1;
static Vector2 bildOrt(Vector3 p, Camera3D c) { return GetWorldToScreenEx(p, c, 1280, 720); }  // das Fenster darf feiner sein
static float rSkal = 0;
static int probenJe = 0;  // so viele Proben hat ein Bildpunkt wirklich
static RenderTexture2D rProben;  // hier wird gezeichnet, danach zu rBild gemittelt
static unsigned rPuffer[2];
static int rZahl = -1;

static Figur ladeFigur(const char* name) {
    Figur f;
    int gr = 0;
    unsigned char* d = LoadFileData((ordner + name + ".fig").c_str(), &gr);
    if (!d || (memcmp(d, "FIG3", 4) && memcmp(d, "FIG4", 4))) {
        TraceLog(LOG_FATAL, "Figur nicht lesbar: %s", name);
        return f;
    }
    uint32_t k[4];
    memcpy(k, d + 4, 16);
    memcpy(&f.hand, d + 20, 4);
    memcpy(&f.k0, d + 24, 12);
    memcpy(&f.k1, d + 36, 12);
    uint32_t zahl = 5;  // FIG4: Hier steht, wie viele es sind
    size_t o = 48;
    if (d[3] == '4') memcpy(&zahl, d + o, 4), o += 4;
    for (uint32_t i = 0; i <= KOSTUEME; i++) memcpy(&f.grenze[i], d + o + 4 * std::min(i, zahl - 1), 4);
    o += 4 * zahl;
    f.indizes = f.grenze[0], f.alle = int(k[1]);
    f.knochen = k[2];
    const int S = 40;
    f.vao = rlLoadVertexArray();
    rlEnableVertexArray(f.vao);
    rlLoadVertexBuffer(d + o, k[0] * S, false);
    o += k[0] * S;
    rlSetVertexAttribute(0, 3, RL_FLOAT, false, S, 0);
    rlSetVertexAttribute(1, 3, RL_FLOAT, false, S, 12);
    rlSetVertexAttribute(2, 2, RL_FLOAT, false, S, 24);
    rlSetVertexAttribute(3, 4, RL_UNSIGNED_BYTE, false, S, 32);
    rlSetVertexAttribute(4, 4, RL_UNSIGNED_BYTE, true, S, 36);
    for (int i = 0; i < 5; i++) rlEnableVertexAttribute(i);
    rlLoadVertexBufferElement(d + o, k[1] * 2, false);
    rlDisableVertexArray();
    o += k[1] * 2;
    o = (o + 3) & ~size_t(3);
    for (uint32_t i = 0; i < k[3]; i++) {
        Anim a;
        memcpy(a.name, d + o, 32);
        uint32_t n;
        memcpy(&n, d + o + 32, 4);
        o += 36;
        a.n = n;
        a.m.resize(n * k[2] * 12);
        memcpy(a.m.data(), d + o, a.m.size() * 4);
        o += a.m.size() * 4;
        f.a.push_back(std::move(a));
    }
    if (o + 8 <= size_t(gr) && !memcmp(d + o, "PKT1", 4)) {
        uint32_t n;
        memcpy(&n, d + o + 4, 4);
        o += 8;
        for (uint32_t i = 0; i < n && o + 28 <= size_t(gr); i++, o += 28) {
            Punktort p;
            memcpy(&p.knochen, d + o, 4), memcpy(&p.o, d + o + 4, 12), memcpy(&p.r, d + o + 16, 12);
            f.punkte.push_back(p);
        }
    }
    UnloadFileData(d);
    f.bild = LoadTexture((ordner + name + ".png").c_str());
    SetTextureFilter(f.bild, TEXTURE_FILTER_BILINEAR);
    if (f.grenze[KOSTUEME] > f.grenze[0])
        for (int i = 0; i < KOSTUEME; i++) {
            std::string n = name;  // Runa hat drei Figuren, aber nur einen Satz Farben
            const std::string bild = ordner + (n.starts_with("meister") ? n : n.substr(0, n.find("_"))) + TextFormat("-k%d.png", i + 1);
            if (!FileExists(bild.c_str())) continue;  // die Meister haben nur eins
            f.kleid[i] = LoadTexture(bild.c_str());
            SetTextureFilter(f.kleid[i], TEXTURE_FILTER_BILINEAR);
        }
    return f;
}
static const std::vector<FV>& teilDatei(const std::string& name) {  // jede Datei nur einmal lesen
    static std::map<std::string, std::vector<FV>> da;
    auto& z = da[name];
    if (!z.empty()) return z;
    int gr = 0;
    unsigned char* d = LoadFileData((ordner + name + ".teil").c_str(), &gr);
    if (!d) return z;
    uint32_t n;
    memcpy(&n, d + 4, 4);
    z.resize(n);
    memcpy(z.data(), d + 8, n * sizeof(FV));
    UnloadFileData(d);
    return z;
}
static void teil(std::vector<FV>& z, const char* name, float x, float zz, float dreh, float s, float hoch = 0) {
    float a = sinf(dreh), b = cosf(dreh);
    for (FV v : teilDatei(name)) {
        float px = v.p[0] * s, pz = v.p[2] * s, nx = v.n[0], nz = v.n[2];
        v.p[0] = b * px + a * pz + x;
        v.p[1] = v.p[1] * s + hoch;
        v.p[2] = -a * px + b * pz + zz;
        v.n[0] = b * nx + a * nz;
        v.n[2] = -a * nx + b * nz;
        z.push_back(v);
    }
}
static Fest fertig(std::vector<FV>& v, Texture2D t) {
    Fest f;
    f.n = int(v.size());
    f.bild = t;
    const int S = sizeof(FV);
    f.vao = rlLoadVertexArray();
    rlEnableVertexArray(f.vao);
    f.vbo = rlLoadVertexBuffer(v.data(), f.n * S, false);
    rlSetVertexAttribute(0, 3, RL_FLOAT, false, S, 0);
    rlSetVertexAttribute(1, 3, RL_FLOAT, false, S, 12);
    rlSetVertexAttribute(2, 2, RL_FLOAT, false, S, 24);
    rlSetVertexAttribute(3, 4, RL_UNSIGNED_BYTE, true, S, 32);
    for (int i = 0; i < 4; i++) rlEnableVertexAttribute(i);
    rlDisableVertexArray();
    return f;
}
static unsigned tiefenBild(unsigned& t) {
    unsigned f = rlLoadFramebuffer();
    t = rlLoadTextureDepth(2048, 2048, false);
    rlFramebufferAttach(f, t, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    kernSchatten(t);
    return f;
}

static Texture2D lade(const char* n, bool kachel = false) {
    auto t = LoadTexture((ordner + n).c_str());
    if (kachel) {
        GenTextureMipmaps(&t);
        SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    }
    SetTextureFilter(t, kachel ? TEXTURE_FILTER_TRILINEAR : TEXTURE_FILTER_BILINEAR);
    return t;
}
// Baut die Kulisse aus den begehbaren Flächen: Weg, Büsche am Rand, Bäume dahinter. Ohne Plan entsteht die Arena.
static void leeren();
static bool pfahlTipp = false;  // einmal je Spiel sagen, was man mit Tamos Totems macht
static bool wechselTipp = false;  // und einmal, dass Tamo sie mitten im Kampf wechselt
static std::array<int, 4> totemRufe{}, totemHiebe{};  // wie oft schon getrommelt oder draufgehauen: Dann wissen sie es
static bool seilTipp = false, steinTipp = false, ballTipp = false,
            pfefferTipp = false;  // ebenso Seil, Stein und Billard
static bool torBrach = false;     // der letzte Versuch endete am Tor
static bool teichHier(V2 o) {     // o: Abstand zur Mitte des großen Teichs
    return powf(fabsf(o.x) / 15.6f, 3.2f) + powf(fabsf(o.z) / 8.8f, 3.2f) < 1;
}
static void flammeBild(V2 p, float y, float g, float zeit, float hoch);
static void leuchte(V2 p, float weit, float stark);
static float kSchwenk = 0, kHoch = .4f;           // Schwenk: 0 Blick nach hinten wie immer, 1 den Gang entlang nach rechts
static Vector3 kRechts{1, 0, 0}, kOben{0, .6f, -.8f};  // danach richten sich alle Bilder, die zur Kamera schauen
#include "burg.h"
#include "tisch.h"
template <class S, class G>
static void strandKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setz, G geh);  // strand.h
template <class S, class G>
static void wuesteKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setz, G geh);  // wueste.h
template <class S, class G>
static void woKulisse(const LevelPlan& p, Zufall& z, S setz, G);  // wolken.h
template <class S, class G>
static void moorKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setz, G geh);  // moor.h
template <class S, class G>
static void hoehleKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setz, G geh);  // hoehle.h
static void strandKarte(const LevelPlan& p, std::vector<unsigned char>& karte, int bx, int bz, V2 a, float px, const std::vector<V2>* weg = nullptr);
static std::vector<Flaeche> strandLand(const LevelPlan& p);
static float landTiefe(const std::vector<Flaeche>& L, V2 p);
static float fwNacht = 0;  // Abend beim Feuerwerk, freunde.h
static void antwortLeer();
static void dunkelWeg();
void viewBuehne(const LevelPlan* plan) {
    antwortLeer();
    leeren();
    fwNacht = 0, dunkelWeg();
    for (auto& k : kulisse) rlUnloadVertexArray(k.f.vao), rlUnloadVertexBuffer(k.f.vbo);
    kulisse.clear();
    if (boden.vao) rlUnloadVertexArray(boden.vao), rlUnloadVertexBuffer(boden.vbo), UnloadTexture(tKarte);
    if (bStrand.vao) rlUnloadVertexArray(bStrand.vao), rlUnloadVertexBuffer(bStrand.vbo), bStrand = {};
    if (bGlut.vao) rlUnloadVertexArray(bGlut.vao), rlUnloadVertexBuffer(bGlut.vbo), bGlut = {};
    if (bWueste.vao) rlUnloadVertexArray(bWueste.vao), rlUnloadVertexBuffer(bWueste.vbo), bWueste = {};
    if (bMoor.vao) rlUnloadVertexArray(bMoor.vao), rlUnloadVertexBuffer(bMoor.vbo), bMoor = {};
    if (bHoehle.vao) rlUnloadVertexArray(bHoehle.vao), rlUnloadVertexBuffer(bHoehle.vbo), bHoehle = {};
    if (bHimmel.vao) rlUnloadVertexArray(bHimmel.vao), rlUnloadVertexBuffer(bHimmel.vbo), bHimmel = {};
    bLevel = plan != nullptr;
    bPlan = plan ? *plan : LevelPlan{};
    if (!bLevel)
        bPlan.boden = {{{-FELD_X, -FELD_Z}, {FELD_X, FELD_Z}}}, bPlan.weg = {{-30, 1}, {-8, -.6f}, {8, 1}, {30, -.5f}};
    bLicht = {1e9f, 0};
    dunkel = bPlan.nacht;
    for (float& f : front) f = bPlan.dorf ? 60 : 0;  // im Dorf liegt kein Staub mehr
    const auto& F = bPlan.boden;
    static const std::vector<Flaeche> KEINE;
    auto moor = [&](V2 p, float r) {  // im Tümpel des Kraken
        for (auto& d : bPlan.dinge)
            if (const V2 o = p - d.pos;
                d.art == DA::Krake && powf(o.x / (MOOR_X + r), 2) + powf(o.z / (MOOR_Z + r), 2) < 1)
                return true;
        return false;
    };
    auto bach = [&](V2 p, float r) {  // die Bäche der Brückenbauer, quer durchs ganze Bild
        for (auto& k : bPlan.kampf)
            for (int n = 0; n < 3 && k.spiel == SA::Bruecke; n++) {
                const float a = k.f.a.x + n * BR_RUNDE + BR_BACH,
                            c = a + BR_SPALTEN[n] * BR_SPALTE + (n > 1 ? BR_FELS : 0);
                if (p.x > a - r && p.x < c + r) return true;
            }
        return false;
    };
    auto geh = [&](float x, float z, float r) {  // begehbar, r > 0: auch noch knapp daneben
        if (bach({x, z}, r + .5f)) return true;
        if (moor({x, z}, r + .4f)) return true;
        for (auto& k : bPlan.kampf)  // auf den Baumstümpfen sitzen Eulen
            for (int n = 0; n < 2 * k.teile() && k.spiel == SA::Busch; n++)
                if (laenge(eulenOrt(k.f, n) - V2{x, z}) < 1.3f + r) return true;
        for (auto& f : F)
            if (f.drin({x, z}, -r)) return true;
        return false;
    };
    LevelPlan kueste;  // auf der Levelkarte nur die Flächen am Strand
    const bool amMeer = bPlan.strandAb < 1e8f;
    if (amMeer) {
        kueste.strandAb = bPlan.strandAb, kueste.glutAb = bPlan.glutAb, kueste.wuesteAb = bPlan.wuesteAb, kueste.moorAb = bPlan.moorAb, kueste.hoehleAb = bPlan.hoehleAb, kueste.wolkeAb = bPlan.wolkeAb;
        for (auto& f : F)
            if (f.a.x >= bPlan.strandAb) kueste.boden.push_back(f);
    }
    const auto sand = bPlan.strand ? strandLand(bPlan) : std::vector<Flaeche>{};
    auto nass = [&](V2 p) {  // auf dem Teich liegen weder Blumen noch Spuren
        if (moor(p, .4f) || bach(p, .8f)) return true;
        if (bPlan.strand && landTiefe(sand, p) < .4f) return true;
        for (auto& s : bPlan.steg)
            if (s.drin(p, -.3f)) return true;
        for (auto& k : bPlan.kampf)
            if (k.spiel == SA::Ritt && teichHier(p - k.f.mitte())) return true;
        return false;
    };
    V2 a{1e9f, 1e9f}, b{-1e9f, -1e9f};
    for (auto& f : F)
        a = {std::min(a.x, f.a.x), std::min(a.z, f.a.z)}, b = {std::max(b.x, f.b.x), std::max(b.z, f.b.z)};
    a = a - V2{16, 15}, b = b + V2{16, 11};
    if (bPlan.burgAb < 1e8f) b.x += 16;                       // Levelkarte: hinter der Burg geht das Land weiter
    if (bPlan.ohneWiese()) a = a - V2{26, 34}, b = b + V2{26, 8};  // von oben sieht man weit ins Tal
    // Weg weicher machen: zweimal die Ecken abschneiden
    auto weg = bPlan.weg;
    if (bLevel) weg.insert(weg.begin(), bPlan.start);
    for (int n = 0; n < 2; n++) {
        std::vector<V2> q{weg[0]};
        for (size_t i = 0; i + 1 < weg.size(); i++)
            q.push_back(weg[i] * .75f + weg[i + 1] * .25f), q.push_back(weg[i] * .25f + weg[i + 1] * .75f);
        q.push_back(weg.back());
        weg = q;
    }
    auto hofFrei = [&](V2 o) {
        return std::any_of(bPlan.kampf.begin(), bPlan.kampf.end(), [&](auto& k) { return k.spiel == SA::Mauer || o.x > bPlan.tischAb || ((k.spiel == SA::Suppe || k.spiel == SA::Jux) && k.f.drin(o)) || (k.spiel == SA::Hof && o.x > k.f.a.x + 1.4f && o.x < k.f.b.x - .6f) || (k.spiel == SA::Ponyjagd && o.x > k.f.a.x + 1.5f && o.x < k.f.b.x - 1.5f) || (k.spiel == SA::Armbrust && o.x > k.f.a.x + AB_MAUER && o.x < k.f.b.x - 1); });
    };
    const float PX = 6;  // Bildpunkte je Meter
    int bx = int((b.x - a.x) * PX), bz = int((b.z - a.z) * PX);
    std::vector<unsigned char> karte(size_t(bx) * bz * 2);  // je Punkt: Weg, Eis
    std::vector<std::pair<V2, V2>> stueck;
    for (size_t i = 0; i + 1 < weg.size(); i++) stueck.push_back({weg[i], weg[i + 1]});
    for (auto& g : bPlan.gabel)  // zu jeder Gasse führt derselbe Weg
        for (float z : g.z) stueck.push_back({{g.a - 6, g.z[1]}, {g.a, z}}), stueck.push_back({{g.a, z}, {g.b, z}}), stueck.push_back({{g.b, z}, {g.b + 6, g.z[1]}});
    for (auto& [p, q] : stueck) {
        const V2 d = q - p;
        float l2 = std::max(1e-4f, d.x * d.x + d.z * d.z);
        int x0 = std::max(0, int((std::min(p.x, q.x) - 4 - a.x) * PX)),
            x1 = std::min(bx - 1, int((std::max(p.x, q.x) + 4 - a.x) * PX)),
            z0 = std::max(0, int((std::min(p.z, q.z) - 4 - a.z) * PX)),
            z1 = std::min(bz - 1, int((std::max(p.z, q.z) + 4 - a.z) * PX));
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++) {
                V2 o{a.x + (x + .5f) / PX, a.z + (z + .5f) / PX};
                float t = std::clamp(((o.x - p.x) * d.x + (o.z - p.z) * d.z) / l2, 0.f, 1.f),
                      w = 1 - laenge(p + d * t - o) / 3.5f;
                if (hofFrei(o)) continue;  // dort gibt es eigene Wege
                auto& k = karte[(size_t(z) * bx + x) * 2];
                k = std::max(k, (unsigned char)(std::max(0.f, w) * 255));
            }
    }
    for (auto& f : bPlan.eis) {  // Eis: Rechteck mit runden Ecken, der Rand liegt genau bei der Hälfte
        const V2 m = f.mitte(), h = f.halb();
        const float ecke = std::min({2.6f, h.x, h.z});
        for (int z = std::max(0, int((f.a.z - 2 - a.z) * PX)); z < std::min(bz, int((f.b.z + 2 - a.z) * PX)); z++)
            for (int x = std::max(0, int((f.a.x - 2 - a.x) * PX)); x < std::min(bx, int((f.b.x + 2 - a.x) * PX)); x++) {
                const V2 o{fabsf(a.x + (x + .5f) / PX - m.x) - h.x + ecke,
                           fabsf(a.z + (z + .5f) / PX - m.z) - h.z + ecke};
                const float d =
                    ecke - laenge(V2{std::max(0.f, o.x), std::max(0.f, o.z)}) - std::min(0.f, std::max(o.x, o.z));
                auto& k = karte[(size_t(z) * bx + x) * 2 + 1];
                k = std::max(k, (unsigned char)(std::clamp(.5f + d / 3, 0.f, 1.f) * 255));
            }
    }
    if (bPlan.burg || bPlan.burgAb < 1e8f)  // Steinboden, wo man gehen kann. Ringsum ist es dunkel
        for (auto& f : F) {
            if ((!bPlan.burg && f.a.x < bPlan.burgAb) || f.a.x >= bPlan.tischAb || f.a.x >= bPlan.strandAb || (bPlan.pyramide && f.nachZwei >= 0)) continue;
            for (int z = std::max(0, int((f.a.z - .4f - a.z) * PX)); z < std::min(bz, int((f.b.z + .4f - a.z) * PX)); z++)
                for (int x = std::max(0, int((f.a.x - .4f - a.x) * PX)); x < std::min(bx, int((f.b.x + .4f - a.x) * PX)); x++)
                    karte[(size_t(z) * bx + x) * 2 + 1] = 255;
        }
    if (bPlan.tischAb < 1e8f)  // tief unter der Tafel liegt der Küchenboden
        for (int z = 0; z < bz; z++)
            for (int x = std::max(0, int((bPlan.tischAb + 6 - a.x) * PX)); x < bx; x++) karte[(size_t(z) * bx + x) * 2 + 1] = 122;  // nur ein Schimmer
    if (bPlan.strand) strandKarte(bPlan, karte, bx, bz, a, PX, bPlan.glut || bPlan.wueste || bPlan.moor || bPlan.wolke ? &weg : nullptr);
    if (amMeer) strandKarte(kueste, karte, bx, bz, a, PX, &weg);
    Image im{karte.data(), bx, bz, 1, PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA};
    tKarte = LoadTextureFromImage(im);
    SetTextureFilter(tKarte, TEXTURE_FILTER_BILINEAR);
    bSpuren.clear();
    float rest = 2;
    if (bLevel)
        for (size_t i = 0; i + 1 < weg.size(); i++)
            for (float l = laenge(weg[i + 1] - weg[i]), t = rest; t < l || (rest = t - l, false); t += .85f)
                if (const V2 p = weg[i] + (weg[i + 1] - weg[i]) * (t / l); !nass(p) && std::none_of(bPlan.gabel.begin(), bPlan.gabel.end(), [&](auto& g) { return p.x > g.a - 6 && p.x < g.b + 5; })) bSpuren.push_back(p);
    // Bodengitter: der Staubschleier wird je Ecke gerechnet
    std::vector<FV> g, gs, gg, gw, gm, gh, gi;
    const float K = 2;
    for (float x = a.x; x < b.x; x += K)
        for (float z = a.z; z < b.z; z += K)
            for (auto [dx, dz] : {std::pair{0.f, 0.f}, {0.f, K}, {K, K}, {0.f, 0.f}, {K, K}, {K, 0.f}}) {
                float X = std::min(x + dx, b.x), Z = std::min(z + dz, b.z);
                const float taut = std::clamp((X - bPlan.strandAb + 16) / 7, 0.f, 1.f);  // zum Meer hin schmilzt der Schnee, dann kommt Sand
                float m = std::clamp((X - bPlan.waldAb) / 5, 0.f, 1.f) * (1 - taut);  // Moos: dunkler und blauer als die Wiese
                (x >= bPlan.wolkeAb ? gi : x >= bPlan.hoehleAb ? gh : x >= bPlan.moorAb ? gm : x >= bPlan.wuesteAb ? gw : x >= bPlan.glutAb ? gg : x >= bPlan.strandAb ? gs : g).push_back(
                    {{X, X > bPlan.tischAb + 2.5f ? -15.f : -bPlan.tief, Z},
                     {0, 1, 0},
                     {(X - a.x) / (b.x - a.x), (Z - a.z) / (b.z - a.z)},
                     {(unsigned char)(255 - 96 * m), (unsigned char)(255 - 50 * m), (unsigned char)(255 - 18 * m),
                      (unsigned char)(x >= bPlan.wolkeAb ? 255 : x >= bPlan.hoehleAb ? 255 * std::clamp((X - bPlan.hoehleAb) / 6, 0.f, 1.f) : x >= bPlan.moorAb ? 255 * std::clamp((X - bPlan.moorAb) / 6, 0.f, 1.f) : x >= bPlan.wuesteAb ? 255 : x >= bPlan.glutAb ? 255 * std::clamp(std::min(X - bPlan.glutAb, bPlan.wuesteAb - X) / 6, 0.f, 1.f) : bPlan.glut ? 255 : x >= bPlan.strandAb ? 255 * std::clamp((X - bPlan.strandAb) / 6, 0.f, 1.f) : 255 - 255 * std::clamp((X - bPlan.schneeAb) / 4, 0.f, 1.f) * (1 - taut))}});
            }
    boden = fertig(g, tGras);
    if (!gs.empty()) bStrand = fertig(gs, tGras);
    if (!gg.empty()) bGlut = fertig(gg, tGras);
    if (!gw.empty()) bWueste = fertig(gw, tGras);
    if (!gm.empty()) bMoor = fertig(gm, tGras);
    if (!gh.empty()) bHoehle = fertig(gh, tGras);
    if (!gi.empty()) bHimmel = fertig(gi, tGras);
    // Kulisse
    const float KA = 16;
    int kx = int((b.x - a.x) / KA) + 1, kz = int((b.z - a.z) / KA) + 1;
    std::vector<std::vector<FV>> na(kx * kz), bu(kx * kz);
    auto setz = [&](bool burg, const char* n, float x, float z, float dreh, float s) {
        int k = std::clamp(int((x - a.x) / KA), 0, kx - 1) + kx * std::clamp(int((z - a.z) / KA), 0, kz - 1);
        teil((burg ? bu : na)[k], n, x, z, dreh, s);
    };
    Zufall z;
    z.s = 99;
    auto weiss = [&](float x, const char* n) {  // im Schnee sieht alles anders aus
        if (x < bPlan.schneeAb || x > bPlan.strandAb - 11) return n;
        return *n == 's' ? "stein_schnee" : *n == 'b' ? "busch_schnee" : *n == 'p' ? "schneehuegel" : "zaun_schnee";
    };
    auto baumOk = [&](float x, float y) {  // Bäume verdecken nichts, was hinter ihnen liegt
        for (float d = 0; d < 5.2f; d += .8f)
            if (geh(x, y - d, d < 1 ? 1.1f : .3f)) return false;
        return !geh(x, y, 1.1f);
    };
    auto naehe = [&](float x, float y) { return geh(x, y, 13); };
    const V2 uhr = bPlan.uhrOrt;
    if (bPlan.ohneWiese()) {  // tief unten: Tannen rund um den Turm, die Mauer oder den Käse. Nichts steht im Bild
        for (int i = 0; i < 330; i++) {
            const V2 p{z.f(a.x + 1, b.x - 1), z.f(a.z + 1, b.z - 1)};
            const V2 o = p - bPlan.kampf[0].f.mitte();
            if (bPlan.tief < 5 ? laenge(o) < 12.5f || (o.z > 2 && std::fabs(o.x) < 19) : bPlan.rund ? laenge(o) < 10.5f : std::fabs(o.z) < 5 && std::fabs(o.x) < 18) continue;
            const int k = std::clamp(int((p.x - a.x) / KA), 0, kx - 1) + kx * std::clamp(int((p.z - a.z) / KA), 0, kz - 1);
            teil(na[size_t(k)], i % 5 == 4 ? "busch" : i % 3 ? "tanne" : "baum", p.x, p.z, z.f(0, 6), z.f(.9f, 1.4f), -bPlan.tief);
        }
    }
    const auto& F2 = bPlan.ohneWiese() || bPlan.burg || bPlan.strand ? KEINE : F;
    auto weit = [&](const char* n, float x, float y, float dreh, float s, float hoch) {
        teil(na[size_t(std::clamp(int((x - a.x) / KA), 0, kx - 1) + kx * std::clamp(int((y - a.z) / KA), 0, kz - 1))], n, x, y, dreh, s, hoch);
    };
    if (bPlan.wueste || bPlan.wuesteAb < 1e8f) wuesteKulisse(bPlan, a, b, z, weit, geh);
    if (bPlan.hoehle || bPlan.hoehleAb < 1e8f) hoehleKulisse(bPlan.hoehle ? bPlan : kueste, a, b, z, weit, geh);
    if (bPlan.wolke || bPlan.wolkeAb < 1e8f) woKulisse(bPlan.wolke ? bPlan : kueste, z, weit, geh);
    if (bPlan.wolke)
        ;
    else if ((bPlan.moor && !bPlan.hoehle) || bPlan.moorAb < 1e8f) moorKulisse(bPlan.moor ? bPlan : kueste, a, b, z, weit, geh);
    if ((bPlan.strand && !bPlan.wueste && !bPlan.moor) || amMeer)
        strandKulisse(amMeer ? kueste : bPlan, amMeer ? V2{bPlan.strandAb - 1, a.z} : a, b, z, [&](const char* n, float x, float y, float dreh, float s, float hoch) {
            teil(na[size_t(std::clamp(int((x - a.x) / KA), 0, kx - 1) + kx * std::clamp(int((y - a.z) / KA), 0, kz - 1))], n, x, y, dreh, s, hoch);
        }, geh);
    for (int i = 0, n = F2.empty() ? 0 : int((b.x - a.x) * (b.z - a.z) * .075f); i < n; i++) {
        float x = z.f(a.x + 1, b.x - 1), y = z.f(a.z + 1, b.z - 1), w = z.f(0, 6), s = z.f(.8f, 1.35f);
        int art = int(z.n() % 10);
        bool haus = false;
        for (auto& h : bPlan.haeuser) haus |= std::fabs(h.pos.x - x) < 4.2f && y > h.pos.z - 2.6f && y < h.pos.z + 5;
        if (haus || x > bPlan.strandAb - 1 || !naehe(x, y) || geh(x, y, 1.f) || (bPlan.uhr && laenge(V2{x, y} - uhr) < 4.4f)) continue;
        if (bPlan.dorf && art < 7 && y > 3 && std::fabs(x) < 11) continue;  // hier schaut die Rüstkammer hindurch
        if (art < 7 && baumOk(x, y))
            setz(false,
                 x > bPlan.schneeAb && x < bPlan.strandAb - 11 ? i % 4 ? "tanne_schnee" : "tanne_schnee_klein"
                 : x < bPlan.waldAb ? "baum"
                 : i % 4            ? "tanne"
                                    : "tanne_klein",
                 x, y, w, x < bPlan.waldAb && x < bPlan.schneeAb ? s : s * 1.2f);
        else if (art < 9)
            setz(false, weiss(x, art == 8 ? "stein" : "busch"), x, y, w, s * .8f);
        else
            setz(false, weiss(x, "pilz"), x, y, w, 1.2f);
    }
    for (auto& f : F2) {  // Rand jeder Fläche, wo es nicht weitergeht
        if (f.a.x >= bPlan.burgAb) continue;
        for (int s = 0; s < 4; s++) {
            bool quer = s < 2;
            float von = quer ? f.a.x : f.a.z, bis = quer ? f.b.x : f.b.z;
            for (float t = von + .5f; t < bis; t += 1.75f) {
                float o = t + z.f(-.35f, .35f),
                      x = quer     ? o
                          : s == 2 ? f.a.x - .9f
                                   : f.b.x + .9f,
                      y = !quer    ? o
                          : s == 0 ? f.a.z - .9f
                                   : f.b.z + .9f,
                      w = z.f(0, 6), gr = z.f(.85f, 1.15f);
                uint32_t art = z.n() % 9;
                if (geh(x, y, .55f) || (bPlan.uhr && laenge(V2{x, y} - uhr) < 3.4f)) continue;
                if (quer && art < 3)
                    if (x < bPlan.waldAb || x > bPlan.schneeAb)
                        setz(false, weiss(x, "zaun"), t, s == 0 ? f.a.z - .75f : f.b.z + .75f, 0, .95f);
                    else  // im Wald stehen junge Tannen statt Zäunen
                        setz(false, "tanne_klein", x, y, w, s == 0 ? 1.15f : .7f);
                else
                    setz(false,
                         weiss(x, art == 3   ? "stein"
                                  : art == 4 ? "pilz"
                                             : "busch"),
                         x, y, w,
                         art == 4 ? 1.3f
                         : s == 1 ? gr * .78f
                                  : gr);
            }
        }
    }
    for (auto& f : F2)
        for (int i = 0, n = int((f.b.x - f.a.x) * (f.b.z - f.a.z) * .05f); i < n; i++) {
            float x = z.f(f.a.x, f.b.x), y = z.f(f.a.z, f.b.z), nah = 9;
            for (V2 q : weg) nah = std::min(nah, laenge(q - V2{x, y}));
            if (nah > 2.6f && !nass({x, y}) && x < bPlan.schneeAb && x < bPlan.burgAb) setz(false, "blumen", x, y, z.f(0, 6), 1);
        }
    for (auto& h : bPlan.haeuser) setz(false, h.was.c_str(), h.pos.x, h.pos.z, h.dreh, h.groesse);
    bFackeln.clear();
    LevelPlan mauern;
    for (auto& f : F)
        if ((bPlan.burg || f.a.x >= bPlan.burgAb) && f.a.x < bPlan.tischAb && f.a.x < bPlan.strandAb && f.nachZwei < 0) mauern.boden.push_back(f);  // eine Brücke hat keine Mauern
    mauern.pyramide = bPlan.pyramide;
    if (!mauern.boden.empty())
        burgBauen(mauern, [&](float x, float y) { return geh(x, y, 0); }, [&](V2 p) -> std::vector<FV>& {
            return bu[size_t(std::clamp(int((p.x - a.x) / KA), 0, kx - 1) + kx * std::clamp(int((p.z - a.z) / KA), 0, kz - 1))];
        });
    tafelBauen(bPlan, [&](float x, float y) { return geh(x, y, 0); }, [&](V2 p) -> std::vector<FV>& {
        return na[size_t(std::clamp(int((p.x - a.x) / KA), 0, kx - 1) + kx * std::clamp(int((p.z - a.z) / KA), 0, kz - 1))];
    });
    if (bPlan.ohneWiese() || bPlan.burg || bPlan.strand) {
    } else if (bLevel) {
        for (auto& k : bPlan.kampf)  // Kampfplätze: Säulen am hinteren Rand, Fässer in den Ecken
            for (float x : {-6.f, 6.f}) {
                float m = k.f.mitte().x + x, o = k.f.a.z - .8f;
                if (!geh(m, o, 1)) setz(true, "pillar_decorated", m, o, 0, .8f);
            }
        for (auto& d : bPlan.dinge)
            if (d.art == DA::Tor)
                for (float o : {-3.5f, 3.5f}) setz(true, "pillar_decorated", d.pos.x, d.pos.z + o, 0, .78f);
    } else {
        for (float x : {-6.f, 6.f}) setz(true, "pillar_decorated", x, -FELD_Z - .6f, 0, .8f);
        setz(true, "barrel_large", -13.6f, -FELD_Z - .3f, 0, .75f);
        setz(true, "crates_stacked", 12.6f, -FELD_Z - .4f, .3f, .75f);
        setz(true, "chest_gold", 0, -FELD_Z - .6f, 0, .9f);
    }
    for (int k = 0; k < kx * kz; k++)
        for (int q = 0; q < 2; q++) {
            auto& v = q ? bu[k] : na[k];
            if (v.empty()) continue;
            V2 o{a.x + k % kx * KA, a.z + k / kx * KA};
            kulisse.push_back({fertig(v, q ? tBurg : tWeiss), o - V2{1.5f, 1.5f}, o + V2{KA + 1.5f, KA + 1.5f}});
        }
}
static void ladeDinge() {
    Image im = GenImageColor(2, 2, WHITE);
    tWeiss = LoadTextureFromImage(im);
    UnloadImage(im);
    tBurg = lade("burg.png"), tGras = lade("gras.png", true), tWeg = lade("weg.png", true);
    tWelt = lade("welt.png"), tBuch = lade("buch.png");
    const char* n[T_ZAHL] = {"haufen",
                             "krug",
                             "kiste",
                             "fass",
                             "strauch",
                             "krug_schnee",
                             "kiste_schnee",
                             "fass_schnee",
                             "strauch_schnee",
                             "scherbe",
                             "latte",
                             "blatt",
                             "herzchen",
                             "podest1",
                             "podest2",
                             "podest1_schnee",
                             "podest2_schnee",
                             "schild",
                             "platte",
                             "platte_an",
                             "spieluhr",
                             "laterne",
                             "laterne_an",
                             "erdloch",
                             "erdloch_zu",
                             "keks",
                             "m_hammer", "m_kugel", "m_glied", "m_glied2", "m_griff", "m_bumerang", "m_schwert", "m_helm", "m_klunker",
                             "apfelbaum",
                             "apfelbaum_staub",
                             "apfel",
                             "sb_stamm",
                             "sb_fuss",
                             "sb_krone",
                             "sb_krone_kahl",
                             "sb_krone_frei",
                             "oma",
                             "schleim",
                             "schleim_frei",
                             "sk_koerper",
                             "sk_schwindlig",
                             "sk_frei",
                             "krone",
                             "kuchen",
                             "karren",
                             "rad",
                             "busch_augen",
                             "brunnen",
                             "kobold",
                             "kobold_froh",
                             "glocke",
                             "kaefer",
                             "blume_zu",
                             "blume_auf",
                             "fahne",
                             "wimpel",
                             "mastplatz",
                             "zelt",
                             "bewohner",
                             "bewohner2",
                             "bewohner3",
                             "burgtor",
                             "torfluegel",
                             "torfluegel_kaputt",
                             "brett",
                             "ak_koerper",
                             "ak_frei",
                             "ak_eimer",
                             "ak_arm",
                             "ak_fuss",
                             "ak_stamm",
                             "br_schlaf",
                             "br_wach",
                             "br_wild",
                             "br_frei",
                             "br_krone",
                             "br_krone_herbst",
                             "br_krone_frei",
                             "br_arm",
                             "br_stumpf",
                             "wurzelhuegel",
                             "wurzel_auf",
                             "wurzelspitze",
                             "zeiger",
                             "knoten",
                             "trommel",
                             "pfahl",
                             "zauberkugel",
                             "lichtpfeil",
                             "topfling",
                             "topfling_deckel",
                             "guckguck",
                             "guckguck_visier",
                             "krabbe", "krabbe_schere", "buddler", "sandhuegel", "sandloch", "glueh_muschel", "planke", "treibfass", "floss", "floss_mast", "floss_wimpel", "seefels", "boje", "bojenglocke", "schaumwalze", "fiete", "moewe", "flaschenpost",
                             "sg_0", "sg_1", "sg_2", "sg_3", "sg_4", "sg_5", "sg_karren", "ta_muschel", "ta_deckel", "ta_s0", "ta_s1", "ta_s2", "sg_5", "ta_korb", "ta_qualle", "ta_loch", "koralle", "koralle2", "seegras", "linse",
                             "lt_laterne", "lt_spiegel", "lt_doppel", "lt_schiene", "lt_glas", "lt_kristall", "lt_motte", "lt_fluegel", "lt_turm", "lt_plattform", "lt_lampe", "lt_kranz", "lt_schiff", "lt_boot",
                             "kb_schiff", "kb_bock", "kb_rad", "kb_lafette", "kb_rohr", "kb_kiste", "kb_kugel", "kb_bombe", "kb_leck", "kb_flicken", "kb_turm", "kb_staubrohr", "kb_fass", "kb_festung", "go_0", "go_1", "go_2", "go_rohr", "go_lider", "go_brauen",
                             "es_krebs", "es_brauen", "es_lider", "es_beine_0", "es_beine_1", "es_schere", "es_zange", "es_schwanz", "es_kanne", "es_truhe", "es_deckel", "es_schiff", "es_anker", "es_glied", "es_schloss", "es_risse_1", "es_risse_2", "es_loch_1", "es_loch_2", "es_kind", "es_nest", "es_burg", "es_akkordeon",
                             "wl_1", "wl_2", "wl_3", "wl_band", "wl_rest", "wl_haufen", "wl_eimer",
                             "gl_schlot", "gl_murmel", "gl_kaefer", "gl_kaefer_heiss", "gl_maus", "gl_geroell1", "gl_geroell2", "gl_brocken", "gl_fels", "gl_stein", "gl_turmfels", "gl_kristall", "gl_laterne", "gl_podest1", "gl_podest2", "gl_podest3", "lr_lore", "lr_gleis", "lr_lang", "lr_bock", "lr_ende", "lr_fels", "lr_balken", "lr_stein", "lr_fleder", "lr_fluegel", "lr_tor", "ei_eimer", "ei_voll", "ei_hahn", "ei_asche", "ei_blase", "fr_geist", "fr_starr", "fr_schlaf", "fw_haus", "fw_haus_aus", "fw_funke", "fw_brocken", "fw_riese", "fw_rakete", "zg_eis", "zg_eisstapel", "zg_bogen", "zg_fels0", "zg_fels1", "zg_fels2", "dr_augen", "dr_kopf", "dr_kopf_zu", "dr_kopf_froh", "dr_nase", "dr_glied", "dr_schal", "dr_spitze", "dr_rumpf", "dr_fluegel_r", "dr_fluegel_l", "dr_fels", "dr_fels_riss", "dr_tuch", "dr_knuell", "dr_ruecken", "dr_welle", "df_fluse", "df_wolke", "df_wolkchen", "df_schloss", "df_geige", "stk_mantel", "stk_mantel_zu", "stk_hand", "stk_riese", "stk_junge", "stk_junge_froh", "stk_floete", "stk_uhr", "stk_spiegel", "portal", "portal_licht", "starkkrone", "wl_traeger", "wl_bombe", "wl_kipp", "wl_golem", "wl_kern", "wl_arm", "wl_fels", "gr_troll", "gr_trollarm", "gr_trollkeule", "gr_keks", "gr_magus", "gr_hut", "gr_stab", "gr_schuetz", "gr_bogen", "gr_pfeil", "gr_hexe", "gr_loeffel", "gr_kessel", "gr_flasche", "gr_schatz", "ju_torte", "ju_sahne", "ju_klecks", "ju_vase", "ju_knall", "ju_riese", "ju_riss1", "ju_riss2", "ju_riss3", "ju_viel_auf", "ju_viel_zu", "ju_viel_satt", "ju_ballon", "ju_ballon_gold", "ju_ballon_bunt", "ju_pinata", "ju_seil", "ju_bonbon", "ju_bonbon2", "ju_bonbon3", "ju_wulst", "ju_turm", "ju_bude", "ju_mast", "ju_faehnchen", "tanne_klein", "baum", "haus1", "haus2", "haus3",
                             "trommelmaus",
                             "flatterling",
                             "flatterling_fluegel",
                             "pustepilz",
                             "federpilz",
                             "teich",
                             "katapult",
                             "katapult_arm",
                             "wurfstein",
                             "steine",
                             "rammwagen",
                             "turm_wagen",
                             "turm_stock",
                             "turm_dach",
                             "seilpfosten",
                             "seil",
                             "heu",
                             "fels",
                             "stammquer",
                             "sterngross",
                             "rampe",
                             "see",
                             "insel",
                             "seerose",
                             "moor",
                             "krake_zu",
                             "krake_auf",
                             "krake_frei",
                             "krake_glied",
                             "krake_glied_frei",
                             "pfeffer",
                             "saecke",
                             "gebuesch",
                             "augenpaar",
                             "eule",
                             "eule_kopf",
                             "eule_kopf_auf",
                             "stumpf",
                             "zweig",
                             "bachufer",
                             "bachwasser",
                             "schaum",
                             "trittplatte",
                             "trittplatte_breit",
                             "umriss",
                             "umriss_breit",
                             "rollfels",
                             "frosch",
                             "frosch_sprung",
                             "wurzelseil",
                             "seiltuch",
                             "schneemann",
                             "schneehaufen",
                             "eisfels",
                             "funkel",
                             "funkel_matt",
                             "flamme",
                             "feuerschale",
                             "feuerstelle",
                             "eiswand",
                             "glockenbogen",
                             "gloeckchen",
                             "eisblock",
                             "bein",
                             "robbe",
                             "robbe_frei",
                             "wicht_rot",
                             "wicht_blau",
                             "wicht_gelb",
                             "wicht_rot_frei",
                             "wicht_blau_frei",
                             "wicht_gelb_frei",
                             "schneeball",
                             "riesenkugel",
                             "rollkugel",
                             "mauer_lage",
                             "mauer_lage2",
                             "mauer_zinne",
                             "muetze",
                             "oberwicht",
                             "oberwicht_frei",
                             "schneebrocken",
                             "schlucht",
                             "schlucht_links",
                             "schlucht_rechts",
                             "eistor",
                             "zielscheibe",
                             "zielpfahl",
                             "schneeburg",
                             "schneeheld",
                             "schal",
                             "flocke",
                             "yeti_rumpf",
                             "yeti_froh",
                             "yeti_arm",
                             "yeti_fuss",
                             "yeti_schnee",
                             "yeti_kugel",
                             "zapfen",
                             "klangrand",
                             "klangplatte",
                             "glocke_gross",
                             "glockenstuhl",
                             "fusstor",
                             "kreide",
                             "wuermchen",
                             "scheibe_aussen",
                             "scheibe_innen",
                             "scheibe_rand",
                             "rollfass",
                             "glockenspiel",
                             "torstange",
                             "schanze",
                             "schlitten_runa",
                             "schlitten_pimm",
                             "schlitten_finn",
                             "schlitten_tamo",
                             "schlitten_klapper",
                             "socke_rot",
                             "socke_blau",
                             "vogel",
                             "piekser",
                             "stacheln",
                             "steinmaul",
                             "rollstein",
                             "sk_kugel",
                             "sk_loch",
                             "sk_schild",
                             "sk_helm",
                             "sk_hellebarden",
                             "sk_saeule",
                             "sk_note",
                             "kr_sockel",
                             "kr_0",
                             "kr_1",
                             "kr_2",
                             "kr_3",
                             "og_taste",
                             "og_gitter",
                             "og_rohr",
                             "og_mund",
                             "og_haus",
                             "og_tor",
                             "og_musiker",
                             "og_arm",
                             "og_knochling",
                             "og_hut",
                             "og_blatt",
                             "og_pult",
                             "hf_tisch",
                             "hf_stueck",
                             "hf_platz",
                             "hf_kiste_0",
                             "hf_kiste_1",
                             "hf_kiste_2",
                             "hf_kiste_3",
                             "hf_turm_0",
                             "hf_turm_1",
                             "hf_turm_2",
                             "hf_turm_3",
                             "hf_armbrust",
                             "hf_moerser",
                             "hf_kugel",
                             "hf_eis",
                             "hf_feuer",
                             "hf_krone",
                             "hf_bolzen",
                             "hf_tor",
                             "hf_pflaster",
                             "hf_lampion",
                             "hf_karren",
                             "ab_fuss",
                             "ab_bogen",
                             "ab_arme",
                             "ab_sehne",
                             "ab_bolzen",
                             "ab_sockel",
                             "ab_stein",
                             "ab_schild",
                             "ab_wagen",
                             "ab_stock",
                             "ab_dach",
                             "ab_ziel",
                             "ab_auf",
                             "ab_wolke",
                             "gw_mauer",
                             "gw_klein",
                             "gw_fluegel",
                             "gw_heu",
                             "gw_staub",
                             "lo_kaese",
                             "lo_huhn",
                             "mb_stein",
                             "mb_hart",
                             "mb_drin",
                             "mb_kugel",
                             "ku_kessel",
                             "ku_suppe",
                             "ku_loeffel",
                             "ku_z0",
                             "ku_z1",
                             "ku_z2",
                             "ku_z3",
                             "ku_z4",
                             "ku_z5",
                             "ku_regal",
                             "ku_tuch",
                             "ku_maus",
                             "te_teller",
                             "te_riese",
                             "te_kartoffel",
                             "te_torte",
                             "te_koch",
                             "te_kopf",
                             "te_kopf_froh",
                             "te_muetze",
                             "te_arm",
                             "ri_kopf",
                             "ri_schwert",
                             "ri_schild",
                             "ri_trompete",
                             "ta_kerze",
                             "klapper_kopf0", "klapper_kopf1", "klapper_kopf2", "klapper_kopf3", "klapper_kopf4", "klapper_kopf5", "klapper_kopf6", "klapper_kopf7", "klapper_kopf8", "klapper_kopf9", "klapper_kopf10", "klapper_arm",
                             "lz_pony",
                             "lz_maehne",
                             "lz_schweif",
                             "lz_bein",
                             "lz_gaul",
                             "lz_gaulbein",
                             "pj_moehre",
                             "pj_hammer",
                             "pj_mauer",
                             "lz_schranke",
                             "lz_huerde",
                             "lz_tribuene",
                             "lz_fan",
                             "lz_brust",
                             "lz_schulter",
                             "ga_geist",
                             "ga_frech",
                             "ga_bang",
                             "ga_wirr",
                             "ga_froh",
                             "ga_ding0",
                             "ga_ding1",
                             "ga_ding2",
                             "ga_ding3",
                             "ga_hecke0",
                             "ga_hecke1",
                             "ga_hecke2",
                             "ga_boden",
                             "ga_laube",
                             "ga_sockel",
                             "ga_glocke",
                             "schrank",
                             "rk_zelt",
                             "rk_staender",
                             "rk_puppe",
                             "ball",
                             "klangstein",
                             "wall_gated",
                             "chest",
                             "chest_deckel",
                             "chest_gold",
                             "chest_gold_deckel",
                             "bottle_A_brown", "staubkristall", "staubgold",
                             "wu_bahn1", "wu_bahn2", "wu_blitz", "wu_duene1", "wu_duene2", "wu_duene3", "wu_fels1", "wu_fels2", "wu_fels3", "wu_fluegel", "wu_geier", "wu_gras", "wu_kaktus1", "wu_kaktus2", "wu_kaktus3", "wu_kamel", "wu_maus", "wu_nadel", "wu_palme", "wu_rad", "wu_ring", "wu_sand", "wu_sandring", "wu_saum", "wu_schwanz", "wu_skorpion", "wu_teich", "wu_wagen", "wu_wolke", "wu_zapfen", "wu_zelt", "wu_podest1", "wu_podest2", "wu_podest3",
                             "oa_ball", "oa_dattel", "oa_fuchs", "oa_kissen", "oa_krug", "oa_loewe", "oa_mast", "oa_stand1", "oa_stand2", "oa_stiel", "oa_teppich", "oa_trichter", "oa_zange1", "oa_zange2",
                             "ed_blau", "ed_fassung", "ed_gitter", "ed_gruen", "ed_rot", "ed_stein", "ed_stern", "ed_tor",
                             "ru_glied", "ru_huegel", "ru_kern", "ru_kiefer", "ru_kopf", "ru_muetze", "ru_schwanz", "ru_wach", "ru_wirr", "ru_zu", "st_laeufer", "st_melone", "st_pfosten", "st_platte", "st_pyramide", "st_rahmen", "st_sonne", "st_sonnenschild",
                             "py_arm", "py_band", "py_bruecke", "py_dicke", "py_hand", "py_katze", "py_klein", "py_kopf", "py_kugel", "py_kurbel", "py_mumie", "py_rad", "py_saeule", "py_sarg", "py_sphinx", "py_sx_auf", "py_sx_gaehnt", "py_sx_mund", "py_sx_wach", "py_sx_zu", "py_tafel", "py_tor", "py_treppe", "py_trommel", "py_z_auge", "py_z_mond", "py_z_sonne", "py_z_stern", "py_z_welle",
                             "kg_deckel", "kg_floete", "kg_glied", "kg_kissen", "kg_kopf", "kg_korb", "kg_wach", "kg_wirr", "kg_zu", "rk_bein", "rk_glied", "rk_kind", "rk_krone", "rk_kugel", "rk_kwach", "rk_kzu", "rk_leib", "rk_mobile", "rk_muede", "rk_nest", "rk_rassel", "rk_schere_auf", "rk_schere_zu", "rk_wach", "rk_wirr", "rk_zu",
                             "gm_backzahn", "gm_balken", "gm_boese", "gm_buerste", "gm_dreck", "gm_leib", "gm_maul", "gm_muede", "gm_ober", "gm_pranke", "gm_rollkopf", "gm_schwanz", "gm_stamm", "gm_stiefel", "gm_strahl", "gm_tuba", "gm_unter", "gm_vogel", "gm_wach", "gm_wanne", "gm_wecker", "gm_weh", "gm_welle", "gm_zahn", "gm_zapf", "gm_zu",
                             "bu_1", "bu_2", "bu_3", "bu_4", "bu_gem", "bu_hinten", "bu_platte", "bu_rand", "bu_riss", "bu_stein", "hl_druse1", "hl_druse2", "hl_druse3", "hl_fluegel", "hl_kristall", "hl_maus", "hl_mausweg", "hl_olli", "hl_sockel", "hl_stein", "hl_stumpf",
                             "pg_dick", "pg_gross1", "pg_gross2", "pg_hut1", "pg_hut2", "pg_hut3", "pg_hut4", "pg_hutplatt", "pg_kind", "pg_kinderhaus", "pg_kindfliegt", "pg_kindschlaf", "pg_moos", "pg_morchel", "pg_riesenhut", "pg_riesenstiel", "pg_bett", "pg_sch_auf", "pg_sch_zu", "pg_schirm", "pg_sn_haus", "pg_sn_leib", "pg_sn_wach", "pg_sn_wirr", "pg_steg", "pg_stiel", "pg_traghut",
                             "ps_augeauf", "ps_augeblinzelt", "ps_augezu", "ps_eis", "ps_flicken1", "ps_flicken2", "ps_flicken3", "ps_flicken4", "ps_gesicht", "ps_hand", "ps_hase", "ps_igel", "ps_igelkleid", "ps_igelkugel", "ps_igelnackt", "ps_kopfkissen", "ps_moos", "ps_mundauf", "ps_mundzu", "ps_saum", "ps_schaf", "ps_schafsee", "ps_stachel", "ps_teddy", "ps_waermflasche", "ps_z", "ps_zipfel",
                             "vz_drache", "vz_fluegel", "vz_gans", "vz_gustav", "vz_helm", "vz_papier", "vz_schal", "vz_schleife", "vz_steht", "wi_hose", "wi_husch", "wi_husch_m", "wi_pusta", "wi_pusta_m", "wi_wirbel", "wi_wirbel_m", "wi_kissen", "wi_mast", "wi_mund_auf", "wi_mund_zu", "wi_sack", "wi_waffen", "ni_auge", "ni_auge_wirr", "ni_auge_froh", "ni_auge_eng", "ni_bauch", "ni_blas", "ni_boot", "ni_flosse", "ni_ganz", "ni_ganz_m", "ni_haut", "ni_kopf", "ni_maul_auf", "ni_maul_zu", "ni_pfropf", "ni_regen", "ni_rippe", "ni_schwall", "ni_schwanz", "ni_tau", "ni_urstaub", "lo_fluegel", "lo_sockel", "hg_arm", "hg_bruecke", "hg_fahne", "hg_graf", "hg_grafarm", "hg_klappe", "hg_korn", "hg_lafette", "hg_luke", "hg_mauer", "hg_nackt", "hg_riss", "hg_ritter", "hg_rohr", "hg_ruestung", "hg_turm", "hg_ziel", "do_arm", "do_blitz", "do_gabel", "do_kugel", "do_note", "do_rumms", "do_schlaegel", "do_taste", "do_taste2", "do_wolke", "wo_ballon", "wo_faden", "wo_feder", "wo_flitz", "wo_fluegel", "wo_spinne", "wo_watte1", "wo_watte2", "gt_arm", "gt_faust", "gt_flach", "gt_kiesel", "gt_kopf", "gt_moos", "gt_moosplatt", "gt_pfropf", "gt_platte", "gt_rumpf", "gt_triangel", "haus1", "haus2", "haus3",
                             "gb_bohrer", "gb_brocken", "gb_brummel", "gb_brummelbrille", "gb_bt_boese", "gb_bt_klappe", "gb_bt_leib", "gb_bt_wach", "gb_bt_wirr", "gb_bt_zu", "gb_fels", "gb_fuhre", "gb_glocke", "gb_glockeplatt", "gb_hebelfuss", "gb_hebelgriff", "gb_heu", "gb_huegel", "gb_karre", "gb_karreleer", "gb_mw_leib", "gb_mw_wirr", "gb_mw_zu", "gb_pfeil", "gb_rahmen", "gb_schild", "gb_tor", "gb_truemmer",
                             "qk_arm", "qk_backe", "qk_boese", "qk_gross", "qk_halm", "qk_leib", "qk_maul", "qk_oma", "qk_pult", "qk_riese", "qk_rund", "qk_schild", "qk_stein", "qk_ton", "qk_unke", "qk_wach", "qk_wirr", "qk_zu",
                             "hb_ausleger", "hb_fuss", "hb_gaehn", "hb_knie", "hb_leib", "hb_quaste", "hb_schnur", "hb_sessel", "hb_socke", "hb_spur", "hb_stube", "hb_wach", "hb_zu", "rp_froh", "rp_hammer", "rp_leib", "rp_spitze", "rp_wach", "rp_wirr", "rp_zeiger", "kn_boese", "kn_glied", "kn_knoten", "kn_kopf", "kn_maul", "kn_ring", "kn_schwanz", "kn_wach", "kn_wirr", "kn_zu", "kn_zunge", "nb_blau", "nb_g_augen", "nb_g_buh", "nb_g_schreck", "nb_g_wach", "nb_geist", "nb_glut", "nb_gruen", "nb_laterne", "nb_muhme", "nb_rosa",
                             "mo_alt", "mo_ast", "mo_bblatt", "mo_blatt", "mo_bluete", "mo_bruecke", "mo_brummer", "mo_farn", "mo_fliege", "mo_fluegel", "mo_frosch", "mo_gold", "mo_gras", "mo_k_bein", "mo_k_gross", "mo_k_leib", "mo_k_ober", "mo_k_schwanz", "mo_k_unter", "mo_k_wach", "mo_k_wirr", "mo_k_zu", "mo_libelle", "mo_linse", "mo_maul", "mo_reit", "mo_schilf", "mo_seil", "mo_stein", "mo_stumpf", "mo_w_bock", "mo_w_brett", "mo_weide", "mo_zspitze", "mo_zunge",
                             "baum", "busch", "zaun", "haus1", "haus2", "haus3", "brunnen", "blumen", "burgturm"};
    for (int i = 0; i < T_ZAHL; i++) {
        std::vector<FV> v;
        teil(v, n[i], 0, 0, 0, 1);
        for (auto& q : v) dingWeit[i] = std::max(dingWeit[i], sqrtf(q.p[0] * q.p[0] + q.p[1] * q.p[1] + q.p[2] * q.p[2]));
        ding[i] = fertig(v, i >= T_TOR && i < T_STAUBKRISTALL ? tBurg : tWeiss);
    }
}

// ---------- Kamera und Effekte ----------
static Camera3D kam{{0, 22, 19}, {0, 0, 0}, {0, 1, 0}, 30, CAMERA_PERSPECTIVE};
static V2 kMitte;
static float kWeit = 29, wackel = 0;
int viewWackeln = 2;
bool viewZeichenGross = false;
enum class FA { Staub, Funke, Ring, Stern, Leer, Kette };  // Kette: v ist das Ende
struct Effekt {
    FA a;
    Vector3 p, v;
    float gr, t, dauer, dreh;
    Color f;
};
static std::vector<Effekt> eff;
struct Bild {
    int anim = -1;
    float zeit = 0, blende = 1;
    float alt[72 * 4], jetzt[72 * 4];
};
static Bild bSp[4], bGe[MAX_GEGNER];
static float schritt[4 + MAX_GEGNER];
static Color pfahlFarbe(int art);
static void bossEreignis(const Welt& w, const Ereignis& e);
struct SigTon;  // signal.h
SigTon zielTon(const Welt& w, V2 ort);  // ziel.h: Farbe für ein Ding, wenn es gerade zur Aufgabe am Boss gehört
static float zielPrallt = 0;            // gerade abgeprallt, 1 bis 0
static int zielSchaut = 0;              // so lange schaut der Boss noch zu dem Ding, das gerade offen liegt
static V2 zielSchautHin;
static bool zielEreignis(const Welt& w, const Ereignis& e);
static void zielTaktBild(const Welt& w);
static void zielFunken(const Welt& w);
static void zielBoden(const Welt& w);
static void zielWinkel(V2 von, V2 nach, float T);
static void zielPfeile(const Welt& w);
static void zielZeile(const Welt& w);
static void zielHelfer(const Welt& w);
static void astflugBild();
static bool fassEreignis(const Welt& w, const Ereignis& e);  // fass.h
static void fassTaktBild(const Welt& w);
static void sagtEinmal(const char* t, V2 p, Color c);  // orgel.h
static void bossEffekte(const Welt& w);
static void bossTaktBild(const Welt& w);
static void schleimTakt(const Welt& w);
static bool schleimEreignis(const Welt& w, const Ereignis& e);
static bool waldEreignis(const Welt& w, const Ereignis& e);
static bool edelEreignis(const Welt& w, const Ereignis& e);  // edel.h
static bool bandeEreignis(const Welt& w, const Ereignis& e);
static bool strandEreignis(const Welt& w, const Ereignis& e);  // strand.h
static void strandTakt(const Welt& w);
static void leuchterKamera(const Welt& w, V2& ziel, float& weit), strandKamera(const Welt& w, V2& ziel, float& weit);
static void strandFlut(const Welt* w, float* f);
static bool strandZeile(const Welt& w);
static bool tiefeEreignis(const Welt& w, const Ereignis& e);  // tiefe.h
static void tiefeRing(const Welt& w, int i, Vector2 q, float r);
static void tiefeTakt(const Welt& w);
static void tiefeKamera(const Welt& w, V2& ziel, float& weit);
static bool tiefeZeile(const Welt& w);
static float niDunkel = 0;  // W-6: im Bauch von Nimbus ist es dunkel
static float tiTief = 0, tiNacht = 0;  // tief: 1 unter Wasser, Nacht: der dunkle dritte Tauchgang
static bool turmEreignis(const Welt& w, const Ereignis& e);  // turm.h
static void turmTakt(const Welt& w);
static void stickBild(float x, float y, float r, float zeit);  // tafel.h
static bool sfSegelt(const Welt& w);  // schiff.h
static void sfWasser(const Welt& w, float* zeit);
static void golemBild(const Welt& w), sfTakt(const Welt& w), golemTaktBild(const Welt& w), sfKamera(const Welt& w, V2& ziel, float& weit);
static bool sfEreignis(const Welt& w, const Ereignis& e), golemEreignis(const Welt& w, const Ereignis& e), sfZeile(const Welt& w);
static void esBild(const Welt& w), esTakt(const Welt& w), sandburgKamera(const Welt& w, V2& ziel, float& weit);  // einsiedler.h
static bool sandburgEreignis(const Welt& w, const Ereignis& e), esEreignis(const Welt& w, const Ereignis& e), sandburgZeile(const Welt& w);
static void glLava(const Welt* w, float* flut, float* zeit), glBild(const Welt& w), glTakt(const Welt& w), glKamera(const Welt& w, V2& ziel, float& weit);  // glut.h
static bool glEreignis(const Welt& w, const Ereignis& e), glZeile(const Welt& w), glDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit), lrFaehrt(const Welt& w), dfFliegt(const Welt& w), tpFliegt(const Welt& w), wsZeile(const Welt& w), wsEreignis(const Welt& w, const Ereignis& e), wsDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static void wsTakt(const Welt& w), wsKamera(const Welt& w, V2& ziel, float& weit, float& steil, float& hoch), wsFlut(const Welt* w, float* flut, float* zeit);  // wueste.h
static float wsDeck(const Welt& w, int i), wsTief(const Gegner& g);
static const char* wsPose(const Welt& w, int i);
static void moTakt(const Welt& w), moKamera(const Welt& w, V2& ziel, float& weit, float& steil), moTier(const Welt& w, int i);  // moor.h
static void nbTakt(const Welt& w), nbKamera(const Welt& w, V2& ziel, float& weit), nbSchwaden(const Welt& w), nbDunst(float T, float dicht);  // nebel.h
static void hsBild(const Welt& w), hsTakt(const Welt& w), hsKamera(const Welt& w, V2& ziel, float& weit);  // haus.h
static void qkBild(const Welt& w), qkTakt(const Welt& w), qkKamera(const Welt& w, V2& ziel, float& weit), qkSchieflage(const Welt& w);  // quaken.h
static float qkHoch(const Welt& w, V2 p);
static void gmBild(const Welt& w), gmSzene(const Welt& w), gmTakt(const Welt& w), gmKamera(const Welt& w, V2& ziel, float& weit);  // grossmaul.h
static bool gmInnen(const Welt& w), zpTierBild(const Welt& w, int i), gmEreignis(const Welt& w, const Ereignis& e), zpZeile(const Welt& w), gmDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool qkTierBild(const Welt& w, int i), qkEreignis(const Welt& w, const Ereignis& e), qkZeile(const Welt& w), qkDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static void hlBild(const Welt& w), hlTakt(const Welt& w), hlKamera(const Welt& w, V2& ziel, float& weit);  // hoehle.h
static bool hlTierBild(const Welt& w, int i), hlEreignis(const Welt& w, const Ereignis& e), hlDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit), woDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool buInnen(const Welt& w), buKamera(const Welt& w), buZeile(const Welt& w);  // buddeln.h
static float buMass(const Welt& w);
static bool gkInnen(const Welt& w), vonVorn(const Welt& w), gkKamera(const Welt& w), gkZeile(const Welt& w);  // pilze.h
static const char *gkPose(const Welt& w, int i), *gbPose(const Welt& w, int i), *psPose(const Welt& w, int i);  // gb: grube.h, ps: pst.h
static float pgDeck(const Welt& w, int i), gbDeck(const Welt& w, int i), psDeck(const Welt& w, int i);
static bool gbTierBild(const Welt& w, int i), gbDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static const Welt* ringWelt = nullptr;
static void freiText(const Welt& w, const char* t, Vector2 m, float g, Color f);  // ringe.h
static void grBild(const Welt& w);  // granit.h
static float grDeck(const Welt& w, int i);
static const char* grPose(const Welt& w, int i);
static bool dnInnen(const Welt& w), dnZeile(const Welt& w), grDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool woTierBild(const Welt& w, int i);
static bool psTierBild(const Welt& w, int i), psDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit), psZeile(const Welt& w);
static bool pgTierBild(const Welt& w, int i), pgEreignis(const Welt& w, const Ereignis& e), pgDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static const char* buPose(const Welt& w, int i);
static float hsSchief(const Welt& w);
static bool hsInnen(const Welt& w);
static bool hsEreignis(const Welt& w, const Ereignis& e), hsDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool nbTierBild(const Welt& w, int i), nbEreignis(const Welt& w, const Ereignis& e), nbZeile(const Welt& w), nbDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static void lohnBild(const Welt& w), lohnTakt(const Welt& w);  // lohn.h
static bool lohnEreignis(const Welt& w, const Ereignis& e);
static bool moEreignis(const Welt& w, const Ereignis& e), moZeile(const Welt& w), moDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static float buchGrau = 0;  // so grau ist die Bilderbuchseite
static bool stkEng(const Welt& w), stkZwilling(const Welt& w), stkRing(const Gefahr& f, int takt);  // koenig.h
static void stkLichter(const Welt& w), stkLeiste(const Welt& w);
static void drKampfBild(const Welt& w), drLeiste(const Welt& w);  // drache.h
static const char* glPose(const Welt& w, int i);
static float glDeck(const Welt& w, int i), hopsHoch(const Gegner& g);
static bool esDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool goDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static void turmKamera(const Welt& w, V2& ziel, float& weit);
static bool turmZeile(const Welt& w);
static float tuTief = 0;  // oben auf dem Leuchtturm: so weit liegen Meer und Land darunter
static bool taSchlapp(const Welt& w, int i);
static float tiefeDeck(const Welt& w, int i);
struct Vorstellung {
    const char *name, *rat;
};
static Vorstellung vorstellung(int art);
static bool riesenEreignis(const Welt& w, const Ereignis& e);
static void riesenEffekte(const Welt& w);
static void riesenTakt(const Welt& w);
static bool torNah(const Welt& w);
static bool rollWeg();  // ging der Versuch verloren, weil die Kugel schmolz?
static bool torNeu();   // ging der Versuch verloren, weil das Tor brach?
static char banner[96], banner2[128];
static float bannerZeit = 0;
static Font schriftGross;  // nur die Zeichen des Countdowns
static int herzHuepft = 0;       // das Herz neben der Leiste freut sich
static bool bannerOben = false;  // stellt einen neuen Gegner vor, ohne ihn zu verdecken
struct Wort {                    // kurzer Text über dem Geschehen
    const char* t;
    V2 p;
    int zeit;
    Color f;
    Vector2 ab{};  // rückt zur Seite, wenn dort schon etwas steht
};
static std::vector<Wort> worte;
struct Note {
    V2 p;
    int t;
};
static std::vector<Note> noten;
struct Scherbe {  // Bruchstück eines Krugs, hüpft davon und verschwindet
    int was, t = 0;
    V2 pos, v;
    float y, vy, dreh, gross;
};
static std::vector<Scherbe> scherben;
static char meldung[96];  // wer in der Blase steckt und wer wen befreit hat
static int meldungZeit = 0, meldungAlt = 0;  // Alt: so lange steht sie schon
static struct { std::string t; Color f; int zeit; } meldungDanach;
static bool meldungNeu = false;
#include "lesen.h"
static Color meldungFarbe = WHITE;
static bool staubWeg[SCHLEIER];
static int kreisZeit = 0;  // Kreis des Herzsafts
static V2 kreisOrt;
static Color kreisFarbe = WHITE;
static float kreisR = 0;
static int landTakt[4] = {-99, -99, -99, -99}, doppelTakt[4] = {};
constexpr int LICHT_BAND = 42;
static int lichtZeit[4], lichtVon[4];  // wen der Lichtstab gerade heilt und wer ihn hält
static int bereitZeit[4], leerZeit[4], wechselZeit[4], ringZeit[4];  // ringZeit: Waffenring um den Helden
static int takteSeit = 0;  // Spieltakte seit dem letzten Bild, damit Überblendungen nicht von der Bildrate abhängen
bool viewRuhig = false;
const char *viewHalbe = "", *viewBrummt = "";
int viewPlus = 1;
bool viewAbgegeben[4] = {};
int viewArt[4] = {1, 1, 1, 1};
int viewKostuem[4] = {}, viewGold[5] = {};
static void kfLeeren();  // kraftlauf.h
static void wgLeeren();  // wege.h
static void sdLeeren();  // schild.h
static void anLeeren();  // ansturm.h
static void leeren() {  // nichts aus dem letzten Spiel bleibt stehen
    noten.clear(), eff.clear(), worte.clear(), scherben.clear();
    kfLeeren(), wgLeeren(), sdLeeren(), anLeeren();
    meldungZeit = kreisZeit = 0, meldungDanach = {};
    zeileLeer();
    bannerZeit = 0;
    torBrach = pfahlTipp = wechselTipp = seilTipp = ballTipp = steinTipp = pfefferTipp = false;
    for (bool& b : staubWeg) b = false;
}
void viewStaubFrei() {
    for (int i = 0; i < SCHLEIER; i++) staubWeg[i] = true, front[i] = 60;
}
static float zf() { return float(GetRandomValue(0, 1000)) / 1000.f; }
static void plus(FA a, V2 p, float y, float gr, float dauer, Color f, Vector3 v = {}, float dreh = 0) {
    if (eff.size() < 220) eff.push_back({a, {p.x, y, p.z}, v, gr, 0, dauer, dreh, f});
}

static Color farbe(El e) {
    static const Color F[5] = {
        {255, 244, 190, 255}, {255, 140, 50, 255}, {130, 215, 255, 255}, {255, 226, 110, 255}, {255, 176, 80, 255}};
    return F[int(e)];
}
static Color tief(El e) {  // satte Farbe, die auch auf heller Wiese auffällt
    return e == El::Feuer ? Color{255, 84, 26, 255} : e == El::Bombe ? Color{255, 130, 40, 255} : e == El::Eis ? Color{50, 140, 255, 255} : e == El::Licht ? Color{255, 176, 20, 255} : Color{176, 84, 255, 255};
}
static const char* const WECHSEL_WO = "Waffe: in der Pause!";  // wer mitten im Level das Steuerkreuz drückt
static struct Knall { V2 o; El el = El::Kein; float r = 0; int t = 99; } knalls[8];  // Explosionen als feste, schnell wachsende Kugel
static int symbolWahl(const Spieler& p) {
    static const int M[HELDEN][3] = {{0, 1, 2}, {3, 4, 5}, {11, 7, 6}, {25, 21, 27}, {37, 38, 39}}, ANFANG[HELDEN] = {0, 23, 22, 24, 37};
    return p.gelernt ? M[int(p.held)][p.wahl] : ANFANG[int(p.held)];
}
static int symbolAngriff(const Spieler& p) {  // Netz und Bombe liegen auf ZL, mit A schießt Finn weiter mit dem Bogen
    return p.held == Held::Schuetze && !(p.gelernt && p.wahl == SCHARF) ? 22 : symbolWahl(p);
}
static int symbolAbwehr(const Spieler& p) {
    return p.held == Held::Ritter        ? 10
           : p.held == Held::Magier      ? 9
           : p.held == Held::Schnitzer   ? 28
           : p.held == Held::Klapper     ? 38
           : p.gelernt && p.wahl == NETZ ? 7
                                         : 6;
}
static const char* wer(const Welt& w, int i) { return TextFormat("P%d %s", i + 1, HN[int(w.sp[i].held)]); }
static void melden(const std::string& t, Color f, int zeit) {
    const std::string da = meldung;
    if (meldungZeit > 0 && zeit > 0 && t != da && woerterIn(da) > 3 && meldungAlt < lesezeit(da) && !eiliger(t)) {  // die erste ist noch nicht gelesen
        meldungDanach = {t, f, zeit};
        return;
    }
    snprintf(meldung, sizeof meldung, "%s", t.c_str());
    meldungFarbe = f;
    if (meldungZeit <= 0 || t != da) meldungAlt = 0, meldungNeu = true;
    meldungZeit = std::max(zeit, zeit > 0 ? lesezeit(t) + 16 : 0);
    meldungDanach = {};
}
static void ringsum(FA a, V2 p, float y, int n, float gr, float dauer, Color f, float tempo, float hoch) {
    float s = zf() * 6.28f;
    for (int i = 0; i < n; i++) {
        float w = s + i * 6.283f / n;
        plus(a, p, y, gr * (.7f + zf() * .6f), dauer, f, {sinf(w) * tempo, hoch * (.6f + zf() * .8f), cosf(w) * tempo},
             zf() * 360);
    }
}

static bool bossDa(const Welt& w) { return w.boss.art != BA::Keiner && w.boss.teil[0] >= 0; }
static V2 bossOrt(const Welt& w) { return w.boss.z == BZ::Befreit ? w.boss.von : w.ge[w.boss.vorn()].pos; }
static bool karrenImBild(const Welt& w) {
    float nah = 1e9f;
    if (w.karren.da)
        for (auto& p : w.sp)
            if (p.aktiv) nah = std::min(nah, laenge(p.pos - w.karren.pos));
    return nah < 13;
}
static const Ding* seilJetzt(const Welt& w) {  // solange man ziehen kann, muss man das Seil auch sehen
    if (w.kampf >= 0 && bossDa(w))
        for (auto& d : w.dinge)
            if (d.art == DA::Seil && w.seilFrei(d)) return &d;
    return nullptr;
}
static bool bossImBild(const Welt& w) { return w.kampf >= 0 && bossDa(w); }
// Passen alle Helden ins Bild, wenn die Kamera im Abstand weit auf (mx, mz) schaut? Unten bleibt Platz für die Anzeige.
static std::vector<V2> imBlickFest;  // was außer den Helden im Bild bleiben muss: Schneekugel, Goldapfel und Krone am Boss
static bool passt(const Welt& w, float mx, float mz, float weit) {
    const float T = .26795f;  // tan(15 Grad), halber Blickwinkel
    auto drin = [&](V2 p, float kopf) {
        float x = p.x - mx, z = p.z - mz;
        for (float y : {-.4f, kopf}) {  // Füße und Kopf, bezogen auf die Blickhöhe
            float tief = (weit - .8f * y - .6f * z) * T, hoch = (.6f * y - .8f * z) / tief;
            if (std::fabs(x) / (tief * 1.7778f) > .955f || hoch > .955f || hoch < -.73f) return false;
        }
        return true;
    };
    for (auto& p : w.sp)
        if (p.aktiv && !drin(p.pos, 1.5f)) return false;
    for (V2 o : imBlickFest)
        if (!drin(o, 1.2f)) return false;
    if (karrenImBild(w) && !drin(w.karren.pos, 1.2f)) return false;
    if (torNah(w) && !drin(w.plan.kampf[w.kampf].tor + V2{-1.2f, 0}, 2.4f)) return false;
    if (auto* s = seilJetzt(w); s && !drin(s->pos, 2.6f)) return false;
    if (!bossImBild(w)) return true;
    if ((w.boss.art == BA::Schleimkoenig || w.boss.art == BA::Wichtelturm) && w.boss.teil[1] >= 0 &&
        w.boss.z != BZ::Befreit)  // zwei Körper: beide gehören ins Bild
        return drin(w.ge[w.boss.teil[0]].pos, 1.8f) && drin(w.ge[w.boss.teil[1]].pos, 1.8f);
    if (w.boss.art == BA::Knochenritter && w.ritter.ab && !drin(w.ritter.kopf + V2{0, .6f}, 1.6f)) return false;
    if ((w.boss.art == BA::Kanonengolems || w.boss.art == BA::DreiWinde) && w.boss.z != BZ::Befreit)
        for (int t : w.boss.teil)
            if (t >= 0 && !drin(w.ge[size_t(t)].pos, 1.8f)) return false;
    if (w.boss.art == BA::Granit) return drin(w.feldMitte() + V2{0, -(w.feldHalb().z + 1.6f)}, 6.9f);  // sein Gesicht. Die Hände liegen auf dem Platz
    V2 o = bossOrt(w);
    const float hoch = w.boss.art == BA::Wichtelturm
                           ? (w.boss.phase ? 8.2f : 9.8f)  // über ihm liegt noch die Bossleiste
                       : w.boss.art == BA::Baumriese   ? 4.4f
                       : w.boss.art == BA::Anklopfer   ? 3.4f
                       : w.boss.art == BA::Brummelyeti ? 4.2f
                       : w.boss.art == BA::Knochenritter ? 4.f
                       : w.boss.art == BA::Kanonengolems ? (w.golem.turm ? 5.8f : 2.6f)
                       : w.boss.art == BA::Einsiedler    ? 3.8f
                       : w.boss.art == BA::Drache        ? 4.2f
                       : w.boss.art == BA::Ruediger      ? 6.2f
                       : w.boss.art == BA::Rasselina     ? 5.f
                       : w.boss.art == BA::Knarz         ? (w.knarz.innen ? 2.6f : 5.4f)
                       : w.boss.art == BA::Grossmaul     ? 3.4f
                       : w.boss.art == BA::Berta         ? 4.4f
                       : w.boss.art == BA::Staubkoenig   ? (w.koenig.riesig ? 5.f : 3.6f)
                       : istMeister(w.boss.art)        ? 3.7f
                                                       : 2.4f;
    return drin(o + V2{-1.9f, .9f}, hoch) && drin(o + V2{1.9f, .9f}, hoch);
}
static void ogKamera(const Welt& w, V2& ziel, float& weit, float& schwenk, float& hoch);
static void abKamera(const Welt& w, V2& ziel, float& weit, float& schwenk, float& hoch);
static void gwKamera(const Welt& w, V2& ziel, float& weit, float& steil);
static void gaKamera(const Welt& w, V2& ziel, float& weit, float& steil);
static void vzKamera(const Welt& w, V2& ziel, float& weit, float& steil);  // vogelzug.h
static float kSteil = 0;  // 1: fast senkrecht von oben
static bool hgFaelltJetzt(const Welt& w, V2& wo);  // hagel.h
static void skKamera(const Welt& w, V2& ziel, float& weit, float& schwenk, float& hoch);
static bool kSprung = false;  // durchs Portal: die Kamera ist sofort drüben
void viewKamera(const Welt& w, bool sofort) {
    sofort |= kSprung, kSprung = false;
    V2 a{1e9f, 1e9f}, b{-1e9f, -1e9f};
    for (auto& p : w.sp)
        if (p.aktiv) {
            a = {std::min(a.x, p.pos.x), std::min(a.z, p.pos.z)};
            b = {std::max(b.x, p.pos.x), std::max(b.z, p.pos.z)};
        }
    if (a.x > b.x) a = b = {};
    auto dazu = [&](V2 q) {
        a = {std::min(a.x, q.x), std::min(a.z, q.z)}, b = {std::max(b.x, q.x), std::max(b.z, q.z)};
    };
    if (karrenImBild(w)) dazu(w.karren.pos);
    if (torNah(w)) dazu(w.plan.kampf[w.kampf].tor);
    if (auto* s = seilJetzt(w)) dazu(s->pos);
    if (bossImBild(w)) {  // der Boss gehört mit ins Bild
        dazu(bossOrt(w));
        if (w.boss.art == BA::Knochenritter && w.ritter.ab) dazu(w.ritter.kopf + V2{0, 1.2f});  // auch der Kopf
        if ((w.boss.art == BA::Kanonengolems || w.boss.art == BA::DreiWinde) && w.boss.z != BZ::Befreit)
            for (int t : w.boss.teil)
                if (t >= 0) dazu(w.ge[size_t(t)].pos);
        if ((w.boss.art == BA::Schleimkoenig || w.boss.art == BA::Wichtelturm) && w.boss.teil[1] >= 0 &&
            w.boss.z != BZ::Befreit)
            dazu(w.ge[w.boss.teil[0]].pos), dazu(w.ge[w.boss.teil[1]].pos);
    }
    if (const int k = w.hkDran(); k >= 0) dazu(w.hkLuke(k, 0) + V2{-1, 0});  // die Hagelkanone und ihr Ziel
    if (V2 q; hgFaelltJetzt(w, q)) dazu(q);
    for (size_t t = 0; t < w.tuerme.size(); t++)
        if (const V2 q = w.plan.tuerme[t].pos; w.tuerme[t].heil > 0 && q.z < 0 && q.x > a.x - 9 && q.x < b.x + 9) dazu({std::clamp(q.x, a.x, b.x), q.z - 3});  // wer wirft, den soll man sehen
    V2 m = (a + b) * .5f;
    if (!w.level || w.kampf >= 0) {  // auf einem Kampfplatz bleibt der Blick beim Platz
        V2 c = w.feldMitte(), h = w.feldHalb();
        m.x = c.x + std::clamp(m.x - c.x, -std::max(0.f, h.x - 9.5f), std::max(0.f, h.x - 9.5f));
        m.z = c.z + std::clamp(m.z - c.z, -std::max(0.f, h.z - 5.8f), std::max(0.f, h.z - 6.6f));
    } else if (!w.plan.dorf && w.irrVor() < 0 && w.wegNr < int(w.plan.weg.size()))  // unterwegs ein Stück vorausschauen
        m = m + norm(w.plan.weg[w.wegNr] - m) * std::min(1.6f, laenge(w.plan.weg[w.wegNr] - m) * .3f);
    if (w.spiel.art == SA::Tennis) m.z -= 2.4f;  // die Bäume werfen von hinten
    const bool katapult = w.spiel.art == SA::Katapult || std::any_of(std::begin(w.sp), std::end(w.sp), [](auto& p) {
                              return p.aktiv && p.schuetze >= 0;
                          });
    if (katapult)
        m = w.feldMitte() + V2{-.6f, 1.1f};  // wer schießt, muss alles sehen, auch das Tor
    if (w.plan.dorf) m.z -= 1.6f;                    // Häuser und Spieluhr gehören mit ins Bild
    V2 ziel = m;
    float gross = 1;
    for (auto& p : w.sp)
        if (p.aktiv) gross = std::max(gross, p.gross);
    float weit = w.plan.dorf ? 31 : 27 + (gross - 1) * (w.parade.z != PZ::Aus ? 7.5f : 4.5f);  // Riesen brauchen Platz
    if (katapult) weit = std::max(weit, 38.f);
    if (w.spiel.art == SA::Talfahrt) {  // schaut voraus, je schneller, desto weiter
        ziel = w.karren.pos + V2{7.f + w.fahrt.tempo * .33f, 0};
        ziel.z = w.feldMitte().z + .4f, weit = 30;
        if (w.wellenPause > 0) ziel.x = w.karren.pos.x + 5;
    } else if (w.spiel.art == SA::Schlitten) {  // hinten gehört die Kugel ins Bild, vorn das nächste Tor
        const float x = w.spiel.t > 0 ? w.schlitten.x : w.feldMitte().x - w.feldHalb().x + SCHL_AB;
        ziel = {x + (w.wellenPause > 0 ? 0.f : 3.4f), w.feldMitte().z}, weit = 36;
    } else if (w.spiel.art == SA::Katapult) {  // beide Katapulte, ihre Steinhaufen und das Tor bleiben im Bild
        ziel = w.feldMitte() + V2{-.6f, 1.1f}, weit = 39;
    } else if (w.spiel.art == SA::Rollen) {  // die Kugel in der Mitte, vorn etwas mehr Weg, wer vorausläuft, bleibt im Bild
        const float x = w.roll.fertig ? w.feldMitte().x + w.feldHalb().x - 10.5f : w.roll.pos.x;
        const float l = std::min(a.x, x - 4), r = std::max(b.x, x + 9);
        ziel = {(l + r) * .5f, w.feldMitte().z + .3f}, weit = 31 + 1.5f * w.roll.r + std::min(17.f, std::max(0.f, r - l - 19) * .9f);
    } else if (w.spiel.art == SA::Schlacht) {  // beide Wege, dazu das nächste Tor
        float l = 1e9f, r = -1e9f;
        for (auto& p : w.sp)
            if (p.aktiv) l = std::min(l, p.pos.x), r = std::max(r, p.pos.x);
        ziel = {(l + r) * .5f + 3, w.feldMitte().z + .2f}, weit = 35 + std::max(0.f, r - l - 9) * .7f;
    } else if (w.spiel.art == SA::Zugabe) {  // Bühne, Gäste und Nimbus dahinter
        ziel = w.feldMitte() + V2{0, -3.2f}, weit = 36;
    } else if (w.spiel.art == SA::Glocken) {  // Platten und Glocke bleiben immer ganz im Bild
        ziel = w.feldMitte() + V2{0, -.9f}, weit = 34;
    } else if (w.spiel.art == SA::Kristalle) {  // alle vier Kristalle
        ziel = w.feldMitte() + V2{0, .4f}, weit = 35;
    } else if (w.spiel.art == SA::Hof) {  // Torte, Türme und alle drei Tore
        ziel = w.feldMitte() + V2{0, .5f}, weit = 58;  // steil von oben wie im Heckengarten, siehe unten
    } else if (w.spiel.art == SA::Suppe) {  // Kessel, Rezept und alle Regale
        ziel = w.feldMitte() + V2{0, -.9f}, weit = 38;
    } else if (w.spiel.art == SA::Teller) {  // der Küchenmeister ragt hinter dem Tisch auf
        ziel = w.feldMitte() + V2{0, -3.4f}, weit = 38;
    } else if (w.spiel.art == SA::Ponyjagd) {  // schaut voraus, dort reitet der Ritter
        ziel = w.feldMitte() + V2{w.spiel.t > 0 ? std::min(w.jagd.x + 6.5f, PJ_LANG / 2 - 14) : -PJ_LANG / 2 + 10, -.7f}, weit = 37;
    } else if (w.plan.rund) {  // die ganze Scheibe
        ziel = w.plan.kampf[0].f.mitte() + V2{0, .9f}, weit = 42;
    } else if (w.spiel.art == SA::Wuermchen) {  // die Wiese mit allen Laternen
        ziel = w.feldMitte() + V2{0, .3f}, weit = 37;
    } else if (w.spiel.art == SA::Fussball) {  // folgt dem Ball und behält alle Helden im Bild
        const V2 f = w.feldMitte();
        const float bx = w.fuss.ort.x * .55f + (a.x + b.x) * .225f;
        ziel = {f.x + std::clamp((bx - f.x) * .7f, -6.f, 6.f), f.z + 1.35f}, weit = 36 + std::max(0.f, b.x - a.x - 12) * .45f;  // auch wer ganz unten steht, bleibt über den Spielerfeldern
    } else if (w.spiel.art == SA::Ritt)  // der ganze Teich bleibt im Bild
        ziel = w.feldMitte() + V2{0, .6f}, weit = 36;
    else if (w.spiel.art == SA::Busch)
        ziel = {w.busch.pos.x + (w.wellenPause > 0 ? 3.f : 5.f), w.feldMitte().z - 1.6f}, weit = 29;
    else if (w.tauLaeuft()) {  // beim Tauziehen gehört sein Gesicht mit ins Bild
        const V2 o = w.ge[w.boss.vorn()].pos;
        ziel = {o.x + std::clamp((m.x - o.x) * .6f, -5.f, 5.f), o.z + 3.5f}, weit = 34;
    } else if (w.spiel.art == SA::Krake)
        ziel = {w.krake.ort.x + std::clamp((m.x - w.krake.ort.x) * .5f, -5.f, 2.f), w.feldMitte().z - 1.7f}, weit = 35;
    else {
        imBlickFest.clear();
        if (const ZS z = w.aufgabe(); z == ZS::Schneekugel || z == ZS::Apfel || z == ZS::Krone)
            for (auto& o : w.zielOrte())
                if (o.jetzt) imBlickFest.push_back(o.ort);
        for (bool fertig = false; !fertig && weit < 50; weit += fertig ? 0 : .5f)
            for (float d = 0; d < 9 && !fertig; d += .5f)
                for (V2 q : {V2{m.x, m.z + d}, V2{m.x, m.z - d}, V2{(a.x + b.x) * .5f, m.z + d},
                             V2{(a.x + b.x) * .5f, m.z - d}})
                    if (!fertig && passt(w, q.x, q.z, weit)) ziel = q, fertig = true;
    }
    float schwenk = 0, hoch = .4f, steil = 0;
    gwKamera(w, ziel, weit, steil);
    if (!w.plan.kampf.empty() && w.plan.kampf[0].spiel == SA::Loecher) ziel = w.plan.kampf[0].f.mitte() + V2{0, .9f}, weit = 43;
    if (!w.plan.kampf.empty() && w.plan.kampf[0].spiel == SA::Mauer) ziel = w.plan.kampf[0].f.mitte() + V2{0, .5f}, weit = 45, steil = .55f;
    gaKamera(w, ziel, weit, steil), vzKamera(w, ziel, weit, steil);
    leuchterKamera(w, ziel, weit), strandKamera(w, ziel, weit), tiefeKamera(w, ziel, weit), turmKamera(w, ziel, weit), sfKamera(w, ziel, weit), sandburgKamera(w, ziel, weit), glKamera(w, ziel, weit), wsKamera(w, ziel, weit, steil, hoch), moKamera(w, ziel, weit, steil), nbKamera(w, ziel, weit), hsKamera(w, ziel, weit), qkKamera(w, ziel, weit), hlKamera(w, ziel, weit), gmKamera(w, ziel, weit);
    if (w.spiel.art == SA::Teller) steil = -.45f;
    if (w.spiel.art == SA::Hof) steil = .72f;
    if (w.spiel.art == SA::Jux) ziel = w.feldMitte() + V2{0, w.jux.art == JU_HUEPFEN ? -.6f : .2f}, weit = 45;
    if (w.spiel.art == SA::Kugel) skKamera(w, ziel, weit, schwenk, hoch);
    if (w.spiel.art == SA::Orgel) ogKamera(w, ziel, weit, schwenk, hoch);
    if (w.spiel.art == SA::Armbrust) abKamera(w, ziel, weit, schwenk, hoch);
    kSchwenk = sofort ? schwenk : kSchwenk + std::clamp(schwenk - kSchwenk, -.0125f, .0125f);
    kSteil = sofort ? steil : kSteil + (steil - kSteil) * .04f;
    kHoch = sofort ? hoch : kHoch + (hoch - kHoch) * .05f;
    float k = sofort ? 1.f : w.level && w.takt < 150 ? .012f + w.takt * .00025f : .05f;
    static float eile = 0;  // ist jemand am Rand, folgt die Kamera schneller, aber ohne Ruck
    bool raus = false;
    for (auto& p : w.sp) raus |= p.aktiv && !(viewImBild(p.pos + V2{0, .8f}) && viewImBild(p.pos));
    eile += ((raus ? 1.f : 0.f) - eile) * (raus ? .15f : .03f);
    if (!sofort && w.takt >= 150) k += .12f * eile;
    kMitte = kMitte + (ziel - kMitte) * k;
    kWeit += (weit - kWeit) * k;
    if (sofort && w.level && w.takt < 2 && w.plan.uhr) kMitte.z -= 5, kWeit = 24;  // der erste Blick gilt der Spieluhr
    float s = wackel * .06f * viewWackeln;
    Vector3 z{kMitte.x + sinf(wackel * 40) * s, kHoch, kMitte.z + cosf(wackel * 33) * s};
    static float schief = 0;  // bergab: das Bild neigt sich ein wenig, rechts geht es hinunter
    const float soll =
        w.spiel.art == SA::Talfahrt && !w.fahrt.aus && w.wellenPause <= 0 ? .055f + .012f * w.spiel.runde : 0;
    schief = sofort ? soll : schief + (soll - schief) * .02f;
    kam.up = {-schief - hsSchief(w), 1, 0};
    kam.target = z;
    const float f = kSchwenk * kSchwenk * (3 - 2 * kSchwenk), wi = f * PI / 2, ab = kWeit * (.60f + .22f * f - .30f * kSteil);
    kam.position = {z.x - sinf(wi) * ab, z.y + kWeit * (.80f - .38f * f + .15f * kSteil), z.z + cosf(wi) * ab};
    buKamera(w), gkKamera(w);
}
float viewMitte() { return kMitte.x; }
bool viewImBild(V2 p) {
    const float y = kSchwenk > .5f ? kHoch - .4f : 0;  // auf der Steinkugel stehen alle weit oben
    Vector2 a = bildOrt({p.x, y, p.z}, kam), b = bildOrt({p.x, y + 1.8f, p.z}, kam);
    return a.x > 20 && a.x < 1260 && b.y > 5 && a.y < 632;
}
static void kraftEffekt(const Welt& w, const Ereignis& e);
static void kraftSpur(const Welt& w);
static bool ballEreignis(const Welt& w, const Ereignis& e);
static bool katapultEreignis(const Welt& w, const Ereignis& e);
static void katapultSpur(const Welt& w);
static bool fahrtEreignis(const Welt& w, const Ereignis& e);
static void fahrtSpur(const Welt& w);
static float fahrtDeck(const Welt& w);
static float skDeck(const Welt& w, int i);
static float skRudert(const Welt& w, int i);
static bool krEreignis(const Welt& w, const Ereignis& e);
static bool ogEreignis(const Welt& w, const Ereignis& e);
static void ogTakt(const Welt& w);
static void krZeile(const Welt& w);
static void ogZeile(const Welt& w);
static bool hofEreignis(const Welt& w, const Ereignis& e);
static void hofTakt(const Welt& w);
static void hofZeile(const Welt& w);
static bool abEreignis(const Welt& w, const Ereignis& e);
static void abTakt(const Welt& w);
static void abZeile(const Welt& w);
static void schneeSpur(const Welt& w);
static void schlSpur(const Welt& w);
static bool schneeEreignis(const Welt& w, const Ereignis& e);
static bool schlEreignis(const Welt& w, const Ereignis& e);
static bool rittEreignis(const Welt& w, const Ereignis& e);
static bool krakeEreignis(const Welt& w, const Ereignis& e);
static bool buschEreignis(const Welt& w, const Ereignis& e);
static bool brueckeEreignis(const Welt& w, const Ereignis& e);
static bool lichtEreignis(const Welt& w, const Ereignis& e);
static bool rollenEreignis(const Welt& w, const Ereignis& e);
static void rollenTakt(const Welt& w);
static bool schlachtEreignis(const Welt& w, const Ereignis& e);
static void schlachtTakt(const Welt& w);
static bool glockenEreignis(const Welt& w, const Ereignis& e);
static bool fussEreignis(const Welt& w, const Ereignis& e);
static void fussTakt(const Welt& w);
static bool wuEreignis(const Welt& w, const Ereignis& e);
static bool dsEreignis(const Welt& w, const Ereignis& e);
static void wuTakt(const Welt& w);
static void dsTakt(const Welt& w);
static bool gwEreignis(const Welt& w, const Ereignis& e);
static bool kuEreignis(const Welt& w, const Ereignis& e);  // kueche.h
static void kuTakt(const Welt& w);
static void teTakt(const Welt& w);
static int daSeit[4] = {-999, -999, -999, -999};  // Takt, in dem er wieder aufgetaucht ist
// Spiele auf Zeit gehen nach der letzten Runde weiter: Dort zählt es hoch, ohne „von 3"
static const char* rundenText(const Welt& w, const char* was, int von) { return w.frist() ? TextFormat("%s %d", was, w.rundeNr()) : TextFormat("%s %d von %d", was, w.spiel.runde, von); }
static bool pjEreignis(const Welt& w, const Ereignis& e);  // ponyjagd.h
static bool ritterEreignis(const Welt& w, const Ereignis& e);
static bool leuchterEreignis(const Welt& w, const Ereignis& e);
static bool klEreignis(const Welt& w, const Ereignis& e);
static void klArmSpur(const Welt& w, const Geschoss& s);  // klapper.h
static void klBoden(const Welt& w, int i);
static void nutzenTakt(const Welt& w);  // tragen.h
struct SigTon;
static SigTon nutzenTon(const Welt& w, int ding);
static bool kfEreignis(const Welt& w, const Ereignis& e);  // kraftlauf.h
static void kfTakt(const Welt& w);
static bool wgEreignis(const Welt& w, const Ereignis& e);  // wege.h
static void wgTakt(const Welt& w);
static void wgLeuchten(const Welt& w);
static bool sdEreignis(const Welt& w, const Ereignis& e);  // schild.h
static void sdTakt(const Welt& w), sdLeuchten(const Welt& w), sdBoden(const Welt& w);
static void kfHinweis(const Welt& w, const Ereignis& e);
static void pjTakt(const Welt& w);
static void ritterTaktBild(const Welt& w);
static void leuchterTaktBild(const Welt& w);
static void pjZeile(const Welt& w);
static void suZeile(const Welt& w);
static void teZeile(const Welt& w);
static bool loEreignis(const Welt& w, const Ereignis& e);
static bool gaEreignis(const Welt& w, const Ereignis& e);
static bool mbEreignis(const Welt& w, const Ereignis& e);
static void gwTakt(const Welt& w);
static void loTakt(const Welt& w);
static void gaTakt(const Welt& w);
static void mbTakt(const Welt& w);
static void gwZeile(const Welt& w);
static void loZeile(const Welt& w);
static void mbZeile(const Welt& w);
static void gaZeile(const Welt& w);
static bool skEreignis(const Welt& w, const Ereignis& e);
static void skTakt(const Welt& w);
static void glockenTakt(const Welt& w);
static bool yetiEreignis(const Welt& w, const Ereignis& e);
static bool arenaEreignis(const Welt& w, const Ereignis& e);  // arena.h
static void arenaWelleBanner(const Welt& w);
static void anLeeren(), ansturmTakt(const Welt& w), sperrenBild(const Welt& w), ansturmZeichen(const Welt& w);  // ansturm.h
static bool ansturmEreignis(const Welt& w, const Ereignis& e), countdownBild(const Welt& w);
static float anHopp(const Gegner& g);
static void arenaTaktBild(const Welt& w);
static void arenaKopf(const Welt& w);
static bool juEreignis(const Welt& w, const Ereignis& e);  // jux.h
static bool wertEreignis(const Welt& w, const Ereignis& e);
static void kristallBild(const Welt& w), kristallBoden(const Welt& w);
static void juTaktBild(const Welt& w), juBoden(const Welt& w), juBild(const Welt& w), juZeichen(const Welt& w);
static bool juZeile(const Welt& w);
static void yetiTaktBild(const Welt& w);
static bool bruchEreignis(const Welt& w, const Ereignis& e);
static bool lastEreignis(const Welt& w, const Ereignis& e);
static bool fallenEreignis(const Welt& w, const Ereignis& e);
static void bruchTaktBild(const Welt& w);
static bool rucksackEreignis(const Welt& w, const Ereignis& e);
static void rucksackTaktBild(const Welt& w);
static void rucksackLeer();
static bool rollSitzt(const Welt& w, int i, V2& wo, float& y);
static void lichtTakt(const Welt& w);
static bool tauEreignis(const Welt& w, const Ereignis& e);
static bool tauHaelt(const Welt& w, int i);
static void krakeSpur(const Welt& w);
static float krakeDeck(const Welt& w, int i);
static void rittSpur(const Welt& w);
static float rittDeck(const Welt& w, int i);
static float fahrtNick(const Welt& w);
static float laengs(V2 a, V2 b);
static void ballSpur(const Welt& w);
static void antwortEreignis(const Welt& w, const Ereignis& e);
static void antwortTakt(const Welt& w);
static void antwortLeer();
static void neuVorstellen(const Welt& w) {  // wer zum ersten Mal mitkommt, wird vorgestellt
    const int n = w.kampf >= 0 ? w.plan.kampf[size_t(w.kampf)].neu : -1;
    if (n < 0 || !w.wellen()[size_t(w.welle)][size_t(n)]) return;
    for (int k = 0; k < w.welle; k++)
        if (w.wellen()[size_t(k)][size_t(n)]) return;
    const auto v = vorstellung(n);
    if (!w.dunkel()) snprintf(banner, 64, "%s", v.name);
    if (w.dunkel()) snprintf(banner2, sizeof banner2, "Und %s Raus aus dem roten Kreis!", v.name);
    else snprintf(banner2, sizeof banner2, "%s", v.rat);
    bannerZeit = w.dunkel() ? 170 : 280, bannerOben = !w.dunkel();
}
void viewEreignisse(const Welt& w) {
    for (auto& e : w.ereignisse) antwortEreignis(w, e);
    for (auto& e : w.ereignisse) switch (e.art) {
            case EA::Staub:
                plus(FA::Staub, e.pos, .85f, 2.9f * e.wert, 42, {196, 160, 246, 255}, {0, .006f, 0}, zf() * 60 - 30);
                for (int i = 0; i < 4; i++) {
                    float a = i * 1.57f + zf();
                    plus(FA::Staub, e.pos + V2{sinf(a) * .5f, cosf(a) * .5f}, .4f, (.9f + zf() * .6f) * e.wert,
                         30 + zf() * 14, {226, 206, 255, 255}, {sinf(a) * .03f, .012f, cosf(a) * .03f}, zf() * 360);
                }
                plus(FA::Stern, e.pos, .9f, .5f, 50, {255, 240, 150, 255}, {0, .05f, 0});
                break;
            case EA::Wechsel:
                if (w.sp[size_t(e.wert)].held == Held::Schnitzer) {
                    if (w.sp[size_t(e.wert)].computer) break;  // der schaltet oft um, das würde nur flackern
                    wechselTipp = true;
                }
                wechselZeit[int(e.wert)] = 45;
                ringZeit[int(e.wert)] = 50;
                if (const auto& p = w.sp[size_t(e.wert)]; p.held == Held::Schnitzer) {
                    static const char* N[3] = {"Donner!", "Herz!", "Kraft!"};
                    std::erase_if(worte, [&](auto& t) { return t.t == N[0] || t.t == N[1] || t.t == N[2]; });
                    worte.push_back({N[p.wahl], p.pos, 0, pfahlFarbe(p.wahl)});
                }
                break;
            case EA::Sprung: {
                const int k = std::clamp(int(e.wert), 0, 3);
                if (e.nach.x > 0) {
                    doppelTakt[k] = w.takt;
                    plus(FA::Ring, e.pos, w.sp[k].y + skDeck(w, k) + grDeck(w, k), 1.5f, 16, WHITE);
                    ringsum(FA::Stern, e.pos, w.sp[k].y + .1f + skDeck(w, k) + grDeck(w, k), 5, .3f, 22, WHITE, .05f, .01f);
                } else
                    ringsum(FA::Staub, e.pos, .12f + w.unter(e.pos, w.sp[k].y) + skDeck(w, k) + grDeck(w, k), 5, .4f, 16, {255, 250, 232, 255}, .045f, .012f);
                break;
            }
            case EA::Landet:
                landTakt[std::clamp(int(e.wert), 0, 3)] = w.takt;
                ringsum(FA::Staub, e.pos, .12f + w.sp[std::clamp(int(e.wert), 0, 3)].y + skDeck(w, std::clamp(int(e.wert), 0, 3)) + grDeck(w, std::clamp(int(e.wert), 0, 3)), 6, .45f, 18, {255, 250, 232, 255}, .055f, .012f);
                break;
            case EA::Sprungschlag:
                wackel = std::max(wackel, .35f);
                plus(FA::Ring, e.pos, .07f, e.wert * 1.05f, 16, farbe(e.el));
                plus(FA::Funke, e.pos, .4f, e.wert * 1.5f, 10, farbe(e.el));
                ringsum(FA::Staub, e.pos, .2f, 10, .7f, 24, {255, 250, 232, 255}, .1f, .03f);
                break;
            case EA::Sturzhieb: {  // Runa schlägt ein: Ringe, Brocken und ein Riss im Boden
                const float r = e.wert, viel = std::min(1.f, e.nach.x / 2.5f);
                wackel = std::max(wackel, .35f + .3f * viel);
                plus(FA::Ring, e.pos, .07f, r * 1.15f, 22, tief(e.el == El::Kein ? El::Licht : e.el));
                plus(FA::Ring, e.pos, .4f, r * .85f, 15, WHITE);
                plus(FA::Funke, e.pos, .5f, r * 2.2f, 10, {255, 190, 70, 255});
                ringsum(FA::Staub, e.pos, .3f, 12, .8f + .4f * viel, 30, {236, 214, 180, 255}, r * .05f, .05f);
                ringsum(FA::Funke, e.pos, .4f, 8, .4f, 22, {255, 196, 70, 255}, r * .06f, .08f);
                if (e.nach.z == 1) {  // der Hammer: eine zweite Welle läuft hinterher, rundum spritzt der Boden hoch
                    wackel = std::max(wackel, .8f);
                    plus(FA::Ring, e.pos, .1f, r * 1.5f, 34, {255, 214, 120, 255});
                    plus(FA::Ring, e.pos, .25f, r * 1.05f, 28, {255, 246, 214, 255});
                    for (int k = 0; k < 20; k++) {
                        const float a = k * .314f + zf() * .2f, weit = r * (k % 2 ? .55f : .9f);
                        const V2 v{sinf(a), cosf(a)};
                        plus(FA::Staub, e.pos + v * weit, .15f, .9f + .5f * zf(), 34, {206, 176, 132, 255}, {v.x * .03f, .05f + .04f * zf(), v.z * .03f}, zf() * 360);
                    }
                } else if (e.nach.z == 2) {  // der Speer: ein schmaler Lichtstoß in die Tiefe
                    for (int k = 0; k < 5; k++) plus(FA::Funke, e.pos, .3f + k * .45f, 1.3f - k * .16f, 14, k % 2 ? WHITE : Color{255, 226, 130, 255});
                }
                break;
            }
            case EA::Hagel:
                plus(FA::Funke, e.pos + w.sp[size_t(e.wert)].blick * .5f, w.sp[size_t(e.wert)].y + .9f, 1.1f, 8, {255, 214, 110, 255});
                break;
            case EA::Huepfkopf:
                plus(FA::Ring, e.pos, e.nach.z + .3f, 1.1f, 14, SPF[size_t(e.wert)]);
                ringsum(FA::Stern, e.pos, e.nach.z + .4f, 4 + int(e.nach.x), .32f, 22, {255, 226, 110, 255}, .07f, .05f);
                if (e.nach.x >= 2) {
                    static const char* H[] = {"Boing!", "Doing!", "Boing! x4", "Boing! x5", "Boing! x6"};
                    worte.push_back({H[std::clamp(int(e.nach.x) - 2, 0, 4)], e.pos, 0, {255, 226, 110, 255}});
                }
                break;
            case EA::Kraftschlag: {  // aufgeladener Angriff: heller Blitz, Ringe und Funken nach vorn
                const auto& p = w.sp[size_t(e.wert)];
                const Color c = p.held == Held::Schnitzer ? Color{150, 235, 255, 255} : farbe(e.el);
                wackel = std::max(wackel, .3f);
                plus(FA::Funke, e.pos, .9f, 3.2f, 9, c);
                plus(FA::Funke, e.pos + e.nach * .5f, 1.f, 1.7f, 7, WHITE);
                plus(FA::Ring, e.pos, .07f, 1.7f, 16, c);
                for (int k = 0; k < 9; k++) {  // im Fächer nach vorn, bei Runa rundum
                    const bool rund = p.held == Held::Ritter && !(p.gelernt && p.wahl == WAECHTER);
                    const float a = atan2f(e.nach.x, e.nach.z) + (rund ? k * .698f : (k - 4) * .17f), v = .13f + .07f * zf();
                    plus(FA::Funke, e.pos + V2{sinf(a) * .5f, cosf(a) * .5f}, .8f, .55f, 16 + 6 * zf(), k % 2 ? c : WHITE, {sinf(a) * v, .015f * zf(), cosf(a) * v});
                }
                ringsum(FA::Staub, e.pos, .15f, 7, .55f, 20, {255, 250, 232, 255}, .05f, .014f);
                break;
            }
            case EA::Luftsprint: {  // Ring dort, wo er losflitzt, dazu Windstriche in seiner Farbe
                const auto& p = w.sp[size_t(e.wert)];
                ringsum(FA::Staub, e.pos, p.y + .3f, 6, .5f, 20, {255, 250, 232, 255}, .05f, .01f);
                plus(FA::Ring, e.pos, .07f, 1.1f, 14, SPF[size_t(e.wert)]);
                break;
            }
            case EA::Rolle:
                ringsum(FA::Staub, e.pos, .15f, 4, .45f, 18, {255, 250, 232, 255}, .05f, .014f);
                break;
            case EA::Aufstieg:
                if (!w.plan.arena) melden("Ein Herz mehr für alle!", {255, 170, 180, 255}, 130);  // in der Arena steht es auf den Karten
                herzHuepft = 40;
                for (auto& p : w.sp)
                    if (p.aktiv) {
                        plus(FA::Funke, p.pos, .8f, 3.4f, 20, {255, 232, 130, 255});
                        plus(FA::Ring, p.pos, .07f, 2.6f, 30, {255, 224, 110, 255});
                        plus(FA::Ring, p.pos, .8f, 1.7f, 24, WHITE);
                        for (int i = 0; i < 14; i++) {
                            float a = i * .449f;
                            plus(FA::Stern, p.pos, .4f + i % 3 * .4f, .5f, 46, WHITE,
                                 {sinf(a) * .07f, .06f + i % 3 * .02f, cosf(a) * .07f});
                        }
                    }
                break;
            case EA::Auswahl:
                bannerZeit = 0;
                break;
            case EA::Gewaehlt:
                ringsum(FA::Stern, e.pos, 1.f, 8, .5f, 34, WHITE, .07f, .05f);
                break;
            case EA::LichtHeil:  // nach.x: der Magier, der heilt
                lichtZeit[int(e.wert)] = LICHT_BAND, lichtVon[int(e.wert)] = int(e.nach.x);
                ringsum(FA::Funke, e.pos, .8f, 7, .5f, 26, {255, 236, 130, 255}, .05f, .07f);
                break;
            case EA::Explosion:
                wackel = std::max(wackel, .45f);
                for (auto& k : knalls)
                    if (k.t >= 15) {
                        k = {e.pos, e.el, e.wert, 0};
                        break;
                    }
                ringsum(FA::Staub, e.pos, .4f, 9, .8f, 24, tief(e.el), e.wert * .05f, .03f);
                plus(FA::Funke, e.pos, .7f, e.wert * 2.6f, 11, farbe(e.el));
                plus(FA::Funke, e.pos, .7f, e.wert * 1.5f, 8, WHITE);
                plus(FA::Ring, e.pos, .07f, e.wert * 1.1f, 18, farbe(e.el));
                plus(FA::Ring, e.pos, .5f, e.wert * .85f, 13, WHITE);
                ringsum(FA::Staub, e.pos, .3f, 7, .95f, 30, {255, 240, 215, 255}, e.wert * .035f, .016f);
                ringsum(FA::Funke, e.pos, .6f, 9, .45f, 24, farbe(e.el), .13f, .09f);
                break;
            case EA::Gefroren:
                plus(FA::Funke, e.pos, .9f, 2.2f, 12, {200, 240, 255, 255});
                plus(FA::Ring, e.pos, .06f, 1.f, 18, {150, 220, 255, 255});
                break;
            case EA::Splittern:
                plus(FA::Ring, e.pos, .5f, 1.6f, 14, {190, 235, 255, 255});
                ringsum(FA::Funke, e.pos, .9f, 12, .5f, 24, {190, 235, 255, 255}, .14f, .09f);
                break;
            case EA::Falle:
                ringsum(FA::Staub, e.pos, .15f, 4, .5f, 18, {255, 250, 232, 255}, .04f, .01f);
                break;
            case EA::Stoss:
                wackel = std::max(wackel, .3f);
                plus(FA::Ring, e.pos, .7f, 1.2f, 14, {255, 246, 200, 255});
                ringsum(FA::Funke, e.pos, .9f, 8, .45f, 18, {255, 236, 170, 255}, .12f, .06f);
                break;
            case EA::Welle2:
                wackel = std::max(wackel, .4f);
                plus(FA::Funke, e.pos, .7f, e.wert * 2.2f, 10, farbe(e.el));
                plus(FA::Ring, e.pos, .07f, e.wert * 1.1f, 20, farbe(e.el));
                plus(FA::Ring, e.pos, .6f, e.wert, 15, WHITE);
                ringsum(e.el == El::Kein ? FA::Staub : FA::Funke, e.pos, .4f, 16, .7f, 22, farbe(e.el), e.wert * .055f,
                        .02f);
                break;
            case EA::Voll:
                kfHinweis(w, e);
                plus(FA::Ring, e.pos, .7f, 1.5f, 14, {255, 240, 150, 255});
                plus(FA::Funke, e.pos, .9f, 2.4f, 10, {255, 240, 170, 255});
                ringsum(FA::Funke, e.pos, .9f, 8, .45f, 18, {255, 236, 140, 255}, .08f, .08f);
                break;
            case EA::Kuppel:
                plus(FA::Ring, e.pos, .07f, e.wert * 1.3f, 18, {170, 220, 255, 255});
                ringsum(FA::Funke, e.pos, .5f, 14, .6f, 20, e.el == El::Kein ? Color{170, 220, 255, 255} : farbe(e.el),
                        .1f, .05f);
                break;
            case EA::Trommelschlag: {  // kleiner Schlag, voller Schlag und großes Trommeln
                const Color c = e.nach.x > 0 ? Color{255, 214, 110, 255} : Color{255, 244, 206, 255};
                plus(FA::Ring, e.pos, .3f, e.wert, 13, c);
                if (e.nach.x > 0) {
                    wackel = std::max(wackel, .3f);
                    plus(FA::Ring, e.pos, .07f, e.wert * 1.15f, 18, WHITE);
                    ringsum(FA::Staub, e.pos, .15f, 10, .5f, 20, {255, 246, 224, 255}, e.wert * .04f, .01f);
                }
                break;
            }
            case EA::PfahlSteht:
                if (!pfahlTipp && !meldungZeit && w.spielerzahl() > 1 && !bossImBild(w))
                    pfahlTipp = true, melden("Haut alle auf das Totem!", {255, 238, 170, 255}, 200);
                wackel = std::max(wackel, e.nach.x > 0 ? .5f : .15f);
                if (e.nach.x > 0) {  // das Riesentotem wächst aus dem Boden
                    plus(FA::Ring, e.pos, .07f, w.w.k.pfahl_radius * w.w.k.totem_gross, 24, pfahlFarbe(int(e.nach.z)));
                    plus(FA::Funke, e.pos, 1.2f, 3.4f, 14, {255, 246, 200, 255});
                    ringsum(FA::Stern, e.pos, .4f, 14, .7f, 40, pfahlFarbe(int(e.nach.z)), .09f, .07f);
                }
                plus(FA::Ring, e.pos, .07f, 1.2f, 14, SPF[int(e.wert)]);
                ringsum(FA::Staub, e.pos, .15f, 8, .55f, 22, {240, 222, 196, 255}, .06f, .015f);
                break;
            case EA::PfahlRuf: {  // vom Trommler zum Totem: Man sieht, was der Schlag geweckt hat
                const int i = int(e.wert);
                int art = w.pfahlArt(i);
                for (auto& q : w.pf)
                    if (q.lebt && laenge(q.pos - e.nach) < .1f) art = q.sorte;
                plus(FA::Kette, e.pos, .9f, .13f, 14, pfahlFarbe(art), {e.nach.x, 1.5f, e.nach.z}, zf() * 99);
                totemRufe[i]++;
                break;
            }
            case EA::PfahlWelle: {
                const int art = int(e.nach.x);
                if (const int von = int(e.nach.z); von >= 0) totemHiebe[von]++;
                const Color c = pfahlFarbe(art);
                wackel = std::max(wackel, art == DONNER ? .35f : .15f);
                bool gross = false;
                for (auto& q : w.pf) gross |= q.lebt && q.riese && laenge(q.pos - e.pos) < .1f;
                if (art == HERZ) {  // sanft: grüne Funken steigen überall im Kreis auf
                    plus(FA::Ring, e.pos, .07f, e.wert * 1.05f, 22, c);
                    for (int i = 0; i < (gross ? 16 : 9); i++) {
                        const float a = zf() * 6.28f, l = e.wert * sqrtf(zf());
                        plus(FA::Funke, e.pos + V2{sinf(a), cosf(a)} * l, .15f, .55f, 34, i % 3 ? c : WHITE, {0, .035f, 0});
                    }
                } else {
                    plus(FA::Ring, e.pos, .07f, e.wert * 1.08f, 18, c);
                    plus(FA::Ring, e.pos, .9f, e.wert * .7f, 14, WHITE);
                    ringsum(FA::Funke, e.pos, .4f, 12, .7f, 20, c, e.wert * .05f, art == KRAFT ? .07f : .02f);
                }
                if (art == DONNER) plus(FA::Funke, e.pos, 1.7f, 2.6f, 9, {255, 250, 200, 255});
                if (art == DONNER && gross)  // Gewitter: Blitze zucken vom Himmel in den Kreis
                    for (int i = 0; i < 5; i++) {
                        const float a = i * 1.257f + zf(), l = e.wert * (.35f + .6f * zf());
                        V2 o = e.pos + V2{sinf(a), cosf(a)} * l;
                        for (int k = 0; k < 6; k++) plus(FA::Funke, o + V2{(k % 2 ? .16f : -.16f), 0}, .25f + k * .55f, 1.05f - .07f * k, 9 + i % 3, k % 2 ? WHITE : c);
                        plus(FA::Ring, o, .06f, .9f, 12, c), plus(FA::Funke, o, .3f, 1.5f, 10, WHITE);
                    }
                break;
            }
            case EA::Mut:
                ringsum(FA::Stern, e.pos, .6f, 6, .4f, 28, pfahlFarbe(KRAFT), .03f, .09f);
                break;
            case EA::Netz:
                plus(FA::Ring, e.pos, .07f, e.wert * 1.1f, 18, {240, 214, 160, 255});
                ringsum(FA::Staub, e.pos, .15f, 8, .6f, 20, {255, 246, 224, 255}, .07f, .01f);
                break;
            case EA::Anvisiert:
                plus(FA::Ring, e.pos, .06f, 1.7f, 12, SPF[int(e.wert)]);
                break;
            case EA::Kombi: {
                static const char* K[5] = {"Splittern!", "Dampf!", "Volltreffer!", "Feuerball!", "Funkenflug!"};
                static const Color F[5] = {{170, 230, 255, 255},
                                           {235, 245, 255, 255},
                                           {255, 226, 110, 255},
                                           {255, 150, 70, 255},
                                           {255, 186, 80, 255}};
                int k = int(e.wert);
                bool frei = worte.size() < 5;  // nicht übereinander
                for (auto& t : worte) frei &= laenge(t.p - e.pos) > 2.5f || t.zeit > 30;
                if (frei) worte.push_back({K[k], e.pos, 0, F[k]});
                wackel = std::max(wackel, .3f);
                plus(FA::Funke, e.pos, .8f, 3.f, 12, F[k]);
                plus(FA::Ring, e.pos, .5f, 2.f, 16, WHITE);
                ringsum(FA::Stern, e.pos, 1.f, 6, .42f, 26, WHITE, .11f, .06f);
                if (k == 1) ringsum(FA::Staub, e.pos, .7f, 7, 1.2f, 34, {240, 248, 255, 255}, .05f, .03f);
                break;
            }
            case EA::Haufen:
                plus(FA::Staub, e.pos, .7f, 2.6f, 34, {206, 176, 246, 255}, {0, .008f, 0}, zf() * 60);
                ringsum(FA::Staub, e.pos, .3f, 6, 1.f, 30, {224, 204, 255, 255}, .06f, .02f);
                ringsum(FA::Stern, e.pos, .7f, 3, .34f, 34, WHITE, .05f, .07f);
                break;
            case EA::PlatzFrei: {  // der Staub fliegt in einer Welle davon
                staubWeg[std::clamp(int(e.wert), 0, SCHLEIER - 1)] = true;
                if (w.plan.uhr) staubWeg[SCHLEIER - 1] = true;
                snprintf(banner, 64, "Geschafft!");
                snprintf(banner2, sizeof banner2,
                         w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Busch
                             ? (w.busch.patzer ? "Am Ende war es doch nur ein Busch" : "Niemand hat etwas gemerkt")
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Bruecke   ? "Alle sind trocken drüben"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Talfahrt  ? "Heil unten angekommen"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Schlitten ? "Alle sind heil unten"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Licht     ? "Jetzt ist es wieder warm"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Rollen    ? "Da rollt sie hin!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Schlacht  ? "Beide Wege sind frei"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Glocken ? "Jetzt klingt sie bis ins Tal"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Fussball ? "Die Knochlinge machen Platz"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Wuermchen ? "Die Nacht leuchtet wieder"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Kugel     ? "Von der Kugel sind nur Krümel übrig"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Kristalle ? "Die Tür geht auf"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Orgel     ? "Was für ein Konzert!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Hof       ? "Jetzt gibt es Torte für alle!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Jux       ? "Und weiter geht die Reise!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Suppe     ? "Alle kosten. Hui, was kribbelt da?"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Teller    ? "Der Küchenmeister ist wieder froh"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Planken   ? "Alle sind trocken drüben. Fast alle"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Floss     ? "Sanft gelandet. Noch mal!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Strandgut ? "Fiete hat seine Sachen wieder"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Tauchen   ? "In der Truhe liegt die Linse!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Spiegel   ? "Der Weg zum Leuchtturm ist frei"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Feuer     ? "Das Leuchtfeuer brennt wieder!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Schiff    ? "Land in Sicht! Alle von Bord"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Sandburg  ? "Alle Krebskinder sind trocken"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Flucht    ? "Puh! Die Lava bleibt liegen und kühlt ab"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Loren     ? "Alle gelandet. Die Mäuse jubeln!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Huetchen  ? "Fips hat verloren, und zwar mit Anstand"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Kegeln    ? "Alle Neune! Und noch ein paar mehr"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Sphinx    ? "„Ja! Jetzt fällt mir alles wieder ein!“"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Sumo ? "Alle nass! Und alle lachen."
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Zugabe ? "So klingt Lichtental"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Dorfnot ? "Alle Häuser stehen noch. Fast gerade"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Pst ? "Zugedeckt, mit Teddy: Er schläft tief und fest"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Gluehkinder ? "Alle im Bett. Und Onkel Schirm ist wach!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Buddeln ? "Unten! Und die Taschen voller Edelsteine."
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Zaehne ? "Die Tuba ist frei, und alles blitzt!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Laterne ? "Alle Geister erwischt!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Froschmaul ? "Alle satt! Burp."
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Teppich   ? "Weich gelandet, mitten in der Oase!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Eimer     ? "Drei Mäuse sagen Danke. Und Piep!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Frost     ? "Die Geister schlafen, der Hang ist kalt"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Feuerwerk ? "Das hat man im ganzen Land gesehen!"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Drachenflug ? "Mit ihm fliegt man bis vors Schloss"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Zugleich  ? "Mit Freunden geht sogar ein Tor auf"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Ponyjagd     ? "Der Ritter humpelt in seinen Saal"
                         : w.plan.kampf[std::max(0, int(e.wert))].spiel == SA::Armbrust  ? "Die Mauer hält!"
                                                                                       : "Der Staub fliegt davon");
                bannerOben = false;
                bannerZeit = 130;
                for (int i = 0; i < 3; i++)
                    plus(FA::Ring, e.pos, .07f, 7.f + i * 5, 34 + i * 10.f, {255, 244, 190, 255});
                for (int i = 0; i < 40; i++) {
                    float a = i * 2.4f, l = 1.2f + sqrtf(float(i)) * 1.5f;
                    plus(i % 3 ? FA::Staub : FA::Stern, e.pos + V2{sinf(a) * l, cosf(a) * l * .6f}, .4f,
                         i % 3 ? 1.1f : .5f, 50 + zf() * 20, i % 3 ? Color{214, 188, 250, 255} : WHITE,
                         {sinf(a) * .07f, .05f + zf() * .04f, cosf(a) * .05f});
                }
                break;
            }
            case EA::Truhe:
                plus(FA::Funke, e.pos, .8f, 4.2f, 22, {255, 232, 130, 255});
                plus(FA::Ring, e.pos, .07f, 2.4f, 26, {255, 224, 110, 255});
                ringsum(FA::Stern, e.pos, 1.f, 12, .5f, 46, WHITE, .08f, .1f);
                break;
            case EA::Stueck: {
                int i = int(e.wert);
                worte.push_back({e.nach.x > 0 ? "Ein Herz mehr!" : "Stern voll!", e.pos, 0, SPF[i]});
                plus(FA::Funke, e.pos, .9f, 3.f, 16, SPF[i]);
                plus(FA::Ring, e.pos, .07f, 1.7f, 24, SPF[i]);
                ringsum(FA::Stern, e.pos, .8f, 7, .45f, 34, WHITE, .06f, .08f);
                break;
            }
            case EA::Klang:
                melden("Ein Notenblatt fürs Dorf!", {255, 232, 130, 255}, 260);
                plus(FA::Funke, e.pos, .8f, 5.f, 30, {150, 220, 255, 255});
                for (int i = 0; i < 3; i++)
                    plus(FA::Ring, e.pos, .07f, 2.f + i * 1.4f, 30 + i * 10.f, {150, 220, 255, 255});
                ringsum(FA::Stern, e.pos, 1.f, 14, .5f, 60, WHITE, .09f, .11f);
                break;
            case EA::Saft:
                kreisZeit = 40, kreisOrt = e.pos, kreisR = e.wert, kreisFarbe = {255, 130, 150, 235};
                plus(FA::Funke, e.pos, .7f, 4.f, 22, {255, 130, 150, 255});
                ringsum(FA::Funke, e.pos, .5f, 16, .5f, 34, {255, 160, 170, 255}, e.wert * .03f, .06f);
                break;
            case EA::Keks:
                kreisZeit = 40, kreisOrt = e.pos, kreisR = e.wert, kreisFarbe = {255, 214, 90, 235};
                plus(FA::Funke, e.pos, .7f, 4.f, 22, {255, 224, 120, 255});
                ringsum(FA::Stern, e.pos, .6f, 14, .5f, 40, WHITE, e.wert * .03f, .07f);
                melden("Alle Sterne voll!", {255, 232, 150, 255}, 120);
                break;
            case EA::Laterne:
                plus(FA::Funke, e.pos + V2{.5f, 0}, 1.7f, e.wert > 0 ? 6.5f : 3.4f, 20, {255, 230, 150, 255});
                plus(FA::Ring, e.pos, .07f, e.wert > 0 ? e.wert : 2.2f, 26, {255, 224, 130, 255});
                ringsum(FA::Funke, e.pos + V2{.5f, 0}, 1.7f, e.wert > 0 ? 16 : 8, .4f, 36, {255, 214, 110, 255}, .08f,
                        .05f);
                if (e.wert > 0) worte.push_back({"Hell!", e.pos, 0, {255, 236, 150, 255}});
                break;
            case EA::AlleHell:
                snprintf(banner, 64, "Alle Laternen an!");
                snprintf(banner2, sizeof banner2, "%s", w.spiel.art != SA::Wuermchen ? "Jetzt kommt keiner mehr aus der Erde"
                                            : w.spiel.runde < 2       ? "Aber was braust denn da heran?"
                                                                      : "So schön hell war es im Wald noch nie");
                bannerOben = false;
                bannerZeit = 120;
                break;
            case EA::Wind:
                if (w.spiel.art == SA::Wuermchen)
                    snprintf(banner, 64, "Pffft!"), snprintf(banner2, sizeof banner2, "Alle Laternen aus! Gleich noch einmal!"),
                        bannerZeit = 130, bannerOben = true;
                else
                    melden("Pffft! Der Staubwind pustet die Laternen aus", {214, 188, 250, 255}, 150);
                for (int i = 0; i < 34; i++)
                    plus(FA::Staub, e.pos + V2{-12.f + zf() * 16, zf() * 14 - 7}, .5f + zf() * 1.6f, .7f + zf() * .7f,
                         46 + zf() * 24, {206, 176, 246, 255}, {.3f + zf() * .14f, .004f, 0}, zf() * 360);
                break;
            case EA::Platte:
                plus(FA::Ring, e.pos, .2f, 1.7f, 22, {255, 230, 130, 255});
                plus(FA::Funke, e.pos, .3f, 2.8f, 16, {255, 236, 150, 255});
                break;
            case EA::Tor:
                wackel = std::max(wackel, .5f);
                melden("Super zusammen!", {170, 255, 180, 255}, 170);
                for (int i = 0; i < 9; i++)
                    plus(FA::Staub, e.pos + V2{zf() - .5f, i * .7f - 2.8f}, .3f, 1.3f, 40, {255, 250, 232, 255},
                         {0, .012f, 0}, zf() * 360);
                break;
            case EA::WiederDa:
                if (const int i = std::clamp(int(e.wert), 0, 3); true) {
                    daSeit[i] = w.takt;
                    plus(FA::Ring, e.pos, .3f, 2.f, 20, SPF[i]), ringsum(FA::Stern, e.pos, .9f, 9, .45f, 28, WHITE, .06f, .07f);
                }
                break;
            case EA::Geholt:
                if (const int i = std::clamp(int(e.wert), 0, 3); true) daSeit[i] = w.takt;
                ringsum(FA::Stern, e.pos, .8f, 8, .5f, 30, WHITE, .05f, .09f);
                ringsum(FA::Stern, e.nach, .8f, 12, .55f, 40, WHITE, .09f, .07f);
                plus(FA::Ring, e.nach, .07f, 2.2f, 26, SPF[int(e.wert)]);
                break;
            case EA::Zusammen:
                melden(w.karren.da ? "Bleibt beim Karren!" : "Bleibt zusammen!", {255, 232, 150, 255}, 110);
                break;
            case EA::Treffer:
                plus(FA::Funke, e.pos, .9f, 1.5f, 7, farbe(e.el));
                for (int i = 0; i < 6; i++) {
                    float a = zf() * 6.28f;
                    plus(FA::Funke, e.pos, .9f, .36f, 16, {255, 244, 190, 255},
                         {sinf(a) * .11f, .05f + zf() * .06f, cosf(a) * .11f});
                }
                break;
            case EA::Wucht:
                wackel = std::max(wackel, .3f);
                plus(FA::Ring, e.pos, .07f, 1.5f, 16, {255, 244, 200, 230});
                for (int i = 0; i < 7; i++) {
                    float a = i * .9f + zf() * .4f;
                    plus(FA::Staub, e.pos + V2{sinf(a) * .4f, cosf(a) * .4f}, .15f, .7f + zf() * .4f, 22 + zf() * 8,
                         {255, 250, 232, 255}, {sinf(a) * .06f, .012f, cosf(a) * .06f}, zf() * 360);
                }
                break;
            case EA::Wirbel:
                wackel = std::max(wackel, .2f);
                plus(FA::Ring, e.pos, .06f, e.wert * 1.05f, 18, {255, 220, 130, 220});
                for (int i = 0; i < 4; i++) {
                    float a = zf() * 6.28f;
                    plus(FA::Staub, e.pos + V2{sinf(a) * e.wert * .7f, cosf(a) * e.wert * .7f}, .15f, .6f + zf() * .3f,
                         20, {255, 250, 232, 255}, {cosf(a) * .05f, .01f, -sinf(a) * .05f}, zf() * 360);
                }
                break;
            case EA::Bereit:
                bereitZeit[int(e.wert)] = 150;
                plus(FA::Ring, e.pos, .07f, 1.9f, 26, {255, 224, 110, 255});
                for (int i = 0; i < 8; i++) {
                    float a = i * .785f;
                    plus(FA::Stern, e.pos, 1.f, .42f, 32, WHITE, {sinf(a) * .08f, .05f, cosf(a) * .08f});
                }
                break;
            case EA::Leer:
                leerZeit[int(e.wert)] = 24;
                plus(FA::Leer, e.pos, 2.f, .6f, 26, WHITE, {0, .012f, 0});
                break;
            case EA::GoldKugel:
                if (static int letzte = -9999;
                    w.takt < letzte || w.takt - letzte > 60 * 60)  // höchstens einmal je Minute
                    letzte = w.takt, melden("Eine goldene Kugel! Schlagt sie zurück!", {255, 226, 120, 255}, 170);
                break;
            case EA::GoldZurueck:
                plus(FA::Funke, e.pos, .9f, 2.6f, 11, WHITE),
                    plus(FA::Ring, e.pos, .8f, 1.9f, 18, {255, 226, 120, 255});
                ringsum(FA::Stern, e.pos, .9f, 6, .32f, 26, WHITE, .08f, .08f);
                wackel = std::max(wackel, .35f);
                if (worte.size() < 5) worte.push_back({"Zurück!", e.pos, 0, {255, 226, 120, 255}});
                break;
            case EA::Haken:
                ringsum(FA::Staub, e.pos, .2f, 6, .5f, 20, {214, 200, 236, 255}, .07f, .03f);
                if (worte.size() < 5 && zf() < .6f) worte.push_back({"Bäääh!", e.pos, 0, {255, 170, 130, 255}});
                break;
            case EA::Block:
            case EA::PerfekterBlock:
                for (int i = 0; i < (e.art == EA::Block ? 4 : 10); i++) {
                    float a = zf() * 6.28f;
                    plus(FA::Funke, e.pos, .9f, .4f, 18, {170, 220, 255, 255}, {sinf(a) * .1f, .08f, cosf(a) * .1f});
                }
                if (e.art == EA::PerfekterBlock) plus(FA::Ring, e.pos, .7f, 1.5f, 16, {190, 230, 255, 255});
                break;
            case EA::SchildPlatzt:
                wackel = std::max(wackel, .7f);
                for (int i = 0; i < 18; i++) {
                    const float a = float(i) * .349f;
                    plus(i % 3 ? FA::Funke : FA::Staub, e.pos, .8f, i % 3 ? .5f : .8f, 26, i % 2 ? Color{170, 220, 255, 255} : Color{255, 235, 170, 255}, {sinf(a) * .17f, .06f, cosf(a) * .17f});
                }
                plus(FA::Ring, e.pos, .08f, e.wert * 1.05f, 20, {150, 215, 255, 255});
                plus(FA::Ring, e.pos, .7f, e.wert * .8f, 15, WHITE);
                break;
            case EA::SchildHeil:
                plus(FA::Ring, e.pos, .8f, 1.3f, 18, {190, 230, 255, 255});
                for (int i = 0; i < 6; i++) plus(FA::Funke, e.pos, .9f, .35f, 20, {190, 230, 255, 255}, {sinf(float(i) * 1.05f) * .05f, .07f, cosf(float(i) * 1.05f) * .05f});
                break;
            case EA::SerieVoll:
                plus(FA::Ring, e.pos, .8f, 1.2f, 16, {255, 214, 90, 255});
                break;
            case EA::Schmerz:
                wackel = std::max(wackel, e.wert >= 4 ? .8f : .5f);
                plus(FA::Staub, e.pos, .7f, 1.1f, 18, {255, 190, 180, 255});
                plus(FA::Ring, e.pos, .9f, 1.2f + .15f * std::min(e.wert, 6.f), 18, {255, 90, 70, 255});
                if (const V2 d = e.nach - e.pos; laenge(d) > .4f)  // ein roter Schweif zeigt, woher der Treffer kam
                    for (int i = 0; i < 6; i++) plus(FA::Funke, e.pos + norm(d) * (std::min(laenge(d), 3.2f) * float(i + 1) / 6), .9f, .75f - .07f * float(i), 34 - 3 * i, {255, 96, 70, 255});
                break;
            case EA::Heilung:
                plus(FA::Funke, e.pos, 1.4f, .5f, 36, {130, 255, 150, 255}, {0, .03f, 0});
                break;
            case EA::Blase:
                melden(std::string(wer(w, int(e.wert))) + " steckt in einer Blase!", SPF[int(e.wert)], 130);
                ringsum(FA::Funke, e.pos, 1.f, 10, .5f, 24, {190, 230, 255, 255}, .06f, .05f);
                break;
            case EA::Befreit: {  // Blase platzt: weißer Blitz, Tropfen, Druckwelle
                plus(FA::Funke, e.pos, 1.f, 4.6f, 14, WHITE);
                plus(FA::Ring, e.pos, .9f, 2.2f, 16, {190, 232, 255, 255});
                plus(FA::Ring, e.pos, .07f, 2.9f, 24, {190, 232, 255, 255});
                plus(FA::Ring, e.pos, .07f, 1.8f, 34, SPF[int(e.wert)]);
                ringsum(FA::Funke, e.pos, 1.2f, 18, .55f, 34, {170, 224, 255, 255}, .15f, .1f);
                ringsum(FA::Stern, e.pos, 1.f, 10, .5f, 44, WHITE, .08f, .07f);
                worte.push_back({"Wieder da!", e.pos, 0, SPF[int(e.wert)]});
                if (e.nach.x >= 0) {
                    std::string a = wer(w, int(e.nach.x));
                    melden(a + " hat " + wer(w, int(e.wert)) + " befreit!", {170, 255, 180, 255}, 150);
                }
                break;
            }
            case EA::Teleport:
                plus(FA::Staub, e.pos, .8f, 1.7f, 22, {150, 190, 255, 255});
                break;
            case EA::KugelDa:
            case EA::Kraft:
            case EA::KraftBald:
            case EA::KraftAus:
            case EA::Stampf:
            case EA::Erdbeben:
            case EA::Platt:
            case EA::Fliegt:
            case EA::BergTreffer:
            case EA::BergPlatt:
            case EA::RieseDa:
            case EA::RiesePlumpst:
                kraftEffekt(w, e);
                break;
            case EA::Entsteht:
                plus(FA::Staub, e.pos, .2f, 1.6f, 34, {170, 140, 210, 255});
                break;
            case EA::NeuDa: neuVorstellen(w); break;
            case EA::Welle:
                if (w.parade.z != PZ::Aus) break;  // die Parade hat ihre eigene Überschrift
                if (w.spiel.art != SA::Keins) {
                    const bool tennis = w.spiel.art == SA::Tennis, fahrt = w.spiel.art == SA::Talfahrt,
                               ritt = w.spiel.art == SA::Ritt, krake = w.spiel.art == SA::Krake,
                               busch = w.spiel.art == SA::Busch, bruecke = w.spiel.art == SA::Bruecke,
                               schl = w.spiel.art == SA::Schlitten, licht = w.spiel.art == SA::Licht,
                               rollt = w.spiel.art == SA::Rollen, wege = w.spiel.art == SA::Schlacht,
                               singt = w.spiel.art == SA::Glocken, kickt = w.spiel.art == SA::Fussball, wurm = w.spiel.art == SA::Wuermchen, dreht = w.spiel.art == SA::Scheibe, stein_ = w.spiel.art == SA::Kugel,
                               lichter = w.spiel.art == SA::Kristalle, orgelt = w.spiel.art == SA::Orgel, baut = w.spiel.art == SA::Hof, spannt = w.spiel.art == SA::Armbrust;
                    if (w.haltepunkt || std::any_of(w.ereignisse.begin(), w.ereignisse.end(),
                                                    [](auto& q) { return q.art == EA::Neustart; }))
                        break;  // „Noch einmal!“ steht schon da
                    const bool stein = w.spiel.art == SA::Katapult;
                    snprintf(banner, 64,
                             w.spiel.art == SA::Geschwader ? "Das Staubgeschwader!"
                             : w.spiel.art == SA::Jux      ? (w.jux.art == JU_KRUEGE ? "Krüge zerdeppern!" : w.jux.art == JU_TORTEN ? "Tortenschlacht!" : "Hüpfburg!")
                             : w.spiel.art == SA::Suppe    ? "Suppe kochen!"
                             : w.spiel.art == SA::Teller   ? "Teller fangen!"
                             : w.spiel.art == SA::Ponyjagd    ? "Ponyjagd!"
                             : w.spiel.art == SA::Planken  ? "Plankenhüpfen!"
                             : w.spiel.art == SA::Floss    ? "Floßfahrt!"
                             : w.spiel.art == SA::Strandgut ? "Strandgut bergen!"
                             : w.spiel.art == SA::Tauchen  ? "Schatztauchen!"
                             : w.spiel.art == SA::Spiegel  ? "Spiegel drehen!"
                             : w.spiel.art == SA::Feuer    ? "Leuchtfeuer!"
                             : w.spiel.art == SA::Schiff   ? "Schiffsfahrt!"
                             : w.spiel.art == SA::Sandburg ? "Sandburg!"
                             : w.spiel.art == SA::Flucht   ? "Lauf!"
                             : w.spiel.art == SA::Loren    ? "Lorenfahrt!"
                             : w.spiel.art == SA::Teppich  ? "Fliegender Teppich!"
                             : w.spiel.art == SA::Huetchen ? "Das Hütchenspiel!"
                             : w.spiel.art == SA::Kegeln   ? "Mumienkegeln!"
                             : w.spiel.art == SA::Sphinx   ? "Das Rätsel der Sphinx!"
                             : w.spiel.art == SA::Zugabe ? "Die Zugabe!"
                             : w.spiel.art == SA::Dorfnot ? "Dorf in Not!"
                             : w.spiel.art == SA::Pst ? "Pst!"
                             : w.spiel.art == SA::Gluehkinder ? "Glühkinder!"
                             : w.spiel.art == SA::Buddeln ? "Buddelschacht!"
                             : w.spiel.art == SA::Zaehne ? "Zähneputzen!"
                             : w.spiel.art == SA::Sumo ? "Blattsumo!"
                             : w.spiel.art == SA::Laterne ? "Laterne im Nebel!"
                             : w.spiel.art == SA::Froschmaul ? "Froschmaul!"
                             : w.spiel.art == SA::Eimer    ? "Eimerkette!"
                             : w.spiel.art == SA::Frost    ? "Kalte Füße!"
                             : w.spiel.art == SA::Feuerwerk ? "Feuerwerk!"
                             : w.spiel.art == SA::Drachenflug ? "Der Drachenflug!"
                             : w.spiel.art == SA::Zugleich ? "Alles auf einmal!"
                             : w.spiel.art == SA::Garten   ? "Nachts im Heckengarten!"
                             : w.spiel.art == SA::Loecher  ? "Kobolde im Loch!"
                             : w.spiel.art == SA::Mauer    ? "Mauerball!"
                             : spannt    ? "Die Riesenarmbrust!"
                             : baut    ? "Unser Hof!"
                             : lichter ? "Vier Lichter!"
                             : orgelt  ? "Die Riesenorgel!"
                             : stein_  ? "Die Steinkugel!"
                             : dreht   ? "Die Drehscheibe!"
                             : wurm    ? "Glühwürmchen!"
                             : kickt   ? "Fußball!"
                             : singt   ? "Das Glockenspiel!"
                             : wege    ? "Zwei Wege!"
                             : rollt   ? "Die große Kugel!"
                             : licht   ? "Trag das Licht!"
                             : schl    ? "Schlittenfahrt!"
                             : bruecke ? "Die Brückenbauer!"
                             : busch   ? "Das wandernde Gebüsch!"
                             : krake   ? "Blubb! Ein Moorkrake!"
                             : ritt    ? "Schleimritt!"
                             : fahrt   ? "Hilfe! Ohne Bremse!"
                             : tennis  ? "Apfel-Tennis!"
                             : stein   ? "Die Rammwagen kommen!"
                                       : "Schleimbillard!");
                    snprintf(banner2, sizeof banner2,
                             w.spiel.art == SA::Geschwader ? (w.spielerzahl() > 1 ? "Schießt sie ab, bevor sie an der Mauer sind!" : "Schieß sie ab, bevor sie an der Mauer sind!")
                             : w.spiel.art == SA::Jux ? (w.jux.art == JU_KRUEGE ? "Reiner Spaß: Haut alles kaputt!" : w.jux.art == JU_TORTEN ? "Reiner Spaß: Allen eine ins Gesicht!" : "Reiner Spaß: Hüpft und lasst Ballons platzen!")
                             : w.spiel.art == SA::Suppe ? "Mit Y holen, mit A in den Kessel werfen!"
                             : w.spiel.art == SA::Teller ? (w.spielerzahl() > 1 ? "Stellt euch in die Ringe, dann ab zum Stapel!" : "Stell dich in die Ringe, dann ab zum Stapel!")
                             : w.spiel.art == SA::Ponyjagd ? (w.spielerzahl() > 1 ? "Er flieht! Möhren machen die Ponys schnell" : "Er flieht! Möhren machen dein Pony schnell")
                             : w.spiel.art == SA::Planken ? "Mit B von Planke zu Planke. Alle müssen hinüber!"
                             : w.spiel.art == SA::Strandgut ? "Bringt alles zu Fietes Karren, bevor die Welle es holt!"
                             : w.spiel.art == SA::Tauchen ? "Achtet auf die Luft. Blasen geben neue!"
                             : w.spiel.art == SA::Spiegel ? "Schickt das Licht zum Kristall!"
                             : w.spiel.art == SA::Feuer  ? "Leuchtet den Booten den Weg nach Hause!"
                             : w.spiel.art == SA::Schiff ? "Steuerrad, Kanonen, Lecks: Jeder packt an!"
                             : w.spiel.art == SA::Sandburg ? "Die Flut kommt! Baut einen Wall um das Nest"
                             : w.spiel.art == SA::Flucht ? (w.spielerzahl() > 1 ? "Rennt nach rechts, die Lava kommt!" : "Renn nach rechts, die Lava kommt!")
                             : w.spiel.art == SA::Loren ? "Weicht aus und sammelt Edelsteine fürs Tor!"
                             : w.spiel.art == SA::Teppich ? (w.spielerzahl() > 1 ? "Gebt mit B Schwung, jeder an seinem Platz!" : "Gib mit B Schwung und weich den Felsen aus!")
                             : w.spiel.art == SA::Huetchen ? (w.spielerzahl() > 1 ? "Merkt euch, wo eure Dattel steckt!" : "Merk dir, wo deine Dattel steckt!")
                             : w.spiel.art == SA::Kegeln ? (w.spielerzahl() > 1 ? "Kegelt sie um, bevor sie bei euch sind!" : "Kegle sie um, bevor sie bei dir sind!")
                             : w.spiel.art == SA::Sphinx ? (w.spielerzahl() > 1 ? "Einer schaut auf die Tafel, die anderen drehen!" : "Merk dir die Zeichen und stell sie ein!")
                             : w.spiel.art == SA::Zugabe ? (w.spielerzahl() > 1 ? "Jeder hat seine Stimme. Schließt sich dein Ring: A" : "Schließt sich dein Ring: A")
                             : w.spiel.art == SA::Dorfnot ? "Lauft dorthin, wo es hochgeht!"
                             : w.spiel.art == SA::Pst ? "Schnarcht er, lauft. Ist er still, steht!"
                             : w.spiel.art == SA::Gluehkinder ? (w.spielerzahl() > 1 ? "Fangt sie auf, damit sie ins Bett hüpfen!" : "Fang sie auf, damit sie ins Bett hüpfen!")
                             : w.spiel.art == SA::Buddeln ? (w.spielerzahl() > 1 ? "Sammelt Edelsteine, dann bricht die Platte!" : "Sammle Edelsteine, dann bricht die Platte!")
                             : w.spiel.art == SA::Zaehne ? (w.spielerzahl() > 1 ? "Schrubbt jeden Zahn mit Y!" : "Schrubb jeden Zahn mit Y!")
                             : w.spiel.art == SA::Sumo ? (w.spielerzahl() > 1 ? "Schubst die Kröten ins Wasser!" : "Schubs die Kröten ins Wasser!")
                             : w.spiel.art == SA::Laterne ? (w.spielerzahl() > 1 ? "Einer leuchtet, die anderen hauen!" : "Nur im Licht kannst du sie treffen!")
                             : w.spiel.art == SA::Froschmaul ? (w.spielerzahl() > 1 ? "Schnappt euch die Fliegen!" : "Schnapp dir die Fliegen!")
                             : w.spiel.art == SA::Eimer ? "Wasser macht Lava zu Stein: Baut eine Brücke!"
                             : w.spiel.art == SA::Frost ? "Mit Eisschuhen über die Lava, alles kühlt ab!"
                             : w.spiel.art == SA::Feuerwerk ? (w.spielerzahl() > 1 ? "Fangt die Funken, bevor sie die Häuser treffen!" : "Fang die Funken, bevor sie die Häuser treffen!")
                             : w.spiel.art == SA::Drachenflug ? (w.spielerzahl() > 1 ? "Klopft ihm die Staubflusen vom Rücken!" : "Klopf ihm die Staubflusen vom Rücken!")
                             : w.spiel.art == SA::Zugleich ? "Jeder Freund braucht etwas anderes!"
                             : w.spiel.art == SA::Floss ? "Es fährt dahin, wohin der Stick zeigt!"
                             : w.spiel.art == SA::Garten ? (w.spielerzahl() > 1 ? "Holt alle Glühnoten, aber Achtung, Geister!" : "Hol alle Glühnoten, aber Achtung, Geister!")
                             : w.spiel.art == SA::Loecher ? (w.spielerzahl() > 1 ? "Haut drauf, sobald einer herausschaut!" : "Hau drauf, sobald einer herausschaut!")
                             : w.spiel.art == SA::Mauer ? (w.spielerzahl() > 1 ? "Schlagt die Kugel, bis die Mauer weg ist!" : "Schlag die Kugel, bis die Mauer weg ist!")
                             : spannt ? "Haltet die Staubbande von der Mauer fern!"
                             : baut ? (w.spielerzahl() > 1 ? "Stellt Türme auf und beschützt die Torte!" : "Stell Türme auf und beschütze die Torte!")
                             : lichter ? (w.spielerzahl() > 1 ? "Merkt euch, wie sie leuchten. Dann haut sie an!" : "Merk dir, wie sie leuchten. Dann hau sie an!")
                             : orgelt ? "Jede Taste pustet eine Bahn frei. Der Schritt ist der Ton!"
                             : stein_ ? "Bleibt oben! Und springt über alles, was in ihr steckt"
                             : dreht ? (w.spielerzahl() > 1 ? "Stellt euch alle zugleich in die Lichter!" : "Bleib im Licht, auch wenn der Boden sich dreht!")
                             : wurm  ? "Fangt sie ein und füllt damit die Laternen!"
                             : kickt ? "Drei Tore, dann lassen euch die Knochlinge durch!"
                             : singt ? "Spielt die Glocke frei! Auf die Platten, und dann A"
                             : wege  ? (w.spielerzahl() > 1 ? "Werft euch gegenseitig die Tore auf! A: Schneeball"
                                                            : "Der Oberwicht macht dir alles nach! A: Schneeball")
                             : rollt ? "Lauft dagegen und schiebt sie durch die Mauern"
                             : licht ? (w.spielerzahl() > 1 ? "Einer trägt Funkel, die anderen stellen sich in den Wind"
                                                            : "Hände um Funkel oder hinter einen Eisfels, wenn es weht")
                             : schl  ? "Stick lenkt, B hüpft, R halten: schneller!"
                             : bruecke ? "Holt Steine (Y) und legt sie in den Bach, bevor die Flut kommt"
                             : busch   ? "Alle zusammen schieben. Schaut die Eule: stillhalten!"
                             : krake   ? "Zieht an seinem Arm (Y), dann schnell Pfeffer ins Maul!"
                             : ritt    ? "Stick: hüpfen. A halten: großer Satz auf müde Kobolde!"
                             : fahrt   ? "Lenkt zusammen: Stick hoch und runter. Vor Stämmen hüpfen!"
                             : tennis  ? "Schlagt die Äpfel zurück, kurz bevor sie landen"
                             : stein   ? "Holt Steine, ladet die Katapulte und zielt gut!"
                                       : "Schubst die kugelrunden Schleime in die Teiche");
                    bannerZeit = 230, bannerOben = true;
                    break;
                }
                if (std::any_of(w.ereignisse.begin(), w.ereignisse.end(),
                                [](auto& q) { return q.art == EA::Neustart; }))
                    break;  // „Noch einmal!" erklärt, was passiert ist, und bleibt stehen
                if (w.arenaDa()) snprintf(banner, 64, "Welle %d", w.arenaWelle()), bannerZeit = 110, banner2[0] = 0, bannerOben = false;
                else if (w.level && e.wert < 2) {
                    bannerZeit = 110, banner2[0] = 0, bannerOben = false;
                    snprintf(banner, 64,
                             w.dunkel()                            ? "Zündet die Laternen an!"
                             : w.fahnenZahl()                      ? "Holt die Fahnen!"
                             : w.amTor()                           ? "Haltet das Tor!"
                             : w.wellen()[0][int(Art::Kobold)] > 2 ? (w.kampf ? "Noch mehr Kobolde!" : "Kobolde!")
                             : w.wellen()[0][int(Art::Schleim)] ? (w.kampf ? "Noch mehr Schleime!" : "Blubb! Schleime!")
                             : !w.wellen()[0][int(Art::Knochling)] ? "Vorsicht, da kommt jemand!"
                             : w.kampf                          ? "Vorsicht, Knochlinge!"
                                                                : "Da klappert etwas!");
                }
                if (w.arenaDa()) staubWeg[std::clamp(w.kampf, 0, SCHLEIER - 1)] = true;  // zum Turnier wird aufgeräumt
                arenaWelleBanner(w);
                neuVorstellen(w);
                break;
            case EA::Sieg:
                snprintf(banner, 64, w.frist() ? "Die Zeit ist um!" : "Geschafft!");
                bannerZeit = 600, banner2[0] = 0;
                break;
            case EA::Neustart:
                if (w.verloren) {
                    snprintf(banner, 64, w.plan.arena ? "Das war knapp!" : "Von vorn!");
                    bannerOben = false;
                    snprintf(banner2, sizeof banner2,
                             w.plan.arena                   ? "Alle Versuche sind verbraucht"
                             : w.plan.wolke                 ? "Alle Federn sind weg"
                             : torNeu()                     ? "Das Tor ist zerbrochen"
                             : w.spiel.art == SA::Talfahrt  ? "Der Karren ist umgekippt"
                             : w.spiel.art == SA::Schlitten ? "Die Schneekugel hat alle verschluckt"
                             : w.spiel.art == SA::Busch     ? "Der Busch ist ganz kahl"
                             : w.spiel.art == SA::Kugel     ? "Alle sind zu oft heruntergepurzelt"
                             : w.spiel.art == SA::Hof       ? "Die Torte ist aufgegessen"
                             : w.spiel.art == SA::Armbrust  ? "Alle Steine sind weg"
                             : w.spiel.art == SA::Orgel     ? "Alle Notenblätter sind weg"
                             : w.spiel.art == SA::Kristalle ? "Dreimal verspielt"
                             : w.spiel.art == SA::Garten && w.spielerzahl() == 1 ? "Die Geister haben dich zu oft erwischt"
                             : w.spiel.art == SA::Licht     ? "Funkel ist ausgegangen"
                             : w.spiel.art == SA::Schlacht  ? "Alle waren Schneemänner"
                             : rollWeg()                    ? "Die Kugel ist geschmolzen"
                             : w.spiel.art == SA::Bruecke   ? "Die Flut hat die Steine mitgenommen"
                                                            : "Alle steckten in Blasen");
                    bannerZeit = 400;
                    break;
                }
                snprintf(banner, 64, "Noch einmal!");
                bannerOben = false;
                bannerZeit = 150;
                snprintf(banner2, sizeof banner2,
                         w.plan.arena                   ? (w.leben ? TextFormat("Danach habt ihr noch %d %s", w.leben, w.leben == 1 ? "Versuch" : "Versuche") : "Das ist euer letzter Versuch!")
                         : torNeu()                     ? "Das Tor ist zerbrochen. Jetzt hält es mehr aus!"
                         : w.spiel.art == SA::Talfahrt  ? "Der Karren ist umgekippt. Gleich weiter!"
                         : w.spiel.art == SA::Schlitten ? "Die Kugel war schneller. Diesmal klappt es!"
                         : w.spiel.art == SA::Busch     ? "Der Busch war kahl. Hier ist ein neuer!"
                         : w.spiel.art == SA::Schlacht  ? "Lauter Schneemänner! Diesmal klappt es!"
                         : rollWeg()                    ? "Hier ist eine neue Kugel. Diesmal klappt es!"
                         : w.spiel.art == SA::Kugel     ? "Die Kugel rollt zurück. Diesmal klappt es!"
                         : w.spiel.art == SA::Hof       ? "Hier ist eine neue Torte. Diesmal klappt es!"
                         : w.spiel.art == SA::Armbrust  ? "Hier sind neue Steine. Diesmal klappt es!"
                         : w.spiel.art == SA::Orgel     ? "Hier sind neue Noten. Diesmal klappt es!"
                         : w.spiel.art == SA::Licht     ? "Funkel hat neue Funken. Diesmal klappt es!"
                         : w.spiel.art == SA::Bruecke   ? "Die Flut war schneller. Diesmal klappt es!"
                         : w.spiel.art == SA::Krake     ? "Der Krake taucht wieder auf. Diesmal klappt es!"
                         : w.spiel.art == SA::Ritt      ? "Zurück auf die Schleime. Diesmal klappt es!"
                         : w.spiel.art != SA::Keins     ? "Weiter geht's an derselben Stelle"
                         : !bossDa(w)                   ? w.arenaDa() ? "Alle steckten in Blasen, die Welle beginnt neu" : "Alle steckten in Blasen. Gleich weiter!"
                         : w.haltepunkt                 ? "Der halbe Staub ist schon ab. Weiter geht's!"
                                                        : "Alle steckten in Blasen, der Kampf beginnt neu");
                break;
            default:
                if (!wgEreignis(w, e) && !sdEreignis(w, e) && !wertEreignis(w, e) && !schlEreignis(w, e) && !lichtEreignis(w, e) && !rollenEreignis(w, e) && !schlachtEreignis(w, e) &&
                    !rucksackEreignis(w, e) && !kfEreignis(w, e) && !bruchEreignis(w, e) && !lastEreignis(w, e) && !fallenEreignis(w, e) && !glockenEreignis(w, e) && !fussEreignis(w, e) && !wuEreignis(w, e) && !dsEreignis(w, e) && !gwEreignis(w, e) && !kuEreignis(w, e) && !loEreignis(w, e) && !mbEreignis(w, e) && !gaEreignis(w, e) && !skEreignis(w, e) && !krEreignis(w, e) && !ogEreignis(w, e) && !hofEreignis(w, e) && !abEreignis(w, e) && !yetiEreignis(w, e) && !pjEreignis(w, e) && !ritterEreignis(w, e) && !leuchterEreignis(w, e) && !klEreignis(w, e) && !arenaEreignis(w, e) && !ansturmEreignis(w, e) && !juEreignis(w, e) && !schneeEreignis(w, e) && !krakeEreignis(w, e) &&
                    !buschEreignis(w, e) && !brueckeEreignis(w, e) && !tauEreignis(w, e) && !rittEreignis(w, e) &&
                    !fahrtEreignis(w, e) && !katapultEreignis(w, e) && !ballEreignis(w, e) && !schleimEreignis(w, e) &&
                    !lohnEreignis(w, e) && !riesenEreignis(w, e) && !waldEreignis(w, e) && !bandeEreignis(w, e) && !strandEreignis(w, e) && !tiefeEreignis(w, e) && !turmEreignis(w, e) && !sfEreignis(w, e) && !golemEreignis(w, e) && !sandburgEreignis(w, e) && !esEreignis(w, e) && !glEreignis(w, e) && !nbEreignis(w, e) && !hsEreignis(w, e) && !gmEreignis(w, e) && !pgEreignis(w, e) && !qkEreignis(w, e) && !hlEreignis(w, e) && !moEreignis(w, e) && !wsEreignis(w, e) && !edelEreignis(w, e) && !fassEreignis(w, e) && !zielEreignis(w, e))
                    bossEreignis(w, e);
                break;
        }
}
// Flugbahn eines Wurfs, f von 0 bis 1. Vorschau und Flug nutzen dieselbe Kurve.
static Vector3 bogen(V2 a, V2 b, float f, bool klein) {
    float weit = laenge(b - a), hoch = klein ? .9f : 1.3f + weit * .22f;
    V2 p = a + (b - a) * f;
    return {p.x, (klein ? .2f : 1.2f) * (1 - f) + .15f * f + 4 * hoch * f * (1 - f), p.z};
}
#include "kleid.h"
void viewTakt(const Welt& w) {
    antwortTakt(w), kleidTakt(w);
    for (auto& e : eff) {
        e.t++;
        if (e.a == FA::Kette) continue;
        e.p = Vector3Add(e.p, e.v);
        if (e.a == FA::Funke || e.a == FA::Stern) {
            e.v.x *= .93f;
            e.v.z *= .93f;
            e.v.y -= e.a == FA::Funke ? .005f : .001f;
        } else if (e.a == FA::Staub)
            e.v = Vector3Scale(e.v, .94f);
    }
    eff.erase(std::remove_if(eff.begin(), eff.end(), [](auto& e) { return e.t >= e.dauer; }), eff.end());
    takteSeit++;
    wackel *= .88f;
    if (w.level) {  // nach dem letzten Kampf wird es langsam hell
        float z = w.plan.nacht * (w.kampfZahl >= int(w.plan.kampf.size()) ? .45f : 1);
        dunkel += std::clamp(z - dunkel, -.003f, .003f);
        if (tiNacht > 0) dunkel = std::max(dunkel, .84f * tiNacht);
        if (w.plan.glut && fwNacht > 0) dunkel = std::max(dunkel, .86f * fwNacht);
        if (niDunkel > 0) dunkel = std::max(dunkel, niDunkel);
    }
    if (kreisZeit > 0) kreisZeit--;
    for (int i = 0; i < SCHLEIER; i++)
        if (w.nurPlatz > i) front[i] = 60;  // Minispiel aus dem Menü: Was vorher kommt, ist schon geschafft
        else if (staubWeg[i]) front[i] = std::min(60.f, front[i] + .24f);
    if (w.level && w.takt % 6 == 0)  // lila Flocken in der Luft, wo noch Staub liegt
        for (int i = w.kampfZahl; i < std::min(SCHLEIER, int(w.plan.kampf.size())); i++) {
            if (w.plan.kampf[i].spiel >= SA::Talfahrt) continue;
            V2 m = w.plan.kampf[i].f.mitte(), p = kMitte + V2{(zf() - .5f) * 26, (zf() - .5f) * 16};
            if (laenge(p - m) < laenge(w.plan.kampf[i].f.halb()) * 1.1f)
                plus(FA::Funke, p, 1.f + zf() * 2, .26f, 80, {206, 170, 255, 255}, {.012f, .012f, 0});
        }
    for (auto& d : w.dinge)  // die Klangkiste summt: Noten steigen auf, je näher, desto mehr
        if (d.art == DA::Klangkiste && !d.fertig) {
            float nah = 1e9f;
            for (auto& p : w.sp)
                if (p.aktiv) nah = std::min(nah, laenge(p.pos - d.pos));
            if (nah < 17 && w.takt % (nah < 8 ? 26 : 48) == 0) noten.push_back({d.pos + V2{zf() - .5f, 0}, 0});
        }
    for (auto& n : noten) n.t++;
    noten.erase(std::remove_if(noten.begin(), noten.end(), [](auto& n) { return n.t > 130; }), noten.end());
    if (bannerZeit > 0) bannerZeit--;
    if (herzHuepft > 0) herzHuepft--;
    if (meldungZeit > 0 && bannerZeit <= 0) {  // wartet, bis das Banner weg ist
        meldungZeit--, meldungAlt++;
        if (!meldungDanach.t.empty() && (meldungZeit <= 0 || meldungAlt >= lesezeit(meldung))) {
            const auto q = std::exchange(meldungDanach, {});
            meldungZeit = 0, melden(q.t, q.f, q.zeit);
        }
    }
    for (auto& t : worte) t.zeit++;
    worte.erase(std::remove_if(worte.begin(), worte.end(), [](auto& t) { return t.zeit > 60; }), worte.end());
    kfTakt(w), wgTakt(w), sdTakt(w);
    for (int i = 0; i < 4; i++) {
        if (lichtZeit[i] > 0) lichtZeit[i]--;
        if (bereitZeit[i] > 0) bereitZeit[i]--;
        if (leerZeit[i] > 0) leerZeit[i]--;
        if (wechselZeit[i] > 0) wechselZeit[i]--;
        if (ringZeit[i] > 0) ringZeit[i]--;
        if (w.sp[i].aktiv && w.sp[i].vorher.kreuz >= 0 && w.sp[i].vorher.kreuz % 2 == 0 && w.sp[i].gelernt && !w.wahlZeit) {
            if (w.waffeFrei(i)) ringZeit[i] = std::max(ringZeit[i], 44);
            else if (w.level && w.spiel.art == SA::Keins && w.sp[i].z == SZ::Frei && w.sp[i].waffen > 1 && !w.sp[i].getauscht && !(w.plan.arena && w.kampf >= 0) && std::none_of(worte.begin(), worte.end(), [&](auto& q) { return q.t == WECHSEL_WO; })) worte.push_back({WECHSEL_WO, w.sp[i].pos, 0, SPF[i]});
        }
        if (w.sp[i].aktiv && w.sp[i].z == SZ::Rolle && !w.sp[i].graebt && !w.sp[i].kraftlauf && w.sp[i].t % 5 == 2)
            plus(FA::Staub, w.sp[i].pos, .15f, .5f + zf() * .2f, 18, {255, 250, 232, 255}, {0, .008f, 0}, zf() * 360);
        auto& p = w.sp[i];
        if (!p.aktiv || w.wahlZeit) continue;
        if (p.rennt && (w.takt + i) % 7 == 0)
            plus(FA::Staub, p.pos - p.blick * .3f, .12f + skDeck(w, i), .4f, 16, {255, 250, 232, 255}, {0, .008f, 0}, zf() * 360);
        if (p.ladung > 8 && w.takt % 3 == 0) {  // Funken strömen zum Helden
            float a = zf() * 6.28f, r = 1.3f;
            Color c = p.held == Held::Magier ? farbe(elementVon(p)) : Color{255, 226, 130, 255};
            plus(FA::Funke, p.pos + V2{sinf(a) * r, cosf(a) * r}, .3f + zf(), .34f, 14, c,
                 {-sinf(a) * .1f, .06f, -cosf(a) * .1f});
        }
    }
    for (auto& k : knalls) k.t += k.t < 99;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].laeuft) schritt[i] += .5f;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        if (g.eis <= 0)
            schritt[4 + i] += (g.frost > 0 ? .2f : .45f) * w.w.stufe[int(w.stufe)].tempo * (w.zeitlupe() ? .25f : 1.f);
        if (g.lebt && g.brand > 0 && (w.takt + i) % 5 == 0)
            plus(FA::Funke, g.pos + V2{zf() * .6f - .3f, zf() * .4f - .1f}, .5f + zf() * .7f, .6f, 22,
                 zf() < .5f ? Color{255, 120, 40, 255} : Color{255, 200, 80, 255}, {0, .035f, 0});
    }
    for (auto& z : w.zo)
        if (z.lebt && (z.art == ZA::Feuer || z.art == ZA::Frost) && w.takt % 2 == 0) {
            float a = zf() * 6.28f, r = z.r * sqrtf(zf());
            bool f = z.art == ZA::Feuer;
            plus(FA::Funke, z.pos + V2{sinf(a) * r, cosf(a) * r}, f ? .2f : 1.4f, f ? .8f : .3f, f ? 26 : 34,
                 !f           ? Color{220, 245, 255, 255}
                 : zf() < .5f ? Color{255, 110, 40, 255}
                              : Color{255, 196, 80, 255},
                 {0, f ? .04f : -.02f, 0});
        }
    for (auto& f : w.wu)  // Lunte der fliegenden Bombe
        if (f.lebt && !f.netz && !f.stinkt && w.takt % 2 == 0) {
            auto q = bogen(f.von, f.nach, float(f.t) / f.dauer, f.klein);
            plus(FA::Funke, {q.x, q.z}, q.y + .3f, .3f, 12, {255, 200, 90, 255});
        }
    for (auto& g : w.gs)  // Funken hinter Elementgeschossen
        if (g.lebt && g.el != El::Kein && g.el != El::Bombe && w.takt % 3 == 0)
            plus(FA::Funke, g.pos + V2{zf() * .2f - .1f, zf() * .2f - .1f}, .85f, .34f, 16, farbe(g.el), {0, .01f, 0});
    bossEffekte(w);
    zielTaktBild(w), zielFunken(w), fassTaktBild(w);
    kraftSpur(w);
    ballSpur(w);
    katapultSpur(w);
    fahrtSpur(w), schlSpur(w), schneeSpur(w), lichtTakt(w), rollenTakt(w), schlachtTakt(w), glockenTakt(w), fussTakt(w), wuTakt(w), dsTakt(w), gwTakt(w), kuTakt(w), teTakt(w), loTakt(w), mbTakt(w), gaTakt(w), skTakt(w), ogTakt(w), hofTakt(w), abTakt(w),
        lohnTakt(w), yetiTaktBild(w), bruchTaktBild(w), nutzenTakt(w), arenaTaktBild(w), ansturmTakt(w), juTaktBild(w), pjTakt(w), ritterTaktBild(w), leuchterTaktBild(w), strandTakt(w), tiefeTakt(w), turmTakt(w), sfTakt(w), golemTaktBild(w), esTakt(w), glTakt(w), wsTakt(w), moTakt(w), nbTakt(w), hsTakt(w), qkTakt(w), hlTakt(w), gmTakt(w);
    rucksackTaktBild(w);
    rittSpur(w);
    krakeSpur(w);
    riesenEffekte(w);
    riesenTakt(w);
    bossTaktBild(w);
    schleimTakt(w);
    viewKamera(w, false);
}

// ---------- Zeichnen ----------
struct Auftrag {
    Figur* f;
    Bild* b;
    float ort[4];
    float skal;
    float ton[4];
    int kleid;
    float form[4] = {1, 1, 1, 0};  // Streckung je Achse
    int wer = 0;                   // Spielernummer ab 1: bekommt einen Umriss
    bool luft = false;             // Trugbild: wirft keinen Schatten
    int gold = 0;                  // goldene Teile, je eines ein Bit
    int held = 0;                  // Spielernummer ab 1, auch ohne Umriss
    float durch = 0;               // so durchscheinend: ein anderer Spieler steht dahinter
};
static std::vector<Auftrag> auf;
std::vector<TextSpur>* viewTextSpur = nullptr;
int viewOhne = 0;
bool viewMessung = false, viewNurAnzeige = false;
static int spurStumm = 0;  // der ganze Satz steht schon in der Spur
static void pose(Figur& f, Bild& b, int anim, float bild, bool schleife, float blendTempo = .2f) {
    auto& a = f.a[anim];
    if (b.anim != anim) {
        if (b.anim >= 0) {
            memcpy(b.alt, b.jetzt, sizeof b.alt);
            b.blende = 0;
        } else
            b.blende = 1;
        b.anim = anim;
    }
    if (!viewMessung) b.blende = std::min(1.f, b.blende + blendTempo * std::max(1, takteSeit));
    bild = schleife ? fmodf(bild, float(a.n - 1)) : std::clamp(bild, 0.f, float(a.n - 1));
    int i = int(bild), j = std::min(i + 1, a.n - 1);
    float r = bild - i;
    int n = f.knochen * 12;
    const float *p = &a.m[i * n], *q = &a.m[j * n];
    float s = b.blende * b.blende * (3 - 2 * b.blende);
    for (int k = 0; k < n; k++) {
        float v = p[k] + (q[k] - p[k]) * r;
        b.jetzt[k] = s < 1 ? b.alt[k] + (v - b.alt[k]) * s : v;
    }
}
// Zeitkurven: welches Animationsbild zu welchem Tick. Das Schlagbild liegt genau auf dem Treffer-Tick.
struct Punkt {
    float t, bild;
};
static float kurve(const Punkt* k, int n, float t) {
    if (t <= k[0].t) return k[0].bild;
    for (int i = 1; i < n; i++)
        if (t <= k[i].t) return k[i - 1].bild + (k[i].bild - k[i - 1].bild) * (t - k[i - 1].t) / (k[i].t - k[i - 1].t);
    return k[n - 1].bild;
}
static const char* HIEB[3] = {"1H_Melee_Attack_Slice_Diagonal", "1H_Melee_Attack_Slice_Horizontal",
                              "1H_Melee_Attack_Chop"};
// Hammer: Überkopfschlag und Schwung im Wechsel. Speer: gerader Stich.
static float hammerBild(int k, float t) {
    static const Punkt P[2][6] = {{{0, 3}, {13, 14.5f}, {18, 19.4f}, {21, 20.6f}, {34, 25}, {46, 38}},
                                  {{0, 1}, {13, 7.2f}, {18, 9.4f}, {21, 11}, {34, 14}, {46, 25}}};
    return kurve(P[k], 6, t);
}
static float stichBild(float t) {
    static const Punkt P[6] = {{0, 2}, {6, 7.4f}, {9, 9.8f}, {12, 11}, {17, 15}, {25, 36}};
    return kurve(P, 6, t);
}
static float hiebBild(int k, float t) {
    static const Punkt P[3][6] = {{{0, 3}, {6, 7.6f}, {9, 10}, {11, 12}, {16, 14}, {24, 22}},
                                  {{0, 1}, {6, 3.6f}, {9, 6.4f}, {11, 8.4f}, {16, 10}, {24, 21}},
                                  {{0, 6}, {6, 11.4f}, {9, 13.8f}, {11, 15}, {18, 16}, {24, 23}}};
    return kurve(P[k], 6, t);
}
// t zählt ab dem Treffer, davor negativ
static float gegnerHieb(float t, float dauer) {
    const Punkt P[5] = {{-dauer, 0}, {-dauer * .35f, 10}, {-5, 11.2f}, {0, 13.8f}, {22, 23}};
    return kurve(P, 5, t);
}
static float trommelBild(float t) {
    static const Punkt P[5] = {{0, 5}, {3, 9}, {float(WIRK_FERN), 14}, {11, 16}, {24, 26}};
    return kurve(P, 5, t);
}
static float setzBild(float t) {
    static const Punkt P[4] = {{0, 10}, {float(SETZ_WIRK), 19.4f}, {12, 21}, {float(SETZ_ENDE), 28}};
    return kurve(P, 4, t);
}
static float fernBild(float t) {
    static const Punkt P[4] = {{0, 1}, {7, 5}, {float(WIRK_FERN), 8}, {24, 20}};
    return kurve(P, 4, t);
}
static float wirbelBild(float t) { return fmodf((t - WIRBEL_AB) * 16.f / 18.f + 32, 16.f); }  // 18 Ticks je Umdrehung

struct Band {  // Schwertspur: Klingenlage je Zeitschritt, letzter Punkt = jetzt
    Vector3 a[24], b[24];
    int n = 0;
    Color f{};
};
static std::vector<Band> baender;
template <class F>
static void spur(const Figur& f, int anim, V2 pos, V2 blick, float skal, float von, float bis, float deck, Color c,
                 F bildZu) {
    if (f.hand < 0 || bis - von < .4f || deck <= 0) return;
    Band g;
    g.f = c;
    g.f.a = (unsigned char)(c.a * std::min(1.f, deck));
    float w = atan2f(blick.x, blick.z), s = sinf(w), k = cosf(w);
    g.n = std::min(24, int((bis - von) / .4f) + 2);
    auto& an = f.a[anim];
    for (int i = 0; i < g.n; i++) {
        float bild = std::clamp(bildZu(von + (bis - von) * i / (g.n - 1)), 0.f, float(an.n - 1));
        int u = int(bild);
        float r = bild - u;
        // Catmull-Rom über vier Animationsbilder, sonst wird die Spur eckig
        const float gew[4] = {.5f * r * (r * (2 - r) - 1), .5f * (r * r * (3 * r - 5) + 2),
                              .5f * r * (r * (4 - 3 * r) + 1), .5f * r * r * (r - 1)};
        auto punktZu = [&](Vector3 p) {
            float e[3] = {};
            for (int q = 0; q < 4; q++) {
                const float* y = &an.m[(std::clamp(u + q - 1, 0, an.n - 1) * f.knochen + f.hand) * 12];
                for (int z = 0; z < 3; z++)
                    e[z] += gew[q] * (y[z * 4] * p.x + y[z * 4 + 1] * p.y + y[z * 4 + 2] * p.z + y[z * 4 + 3]);
            }
            return Vector3{(k * e[0] + s * e[2]) * skal + pos.x, e[1] * skal, (-s * e[0] + k * e[2]) * skal + pos.z};
        };
        g.a[i] = punktZu(f.k0);
        g.b[i] = punktZu(f.k1);
    }
    baender.push_back(g);
}
static Auftrag& ein(Figur& f, Bild& b, V2 p, float y, V2 blick, float skal, Color ton, float ts, int kleid = 0) {
    auf.push_back({&f,
                   &b,
                   {p.x, y, p.z, atan2f(blick.x, blick.z)},
                   skal,
                   {ton.r / 255.f, ton.g / 255.f, ton.b / 255.f, ts},
                   std::clamp(kleid, 0, KOSTUEME)});
    return auf.back();
}
static const float NULLORT[4] = {0, 0, 0, 0};
// Die Grafik rundet den Anteil ab: Bei zwei Proben je Punkt wäre „45 Prozent" gar nichts. Eine Probe bleibt deshalb immer, bis das Ding wirklich fort ist
static float deckung(float durch) {
    if (durch < .02f) return 1;
    const int k = std::clamp(int(lroundf((1 - durch) * float(probenJe))), durch > .96f ? 0 : 1, probenJe);
    return k >= probenJe ? 1.f : (float(k) + .25f) / float(probenJe);
}
static void figuren(unsigned p, const Orte& o, bool licht, int welche = 0) {  // 1: alle außer den Spielern, 2: nur sie
    rlEnableShader(p);
    for (auto& a : auf) {
        if ((welche && (welche == 2) != (a.wer > 0)) || (!licht && a.luft)) continue;
        if (licht) {
            rlActiveTextureSlot(0);
            rlEnableTexture((a.kleid && a.f->kleid[a.kleid - 1].id ? a.f->kleid[a.kleid - 1] : a.f->bild).id);
            rlSetUniform(o.ton, a.ton, RL_SHADER_UNIFORM_VEC4, 1);
            const float gold[4] = {float(a.gold & 1), float(a.gold >> 1 & 1), float(a.gold >> 2 & 1), float(a.gold >> 3 & 1)};
            rlSetUniform(uGold, gold, RL_SHADER_UNIFORM_VEC4, 1);
            const float ohne[2] = {-9, -9};
            rlSetUniform(uGoldW, a.gold >> 4 & 1 ? a.f->waffe : ohne, RL_SHADER_UNIFORM_VEC2, 1);
        }
        rlSetUniform(o.ort, a.ort, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(o.skal, &a.skal, RL_SHADER_UNIFORM_FLOAT, 1);
        rlSetUniform(o.form, a.form, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(o.kn, a.b->jetzt, RL_SHADER_UNIFORM_VEC4, a.f->knochen * 3);
        if (welche == 2 && rProben.id)
            kernDeckung(deckung(a.durch));
        else if (welche == 2)
            rlSetUniform(o.durch, &a.durch, RL_SHADER_UNIFORM_FLOAT, 1);
        rlEnableVertexArray(a.f->vao);
        rlDrawVertexArrayElements(0, a.f->indizes, 0);
        viewDreiecke += a.f->indizes / 3;
        viewAufrufe++;
        // eigene Teile des Kostüms. Ganz hinten stehen die, die es nur ohne Kostüm gibt (Klappers Mütze)
        if (int von = a.f->grenze[a.kleid ? a.kleid - 1 : KOSTUEME], n = (a.kleid ? int(a.f->grenze[a.kleid]) : a.f->alle) - von; n > 0) {
            rlDrawVertexArrayElements(von, n, 0);
            viewDreiecke += n / 3, viewAufrufe++;
        }
    }
    if (welche == 2 && rProben.id) kernDeckung(1);
    if (welche == 2) rlSetUniform(o.durch, NULLORT, RL_SHADER_UNIFORM_FLOAT, 1);
    rlDisableVertexArray();
}
// Pimms Hut ist groß: Wer vor der Figur eines anderen Spielers steht, wird durchscheinend. Freunde ohne Spieler stärker, sie sucht ja niemand
constexpr float VOR_FREUND = .75f, VOR_SPIELER = .5f;
static float heldDurch[MAX_SPIELER] = {};
static void heldenDurch(const Welt& w) {
    auto& durch = heldDurch;
    float soll[MAX_SPIELER] = {};
    for (auto& a : auf)
        for (auto& q : auf) {
            if (!a.wer || !q.wer || a.wer == q.wer || w.sp[size_t(q.wer - 1)].computer) continue;
            const float vor = a.ort[2] - q.ort[2], quer = fabsf(a.ort[0] - q.ort[0]);
            if (vor > .12f && vor < 1.9f && quer < (vor < 1.3f ? .85f : .6f)) soll[a.wer - 1] = w.sp[size_t(a.wer - 1)].computer ? VOR_FREUND : VOR_SPIELER;
        }
    static int vorhin = 0;
    const float f = w.takt < vorhin || w.takt > vorhin + 12 ? 1 : .2f;  // weich, außer zwischen den Bildern ist viel Zeit vergangen
    vorhin = w.takt;
    for (int i = 0; i < MAX_SPIELER; i++) durch[i] += (soll[i] - durch[i]) * f;
    for (auto& a : auf)
        if (a.wer) a.durch = durch[a.wer - 1] > .04f ? durch[a.wer - 1] : 0;
}
// Damit niemand seine Figur aus den Augen verliert: Rand in Spielerfarbe, hinter Gegnern und Mauern eine Fläche in dieser Farbe.
// Muss nach allem anderen und vor den Helden selbst gezeichnet werden
static unsigned pRand;
static int uRand, uRandDurch;
static Orte oRand;
static void umrisse(const Matrix& vp) {
    rlEnableShader(pRand);
    rlSetUniformMatrix(oRand.vp, vp);
    rlDisableDepthMask();
    for (auto& a : auf) {
        if (!a.wer) continue;
        const Color f = SPF[a.wer - 1];
        const float ton[4] = {f.r / 255.f * .85f + .15f, f.g / 255.f * .85f + .15f, f.b / 255.f * .85f + .15f, 1};
        rlSetUniform(oRand.ton, ton, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(oRand.ort, a.ort, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(oRand.skal, &a.skal, RL_SHADER_UNIFORM_FLOAT, 1);
        rlSetUniform(oRand.form, a.form, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(oRand.kn, a.b->jetzt, RL_SHADER_UNIFORM_VEC4, a.f->knochen * 3);
        rlEnableVertexArray(a.f->vao);
        for (int k = 0; k < 5; k++) {  // erst die Fläche, dann viermal leicht versetzt der Rand
            const float dick = !k ? 0 : bLevel && bPlan.burg ? 3.8f : 2.4f, durch = rProben.id ? 0 : a.durch;
            const float rand[2] = {(k & 1 ? dick : -dick) / 640, (k & 2 ? dick : -dick) / 360};
            rlSetUniform(uRand, rand, RL_SHADER_UNIFORM_VEC2, 1), rlSetUniform(uRandDurch, &durch, RL_SHADER_UNIFORM_FLOAT, 1);
            if (rProben.id) kernDeckung(a.durch > 0 ? deckung(a.durch) : k ? 1.f : .9f);  // durch die Lücken scheint der Held dahinter
            if (k)
                rlEnableDepthTest();
            else
                rlDisableDepthTest();
            rlDrawVertexArrayElements(0, a.f->indizes, 0);
            viewDreiecke += a.f->indizes / 3, viewAufrufe++;
        }
    }
    rlDisableVertexArray();
    rlEnableDepthTest(), rlEnableDepthMask();
}
static void fest(const Fest& f) {
    rlActiveTextureSlot(0);
    rlEnableTexture(f.bild.id);
    rlEnableVertexArray(f.vao);
    rlDrawVertexArray(0, f.n);
    rlDisableVertexArray();
    viewDreiecke += f.n / 3;
    viewAufrufe++;
}
struct Lage {  // ein Ding mit eigener Lage
    int was;
    float ort[4], skal, kipp;
    float ton[4];
    float form[4] = {1, 1, 1, 0};  // Streckung je Achse, Neigung zur Seite
    float durch = 0;               // so durchscheinend, damit man Helden dahinter sieht
    bool luft = false;             // Trugbild: wirft keinen Schatten
};
static std::vector<Lage> lagen;
static float versunken = 0;  // so tief steckt der Gegner im Treibsand, der gerade gemalt wird
static Lage& stelle(int was, V2 p, float y, float dreh, float skal, float kipp = 0, Color ton = WHITE, float ts = 0) {
    lagen.push_back({was, {p.x, y - versunken, p.z, dreh}, skal, kipp, {ton.r / 255.f, ton.g / 255.f, ton.b / 255.f, ts}});
    return lagen.back();
}
static const float GERADE[4] = {1, 1, 1, 0};
static void lage(const Orte& o, const float* ort, float skal, float kipp, const float* form = GERADE) {
    rlSetUniform(o.form, form, RL_SHADER_UNIFORM_VEC4, 1);
    rlSetUniform(o.ort, ort, RL_SHADER_UNIFORM_VEC4, 1);
    rlSetUniform(o.skal, &skal, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(o.kipp, &kipp, RL_SHADER_UNIFORM_FLOAT, 1);
}
// Kulisse unter Staub: Schild, Tor und Spieluhr. Alles, womit man etwas tut, bleibt klar zu erkennen.
static bool verstaubt(int was) { return was == T_SCHILD || was == T_TOR || was == T_UHR; }
static void dinge(const Orte& o, bool licht, int staub = -1) {
    for (auto& l : lagen) {
        if (staub >= 0 && verstaubt(l.was) != (staub == 1)) continue;
        if (!licht && l.luft) continue;
        if (licht) rlSetUniform(o.ton, l.ton, RL_SHADER_UNIFORM_VEC4, 1);
        if (licht && rProben.id)
            kernDeckung(deckung(l.durch));
        else if (licht)
            rlSetUniform(o.durch, &l.durch, RL_SHADER_UNIFORM_FLOAT, 1);
        lage(o, l.ort, l.skal, l.kipp, l.form);
        fest(ding[l.was]);
    }
    if (licht) rlSetUniform(o.ton, NULLORT, RL_SHADER_UNIFORM_VEC4, 1);
    if (licht && rProben.id) kernDeckung(1);
    if (licht) rlSetUniform(o.durch, NULLORT, RL_SHADER_UNIFORM_FLOAT, 1);
    lage(o, NULLORT, 1, 0);
}
// Liegt eine Kachel der Kulisse ganz außerhalb des Bildes?
static bool draussen(const Block& k, const Matrix& m) {
    int l = 0, r = 0, u = 0, o = 0, h = 0;
    for (int i = 0; i < 8; i++) {
        float x = i & 1 ? k.b.x : k.a.x, y = i & 2 ? 5.4f : 0, z = i & 4 ? k.b.z : k.a.z;
        float X = m.m0 * x + m.m4 * y + m.m8 * z + m.m12, Y = m.m1 * x + m.m5 * y + m.m9 * z + m.m13,
              W = m.m3 * x + m.m7 * y + m.m11 * z + m.m15;
        l += X<-W, r += X> W, u += Y<-W, o += Y> W, h += W < 0;
    }
    return l == 8 || r == 8 || u == 8 || o == 8 || h == 8;
}
static bool kulissenWeg = false;
static bool bodenWeg = false;  // beim Drachenflug gibt es unten nur Wolken  // auf See: ringsum nur Wasser, auch keine Schatten von Palmen
static void kulissen(const Matrix& vp) {
    for (auto& k : kulisse)
        if (!draussen(k, vp)) fest(k.f);
}
static void rahmen(unsigned f, int g) {
    rlEnableFramebuffer(f);
    rlViewport(0, 0, g, g);
}
// Alle Lampen zusammen auf einer kleinen Karte von oben: Ein Blick darauf ersetzt je Bildpunkt die Rechnung mit jeder Lampe.
// Die Grafik malt sie selbst, jede Lampe als weichen Fleck. Hochladen vom Prozessor kostete auf der Konsole über 1 ms
constexpr int LK = 128;         // so viele Punkte je Seite
constexpr float LK_METER = 64;  // so viel Land zeigt sie, rund um den Blickpunkt
constexpr float LK_VOLL = 2;    // so stark ist eine Lampe höchstens
static RenderTexture2D rLichter;
static Texture2D tKegel;
static float lkOrt[3] = {0, 0, 1 / LK_METER};
static void lichtStart() {
    std::vector<float> k(64 * 64);
    for (int i = 0; i < 64 * 64; i++) {
        const float d = std::max(0.f, 1 - hypotf(i % 64 - 31.5f, i / 64 - 31.5f) / 31.5f);
        k[size_t(i)] = d * d * LK_VOLL;
    }
    tKegel = LoadTextureFromImage({k.data(), 64, 64, 1, PIXELFORMAT_UNCOMPRESSED_R32});
    SetTextureFilter(tKegel, TEXTURE_FILTER_BILINEAR), SetTextureWrap(tKegel, TEXTURE_WRAP_CLAMP);
    rLichter = LoadRenderTexture(LK, LK);
    rlUnloadTexture(rLichter.texture.id);  // Werte über 1 und feine Stufen: halbe Kommazahlen statt 8 Bit
    rLichter.texture.format = PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    rLichter.texture.id = rlLoadTexture(nullptr, LK, LK, rLichter.texture.format, 1);
    rlFramebufferAttach(rLichter.id, rLichter.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    SetTextureFilter(rLichter.texture, TEXTURE_FILTER_BILINEAR), SetTextureWrap(rLichter.texture, TEXTURE_WRAP_CLAMP);
}
static void lichtkarte() {
    static bool leer = false;
    const float K = LK_METER / LK;
    const int n = dunkel > 0 ? lampenZahl : 0;
    if (!n && leer) return;
    leer = !n;
    lkOrt[0] = roundf(kam.target.x / K) * K - LK_METER / 2, lkOrt[1] = roundf(kam.target.z / K) * K - LK_METER / 2;
    BeginTextureMode(rLichter);
    ClearBackground({0, 0, 0, 0});
    BeginBlendMode(BLEND_ADD_COLORS);
    BeginScissorMode(1, 1, LK - 2, LK - 2);  // der Rand bleibt dunkel, er gilt für alles weiter draußen
    for (int i = 0; i < n; i++) {
        const float *l = lampen[i], r = l[2] / K, x = (l[0] - lkOrt[0]) / K, z = LK - (l[1] - lkOrt[1]) / K;
        const unsigned char h = (unsigned char)(std::clamp(l[3] / LK_VOLL, 0.f, 1.f) * 255 + .5f);
        DrawTexturePro(tKegel, {0, 0, 64, 64}, {x - r, z - r, 2 * r, 2 * r}, {}, 0, {h, h, h, h});
    }
    EndScissorMode();
    EndBlendMode();
    EndTextureMode();
}
static void licht(unsigned p, const Orte& o, const Matrix& vp, bool sch) {
    rlEnableShader(p);
    int a = 0, b = 1, m = sch;
    float t[4] = {0, 0, 0, 0};
    rlSetUniformMatrix(o.vp, vp);
    rlSetUniformMatrix(o.lvp, mLicht);
    rlSetUniform(o.auge, &kam.position, RL_SHADER_UNIFORM_VEC3, 1);
    rlSetUniform(o.ton, t, RL_SHADER_UNIFORM_VEC4, 1);
    rlSetUniform(o.ms, &m, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(o.bild, &a, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(o.sch, &b, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(o.dunkel, &dunkel, RL_SHADER_UNIFORM_FLOAT, 1);
    const int vier = 4;
    rlSetUniform(o.lichter, &vier, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(o.lampe, lkOrt, RL_SHADER_UNIFORM_VEC3, 1);
}

static void titelLaden();
bool viewMisst = false;
void (*viewSpur)(const char*) = [](const char*) {};
void viewStart(const std::string& d) {
    ordner = d;
    // Kreise und Rahmen: reines Weiß statt eines Feldes aus der Schrift, sonst greifen geglättete Kanten daneben (feine Pünktchen)
    SetShapesTexture({rlGetTextureIdDefault(), 1, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8}, {0, 0, 1, 1});
    const char* n[10] = {"ritter",   "magier",        "schuetze",     "knochling", "krieger",
                        "zauberer", "ritter_hammer", "ritter_speer", "schnitzer", "klapper"};
    for (int i = 0; i < 10; i++) fig[i] = ladeFigur(n[i]);
    for (int i : {0, 6, 7}) fig[i].waffe[0] = float(fig[i].hand);
    fig[1].waffe[0] = fig[2].waffe[0] = 11, fig[8].waffe[0] = 12, fig[8].waffe[1] = 7;  // Stab, Bogen, zwei Trommelstöcke. Klapper wirft seinen Kopf
    tStaub = LoadTexture((d + "staub.png").c_str());
    tZeichen = LoadTexture((d + "zeichen.png").c_str());
    tSymbol = LoadTexture((d + "symbole.png").c_str());
    viewSpur("Figuren und Bilder"), titelLaden(), viewSpur("Schriftzug");
    GenTextureMipmaps(&tSymbol);
    SetTextureFilter(tSymbol, TEXTURE_FILTER_TRILINEAR);
    SetTextureFilter(tStaub, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(tZeichen, TEXTURE_FILTER_BILINEAR);
    int cp[128 + 16 + 64], c = 0;
    for (int i = 32; i < 127; i++) cp[c++] = i;
    for (int i = 0xC0; i < 0x100; i++) cp[c++] = i;  // Umlaute, dazu Buchstaben aus anderen Sprachen für Kontonamen
    for (int i : {0x2013, 0x201E, 0x201C, 0x2026}) cp[c++] = i;
    schrift = LoadFontEx((d + "schrift.ttf").c_str(), 84, cp, c);
    schriftGross = LoadFontEx((d + "schrift.ttf").c_str(), 240, std::array{'1' + 0, '2' + 0, '3' + 0, '4' + 0, '5' + 0, 'L' + 0, 'o' + 0, 's' + 0, '!' + 0}.data(), 9);  // Countdown
    SetTextureFilter(schriftGross.texture, TEXTURE_FILTER_BILINEAR);
    GenTextureMipmaps(&schrift.texture);  // groß genug für Full HD, verkleinert für kleine Texte
    SetTextureFilter(schrift.texture, TEXTURE_FILTER_TRILINEAR);
    viewSpur("Schrift");
    pFig = rlLoadShaderProgram(V_FIG, F_FIGUR);
    uGold = rlGetLocationUniform(pFig, "gold"), uGoldW = rlGetLocationUniform(pFig, "goldw");
    pFest = rlLoadShaderProgram(V_FEST, F_LICHT);
    viewSpur("Farbprogramme 1"), pBoden = rlLoadShaderProgram(V_FEST, F_BODEN), viewSpur("Farbprogramm Boden"), pBurg = rlLoadShaderProgram(V_FEST, F_BURG), viewSpur("Farbprogramm Burg"), pPyr = rlLoadShaderProgram(V_FEST, pyramidenProgramm().c_str()), viewSpur("Farbprogramm Pyramide"), pStrand = rlLoadShaderProgram(V_FEST, F_MEER), viewSpur("Farbprogramm Strand"), pWueste = rlLoadShaderProgram(V_FEST, strandProgramm(true).c_str()), viewSpur("Farbprogramm Wüste"), pMoor = rlLoadShaderProgram(V_FEST, moorProgramm().c_str()), viewSpur("Farbprogramm Höhle"), pHoehle = rlLoadShaderProgram(V_FEST, hoehlenProgramm().c_str()), pHimmel = rlLoadShaderProgram(V_FEST, himmelProgramm().c_str()), viewSpur("Farbprogramm Himmel"), viewSpur("Farbprogramm Moor"), pGlut = rlLoadShaderProgram(V_FEST, F_GLUT), viewSpur("Farbprogramm Strand");
    pFigS = rlLoadShaderProgram(V_FIG, F_LEER);
    pRand = rlLoadShaderProgram(V_FIG, F_RAND);
    oRand = orte(pRand), uRand = rlGetLocationUniform(pRand, "rand"), uRandDurch = rlGetLocationUniform(pRand, "durch");
    pFestS = rlLoadShaderProgram(V_FEST, F_LEER);
    oFig = orte(pFig);
    oFest = orte(pFest);
    oBoden = orte(pBoden);
    oBurg = orte(pBurg), oPyr = orte(pPyr);
    for (int i = 0; i < 2; i++) uWeg[i] = rlGetLocationUniform(i ? pBurg : pBoden, "weg"), uKarte[i] = rlGetLocationUniform(i ? pBurg : pBoden, "karte");
    uBurg = rlGetLocationUniform(pBurg, "burg"), uPyr[0] = rlGetLocationUniform(pPyr, "weg"), uPyr[1] = rlGetLocationUniform(pPyr, "karte"), uPyr[2] = rlGetLocationUniform(pPyr, "burg");
    oStrand = orte(pStrand), oGlut = orte(pGlut), oWueste = orte(pWueste), oMoor = orte(pMoor), oHoehle = orte(pHoehle), oHimmel = orte(pHimmel);
    for (int i = 0; i < 6; i++) {
        const unsigned q = i == 5 ? pHimmel : i == 4 ? pHoehle : i == 3 ? pMoor : i == 2 ? pWueste : i ? pGlut : pStrand;
        uKarte[2 + i] = rlGetLocationUniform(q, "karte"), uFlut[i] = rlGetLocationUniform(q, "flut"), uZeit[i] = rlGetLocationUniform(q, "zeit");
    }
    oFigS = orte(pFigS);
    oFestS = orte(pFestS);
    sWeich = LoadShaderFromMemory(nullptr, F_WEICH);
    sEnde = LoadShaderFromMemory(nullptr, F_ENDE);
    uDir = GetShaderLocation(sWeich, "dir");
    uWeich = GetShaderLocation(sEnde, "weich");
    uStark = GetShaderLocation(sEnde, "staerke");
    uNacht = GetShaderLocation(sEnde, "nacht");
    uGrau = GetShaderLocation(sEnde, "grau");
    viewSpur("Farbprogramme 2"), ladeDinge(), viewSpur("Dinge"), viewBuehne(nullptr), viewSpur("Buehne");
    lichtStart(), viewSpur("Lichtkarte");
    fbS = tiefenBild(tS);
    fbF = tiefenBild(tF);
    rA = LoadRenderTexture(640, 360);
    rB = LoadRenderTexture(640, 360);
    for (auto* r : {&rA, &rB}) {
        SetTextureFilter(r->texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(r->texture, TEXTURE_WRAP_CLAMP);
    }
}
// Schatten der Kulisse: einmal vorbereitet, neu nur, wenn die Kamera ein Stück weitergewandert ist
static bool schattenKulisse(V2 m) {
    V2 c{roundf(m.x / 4) * 4, roundf(m.z / 4) * 4};
    static bool warWeg = false;
    if (c.x == bLicht.x && c.z == bLicht.z && warWeg == kulissenWeg) return false;
    bLicht = c, warWeg = kulissenWeg;
    Vector3 C{c.x, 0, c.z}, L{-.3939f, .8053f, .4431f};
    mLicht = MatrixMultiply(MatrixLookAt(Vector3Add(C, Vector3Scale(L, 40)), C, {0, 0, -1}),
                            MatrixOrtho(-23, 23, -19, 19, 5, 75));
    rahmen(fbF, 2048);
    rlEnableDepthTest();
    rlClearScreenBuffers();
    rlEnableShader(pFestS);
    rlSetUniformMatrix(oFestS.vp, mLicht);
    lage(oFestS, NULLORT, 1, 0);
    if (!kulissenWeg) kulissen(mLicht);
    rlDisableShader();
    rlDisableFramebuffer();
    rlDisableDepthTest();
    return true;
}
// Auf die Schattenkarte der Kulisse kommen jedes Bild die Schatten der Figuren und Dinge. Vorher muss weg, was im Bild davor
// dort lag und nun nicht mehr. Die ganze Karte zu kopieren kostet auf der Konsole 3 ms, darum nur die Stellen, an denen etwas war.
struct Fleck {
    int x0, y0, x1, y1;
};
static std::vector<Fleck> flecken;
static void fleck(const float* ort, float hoch, float r) {
    const Vector3 q = Vector3Transform({ort[0], ort[1] + hoch, ort[2]}, mLicht);
    const float x = (q.x * .5f + .5f) * 2048, y = (q.y * .5f + .5f) * 2048, a = r / 23 * 1024 + 2, b = r / 19 * 1024 + 2;
    const Fleck f{std::max(0, int(x - a)), std::max(0, int(y - b)), std::min(2048, int(x + a) + 1), std::min(2048, int(y + b) + 1)};
    if (f.x0 < f.x1 && f.y0 < f.y1) flecken.push_back(f);
}
static std::vector<Lage> lagenWar;  // vom letzten Bild
// Liegt es noch genauso da, wirft es denselben Schatten, und der darf bleiben. Auch, wenn sich die Drehscheibe dreht
static bool ruht(const Lage& a, const Lage& b) {
    return a.was == b.was && !memcmp(a.ort, b.ort, 12) && (a.ort[3] == b.ort[3] || a.was == T_SCHEIBE_AUSSEN || a.was == T_SCHEIBE_INNEN) &&
           a.skal == b.skal && a.kipp == b.kipp && !memcmp(a.form, b.form, sizeof a.form);
}
static void schattenGrund(bool ganz) {
    const auto dick = [](const float* f) { return std::max({1.f, f[0], f[1], f[2]}); };
    for (size_t i = 0; i < lagenWar.size() && !ganz; i++) {
        const auto& l = lagenWar[i];
        if (l.luft || (i < lagen.size() && ruht(l, lagen[i]))) continue;
        if (std::none_of(lagen.begin(), lagen.end(), [&](auto& q) { return ruht(l, q); })) fleck(l.ort, 0, dingWeit[l.was] * l.skal * dick(l.form));
    }
    lagenWar = lagen;
    rlBindFramebuffer(RL_READ_FRAMEBUFFER, fbF);
    rlBindFramebuffer(RL_DRAW_FRAMEBUFFER, fbS);
    long flaeche = 0;
    for (auto& f : flecken) flaeche += long(f.x1 - f.x0) * (f.y1 - f.y0);
    if (ganz || flaeche > 2048L * 2048 * 3 / 4) flecken.assign(1, {0, 0, 2048, 2048});
    for (auto& f : flecken) rlBlitFramebuffer(f.x0, f.y0, f.x1, f.y1, f.x0, f.y0, f.x1, f.y1, 0x100);
    flecken.clear();
    for (auto& a : auf) fleck(a.ort, .9f * a.skal, 2.6f * a.skal * dick(a.form));
}
static void flach(Rectangle q, V2 m, float y, float r, float dreh, Color c) {  // Bild liegt auf dem Boden
    float s = sinf(dreh), k = cosf(dreh);
    float u0 = q.x / 512, u1 = (q.x + q.width) / 512;
    rlColor4ub(c.r, c.g, c.b, c.a);
    float e[4][4] = {{-1, -1, u0, 1}, {-1, 1, u0, 0}, {1, 1, u1, 0}, {1, -1, u1, 1}};
    for (auto& v : e) {
        rlTexCoord2f(v[2], v[3]);
        rlVertex3f(m.x + (k * v[0] + s * v[1]) * r, y, m.z + (-s * v[0] + k * v[1]) * r);
    }
}
// Kreis am Boden aus Geometrie: bleibt in jeder Größe glatt. Fläche schwach, Rand kräftig, außen weich.
static void kreis(V2 m, float y, float r, Color c, float breit = .13f, float flaeche = .22f) {
    static float S[49], K[49];
    if (K[0] == 0)
        for (int i = 0; i <= 48; i++) S[i] = sinf(i * PI / 24), K[i] = cosf(i * PI / 24);
    float rand = std::min(breit, r * .3f), rad[5] = {0, r - rand - .05f, r - rand, r - .05f, r},
          al[5] = {flaeche, flaeche, 1, 1, 0};
    int st = r > 1.5f ? 1 : 2;
    for (int i = 0; i < 48; i += st)
        for (int q = 0; q < 4; q++) {
            auto ecke = [&](int w, int z) {
                rlColor4ub(c.r, c.g, c.b, (unsigned char)(c.a * al[z]));
                rlTexCoord2f(6.5f / 8, .5f);
                rlVertex3f(m.x + S[w] * rad[z], y, m.z + K[w] * rad[z]);
            };
            ecke(i, q), ecke(i, q + 1), ecke(i + st, q + 1), ecke(i + st, q);
        }
}
static void steht(Vector3 p, float gr, float dreh, Rectangle uv, Color c) {  // Bild schaut zur Kamera
    float s = sinf(dreh), k = cosf(dreh);
    rlColor4ub(c.r, c.g, c.b, c.a);
    float e[4][2] = {{-1, 1}, {-1, -1}, {1, -1}, {1, 1}},
          t[4][2] = {
              {uv.x, uv.y}, {uv.x, uv.y + uv.height}, {uv.x + uv.width, uv.y + uv.height}, {uv.x + uv.width, uv.y}};
    for (int i = 0; i < 4; i++) {
        float a = (e[i][0] * k - e[i][1] * s) * gr * .5f, b = (e[i][0] * s + e[i][1] * k) * gr * .5f;
        rlTexCoord2f(t[i][0], t[i][1]);
        rlVertex3f(p.x + kRechts.x * a + kOben.x * b, p.y + kOben.y * b, p.z + kRechts.z * a + kOben.z * b);
    }
}
static void welt(int i, V2 m, float y, float r, float dreh, Color c) {  // Feld aus welt.png flach auf dem Boden
    float s = sinf(dreh), k = cosf(dreh), u = i % 4 * .25f + .002f, v = i / 4 / 6.f + .0014f, g = .246f, gv = .1639f;
    rlColor4ub(c.r, c.g, c.b, c.a);
    float e[4][4] = {{-1, -1, u, v}, {-1, 1, u, v + gv}, {1, 1, u + g, v + gv}, {1, -1, u + g, v}};
    for (auto& q : e) {
        rlTexCoord2f(q[2], q[3]);
        rlVertex3f(m.x + (k * q[0] + s * q[1]) * r, y, m.z + (-s * q[0] + k * q[1]) * r);
    }
}
// Schild steht für Omas Kuchen: Mit Karren zählt nichts, was am Weg steht
int viewZeichen(DA d) {
    switch (d) {
        case DA::Laterne:
            return 9;
        case DA::Baum:
            return 12;
        case DA::Schild:
            return 13;
        case DA::Blume:
            return 14;
        case DA::Wimpel:
            return 16;
        case DA::Bewohner:
            return 17;
        case DA::Brett:
            return 18;
        case DA::Wurzel:
            return 19;
        case DA::Gloeckchen:
            return 20;
        case DA::Schneehaufen:
            return 21;
        case DA::Muetze:
            return 22;
        case DA::Flocke:
            return 23;
        default:
            return 7;
    }
}
static Rectangle zei(int i) { return {i * 64.f, 0, 64, 64}; }
static Rectangle zuv(int i) { return {i / 8.f + .002f, .02f, .121f, .96f}; }
static Rectangle sym(int i) { return {i % 6 * 128.f, i / 6 * 128.f, 128, 128}; }
static Rectangle suv(int i) { return {i % 6 / 6.f + .002f, i / 6 / 10.f + .0011f, .1626f, .098f}; }
static Rectangle wfeld(int i) { return {i % 4 * 128.f, i / 4 * 128.f, 128, 128}; }
static Color mitA(Color c, float a) {
    c.a = (unsigned char)(c.a * std::clamp(a, 0.f, 1.f));
    return c;
}

static void leuchte(V2 p, float weit, float stark) {
    if (lampenZahl < 12) {
        float q[4] = {p.x, p.z, weit, stark};
        memcpy(lampen[lampenZahl++], q, sizeof q);
    }
}
#include "signal.h"
#include "schleim.h"
#include "wald.h"
static Color kraftFarbe(Kr k);
#include "tau.h"
#include "fass.h"
#include "riesen.h"
#include "boss.h"
#include "bande.h"
#include "kraft.h"
#include "ball.h"
#include "katapult.h"
#include "fahrt.h"
#include "ritt.h"
#include "krake.h"
#include "busch.h"
#include "bruecke.h"
#include "schnee.h"
#include "licht.h"
#include "rollen.h"
#include "schlacht.h"
#include "glocken.h"
#include "fussball.h"
#include "wuermchen.h"
#include "scheibe.h"
#include "steinkugel.h"
#include "orgel.h"
#include "hof.h"
#include "armbrust.h"
#include "klassiker.h"
#include "garten.h"
#include "kueche.h"
#include "yeti.h"
#include "wilde.h"
#include "grosse.h"
#include "arena.h"
#include "ritter.h"
#include "leuchter.h"
#include "ponyjagd.h"
#include "strand.h"
#include "tiefe.h"
#include "turm.h"
#include "schiff.h"
#include "einsiedler.h"
#include "glut.h"
#include "wueste.h"
#include "oasen.h"
#include "sturm.h"
#include "pyramide.h"
#include "wolken.h"
#include "donner.h"
#include "hagel.h"
#include "vogelzug.h"
#include "winde.h"
#include "nimbus.h"
#include "chor.h"
#include "lohn.h"
#include "ansturm.h"
#include "moor.h"
#include "nebel.h"
#include "haus.h"
#include "quaken.h"
#include "buddeln.h"
#include "pilze.h"
#include "grube.h"
#include "pst.h"
#include "granit.h"
#include "hoehle.h"
#include "grossmaul.h"
#include "bruch.h"
static void spielerForm(int i, float x, float y, float r, float a = 1);
#include "tragen.h"
#include "fallen.h"
#include "rucksack.h"
#include "schlitten.h"
#include "tafel.h"
#include "rat.h"
#include "ziel.h"
#include "antwort.h"
#include "edel.h"
#include "dorf.h"
static void dunkelWeg() { niDunkel = tuTief = tuWisch = tiTief = tiGuss = tiNacht = 0; }  // sonst bleibt es Nacht, wenn jemand mitten im Bauch von Nimbus aufhört

// Trommelpfähle: Farbe je Richtung. Ein Pfahl, der wieder antwortet, leuchtet am Boden
static Color pfahlFarbe(int art) {
    static const Color F[4] = {{255, 240, 180, 255}, {255, 222, 84, 255}, {120, 255, 150, 255}, {255, 122, 72, 255}};
    return F[art + 1];
}
static void pfahlBoden(const Welt& w) {
    for (auto& q : w.pf) {
        if (!q.lebt) continue;
        Color c = pfahlFarbe(q.sorte);
        const float r = w.totemRadius(q), da = std::min(1.f, q.t / 12.f);
        const bool bereit = q.ruhe <= 0;
        kreis(q.pos, .045f, r * da, mitA(c, bereit ? .55f : .2f), .09f, bereit ? .1f : .03f);
        if (q.riese) {  // farbige Fläche, darüber läuft der Takt bis zur nächsten Welle nach außen
            const Color gruen = c;
            const float a = std::min(1.f, q.riese / 30.f), n = q.still / (w.w.k.totem_takt * (w.stufe == Stufe::Hardcore ? w.w.k.hart_ruhe : 1.f));
            kreis(q.pos, .04f, r * da, mitA(gruen, .7f * a), .12f, .09f * a);
            kreis(q.pos, .06f, r * std::min(1.f, n), mitA(gruen, .5f * a), .1f, 0);
        }
        kreis(q.pos, .05f, q.riese ? 1.1f : .62f, SPF[q.besitzer], .1f, .15f);
        if (bereit) flach(zei(6), q.pos, .055f, 1.05f + .1f * sinf(w.takt * .12f), 0, mitA(c, .9f));
    }
    for (auto& p : w.sp)  // Mut: der Held steht in einem warmen Kreis, der langsam vergeht
        if (p.aktiv && p.mut > 0 && p.z != SZ::Blase) {
            const float a = std::min(1.f, p.mut / 50.f);
            flach(zei(6), p.pos, .055f, 1.35f + .1f * sinf(w.takt * .25f), 0, mitA(pfahlFarbe(KRAFT), .8f * a));
            kreis(p.pos, .06f, 1.f, mitA(pfahlFarbe(KRAFT), a), .12f, .05f);
        }
}
// Über jedem Totem schwebt sein Zeichen, neben jedem Gestärkten der Pfeil nach oben. Ein leeres Herz ist grau, bis es sich wieder füllt
static void pfahlZeichen(const Welt& w) {
    for (auto& q : w.pf) {
        if (!q.lebt || q.t < 6) continue;
        Vector2 m = bildOrt({q.pos.x, q.riese ? 4.35f : 2.45f, q.pos.z}, kam);
        const bool leer = q.sorte == HERZ && !q.riese && w.sp[size_t(q.besitzer)].herzVorrat <= 0;
        const float r = (q.riese ? 25.f : 17.f) * (1 + .25f * q.schlag / 14.f);
        float y = m.y + 2.5f * sinf(w.takt * .07f + q.pos.x);
        const Vector2 ab = freierFleck({m.x - r - 3, m.y - r - 3, 2 * r + 6, 2 * r + 6}, {}, rufOben());
        belegen({m.x + ab.x - r - 3, m.y + ab.y - r - 3, 2 * r + 6, 2 * r + 6});
        m.x += ab.x, y += ab.y;
        DrawCircleV({m.x, y}, r + 3, {40, 30, 62, 235}), DrawCircleV({m.x, y}, r, leer ? Color{96, 90, 116, 255} : mitA(SPF[q.besitzer], .8f));
        static const int S[3] = {25, 21, 27};
        DrawTexturePro(tSymbol, sym(S[q.sorte]), {m.x - r * .85f, y - r * .85f, r * 1.7f, r * 1.7f}, {}, 0, leer ? Color{150, 150, 160, 200} : WHITE);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.mut <= 0 || p.z == SZ::Blase || !viewArt[i]) continue;
        Vector2 m = bildOrt({p.pos.x + .72f * p.gross, p.y + 1.5f, p.pos.z}, kam);
        static Vector2 war[4];
        const float g = (p.mutMal > 1.4f ? 40.f : p.mutMal < 1.2f ? 24.f : 31.f) * std::max(.75f, rufMass());
        war[i] = freierFleck({m.x - g / 2, m.y - g / 2, g, g}, war[i], rufOben());
        m.x += war[i].x, m.y += war[i].y, belegen({m.x - g / 2, m.y - g / 2, g, g});
        const float hopp = 4 * fabsf(sinf(w.takt * .1f));
        DrawTexturePro(tSymbol, sym(27), {m.x - g / 2, m.y - g / 2 - hopp, g, g}, {}, 0, mitA(WHITE, std::min(1.f, p.mut / 40.f)));
    }
}
static void pfahlBild(const Welt& w) {
    for (auto& q : w.pf) {
        if (!q.lebt) continue;
        const float fall = q.t < 7 ? (1 - q.t / 7.f) * 1.4f : 0, weg = std::max(0, q.t - (PFAHL_STEHT - 40)) / 40.f,
                    hieb = q.schlag / 14.f, wipp = sinf(q.schlag * .9f) * hieb;
        if (q.riese) {  // wächst aus dem Boden und sinkt am Ende wieder hinein
            const float hoch = std::min({1.f, q.t / 14.f, q.riese / 24.f});
            auto& l = stelle(T_PFAHL, q.pos, -3.2f * (1 - hoch), sinf(q.pos.x * 3) * .3f, 1.95f, wipp * .08f,
                             pfahlFarbe(q.sorte), q.schlag > 7 ? .55f : .12f);
            l.form[0] = l.form[2] = 1 + .12f * wipp, l.form[1] = 1 - .15f * wipp;
            continue;
        }
        auto& l = stelle(T_PFAHL, q.pos, fall - 1.7f * weg, sinf(q.pos.x * 3) * .3f, 1.05f, wipp * .1f,
                         pfahlFarbe(q.sorte), q.schlag > 7 ? .55f : 0);
        l.form[0] = l.form[2] = 1 + .16f * wipp, l.form[1] = 1 - .2f * wipp;
    }
}
static void kraftBild(const Welt& w) {
    const float T = w.takt;
    for (auto& s : w.gs) {
        if (!s.lebt || !s.voll || s.rollt) continue;
        const float dreh = atan2f(s.v.x, s.v.z);
        if (s.art == GA::Zauber)
            stelle(T_ZAUBERKUGEL, s.pos, 1.f, T * .25f, .7f + .04f * sinf(T * .5f), .4f, tief(s.el), .5f);
        else if (s.art == GA::Pfeil)
            stelle(T_LICHTPFEIL, s.pos, .85f, dreh, w.ist(s.besitzer, Held::Schuetze, SCHARF) ? 1.75f : 1.f, 0, {255, 214, 90, 255}, .25f).form[3] = T * .3f;
    }
    for (auto& k : knalls)
        if (k.t < 15) {
            const float n = k.t / 15.f, r = k.r * (.35f + .65f * (1 - (1 - n) * (1 - n)));
            auto& l = stelle(T_ZAUBERKUGEL, k.o, .5f, k.t * .12f, r, 0, tief(k.el), .6f);
            l.form[1] = .75f, l.durch = .2f + .75f * n;
        }
    for (int i = 0; i < MAX_SPIELER; i++) {  // Beim Aufladen wächst sichtbar, was gleich losfliegt
        auto& p = w.sp[i];
        if (!p.aktiv || p.ladung <= 8 || p.z != SZ::Frei) continue;
        const float v = std::min(1.f, float(p.ladung) / w.ladezeit(i)), puls = 1 + (v >= 1 ? .08f * sinf(T * .4f) : 0), dreh = atan2f(p.blick.x, p.blick.z);
        const V2 quer{p.blick.z, -p.blick.x};
        if (p.held == Held::Magier)
            stelle(T_ZAUBERKUGEL, p.pos + p.blick * .45f - quer * 1.2f, 1.2f, T * .2f, (.12f + .46f * v) * puls, .4f, tief(elementVon(p)), .5f);
        else if (p.held == Held::Schuetze) {
            const bool scharf = w.ist(i, Held::Schuetze, SCHARF);
            for (int s = scharf ? 0 : -1; s <= (scharf ? 0 : 1); s++) {
                const float a = dreh + s * w.w.k.faecher_winkel * 1.6f;
                stelle(T_LICHTPFEIL, p.pos + V2{sinf(a), cosf(a)} * (1.15f + .35f * v), .95f, a, (scharf ? 1.5f : .9f) * v * puls, 0, {255, 214, 90, 255}, .25f);
            }
        }
    }
}
// Schein und Funken dazu
static void ladeBild(const Welt& w, int i) {
    auto& p = w.sp[i];
    if (!p.aktiv || p.ladung <= 8) return;
    const float v = std::min(1.f, float(p.ladung) / w.ladezeit(i)), T = w.takt, puls = 1 + (v >= 1 ? .12f * sinf(T * .4f) : 0);
    const V2 quer{p.blick.z, -p.blick.x};
    const Color c = p.held == Held::Magier ? farbe(elementVon(p)) : p.held == Held::Schnitzer ? Color{150, 235, 255, 255} : Color{255, 226, 130, 255};
    if (p.held == Held::Magier) {  // die dicke Kugel
        const V2 o = p.pos + p.blick * .45f - quer * 1.2f;
        steht({o.x, 1.25f, o.z}, (.6f + 2.1f * v) * puls, 0, zuv(6), mitA(tief(elementVon(p)), .7f));
        steht({o.x, 1.26f, o.z}, (.3f + .8f * v) * puls, 0, zuv(6), mitA(WHITE, .55f));
    }
    if (v >= 1)  // voll: Funken kreisen um den Helden
        for (int k = 0; k < 6; k++) {
            const float a = T * .16f + (k % 3) * 2.094f - (k / 3) * .28f;
            steht({p.pos.x + sinf(a) * .95f, .5f + .35f * sinf(T * .1f + k % 3), p.pos.z + cosf(a) * .95f}, k < 3 ? .42f : .26f, 0, zuv(6), k < 3 ? WHITE : mitA(c, .7f));
        }
}
static float bodenDeck(const Welt& w, int i);
static bool heldWeg(const Welt& w, int i) {  // untergegangen und noch nicht wieder da. Danach blinkt er
    const auto v = w.fort(i);
    return v && (!v.sinkt || v.t >= WEG_SINKT);
}
static float dfDeckBei(V2 o);
static void kommtWieder(const Welt& w, int i) {  // hier taucht er gleich auf: Ein Ring in seiner Farbe zieht sich zusammen
    const V2 o = w.fort(i).nach;
    const float y = w.plLaeuft() ? .27f : w.spiel.art == SA::Kugel ? w.skHoehe(o - w.steinkugel.pos) + .1f : w.dfLaeuft() ? dfDeckBei(o - w.feldMitte()) + .1f : .12f, u = fmodf(w.takt / 18.f, 1.f);
    kreis(o, y, 1.5f - .75f * u, mitA(SPF[i], .35f + .6f * u), .12f, .12f);
    kreis(o, y, .62f, mitA(SPF[i], .8f), .1f, .1f);
}
static void effekte(const Welt* w) {
    rlDisableDepthMask();
    rlSetTexture(tZeichen.id);
    rlBegin(RL_QUADS);
    rlNormal3f(0, 1, 0);
    rlPushMatrix();
    if (w) qkSchieflage(*w);
    if (w) {
        for (int i = 0; i < 4; i++) {
            auto& p = w->sp[i];
            if (!p.aktiv) continue;
            if (heldWeg(*w, i)) {
                kommtWieder(*w, i);
                continue;
            }
            if (schlLaeuft(*w) || w->roll.klebt[i] > 0 || vonVorn(*w)) continue;
            const float fuss = w->unter(p.pos, p.y),
                        deck = fahrtDeck(*w) + skDeck(*w, i) + fuss;  // auf Karren und Podest liegt der Ring oben auf
            if (skDeck(*w, i) > 1)  // auf der Steinkugel steht jeder auf einem satten Fleck in seiner Farbe
                kreis(p.pos, .09f + deck, .86f, SPF[i], .17f, .5f);
            else
                kreis(p.pos, .05f + deck + bodenDeck(*w, i), (deck > fuss ? .55f : .82f) * p.gross, mitA(SPF[i], .95f), deck > fuss ? .1f : .13f);
            if (p.y > fuss + .1f) {  // sein Schatten, genau unter ihm: Hier landet er. Satt und groß, er ist die beste Hilfe beim Springen
                const float h = std::min(1.f, (p.y - fuss) / 2.4f);
                kreis(p.pos, .055f + fuss + skDeck(*w, i) + grDeck(*w, i) + bodenDeck(*w, i), .66f - .12f * h, {30, 22, 52, (unsigned char)(205 - 45 * h)}, .1f, .85f);
            }
            if (p.halten && !p.computer && p.z != SZ::Blase)  // Blick gehalten: Zielpunkte nach vorn, dorthin fliegt der Schuss
                for (int k = 0; k < (p.held == Held::Ritter ? 3 : 6); k++) {
                    V2 o = p.pos + p.blick * (1.25f + k * .55f);
                    kreis(o, .05f, .13f - k * .012f, mitA(SPF[i], .95f - k * .1f), .05f, 1);
                }
            if (p.anvisiert >= 0 && w->ge[p.anvisiert].lebt &&
                !(w->boss.heu &&
                  w->ge[p.anvisiert].art == Art::Teil)) {  // vier Punkte kreisen um den anvisierten Gegner oder den wunden Punkt
                const V2 o = w->zielOrt(i);
                float r = (p.wunder() ? .62f : koerper(w->ge[p.anvisiert])) + .22f;
                for (int k = 0; k < i; k++)  // haben mehrere dasselbe Ziel, liegen die Ringe umeinander
                    if (w->sp[k].aktiv && w->sp[k].anvisiert == p.anvisiert && w->sp[k].wunder() == p.wunder() && laenge(w->zielOrt(k) - o) < .3f) r += .27f;
                kreis(o, .058f + i * .004f, r + .05f, {40, 30, 62, 200}, .24f, 0);
                kreis(o, .06f + i * .004f, r, SPF[i], .15f, .12f);
                for (int k = 0; k < 4; k++) {
                    float a = w->takt * .04f + k * PI / 2 + i * .4f;
                    kreis(o + V2{sinf(a), cosf(a)} * (r + .1f), .07f, .2f, SPF[i], .06f, 1);
                }
            }
            if (p.z == SZ::Luft && p.sturz > 0) {  // so groß schlägt Runa gleich ein
                const V2 hin = p.pos + p.blick * ((p.y - w->unter(p.pos, p.y)) / STURZ_TIEF * STURZ_VOR);
                kreis(hin, .065f, w->sturzRadius(i), {255, 190, 60, 255}, .14f, .22f);
            }
            if (p.ladung > 8) {  // Ring zieht sich zu, voll leuchtet er golden
                float v = std::min(1.f, float(p.ladung) / w->ladezeit(i));
                Color c = p.held == Held::Magier ? farbe(elementVon(p)) : Color{255, 226, 130, 255};
                if (v >= 1) {
                    flach(zei(6), p.pos, .05f, 2.1f + .2f * sinf(w->takt * .4f), 0, c);
                    kreis(p.pos, .06f, 1.15f + .06f * sinf(w->takt * .4f), {255, 250, 200, 255}, .16f);
                } else
                    kreis(p.pos, .06f, 1.9f - .85f * v, mitA(c, .35f + .5f * v), .1f, .05f);
            }
            if (!w->plan.dorf && p.z != SZ::Blase &&
                p.energie >= 50)  // Spezialattacke bereit: goldener Schein am Boden
                flach(zei(6), p.pos, .045f + skDeck(*w, i), 1.5f + .12f * sinf(w->takt * .1f), 0, {255, 214, 90, 210});
            klBoden(*w, i);
            if (!i) skRing(*w);
            if (p.z == SZ::Spezial && p.held == Held::Ritter) {
                float v = std::min(1.f, p.t / float(WIRBEL_AB));
                kreis(p.pos, .055f, w->xRadius(i) * 1.06f, mitA({255, 214, 110, 235}, v));
            }
            if (p.z == SZ::Spezial && p.held != Held::Ritter && p.held != Held::Schnitzer && p.held != Held::Klapper && p.t <= SPEZIAL_WIRK) {
                float v = p.t / float(SPEZIAL_WIRK);
                kreis(p.ziel, .055f, w->xRadius(i) * (1.6f - .55f * v),
                      mitA({255, 214, 110, 235}, v));
            }
            if (p.z == SZ::Schild ||
                p.z == SZ::Stoss) {  // breiter Schildbogen und der Kreis, in dem Freunde sicher sind
                float r = atan2f(p.blick.x, p.blick.z),
                      puls = p.t < w->w.k.schild_fenster && p.z == SZ::Schild ? 1.f : .75f;
                if (p.z == SZ::Schild)
                    kreis(p.pos, .055f, w->schutzRadius(i), mitA({150, 215, 255, 200}, puls), .1f, .16f);
                float weit = 1.45f + std::min(8, p.wut) * .06f;
                const float voll = p.schildWeg / w->schildHaelt(i);  // fast voll: rot und blinkend, gleich knallt es
                const bool rot = voll > .65f && w->takt % (voll > .85f ? 10 : 18) < (voll > .85f ? 5 : 9);
                for (float h : {.35f, .7f, 1.05f})
                    flach(zei(7), p.pos, h, weit, r,
                          mitA(rot ? Color{255, 80, 60, 255} : p.wut > 2 ? Color{255, 220, 130, 255} : Color{160, 220, 255, 255}, puls));
            }
        }
        pfahlBoden(*w);
        nutzenBoden(*w);
        lastBoden(*w);
        wurfBoden(*w), wurfBogen(*w);
        fallenBoden(*w);
        kraftBoden(*w);
        ballBoden(*w);
        katapultBoden(*w);
        fahrtBoden(*w);
        schlBoden(*w);
        schneeBoden(*w);
        lichtBoden(*w);
        rollenBoden(*w);
        schlachtBoden(*w);
        glockenBoden(*w);
        fussBoden(*w);
        wuBoden(*w);
        dsBoden(*w), gwBoden(*w), suBoden(*w), teBoden(*w), loBoden(*w), mbBoden(*w), gaBoden(*w);
        skBoden(*w);
        krBoden(*w), ogBoden(*w), hofBoden(*w), abBoden(*w);
        yetiBoden(*w);
        arenaBoden(*w), juBoden(*w), kristallBoden(*w), pjBoden(*w), ritterBoden(*w), leuchterBoden(*w), strandBoden(*w), tiefeBoden(*w), turmBoden(*w), sfBoden(*w), golemBoden(*w), sandburgBoden(*w), esBoden(*w), glBoden(*w), wsBoden(*w), moBoden(*w), nbBoden(*w), hsBoden(*w), qkBoden(*w), hlBoden(*w), gmBoden(*w), ksScheine(*w);
        rittBoden(*w);
        krakeBoden(*w);
        buschBoden(*w);
        brueckeBoden(*w);
        tauBoden(*w);
        kroneBoden(*w);
        waldBoden(*w);
        bandeBoden(*w);
        sdBoden(*w);
        if (bossDa(*w) && w->boss.luft &&
            w->boss.art == BA::Schleimkoenig) {  // der fliegende König: dunkle Scheibe genau unter ihm
            auto& g = w->ge[w->boss.vorn()];
            kreis(g.pos, .05f, 1.2f + g.dick, {40, 30, 62, 150}, .5f, .55f);
        }
        for (auto& f : w->gf)
            if (f.lebt && kettenZeiger(f))
                ketteBoden(*w, f);
            else if (f.lebt && f.form == GF::Zeiger)
                zeigerBoden(*w, f);
            else if (f.lebt && f.ball)
                apfelKreis(*w, f);
            else if (f.lebt && stkRing(f, w->takt))
                ;
            else if (f.lebt && f.freund)
                eigenBild(f, w->takt);
            else if (f.lebt && f.blitz)
                doFeld(f, w->takt);
            else if (f.lebt && f.haelt)
                umarmungBoden(f, w->takt);
            else if (f.lebt)
                gefahrBild(f, w->takt);
        drSicher(*w), stkLichter(*w), wildeBoden(*w), zielBoden(*w);
        for (auto& h : w->ha)
            if (h.lebt) flach(zei(6), h.pos, .05f, 1.2f + .1f * sinf(w->takt * .07f), 0, {255, 170, 150, 190});
        for (auto& g : w->ge)
            if (g.lebt && !g.riese && !steht(g.art) && g.z == GZ::Ansage && g.art != Art::Schleim &&
                g.art != Art::Flatterling && g.art != Art::Pustepilz && g.art != Art::Wurzel && g.art != Art::Robbe &&
                g.art != Art::Wicht && !(g.art >= Art::Lunte && g.art <= Art::Papierdrache)) {
                float v = float(g.t) / g.dauer;
                auto& q = w->w.gegner[int(g.art)];
                float r = g.art == Art::Zauberer ? 1.f : q.reichweite + .3f;
                kreis(g.pos, .05f, r * (.35f + .65f * v), {255, 90, 70, (unsigned char)(110 + 110 * v)});
            }
        for (auto& f : w->fa)
            if (f.lebt) kreis(f.pos, .05f, .85f + .04f * sinf(f.t * .1f), {240, 214, 160, 230}, .08f, .2f);
        for (auto& f : w->wu)
            if (f.lebt)
                kreis(f.nach, .05f, f.stinkt ? w->w.k.item_wolke : f.klein ? 1.3f : w->wurfRadius(f.besitzer),
                      mitA(f.stinkt ? ITEM_FARBE[3] : SPF[f.besitzer], .5f + .5f * f.t / f.dauer),
                      .1f, .15f);
        for (auto& z : w->zo)
            if (z.lebt) {
                float a = std::min(1.f, z.t / 12.f) * std::min(1.f, (z.ttl - z.t) / 20.f);
                bool heilt = z.art == ZA::Zauberkreis || z.art == ZA::Heilwolke || (z.art == ZA::Kuppel && z.el == El::Licht);
                Color c = z.el == El::Licht                                 ? Color{255, 226, 120, 235}
                          : z.art == ZA::Kuppel || z.art == ZA::Zauberkreis ? Color{120, 200, 255, 235}
                          : z.art >= ZA::Heilwolke ? ITEM_FARBE[z.art == ZA::Heilwolke ? 1 : z.art == ZA::Nebel ? 2 : 3]
                                                                            : farbe(z.el);
                kreis(z.pos, .055f, z.r * 1.05f, mitA(c, a), .13f,
                      z.art == ZA::Feuer ? .13f : z.art == ZA::Frost ? .3f : .16f);  // blass: kräftiges Rot heißt Gefahr, und das hier ist die eigene Hilfe
                if (heilt || z.art == ZA::Kuppel)
                    for (int i = 0; i < 10; i++) {  // kreisende Lichter
                        float w = i * .628f + z.t * .03f;
                        flach(zei(6), z.pos + V2{sinf(w) * z.r * .9f, cosf(w) * z.r * .9f}, .065f, .3f, 0,
                              mitA({235, 250, 255, 255}, a));
                    }
            }
    }
    flockenBild(w);
    if (w && kreisZeit > 0)
        kreis(kreisOrt, .06f, kreisR * std::min(1.f, (40 - kreisZeit) / 12.f), mitA(kreisFarbe, kreisZeit / 20.f));
    if (w && w->level) {
        if (!w->plan.dorf && w->kampfZahl >= int(w->plan.kampf.size()) && !w->gewonnen) {  // Ziel
            flach(zei(6), w->plan.ziel, .05f, 3.f + .3f * sinf(w->takt * .08f), 0, {255, 224, 110, 220});
            kreis(w->plan.ziel, .06f, 2.1f + .1f * sinf(w->takt * .08f), {255, 224, 110, 240});
            if (w->zielZeit && !w->gewonnen)  // der helle Ring füllt sich, solange auf die anderen gewartet wird
                kreis(w->plan.ziel, .07f, 2.1f * std::min(1.f, float(w->zielZeit) / ZIEL_WARTET), {255, 250, 220, 255},
                      .16f);
        }
        for (auto& d : w->dinge) {
            if (d.fertig) continue;
            if (d.art == DA::Truhe || d.art == DA::Goldtruhe || (d.art == DA::Luft && d.nr < 2))  // Trugbilder leuchten genauso, ihnen fehlt nur der Schatten
                flach(zei(6), d.pos, .05f, 2.2f + .2f * sinf(w->takt * .07f), 0, {255, 224, 120, 190});
            if (d.art == DA::Klangkiste)
                flach(zei(6), d.pos, .05f, 2.2f + .3f * sinf(w->takt * .05f), 0, {130, 210, 255, 200});
            if (d.art == DA::Saft || (d.art == DA::Luft && d.nr == 2))
                flach(zei(6), d.pos, .05f, 1.3f + .1f * sinf(w->takt * .07f), 0, {255, 150, 160, 200});
        }
        for (auto& s : w->stuecke)
            if (s.lebt) kreis(s.pos, .055f, .62f + .06f * sinf(s.t * .15f), SPF[s.fuer], .1f, .3f);
    }
    for (auto& e : eff) {
        float t = e.t / e.dauer;
        V2 p{e.p.x, e.p.z};
        if (e.a == FA::Ring) kreis(p, e.p.y, e.gr * (.3f + .7f * t), mitA(e.f, 1 - t));
    }
    for (auto& e : eff) {
        float t = e.t / e.dauer;
        if (e.a == FA::Funke && e.gr > 2)  // große Scheine liegen flach, sonst schneidet der Boden sie ab
            flach(zei(6), {e.p.x, e.p.z}, .08f, e.gr * (.6f + .3f * t), 0, mitA(e.f, 1 - t));
        else if (e.a == FA::Funke)
            steht(e.p, e.gr * (1 - t * .6f), 0, zuv(6), mitA(e.f, 1 - t));
        if (e.a == FA::Leer)
            steht({e.p.x + sinf(e.t * 1.1f) * .08f, e.p.y, e.p.z}, e.gr, 0, zuv(4), mitA(WHITE, 2 - 2 * t));
        if (e.a == FA::Stern) steht(e.p, e.gr * (1 - t * .4f), t * 3, zuv(3), mitA(WHITE, 1.4f - t * 1.4f));
    }
    if (w)
        for (int i = 0; i < 4; i++) {
            auto& p = w->sp[i];
            if (!p.aktiv || p.z == SZ::Blase || p.z == SZ::Spezial) continue;
            int n = w->plan.dorf || w->lichtTraegt() == i || w->nbTraegt() == i || tpFliegt(*w) || vonVorn(*w) ? 0 : p.energie / 50;
            float neu = std::clamp((bereitZeit[i] - 120) / 30.f, 0.f, 1.f),
                  y = 2.35f * p.gross + sinf(w->takt * .08f + i) * .06f;
            for (int k = 0; k < n; k++) {
                Vector3 o{p.pos.x + (k - (n - 1) * .5f) * .55f, y, p.pos.z};
                steht(o, 1.f + neu, 0, zuv(6), {255, 236, 150, 190});
                steht(o, .55f + neu * .5f, sinf(w->takt * .05f) * .2f, zuv(3), WHITE);
            }
        }
    if (w) kugelBild(*w);
    if (w)
        for (int i = 0; i < MAX_SPIELER; i++) ladeBild(*w, i);
    if (w && w->level) lichtGlanz(*w), lichtSturm(*w), nbSchwaden(*w);
    if (!w && bLevel && bPlan.nebel) nbDunst(float(GetTime()) * 60, .3f);  // im Bilderbuch
    if (w)
        for (auto& s : w->gs)
            if (s.lebt) {
                if (s.art == GA::Arm) {
                    klArmSpur(*w, s);
                    continue;
                }
                if (s.rollt || s.korn) continue;
                if (s.voll && s.art == GA::Zauber) {  // dicke aufgeladene Kugel: Schweif, Hof, heller Kern, zwei Funken kreisen
                    const float T = w->takt, puls = 1 + .1f * sinf(T * .5f);
                    const Color c = farbe(s.el), satt = tief(s.el);
                    const V2 r = norm(s.v);
                    for (int i = 9; i > 0; i--)
                        steht({s.pos.x - r.x * i * .17f, 1.f, s.pos.z - r.z * i * .17f}, 2.1f - .17f * i, 0, zuv(6), mitA(i % 2 ? c : satt, .8f - .07f * i));
                    steht({s.pos.x, 1.f, s.pos.z}, 3.4f * puls, 0, zuv(6), mitA(satt, .75f));
                    steht({s.pos.x, 1.01f, s.pos.z}, 1.1f * puls, 0, zuv(6), mitA(WHITE, .6f));
                    for (int k = 0; k < 6; k++) {
                        const float a = T * .35f + (k % 2) * PI - (k / 2) * .3f;
                        steht({s.pos.x + sinf(a) * .85f, 1.f + .35f * cosf(a * .7f), s.pos.z + cosf(a) * .85f}, .38f - .1f * (k / 2), 0, zuv(6), k < 2 ? WHITE : mitA(c, .8f));
                    }
                    continue;
                }
                if (s.gold) {  // dick und golden, mit Funkenkranz
                    const float T = w->takt, puls = 1 + .08f * sinf(T * .3f);
                    const V2 r = norm(s.v);
                    for (int i = 5; i > 0; i--)
                        steht({s.pos.x - r.x * i * .2f, .95f, s.pos.z - r.z * i * .2f}, 1.5f - .2f * i, 0, zuv(6),
                              {255, 206, 90, (unsigned char)(150 - 24 * i)});
                    steht({s.pos.x, .95f, s.pos.z}, 2.5f * puls, 0, zuv(6), {255, 190, 60, 150});
                    steht({s.pos.x, .96f, s.pos.z}, 1.25f * puls, 0, zuv(6), {255, 238, 150, 255});
                    steht({s.pos.x, .97f, s.pos.z}, .95f, T * .1f, zuv(3), WHITE);
                    continue;
                }
                if (s.klinge) continue;  // Runas Schwertwelle, in wege.h
                Color c = s.art == GA::Feind ? Color{230, 90, 220, 255}
                          : s.magisch        ? Color{120, 225, 255, 255}
                                             : farbe(s.el);
                V2 r = norm(s.v);
                const bool dick = s.voll && s.art == GA::Pfeil && w->ist(s.besitzer, Held::Schuetze, SCHARF);
                int n = s.art == GA::Pfeil ? (dick ? 22 : s.voll ? 16 : 9) : 6;
                if (s.voll && s.art == GA::Pfeil) {
                    c = {255, 170, 40, 255};
                    steht({s.pos.x, .84f, s.pos.z}, dick ? 2.4f : 1.3f, 0, zuv(6), {255, 150, 30, 190});
                } else if (s.art == GA::Pfeil && s.besitzer >= 0 && w->sp[size_t(s.besitzer)].held == Held::Schuetze && w->sp[size_t(s.besitzer)].serie >= 5)
                    c = {255, 214, 90, 255};  // volle Serie
                for (int i = n; i >= 0; i--) {
                    float f = 1 - float(i) / (n + 1);
                    steht({s.pos.x - r.x * i * .11f, .85f + s.hoch + i * .035f * (s.hoch > 0), s.pos.z - r.z * i * .11f},
                          (s.art == GA::Pfeil ? .20f + .10f * f : .32f + .62f * f) * (dick ? 3.4f : s.voll ? 2.1f : 1.f), 0, zuv(6),
                          i ? mitA(c, .75f * f) : WHITE);
                }
            }
    if (w)
        for (auto& g : w->ge)
            if (g.lebt && g.eis > 0)
                steht({g.pos.x, g.art == Art::Teil ? 2.f : .9f, g.pos.z}, g.art == Art::Teil ? 5.f : 2.5f, 0, zuv(6),
                      {190, 235, 255, 150});
    if (w)
        for (auto& z : w->zo)
            if (z.lebt && z.art == ZA::Pfeilregen)
                for (int i = 0; i < 14; i++) {
                    float a = i * 2.4f + z.pos.x, r = z.r * sqrtf((i + .5f) / 14),
                          h = 5.f * (1 - fmodf(z.t * .055f + i * .37f, 1.f));
                    for (int k = 0; k < 4; k++)
                        steht({z.pos.x + sinf(a) * r, h + k * .2f, z.pos.z + cosf(a) * r}, .24f, 0, zuv(6),
                              mitA(farbe(z.el), (230 - k * 50) / 255.f));
                }
    if (w) wolkenBild(*w), lichtHeilBild(*w);
    if (w) tiefeBlasen(*w), turmLicht(*w);
    if (w)
        for (auto& z : w->zo)
            if (z.lebt && z.art == ZA::Kuppel) {
                float a = std::min(1.f, z.t / 8.f) * std::min(1.f, (z.ttl - z.t) / 20.f);
                Color c = z.el == El::Licht   ? Color{255, 236, 170, 200}
                          : z.el == El::Feuer ? Color{255, 196, 160, 190}
                                              : Color{180, 222, 255, 200};
                steht({z.pos.x, .75f, z.pos.z}, z.r * 2.3f, 0, zuv(5), mitA(c, a));
                steht({z.pos.x - z.r * .4f, 1.6f, z.pos.z}, .8f, 0, zuv(6), mitA(WHITE, a));
            }
    if (w) sdLeuchten(*w), wgLeuchten(*w);
    if (w)
        for (int i = 0; i < 4; i++)
            if (w->sp[i].aktiv && (w->sp[i].z == SZ::Blase || taSchlapp(*w, i))) {
                float y = 1.25f + skDeck(*w, i) + tiefeDeck(*w, i) + sinf(w->takt * .06f + i) * .15f;
                float v = w->sp[i].rettung, zitter = v > 0 ? sinf(w->takt * 1.1f) * .06f * v : 0;
                steht({w->sp[i].pos.x + zitter, y, w->sp[i].pos.z}, 2.5f + .7f * v, 0, zuv(5), {190, 230, 255, 220});
                if (w->sp[i].z == SZ::Blase)  // Schwer und Hardcore: Jede weitere Schicht heißt, dass das Wecken länger dauert
                    for (int n = 1; n <= int((w->blaseDick(i) - 1) * 1.5f + .9f) && n < 6; n++) steht({w->sp[i].pos.x + zitter, y, w->sp[i].pos.z}, 2.5f + .7f * v + .16f * float(n), 0, zuv(5), {150, 196, 255, 200});
                steht({w->sp[i].pos.x - .4f, y + .45f, w->sp[i].pos.z}, .5f, 0, zuv(6), WHITE);
            }
    if (w)
        for (auto& g : w->ge)
            if (g.lebt && g.z == GZ::Betaeubt && g.dauer < 1000)
                for (int i = 0; i < 3; i++) {
                    float a = g.t * .12f + i * 2.09f;
                    float b = g.art == Art::Teil ? 1.3f : .5f;
                    steht({g.pos.x + sinf(a) * b, kopf(g) - .2f, g.pos.z + cosf(a) * b}, .3f + b * .15f, 0, zuv(3),
                          WHITE);
                }
    rlEnd();
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlDisableDepthTest();  // Spur bleibt auch vor großen Gegnern sichtbar
    rlBegin(RL_QUADS);
    for (auto& e : eff)
        if (e.a == FA::Kette) {  // Lichtstrahl zum Freund
            V2 a{e.p.x, e.p.z}, b{e.v.x, e.v.z}, n = norm(V2{a.z - b.z, b.x - a.x}), alt = a;
            float ha = 0;
            for (int i = 1; i <= 5; i++) {
                float f = i / 5.f, q = i < 5 ? sinf(e.dreh + i * 12.9f + int(e.t / 3) * 7.7f) * .12f : 0;
                V2 p = a + (b - a) * f + n * q;
                for (int l = 0; l < 2; l++) {
                    float br = l ? .045f : .13f;
                    auto c = mitA(l ? Color{255, 255, 225, 255} : e.f, 1.2f - e.t / e.dauer);
                    rlColor4ub(c.r, c.g, c.b, c.a);
                    V2 q0 = norm(V2{alt.z - p.z, p.x - alt.x}) * br;
                    rlTexCoord2f(6.5f / 8, .5f);
                    rlVertex3f(alt.x - q0.x, 1.f + ha, alt.z - q0.z);
                    rlVertex3f(alt.x + q0.x, 1.f + ha, alt.z + q0.z);
                    rlVertex3f(p.x + q0.x, 1.f + q, p.z + q0.z);
                    rlVertex3f(p.x - q0.x, 1.f + q, p.z - q0.z);
                }
                alt = p;
                ha = q;
            }
        }
    for (auto& g : baender)
        for (int i = 0; i + 1 < g.n; i++) {
            float d0 = float(i) / (g.n - 1), d1 = float(i + 1) / (g.n - 1);
            float hell = 0;
            auto ecke = [&](Vector3 a, Vector3 b, float r, float d) {
                auto x = [&](unsigned char f) { return (unsigned char)(f + (255 - f) * hell); };
                rlColor4ub(x(g.f.r), x(g.f.g), x(g.f.b), (unsigned char)(g.f.a * d));
                rlTexCoord2f(6.5f / 8, .5f);
                rlVertex3f(a.x + (b.x - a.x) * r, a.y + (b.y - a.y) * r, a.z + (b.z - a.z) * r);
            };
            // weich vom Griff her, vorn an der Spitze eine helle Kante
            for (auto [r0, r1, a0, a1] : {std::array{0.f, .85f, .1f, .7f}, std::array{.85f, 1.2f, 1.f, 1.f}}) {
                if (r0 > 0) hell = 1;
                ecke(g.a[i], g.b[i], r0, d0 * a0);
                ecke(g.a[i], g.b[i], r1, d0 * a1);
                ecke(g.a[i + 1], g.b[i + 1], r1, d1 * a1);
                ecke(g.a[i + 1], g.b[i + 1], r0, d1 * a0);
            }
        }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    rlEnableBackfaceCulling();
    if (w) {
        rlSetTexture(tSymbol.id);
        rlBegin(RL_QUADS);
        for (auto& f : w->fa)
            if (f.lebt) steht({f.pos.x, .3f, f.pos.z}, 1.25f, 0, suv(7), WHITE);
        kugelSymbol(*w);
        rucksackSymbole(*w);
        for (auto& f : w->wu)
            if (f.lebt) {
                auto q = bogen(f.von, f.nach, float(f.t) / f.dauer, f.klein);
                const bool brennt = !f.netz && !f.stinkt;  // die Lunte: blinkt rot, immer schneller
                const float rest = float(f.dauer - f.t);
                steht(q, (f.netz ? 1.f : f.klein ? .55f : .9f) * (brennt ? sigKnalltGross(rest) : 1), f.t * .2f, suv(f.stinkt ? S_ITEM + 3 : f.netz ? 7 : 6),
                      brennt && sigKnalltTon(rest).s > .5f ? SIG_ROT : WHITE);
            }
        for (int i = 0; i < 4; i++) {
            auto& p = w->sp[i];
            if (p.aktiv && p.z == SZ::Wurf && !p.voll)
                steht({p.pos.x + p.blick.z * -.35f, 1.75f, p.pos.z + p.blick.x * .35f}, .7f, 0, suv(symbolAbwehr(p)),
                      WHITE);
        }
        for (auto& g : w->ge) {
            if (!g.lebt) continue;
            float hoch = kopf(g);
            bool gross = schwer(g.art);
            if (g.netz > 0)
                steht({g.pos.x, .85f, g.pos.z + .7f},
                      g.art == Art::Teil ? 3.4f
                      : gross            ? 2.3f
                                         : 1.7f,
                      0, suv(7), {255, 255, 255, 225});
            if (g.eis > 0) steht({g.pos.x, hoch, g.pos.z}, .6f, 0, suv(4), WHITE);
            else if (g.muerbe > 0) steht({g.pos.x, hoch, g.pos.z}, .42f, 0, suv(4), mitA(WHITE, g.muerbe < 45 && g.muerbe % 10 < 5 ? .25f : .8f));  // noch mürbe vom Eis
            if (g.markiert > 0)
                steht({g.pos.x, hoch + .1f, g.pos.z}, .7f + .06f * sinf(w->takt * .2f), 0, suv(11), WHITE);
        }
        rlEnd();
    }
    if (bLevel) {
        rlSetTexture(tWelt.id);
        rlBegin(RL_QUADS);
        rlNormal3f(0, 1, 0);
        for (size_t i = 0; i < bSpuren.size() && !bPlan.dorf && !bPlan.arena && !bPlan.ohneWiese() && !bPlan.burg && !bodenWeg && !(w && (hsInnen(*w) || gmInnen(*w))) && !(w && (gaDa(*w) || tpFliegt(*w))); i++) {  // kleine Fußspuren, abwechselnd links und rechts
            V2 p = bSpuren[i], r = norm(bSpuren[std::min(i + 1, bSpuren.size() - 1)] - bSpuren[i ? i - 1 : 0]);
            if (laenge(p - V2{kam.target.x, kam.target.z}) > 26) continue;
            welt(0, p + V2{-r.z, r.x} * (i % 2 ? .26f : -.26f), .035f, .27f, atan2f(-r.x, -r.z), {142, 104, 190, 200});
        }
        if (w && w->level && w->kampf < 0 && !w->gewonnen && w->irrVor() < 0 && w->ohneWeiter > 260 && w->wegNr < int(w->plan.weg.size()) &&
            w->ohneWeiter % 50 < 34) {  // wer lange steht, bekommt einen Pfeil
            V2 r = norm(w->plan.weg[w->wegNr] - kMitte), p = kMitte + r * (3.2f + (w->ohneWeiter % 50) * .03f);
            welt(3, p, .1f, 1.1f, atan2f(-r.z, r.x), WHITE);
        }
        auto wuv = [](int i) { return Rectangle{i % 4 * .25f + .002f, i / 4 / 6.f + .0014f, .246f, .1639f}; };
        if (w)
            for (auto& n : noten)
                steht({n.p.x + sinf(n.t * .06f) * .5f, .9f + n.t * .022f, n.p.z}, .75f, sinf(n.t * .05f) * .25f,
                      wuv(1 + int(fabsf(n.p.x * 10)) % 2), mitA(WHITE, std::min(n.t / 12.f, (130 - n.t) / 40.f)));
        if (w)
            for (auto& d : w->dinge)
                if (d.art == DA::Klangkiste && d.fertig && d.t < 240)  // das Notenblatt schwebt heraus
                    steht({d.pos.x, 1.f + std::min(1.6f, d.t * .04f), d.pos.z}, std::min(1.7f, .4f + d.t * .03f),
                          sinf(d.t * .05f) * .1f, wuv(4), mitA(WHITE, (240 - d.t) / 30.f));
        rlEnd();
    }
    if (w && w->level) {
        rlSetTexture(tZeichen.id);
        rlBegin(RL_QUADS);
        for (auto& s : w->stuecke)
            if (s.lebt) {
                float f = std::min(1.f, s.t / 40.f), y = .75f + 6.f * f * (1 - f) + .1f * sinf(s.t * .12f);
                steht({s.pos.x, y, s.pos.z}, 1.9f, 0, zuv(6), mitA(SPF[s.fuer], .8f));
                steht({s.pos.x, y, s.pos.z}, .85f, sinf(s.t * .08f) * .2f, zuv(s.herz ? 0 : 3), WHITE);
            }
        for (auto& h : w->ha)
            if (h.lebt && h.fund == Fund::Nichts && h.t > 30)
                steht({h.pos.x, (h.saft ? 1.75f : 1.15f) + .08f * sinf(w->takt * .08f), h.pos.z}, h.saft ? .5f : .34f,
                      0, zuv(0), WHITE);
        for (auto& d : w->dinge)
            if ((d.art == DA::Saft || (d.art == DA::Luft && d.nr == 2)) && !d.fertig)
                steht({d.pos.x, 1.75f + .08f * sinf(w->takt * .08f), d.pos.z}, .5f, 0, zuv(0), WHITE);
        rlEnd();
    }
    rlSetTexture(tStaub.id);
    rlBegin(RL_QUADS);
    for (auto& e : eff)
        if (e.a == FA::Staub) {
            int b = std::min(7, int(e.t / e.dauer * 8));
            steht(e.p, e.gr, e.dreh * DEG2RAD, {(b % 4) * .25f + .001f, (b / 4) * .5f + .002f, .248f, .496f}, e.f);
        }
    rlEnd();
    rlPopMatrix();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
}
static bool ohneBoden = false, ohneBurg = false, ohnePyr = false, ohneRand = false, ohneStrand = false, ohneGlut = false, ohneMoor = false, ohneHoehle = false, ohneHimmel = false;  // kann die Grafik der Konsole nicht
bool (*viewWagt)(const char*) = [](const char*) { return true; };
static float kartenZeit = 0;
static bool himmelProbe = false;
static void strandMalen(const Matrix& vp, bool schatten, const float* staub, const Welt* w, const Fest& was, bool glut = false, bool wueste = false, bool sumpf = false, bool fels = false, bool oben = false) {
    glut = glut && !ohneGlut;
    const bool duenen = !glut && (w ? w->plan.wueste : wueste || bPlan.wueste);
    const bool hoehle = !glut && !duenen && !ohneHoehle && (fels || (w ? w->plan.hoehle : bPlan.hoehle));
    const bool himmel = !ohneHimmel && (himmelProbe || oben || (w ? w->plan.wolke : bPlan.wolke));
    const bool moor = !himmel && !glut && !duenen && !hoehle && !ohneMoor && (w ? w->plan.moor : sumpf || bPlan.moor);
    const int nr = himmel ? 5 : hoehle ? 4 : moor ? 3 : duenen ? 2 : glut;
    const Orte& o = himmel ? oHimmel : hoehle ? oHoehle : moor ? oMoor : duenen ? oWueste : glut ? oGlut : oStrand;
    licht(himmel ? pHimmel : hoehle ? pHoehle : moor ? pMoor : duenen ? pWueste : glut ? pGlut : pStrand, o, vp, schatten);
    rlSetUniform(o.staub, staub, RL_SHADER_UNIFORM_VEC4, SCHLEIER);
    const float tiefer[4] = {0, -tuTief, 0, 0};
    lage(o, tiefer, 1, 0);
    int t3 = 3;
    float flut[4], zeit[3] = {fmodf(w ? float(w->takt) * .03f : kartenZeit * 1.8f, 20 * PI), 0, 0};
    if (w) sfWasser(*w, zeit);
    strandFlut(w, flut);
    if (glut) glLava(w, flut, zeit);
    if (duenen) wsFlut(w, flut, zeit);
    if (himmel) zeit[1] = w && w->vzFliegt() ? w->zug.zog * .6f : 0;  // unter dem Vogelzug zieht das Land vorbei
    rlSetUniform(uKarte[2 + nr], &t3, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(uFlut[nr], flut, RL_SHADER_UNIFORM_VEC4, 1);
    rlSetUniform(uZeit[nr], zeit, RL_SHADER_UNIFORM_VEC3, 1);
    rlActiveTextureSlot(3);
    rlEnableTexture(tKarte.id);
    fest(was);
    rlActiveTextureSlot(3), rlDisableTexture();
}
static void bodenMalen(const Matrix& vp, bool schatten, const float* staub, float burgAb, bool sand = false) {
    const bool burg = burgAb < 1e8f && !ohneBurg, pyr = burg && sand && !ohnePyr;
    if (ohneBoden && !burg) {  // Notlösung: schlichte Wiese
        lage(oFest, NULLORT, 1, 0), fest(boden);
        return;
    }
    const Orte& o = pyr ? oPyr : burg ? oBurg : oBoden;
    licht(pyr ? pPyr : burg ? pBurg : pBoden, o, vp, schatten);
    rlSetUniform(o.staub, staub, RL_SHADER_UNIFORM_VEC4, SCHLEIER);
    lage(o, NULLORT, 1, 0);
    int t2 = 2, t3 = 3;
    rlSetUniform(pyr ? uPyr[0] : uWeg[burg], &t2, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(pyr ? uPyr[1] : uKarte[burg], &t3, RL_SHADER_UNIFORM_INT, 1);
    if (burg) rlSetUniform(pyr ? uPyr[2] : uBurg, &burgAb, RL_SHADER_UNIFORM_FLOAT, 1);
    rlActiveTextureSlot(2);
    rlEnableTexture(tWeg.id);
    rlActiveTextureSlot(3);
    rlEnableTexture(tKarte.id);
    fest(boden);
    for (int i : {3, 2}) rlActiveTextureSlot(i), rlDisableTexture();
}
// Gleich im ersten Bild, unsichtbar: jedes heikle Farbprogramm einmal benutzen. Stürzt die Konsole dabei ab, weiß der
// nächste Start, welches es war, und kommt ohne aus. So trifft es niemanden mitten im Spiel.
static void probe(const Matrix& vp, bool schatten) {
    const float klar[SCHLEIER * 4] = {};
    if (ohneBoden = !viewWagt("boden"); !ohneBoden) bodenMalen(vp, schatten, klar, 1e9f), viewWagt(nullptr);
    if (ohneBurg = !viewWagt("burg"); !ohneBurg) bodenMalen(vp, schatten, klar, 0), bodenMalen(vp, schatten, klar, -1e9f), viewWagt(nullptr);
    if (ohnePyr = !viewWagt("pyramide"); !ohnePyr) bodenMalen(vp, schatten, klar, -1e9f, true), viewWagt(nullptr);
    if (ohneStrand = !viewWagt("strand"); !ohneStrand) strandMalen(vp, schatten, klar, nullptr, boden), strandMalen(vp, schatten, klar, nullptr, boden, false, true), viewWagt(nullptr);
    if (ohneGlut = !viewWagt("glut"); !ohneGlut) strandMalen(vp, schatten, klar, nullptr, boden, true), viewWagt(nullptr);
    if (ohneMoor = !viewWagt("moor"); !ohneMoor) strandMalen(vp, schatten, klar, nullptr, boden, false, false, true), viewWagt(nullptr);
    if (ohneHoehle = !viewWagt("hoehle"); !ohneHoehle) strandMalen(vp, schatten, klar, nullptr, boden, false, false, false, true), viewWagt(nullptr);
    if (ohneHimmel = !viewWagt("himmel"); !ohneHimmel) himmelProbe = true, strandMalen(vp, schatten, klar, nullptr, boden), himmelProbe = false, viewWagt(nullptr);
    if (ohneRand = !viewWagt("rand"); !ohneRand) {
        std::vector<int> wer;
        for (auto& a : auf) wer.push_back(a.wer), a.wer = 1;
        umrisse(vp), viewWagt(nullptr);
        for (size_t i = 0; i < auf.size(); i++) auf[i].wer = wer[i];
    }
}
static void szene(const Welt* w, const Einstellung& e) {
    if (viewNurAnzeige) return;
    if (!w) kulissenWeg = bodenWeg = false;  // Karte, Buch und Titel haben immer Boden
    viewDreiecke = viewAufrufe = 0;
    static int bildNr = 0;
    const bool neu = bildNr < 3;
    bildNr += neu;
    auto spur = [&](const char* was) {
        if (neu || viewMisst) rlDrawRenderBatchActive(), viewSpur(was);
    };
    if (rSkal != e.aufloesung || rZahl != e.proben) {
        if (rSkal) UnloadRenderTexture(rBild), kernProbenWeg(rProben.id, rPuffer);
        rSkal = e.aufloesung, rZahl = e.proben;
        rBild = LoadRenderTexture(int(1280 * rSkal), int(720 * rSkal));
        SetTextureFilter(rBild.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(rBild.texture, TEXTURE_WRAP_CLAMP);
        int n = e.proben;
        rProben = rBild, rProben.id = kernProben(rBild.texture.width, rBild.texture.height, &n, rPuffer, 1);
        probenJe = std::max(1, n);
    }
    rlDrawRenderBatchActive();
    spur("Bild: Anfang");
    lichtkarte();
    if (viewMisst) spur("Bild: Lichtkarte");
    if (e.schatten) {
        schattenGrund(schattenKulisse({kam.target.x, kam.target.z}));
        if (viewMisst) spur("Bild: Schattenkopie");
        rahmen(fbS, 2048);
        rlEnableDepthTest();
        rlEnableShader(pFigS);
        rlSetUniformMatrix(oFigS.vp, mLicht);
        figuren(pFigS, oFigS, false);
        rlEnableShader(pFestS);
        rlSetUniformMatrix(oFestS.vp, mLicht);
        dinge(oFestS, false);
        rlDisableShader();
        rlDisableFramebuffer();
    }
    spur("Bild: Schatten");
    BeginTextureMode(rProben.id ? rProben : rBild);
    const bool freies = w && stkEng(*w);  // der Staubriese: unter den Helden liegt ganz Lichtental
    const Color himmel = freies ? Color{150, 196, 120, 255} : bLevel && bPlan.burg ? Color{44, 36, 66, 255}  // drinnen gibt es keinen Himmel
                                              : ColorLerp(bLevel && bodenWeg && !bPlan.hoehle ? Color{250, 170, 158, 255} : bLevel && bPlan.glut ? Color{244, 188, 150, 255} : bLevel && bPlan.hoehle ? Color{40, 34, 74, 255} : bLevel && bPlan.moor ? Color{178, 212, 190, 255} : bLevel && bPlan.wueste ? Color{160, 214, 238, 255} : Color{176, 214, 236, 255}, {34, 40, 84, 255}, std::min(1.f, dunkel * 1.2f));
    ClearBackground(himmel);
    if (bLevel && bodenWeg && !bPlan.hoehle) DrawRectangleGradientV(0, 0, rBild.texture.width, rBild.texture.height, {176, 160, 220, 255}, {255, 206, 176, 255}), rlDrawRenderBatchActive();  // Abendhimmel, von oben gesehen
    BeginMode3D(kam);
    const Vector3 vor = Vector3Normalize(Vector3Subtract(kam.target, kam.position));
    kRechts = Vector3Normalize(Vector3CrossProduct(vor, {0, 1, 0})), kOben = Vector3CrossProduct(kRechts, vor);
    Matrix vp = MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection());
    const auto karten = [] {
        rlActiveTextureSlot(4), rlEnableTexture(rLichter.texture.id);
        rlActiveTextureSlot(1), rlEnableTexture(tS);
    };
    karten();
    if (bildNr == 1 && neu) {
        probe(vp, e.schatten), ClearBackground(himmel);
        karten();
        spur("Bild: Probe");
    }
    licht(pFest, oFest, vp, e.schatten);
    licht(pFig, oFig, vp, e.schatten);
    figuren(pFig, oFig, true, 1);
    spur("Bild: Figuren");
    float st[SCHLEIER * 4] = {};
    if (bLevel)
        for (int i = 0; i < SCHLEIER; i++) {  // Kampfplätze, als letztes der Hügel mit der Spieluhr
            bool k = i < int(bPlan.kampf.size());
            if (!k && (i != SCHLEIER - 1 || !bPlan.uhr)) continue;
            if (k && bPlan.kampf[i].spiel >= SA::Talfahrt) continue;  // am Hang und auf dem Teich liegt kein Staub
            V2 m = k ? bPlan.kampf[i].f.mitte() : bPlan.uhrOrt + V2{0, 1.8f};
            float w[4] = {m.x, m.z, k ? laenge(bPlan.kampf[i].f.halb()) * 1.25f : 19.f, front[i]};
            memcpy(st + i * 4, w, sizeof w);
        }
    rlEnableShader(pFest);
    const auto saubere = [&] {  // Dinge, auf denen nie Staub liegt
        const float klar[SCHLEIER * 4] = {};
        rlSetUniform(oFest.staub, klar, RL_SHADER_UNIFORM_VEC4, SCHLEIER);
        dinge(oFest, true, 0);
    };
    if (bPlan.ohneWiese()) saubere();  // die große Scheibe zuerst: Was sie verdeckt, muss gar nicht erst gemalt werden
    rlSetUniform(oFest.staub, st, RL_SHADER_UNIFORM_VEC4, SCHLEIER);
    dinge(oFest, true, 1);
    if (viewMisst) spur("Bild: Scheibe");
    if (const float tiefer[4] = {0, -tuTief, 0, 0}; tuTief > 0) lage(oFest, tiefer, 1, 0);
    if (!kulissenWeg) kulissen(vp);
    if (tuTief > 0) lage(oFest, NULLORT, 1, 0);
    if (viewMisst) spur("Bild: Kulisse");
    if (!bPlan.ohneWiese()) saubere();
    spur("Bild: Dinge");
    if (bodenWeg)
        ;  // hoch über den Wolken
    else if (bPlan.strand && !ohneStrand)
        strandMalen(vp, e.schatten, st, w, boden, bPlan.glut);
    else
        bodenMalen(vp, e.schatten, st, freies ? 1e9f : bPlan.burg ? -1e9f : bPlan.burgAb, bPlan.pyramide);  // rechts davon Steinboden
    if (bPlan.strandAb < 1e8f && !ohneStrand) strandMalen(vp, e.schatten, st, w, bStrand);
    if (bGlut.vao && !ohneStrand) strandMalen(vp, e.schatten, st, w, bGlut, true);
    if (bWueste.vao && !ohneStrand) strandMalen(vp, e.schatten, st, w, bWueste, false, true);
    if (bMoor.vao && !ohneStrand) strandMalen(vp, e.schatten, st, w, bMoor, false, false, true);
    if (bHoehle.vao && !ohneStrand) strandMalen(vp, e.schatten, st, w, bHoehle, false, false, false, true);
    if (bHimmel.vao && !ohneStrand) strandMalen(vp, e.schatten, st, w, bHimmel, false, false, false, false, true);
    spur("Bild: Boden");
    if (w) heldenDurch(*w);
    if (!ohneRand) umrisse(vp);
    if (viewMisst) spur("Bild: Raender");
    figuren(pFig, oFig, true, 2);
    for (int i : {4, 1}) rlActiveTextureSlot(i), rlDisableTexture();
    rlActiveTextureSlot(0);
    rlDisableTexture();
    rlDisableShader();
    spur("Bild: Umrisse");
    effekte(w);
    EndMode3D();
    if (viewMisst) spur("Bild: Effekte gemalt");
    if (rProben.id) rlDrawRenderBatchActive(), kernAufloesen(rProben.id, rBild.id, rBild.texture.width, rBild.texture.height);
    EndTextureMode();
    spur("Bild: Effekte");
    auto R = [](RenderTexture2D& t) { return Rectangle{0, 0, float(t.texture.width), -float(t.texture.height)}; };
    if (e.unschaerfe)
        for (int i = 0; i < 4; i++) {
            RenderTexture2D &q = i % 2 ? rA : i ? rB : rBild, &z = i % 2 ? rB : rA;
            float d[2] = {i % 2 ? 0 : 1.25f / 640, i % 2 ? 1.25f / 360 : 0};
            BeginTextureMode(z);
            SetShaderValue(sWeich, uDir, d, SHADER_UNIFORM_VEC2);
            BeginShaderMode(sWeich);
            const float b = float(q.texture.width), h = float(q.texture.height);  // nur oben und unten, dazwischen bleibt das Bild scharf
            for (float ab : {0.f, .8f}) DrawTexturePro(q.texture, {0, (.8f - ab) * h, b, -.2f * h}, {0, ab * 360, 640, 72}, {}, 0, WHITE);
            EndShaderMode();
            EndTextureMode();
        }
    // Weit verteilte Gruppe: weniger Unschärfe, damit niemand am Rand verschwimmt
    float s = !e.unschaerfe       ? 0.f
              : w && w->plan.dorf ? .25f
              : w                 ? std::clamp(1.f - (kWeit - 28.f) / 7.f, .15f, 1.f)
                                  : 1.f;
    spur("Bild: Unschaerfe");
    BeginShaderMode(sEnde);
    SetShaderValue(sEnde, uStark, &s, SHADER_UNIFORM_FLOAT);
    const float toenung = w && tiTief > 0 ? -.5f * tiTief : nacht;
    SetShaderValue(sEnde, uNacht, &toenung, SHADER_UNIFORM_FLOAT);
    const float grau = w && w->plan.grau ? w->takt < 2 ? .9f : stkGrau : w ? 0 : buchGrau;  // im Staubschloss kommt die Farbe erst mit der Musik zurück
    SetShaderValue(sEnde, uGrau, &grau, SHADER_UNIFORM_FLOAT);
    SetShaderValueTexture(sEnde, uWeich, rB.texture);
    DrawTexturePro(rBild.texture, R(rBild), {0, 0, 1280, 720}, {}, 0, WHITE);
    EndShaderMode();
    spur("Bild: Welt fertig");
}
// Prüfstand: ein Held allein als weiße Fläche. Der Vergleich mit dem Bild zeigt, wie viel von ihm zu sehen ist
void viewMaske(int i) {
    ClearBackground(BLACK);
    BeginMode3D(kam);
    rlEnableShader(pRand);
    rlSetUniformMatrix(oRand.vp, MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
    rlDisableDepthTest();
    const float ton[4] = {1, 1, 1, 1}, rand[2] = {}, durch = 0;
    rlSetUniform(oRand.ton, ton, RL_SHADER_UNIFORM_VEC4, 1);
    rlSetUniform(uRand, rand, RL_SHADER_UNIFORM_VEC2, 1), rlSetUniform(uRandDurch, &durch, RL_SHADER_UNIFORM_FLOAT, 1);
    for (auto& a : auf) {
        if (a.held != i + 1) continue;
        rlSetUniform(oRand.ort, a.ort, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(oRand.skal, &a.skal, RL_SHADER_UNIFORM_FLOAT, 1);
        rlSetUniform(oRand.form, a.form, RL_SHADER_UNIFORM_VEC4, 1);
        rlSetUniform(oRand.kn, a.b->jetzt, RL_SHADER_UNIFORM_VEC4, a.f->knochen * 3);
        rlEnableVertexArray(a.f->vao);
        rlDrawVertexArrayElements(0, a.f->indizes, 0);
    }
    rlDisableVertexArray(), rlDisableShader(), rlEnableDepthTest();
    EndMode3D();
}
void viewText(const char* t, float x, float y, float g, Color f, int a) {
    if (zeileOben && a == 1 && x == 640 && y == 8 && ringWelt) t = zeileHalten(t, ringWelt->takt);
    Vector2 m = MeasureTextEx(schrift, t, g, 0);
    if (a) x -= a == 1 ? m.x / 2 : m.x;
    if (viewTextSpur && !spurStumm) viewTextSpur->push_back({t, {x, y, m.x, m.y}, g, f.a});
    Color s{40, 30, 60, (unsigned char)(f.a * .8f)};
    float o = std::max(1.5f, g * .05f);
    for (auto d : {Vector2{-o, 0}, {o, 0}, {0, -o}, {0, o * 1.6f}}) DrawTextEx(schrift, t, {x + d.x, y + d.y}, g, 0, s);
    DrawTextEx(schrift, t, {x, y}, g, 0, f);
}

static Vector3 heldOrt[4];  // hier wurde er zuletzt gezeichnet
static int heldTakt[4];
#include "klapper.h"
#include "kraftlauf.h"
#include "wege.h"
#include "schild.h"
#include "jux.h"
static std::string uhrzeit(int takte) { return TextFormat("%d:%02d", takte / TAKT / 60, takte / TAKT % 60); }
#include "wertung.h"
// So hoch liegt der Boden genau unter ihm, auch wenn er gerade darüber fliegt: Dort liegt sein Schatten, sonst steckt er unter dem Blatt
static float bodenDeck(const Welt& w, int i) {
    const V2 p = w.sp[size_t(i)].pos;
    float y = strandGrund(w, i) + pgDeck(w, i) + psDeck(w, i);
    if (w.plan.moor && !w.plan.wolke && !moReitet(w) && !w.nass[size_t(i)])
        if (const int b = w.blattBei(p); b >= 0) y += w.plan.blatt[size_t(b)].r > 5 ? qkHoch(w, p) : .13f - .9f * moTief[size_t(b) % moTief.size()];
    return y;
}
static void spielerBild(const Welt& w, int i) {
    auto& p = w.sp[i];
    if (schneeHeld(w, i) || heldWeg(w, i)) return;
    if (w.pjLaeuft() && w.jagd.r[size_t(i)].raus > PJ_PLUMPS / 2) return;  // vom Pony geplumpst, sitzt gleich blinkend wieder oben
    if (const int da = w.takt - daSeit[i]; da >= 0 && da < 52 && da / 4 % 2) return;  // eben aufgetaucht: Er blinkt
    auto& f = p.held == Held::Ritter && p.gelernt && p.wahl ? fig[5 + p.wahl] : figurVon(int(p.held));
    static Figur* war[4];
    if (war[i] != &f) bSp[i].anim = -1, war[i] = &f;  // andere Figur: nicht überblenden
    auto& b = bSp[i];
    auto A = [&](const char* n) { return f.finde(n); };
    float y = 0;
    float t = p.t;
    if (p.z == SZ::Blase || taSchlapp(w, i)) {
        pose(f, b, A("Sit_Floor_Idle"), w.takt * .4f, true);
        y = .65f + sinf(w.takt * .06f + i) * .15f;
    } else if (w.gewonnen)
        pose(f, b, A("Cheer"), w.takt * .4f + i * 7, true);
    else if (lrFaehrt(w) && w.loren.lore[size_t(i)].hau > 0)  // in der Lore: weit ausholen und durchziehen
        pose(f, b, A(HIEB[1]), hiebBild(1, float(18 - w.loren.lore[size_t(i)].hau)), false, .5f);
    else if (juPose(w, i, f, b)) {
    }
    else if (p.kraftlauf && kfPose(w, i, f, b)) {
    } else if (p.held == Held::Klapper && klPose(w, i, f, b)) {
    } else if (w.schlacht.warf[i] > 0 && p.z == SZ::Frei && w.spiel.art == SA::Schlacht)
        pose(f, b, A("Throw"), 9 + (16 - w.schlacht.warf[i]) * 1.1f, false, .5f);
    else if (w.chorLaeuft() && w.chor.schlug[size_t(i)] > 0 && p.z == SZ::Frei)
        pose(f, b, A("Throw"), 12 + float(14 - w.chor.schlug[size_t(i)]) * .9f, false, .5f);
    else if (w.chorLaeuft() && w.chor.fertig)
        pose(f, b, A("Cheer"), w.takt * .4f + float(i) * 7, true);
    else if (w.spiel.art == SA::Glocken && w.glocken.schlug[i] > 0 && p.z == SZ::Frei)
        pose(f, b, A("Throw"), 12 + (14 - w.glocken.schlug[i]) * .9f, false, .5f);
    else if (w.schlacht.ladung[i] > 5 && p.z == SZ::Frei && w.spiel.art == SA::Schlacht && !p.laeuft)
        pose(f, b, A("Throw"), std::min(8.f, w.schlacht.ladung[i] * .5f), false, .3f);
    else if (p.z == SZ::Stampf) {  // Arme hoch, Sprung, Rums
        pose(f, b, A("Cheer"), 6 + std::min(t, float(STAMPF_WIRK)) * .5f, false, .5f);
        if (t < STAMPF_WIRK) y = 1.5f * sinf(PI * t / STAMPF_WIRK);
    } else if (p.z == SZ::Angriff) {
        bool rund = p.held == Held::Ritter && p.voll && p.wahl != HAMMER && !(p.gelernt && p.wahl == WAECHTER);
        if (rund && t < WIRK_KRAFT)  // aufgeladen: weit ausholen, dann eine volle Drehung
            pose(f, b, A("2H_Melee_Attack_Spin"), t * 13.f / WIRK_KRAFT, false, .4f);
        else if (rund) {
            int a = A("2H_Melee_Attack_Spinning");
            pose(f, b, a, wirbelBild(t), true, .5f);
            spur(f, a, p.pos, p.blick, .92f * wgWaffe(w, i) * (p.gelernt ? 1.25f : 1.f), std::max(float(WIRK_KRAFT), t - 12),
                 std::min(t, 27.f), (31 - t) / 5, {255, 176, 60, 255}, wirbelBild);
        } else if (p.held == Held::Ritter && p.wahl == 1) {
            int k = p.kombo == 2, a = A(k ? "2H_Melee_Attack_Slice" : "2H_Melee_Attack_Chop");
            pose(f, b, a, hammerBild(k, t), false, .3f);
            float kopf = std::min(t, 21.f);
            spur(f, a, p.pos, p.blick, .92f * wgWaffe(w, i), std::max(12.f, kopf - 8), kopf, (28 - t) / 6, {255, 176, 60, 255},
                 [&](float x) { return hammerBild(k, x); });
        } else if (p.held == Held::Ritter && p.wahl == 2) {
            pose(f, b, A("1H_Melee_Attack_Stab"), stichBild(t), false, .4f);
            if (t >= 7 && t < 18) {  // Stoßspur: schmaler Keil nach vorn
                Band g, u;
                g.f = p.kombo == 3 || p.voll ? Color{255, 176, 60, 255} : Color{120, 190, 255, 255};
                g.f.a = (unsigned char)(255 * std::min(1.f, (18 - t) / 6));
                g.n = 8;
                float weit = (p.voll ? w.w.k.stich_weite : w.w.waffe[2].reichweite) * std::min(1.f, (t - 5) / 4);
                V2 q{-p.blick.z, p.blick.x};
                for (int n = 0; n < g.n; n++) {
                    float d = n / 7.f, br = .55f * (1 - d * d) * (.35f + .65f * d) + .03f;
                    V2 m = p.pos + p.blick * (.7f + (weit - .7f) * d) + q * .3f;
                    g.a[n] = {m.x - q.x * br, .95f, m.z - q.z * br};
                    g.b[n] = {m.x, .95f, m.z};
                    u.a[n] = {m.x + q.x * br, .95f, m.z + q.z * br};
                    u.b[n] = g.b[n];
                }
                u.f = g.f;
                u.n = g.n;
                baender.push_back(g);
                baender.push_back(u);
            }
        } else if (p.held == Held::Ritter) {
            int k = (p.kombo + 2) % 3, a = A(HIEB[k]);
            pose(f, b, a, hiebBild(k, t), false, .4f);
            float kopf = std::min(t, 12.f);
            spur(f, a, p.pos, p.blick, .92f * wgWaffe(w, i), std::max(3.f, kopf - 8), kopf, (18 - t) / 5,
                 k == 2 ? Color{255, 176, 60, 255} : Color{120, 190, 255, 255},
                 [&](float x) { return hiebBild(k, x); });
        } else if (p.held == Held::Schnitzer)
            pose(f, b, A("Dualwield_Melee_Attack_Chop"), trommelBild(t), false, .5f);
        else {
            int a = A(p.held == Held::Magier ? "Spellcast_Shoot" : "1H_Ranged_Shoot");
            pose(f, b, a, fernBild(t), false, .34f);
        }
    } else if (p.z == SZ::Schild)
        pose(f, b, A("Blocking"), w.takt * .4f, true, .3f);
    else if (p.z == SZ::Stoss)
        pose(f, b, A("Block_Attack"), 4 + t * 1.2f, false, .6f);
    else if (p.z == SZ::Kuppel)
        pose(f, b, A("Spellcast_Raise"), t * 1.5f, false, .4f);
    else if (p.z == SZ::Setzen)
        pose(f, b, A("2H_Melee_Attack_Chop"), setzBild(t), false, .5f);
    else if (p.z == SZ::Wurf) {
        pose(f, b, A("Throw"), p.voll ? 9 + t * 1.1f : std::min(9.f, t * .8f), false, .4f);
    } else if (p.z == SZ::Rolle) {
        if (p.held == Held::Ritter)
            pose(f, b, A("Blocking"), w.takt * .4f, true, .5f);
        else if (p.anvisiert >= 0 && punkt(p.rolle, p.blick) < .6f)  // Blick bleibt am Gegner: ein Satz zur Seite oder zurück
            pose(f, b, A("Jump_Idle"), w.takt * .5f, true, .6f);
        else
            pose(f, b, A("Rolle"), t, false, .6f);
    } else if (p.z == SZ::Luft && !(schlLaeuft(w) && w.spiel.t > 0)) {
        if (p.hagel > 0)
            pose(f, b, A("1H_Ranged_Aiming"), w.takt * .4f, true, .6f);
        else if (p.held == Held::Magier && p.schwebt > 0 && !p.schlag)  // segelt am Stab
            pose(f, b, A("Spellcast_Raise"), 14 + sinf(w.takt * .15f), false, .3f);
        else if (p.schlag)  // Waffe hoch, saust herunter
            pose(f, b, A("2H_Melee_Attack_Chop"), 12, false, .5f);
        else
            pose(f, b, A("Jump_Idle"), w.takt * .5f, true, .45f);
    } else if (p.z == SZ::Spezial) {
        if (p.held == Held::Schnitzer) {  // ausholen, ein großer Schlag auf den Boden
            const float u = t - TOTEM_WIRK;
            pose(f, b, A("Dualwield_Melee_Attack_Chop"), u < 0 ? 14 + std::max(-9.f, u * .75f) : 14 + u * .4f, false,
                 .5f);
        } else if (p.held != Held::Ritter) {
            int a = A("Spellcast_Raise");
            pose(f, b, a, f.a[a].n * t / 33.f, false, .3f);
        } else if (t < WIRBEL_AB)
            pose(f, b, A("2H_Melee_Attack_Spin"), t * 13.f / WIRBEL_AB, false, .4f);
        else if (t < WIRBEL_BIS) {
            int a = A("2H_Melee_Attack_Spinning");
            pose(f, b, a, wirbelBild(t), true, .5f);
            spur(f, a, p.pos, p.blick, .92f * wgWaffe(w, i), std::max(float(WIRBEL_AB), t - 9), t, 1, {255, 176, 60, 255}, wirbelBild);
        } else
            pose(f, b, A("Idle"), w.takt * .4f, true, .25f);
    } else if (p.z == SZ::Getroffen)
        pose(f, b, A("Hit_A"), t * .9f, false, .4f);
    else if (tauHaelt(w, i))  // beide Hände am Seil, der Ruck geht durch den ganzen Körper
        pose(f, b, A("2H_Melee_Attack_Chop"),
             w.tau.z == TZ::Schnauft && w.tau.ruck[i] ? 6 + 10 * std::min(1.f, (w.tau.t - w.tau.zugT[i]) / 12.f)
                                                      : 14 + .6f * sinf(w.takt * (w.tau.z == TZ::Stemmt ? .9f : .15f)),
             false, .3f);
    else if (p.rettet >= 0 || p.oeffnet >= 0)  // beide Hände an der Blase oder Truhe
        pose(f, b,
             A(p.held == Held::Ritter   ? "Block_Attack"
               : p.held == Held::Magier ? "Spellcast_Raise"
                                        : "Spellcast_Raise"),
             (p.held == Held::Ritter ? 9.f : 16.f) + sinf(w.takt * .3f) * 2, false, .2f);
    else if (p.ladung > 8 && !p.laeuft) {
        float l = std::min(1.f, p.ladung / 30.f);
        if (p.held == Held::Schuetze)
            pose(f, b, A("1H_Ranged_Aiming"), w.takt * .4f, true, .25f);
        else if (p.held == Held::Schnitzer)
            pose(f, b, A("Dualwield_Melee_Attack_Chop"), 9 * l + sinf(w.takt * .5f) * .3f, false, .25f);
        else if (p.held == Held::Magier)
            pose(f, b, A("Spellcast_Raise"), 14 * l + sinf(w.takt * .2f), false, .25f);
        else if (p.gelernt && p.wahl == HAMMER)
            pose(f, b, A("2H_Melee_Attack_Chop"), 13 * l, false, .25f);
        else if (p.gelernt && p.wahl == WAECHTER)
            pose(f, b, A("1H_Melee_Attack_Stab"), 6 * l, false, .25f);
        else
            pose(f, b, A("2H_Melee_Attack_Spin"), 9 * l, false, .25f);
    } else if (w.taLaeuft() && w.tauchen.fertig < TA_HOCH && w.tauchen.traegt[size_t(i)] < 0) {  // schwimmt: rudert, beim Stoß lang gestreckt
        pose(f, b, A(w.tauchen.stoss[size_t(i)] > 24 || w.tauchen.fertig ? "Cheer" : "Jump_Idle"), w.takt * (p.laeuft ? .9f : .4f) + i * 9, true, .3f);
    } else if (skRudert(w, i) > 0)
        pose(f, b, A("Jump_Idle"), w.takt * 1.6f + i * 9, true, .35f);  // Steinkugel, weit unten: die Arme rudern
    else if (p.laeuft) {
        V2 l = norm(p.vorher.weg);
        float vor = l.x * p.blick.x + l.z * p.blick.z, seit = l.z * p.blick.x - l.x * p.blick.z;
        pose(f, b,
             A(vor > .6f    ? "Running_A"
               : vor < -.6f ? "Walking_Backwards"
               : seit > 0   ? "Running_Strafe_Right"
                            : "Running_Strafe_Left"),
             schritt[i] * (vor < -.6f ? 1.4f : 1.f), true);
    } else if (schlLaeuft(w) && w.spiel.t > 0) {
        const auto& r = w.schlitten.r[i];  // sitzt, beim großen Satz und in der Kugel fliegen die Arme hoch
        pose(f, b,
             A(r.kugel || r.flug || w.schlitten.geplatzt ? "Cheer" : "Sit_Floor_Idle"),
             w.takt * .5f + i * 9, true, .3f);
    } else if (w.pjLaeuft() && w.spiel.t > 0) {
        const auto& s = w.jagd;
        const auto& r = s.r[i];
        if (r.raus)
            pose(f, b, A("Sit_Floor_Idle"), w.takt * .5f, true, .4f);
        else
            pose(f, b, A(r.hops >= 0 || r.voll || s.fertig || (s.z == 2 && s.t < 50) || r.wackelt ? "Cheer" : "Sit_Floor_Idle"), w.takt * .5f + i * 9, true, .3f);
    } else if (p.last >= 0 || w.gmTraegt(i) >= 0 || w.nbTraegt() == i || w.wurfTraegt(i) >= 0 || w.hofTraegt(i) >= 0 || (w.suLaeuft() && w.suppe.traegt[size_t(i)] >= 0) || (w.teLaeuft() && w.teller.traegt[size_t(i)] > 0) || (w.sgLaeuft() && w.strandgut.traegt[size_t(i)] >= 0) || (w.taLaeuft() && w.tauchen.traegt[size_t(i)] >= 0) || (w.lfLaeuft() && w.feuer.traegt[size_t(i)]) || w.eiTraegt(i) >= 0 || w.zgTraegt(i) >= 0)
        pose(f, b, A("Cheer"), 9, false, .3f);  // Arme hoch
    else if (w.roll.klebt[i] > 0)
        pose(f, b, A(p.vorher.angriff ? "Cheer" : "Sit_Floor_Idle"), w.takt * .4f + i * 9, true, .2f);  // sitzt oben auf der Schneekugel, reckt die Arme
    else if (const char* q = glPose(w, i))
        pose(f, b, A(q), w.takt * .6f + i * 9, true, .3f);
    else if (const char* t = wsPose(w, i))
        pose(f, b, A(t), w.takt * .6f + i * 9, true, .3f);
    else if (buInnen(w) && w.buddel.wer[size_t(i)].graebt > 0)
        pose(f, b, A("2H_Melee_Attack_Chop"), 9 + (14 - w.buddel.wer[size_t(i)].graebt) * 1.2f, false, .4f);
    else if (buInnen(w) && w.buddel.wer[size_t(i)].leer > 0 && !w.buddel.fertig)
        pose(f, b, A("2H_Melee_Attack_Chop"), 9 + (14 - w.buddel.wer[size_t(i)].leer) * 1.2f, false, .4f);
    else if (const char* t = buPose(w, i))
        pose(f, b, A(t), w.takt * .6f + i * 9, true, .3f);
    else if (const char* t = grPose(w, i))
        pose(f, b, A(t), w.takt * (t[0] == 'D' || t[0] == '2' ? .9f : .5f) + i * 9, true, .2f);
    else if (const char* t = psPose(w, i))
        pose(f, b, A(t), w.takt * .5f + i * 9, true, .2f);
    else if (const char* t = gbPose(w, i))
        pose(f, b, A(t), w.takt * .5f + i * 9, true, .2f);
    else if (const char* t = gkPose(w, i))
        pose(f, b, A(t), w.takt * .6f + i * 9, true, .3f);
    else if (w.plan.pilze && p.stemmt > 0 && w.riesenPilz(p.pos) >= 0)
        pose(f, b, A(p.y > .5f ? "Cheer" : "Jump_Idle"), w.takt * .6f + i * 9, true, .3f);
    else if (const char* m = moPose(w, i))
        pose(f, b, A(m), w.takt * .6f + i * 9, true, .3f);
    else if (w.spiel.art == SA::Ritt && !w.gewonnen && w.wellenPause < 70) {
        const auto& r = w.ritt.reiter[i];  // Hände hoch beim großen Hüpfer, sonst sitzt er
        pose(f, b, A(r.h.t >= 0 && r.gross ? "Cheer" : "Sit_Floor_Idle"), w.takt * .5f + i * 9, true, .3f);
    } else if (w.spiel.art == SA::Talfahrt && (w.fahrt.hops >= 0 || w.fahrt.schwung > 1))
        pose(f, b, A("Cheer"), w.takt * .5f + i * 9, true);  // Juhu!
    else if (wlStemmt(w, i))
        pose(f, b, A("Blocking"), w.takt * .4f, true, .4f);
    else
        pose(f, b, A("Idle"), w.takt * .4f + i * 9, true);
    const bool bald = p.kraft != Kr::Keine && p.kraftZeit < KRAFT_BALD && w.takt / 6 % 2;
    if (p.held == Held::Klapper) klArme(w, i, f, b);
    wgFigur(w, i, f, b);
    if (p.taucht) klKopfueber(f, b);
    if (klKegelt(w, i, f, b) || klGraebt(w, i, f, b) || kfLicht(w, i)) return;
    y += fahrtDeck(w) + rittDeck(w, i) + krakeDeck(w, i) + skDeck(w, i) + strandDeck(w, i) + tiefeDeck(w, i) + glDeck(w, i) + wsDeck(w, i) + moDeck(w, i) + pgDeck(w, i) + gbDeck(w, i) + psDeck(w, i) + grDeck(w, i);
    if (const auto v = w.fort(i)) y -= (w.plan.wolke || w.dfLaeuft() ? 5.f : 1.9f) * float(v.t * v.t) / float(WEG_SINKT * WEG_SINKT);  // hinunter
    V2 wo = p.pos;
    if (!schlSitzt(w, i, wo, y)) return;
    rollSitzt(w, i, wo, y);
    pjSitzt(w, i, y);
    if (w.spiel.art == SA::Talfahrt) y += sinf(fahrtNick(w)) * laengs(p.pos - w.karren.pos, w.karren.blick);
    y += p.y + kfHoch(w, i);
    if (p.hopps > 0) y += 1.4f * sinf(PI * p.hopps / 26.f);
    if (const float v = klSatz(w, i); v < 1) y += .95f * sinf(PI * v) - .5f * (1 - std::min(1.f, v * 5));
    if (p.kraft == Kr::Stern || bald) {  // goldener Schimmer, am Ende blinkt es
        ein(f, b, wo, y, p.z == SZ::Rolle && p.anvisiert < 0 ? p.rolle : p.blick, .92f * p.gross * buMass(w), bald ? WHITE : GLANZ,
            bald ? .55f : .42f + .16f * sinf(w.takt * .35f), viewKostuem[i]).wer = i + 1, auf.back().gold = p.gold;
        heldOrt[i] = {wo.x, y, wo.z}, heldTakt[i] = w.takt;
        return;
    }
    bool blink = p.schutz > 0 && p.z != SZ::Rolle && p.z != SZ::Spezial && p.z != SZ::Haufen && (p.schutz / 5) % 2;
    const bool drin = w.plan.burg && !w.plan.pyramide;  // Rüstung auf Steinboden: in der Burg leuchtet jeder Held warm und hat einen dickeren Rand
    auto& a = ein(f, b, wo, y, p.z == SZ::Rolle && p.anvisiert < 0 ? p.rolle : p.blick, .92f * p.gross * buMass(w) * (wlStemmt(w, i) ? 1.06f + .07f * sinf(w.takt * .35f) : 1.f), blink ? WHITE : drin ? Color{255, 236, 196, 255} : SPF[i],
                  blink ? .45f : drin ? .2f : 0, viewKostuem[i]);
    if (!blink && !drin && w.erwacht(i)) {  // die erwachte Rüstung schimmert
        const Vector4 g = ColorNormalize({255, 216, 112, 255});
        a.ton[0] = g.x, a.ton[1] = g.y, a.ton[2] = g.z, a.ton[3] = .1f + .06f * sinf(w.takt * .07f + float(i));
    }
    a.gold = p.gold, a.wer = p.sinkt || w.nass[size_t(i)] ? 0 : i + 1, heldOrt[i] = {wo.x, y, wo.z}, heldTakt[i] = w.takt;  // unter dem Sand hat er keinen Umriss
    if (p.sinkt) a.ort[3] += .35f * float(p.sinkt);
    static float wippe[4] = {};  // streckt sich in der Luft, staucht sich beim Landen
    wippe[i] = p.z == SZ::Luft ? std::clamp(p.vy * .016f, -.05f, .13f) : wippe[i] < 0 ? wippe[i] * .8f : 0;
    if (p.z == SZ::Frei && landTakt[i] >= 0 && w.takt - landTakt[i] < 12 && w.takt >= landTakt[i])
        wippe[i] = -.2f * (1 - (w.takt - landTakt[i]) / 12.f);
    if (p.z == SZ::Haufen && p.t > 18 && (!p.voll || p.t < 52)) a.form[1] = 1 + .16f * std::max(0.f, sinf((p.t % 24 - 10) * .9f)) * float(p.t % 24 > 10);  // klappert
    if (wippe[i] != 0 && p.z != SZ::Stampf) a.form[1] = 1 + wippe[i], a.form[0] = a.form[2] = 1 - wippe[i] * .6f;
    if (p.z == SZ::Luft && p.sturz > 0) {  // Runa stürzt mit dem Schwert voran, hinter ihr Funken
        a.form[1] = p.schwebt > 0 ? 1.18f : .84f, a.form[2] = p.schwebt > 0 ? .86f : 1.32f;
        static int streif[4] = {};
        if (p.schwebt <= 0 && streif[i] != w.takt)
            for (int k = streif[i] = w.takt, n = 0; n < 3 && k; n++) plus(FA::Funke, p.pos - p.blick * (.2f + n * .3f), y + .9f + n * .35f, 1.1f - .2f * n, 12, n % 2 ? WHITE : Color{255, 180, 60, 255});
    }
    if (p.z == SZ::Luft && p.held == Held::Magier && p.schwebt > 0 && !p.schlag) {  // Pimm segelt: der Stab glitzert, er schaukelt sacht
        a.form[3] = .14f * sinf(w.takt * .12f);
        static int glitz[4] = {};
        if (w.takt % 3 == 0 && glitz[i] != w.takt) glitz[i] = w.takt, plus(FA::Funke, p.pos + V2{zf() - .5f, zf() - .5f} * 1.2f, y + .1f, .5f, 22, farbe(elementVon(p)), {0, -.02f, 0});
    }
    if (p.z == SZ::Luft && p.saust > 0) {  // Luftsprint: lang und flach, hinter ihm Windstriche
        const float vor = fabsf(punkt(p.rolle, p.blick));
        a.form[2] = .88f + .4f * vor, a.form[0] = 1.28f - .4f * vor, a.form[1] = .9f;
        static int strich[4] = {};
        if (strich[i] != w.takt) strich[i] = w.takt, plus(FA::Staub, p.pos - p.rolle * .5f, y + .35f + .5f * zf(), .42f, 16, {255, 252, 240, 220}, {p.rolle.x * -.02f, .004f, p.rolle.z * -.02f}, zf() * 360), plus(FA::Funke, p.pos - p.rolle * .3f, y + .6f, .5f, 12, SPF[i]);
    } else if (p.z == SZ::Luft && p.luft >= 2 && !p.schlag)  // beim Doppelsprung dreht er sich einmal
        a.ort[3] += 6.283f * std::min(1.f, (w.takt - doppelTakt[i]) / 20.f);
    if (const float ru = skRudert(w, i); ru > 0) a.form[3] = (.1f + .16f * ru) * sinf(w.takt * (.25f + .2f * ru));  // er wankt, bevor er fällt
    if (w.juLaeuft() && w.jux.art == JU_HUEPFEN) {  // Drehtritt, und beim Aufkommen gehen die Knie in den Stoff
        if (w.jux.tritt[size_t(i)] > 4) a.ort[3] += 12.566f * float(24 - w.jux.tritt[size_t(i)]) / 20;
        if (w.jux.steht[size_t(i)] > 0) a.form[1] = .8f, a.form[0] = a.form[2] = 1.14f;
    }
    if (w.spiel.art == SA::Talfahrt)
        a.form[3] = w.fahrt.umgekippt ? .5f : -.38f * w.fahrt.lehnt[i];  // lehnt sich hinaus
    if (p.z == SZ::Stampf) {  // streckt sich beim Springen, staucht sich beim Aufkommen
        const float s = t < STAMPF_WIRK ? .1f * sinf(PI * t / STAMPF_WIRK) : -.24f * expf(-(t - STAMPF_WIRK) * .3f);
        a.form[1] = 1 + s, a.form[0] = a.form[2] = 1 - s * .6f;
    }
    if (!w.plan.stapf.empty()) hsFigur(w, i, a);
}
// Steuerkreuz als kleines Symbol, damit klar ist, womit man wechselt
static void kreuzBild(float x, float y, float g, Color c) {
    DrawRectangleRounded({x - g / 2, y - g / 6, g, g / 3}, .4f, 4, c);
    DrawRectangleRounded({x - g / 6, y - g / 2, g / 3, g}, .4f, 4, c);
}
// Runde Waffenauswahl um den Helden: Steuerkreuz hoch und runter dreht sie weiter
// Jeder Spieler hat eine Form und eine Zahl: über dem Kopf und unten in seinem Feld
static void spielerForm(int i, float x, float y, float r, float a) {
    static const int ECKEN[4] = {0, 4, 3, 4};
    static const float DREH[4] = {0, 45, -90, 0}, GR[4] = {1, 1.2f, 1.42f, 1.3f};
    const float ab = i == 2 ? r * .22f : 0;
    for (auto [d, c] : {std::pair{5.f, Color{40, 30, 62, 255}}, {2.6f, WHITE}, {0.f, SPF[i]}}) {
        const float g = (r + d * (.55f + r * .025f)) * GR[i];
        if (ECKEN[i])
            DrawPoly({x, y + ab}, ECKEN[i], g, DREH[i], mitA(c, a));
        else
            DrawCircleV({x, y}, g, mitA(c, a));
    }
    if (r > 8) viewText(TextFormat("%d", i + 1), x, y - r * .82f + ab * .6f, r * 1.6f, mitA(WHITE, a), 1);
}
// Zeichen über dem Kopf: klein und ruhig, im Gewusel und nach einem Ortswechsel groß und hüpfend
// Über dem anvisierten Gegner hüpft ein Pfeil in der Farbe des Helden, immer ganz vorn und nie verdeckt
static void zielZeichen(const Welt& w) {
    static int war[4] = {-1, -1, -1, -1}, seit[4] = {};
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        const int z = p.aktiv && !p.computer && p.z != SZ::Blase ? p.anvisiert : -1, merk = z < 0 ? -1 : z + (p.wund ? 1000 : 0);
        if (merk != war[i]) war[i] = merk, seit[i] = w.takt;
        if (z < 0 || !w.ge[z].lebt) continue;
        const auto& g = w.ge[z];
        const float neu = std::clamp(1 - float(w.takt - seit[i]) / 14, 0.f, 1.f), r = 15 + 16 * neu;  // springt groß ins Bild
        const V2 o = w.zielOrt(i);
        Vector2 m = bildOrt({o.x, p.wund ? 1.5f : 1.75f + 1.3f * g.dick, o.z}, kam);
        for (int k = 0; k < i; k++)
            if (w.sp[k].aktiv && !w.sp[k].computer && w.sp[k].anvisiert == z && laenge(w.zielOrt(k) - o) < .3f) m.x += 34;
        m.x = std::clamp(m.x, 40.f, 1240.f), m.y = std::clamp(m.y - 6 * fabsf(sinf(w.takt * .12f)), 70.f, 600.f);
        const auto pfeil = [&](float q, Color c) { DrawTriangle({m.x - q, m.y - q * .8f}, {m.x, m.y + q * 1.05f}, {m.x + q, m.y - q * .8f}, c); };
        pfeil(r + 7, {40, 30, 62, 255}), pfeil(r + 3, WHITE), pfeil(r - 1, SPF[i]);
    }
}
static Vector2 zeichenOrt[4];  // wo die Nummer gerade steht
static float zeichenR[4];
static void ichZeichen(const Welt& w) {
    static float gr[4];
    static int frisch[4];
    static Vector3 alt[4];
    static float seit[4];
    float X[4]{}, Y[4]{}, R[4]{}, weg[4]{};
    int alle = 0;
    for (auto& p : w.sp) alle += p.aktiv;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        const Vector3 o = heldOrt[i];
        if (!p.aktiv || w.takt - heldTakt[i] > 4 || w.takt < heldTakt[i]) {
            gr[i] = 0;
            continue;
        }
        if (Vector3Distance(o, alt[i]) > 1.8f) frisch[i] = 100;
        alt[i] = o;
        if (frisch[i] > 0) frisch[i]--;
        int eng = 0;
        for (auto& g : w.ge) eng += g.lebt && laenge(g.pos - V2{o.x, o.z}) < 3.2f;
        for (int k = 0; k < 4; k++) eng += k != i && w.sp[k].aktiv && laenge(w.sp[k].pos - V2{o.x, o.z}) < 1.4f;
        const bool taucht = w.taLaeuft() && !w.tauchen.fertig;
        const float soll = p.computer && heldDurch[i] > .2f ? .4f : taucht || eng > 2 || frisch[i] > 0 || w.takt < 200 || viewZeichenGross ? 1.f : alle > 1 ? .4f : 0.f;
        gr[i] += (soll - gr[i]) * .12f;
        if (gr[i] < .05f) continue;
        const Vector2 m = bildOrt({o.x, o.y + (taucht && w.tauchen.traegt[size_t(i)] >= 0 ? 3.2f : 2.15f) * p.gross, o.z}, kam);
        R[i] = 17 * gr[i];
        X[i] = m.x, Y[i] = m.y - R[i] - 9 * gr[i] - (gr[i] > .6f ? 5 * fabsf(sinf(w.takt * .11f + i)) : 0);
    }
    for (int rund = 0; rund < 4; rund++)  // stehen alle auf einem Haufen, rücken die Zeichen auseinander
        for (int i = 0; i < 4; i++)
            for (int k = i + 1; k < 4; k++) {
                const float d = X[k] + weg[k] - X[i] - weg[i], platz = (R[i] + R[k]) * 1.15f;
                if (R[i] <= 0 || R[k] <= 0 || fabsf(d) >= platz || fabsf(Y[k] - Y[i]) >= platz) continue;
                const float schub = (platz - fabsf(d)) * (d < 0 ? -.5f : .5f);
                weg[i] -= schub, weg[k] += schub;
            }
    for (int i = 0; i < 4; i++) {
        seit[i] += (weg[i] - seit[i]) * .2f;
        zeichenR[i] = R[i], zeichenOrt[i] = {X[i] + seit[i], Y[i]};
        if (R[i] <= 0) continue;
        const float x = X[i] + seit[i], y = Y[i], r = R[i];
        DrawTriangle({x - r * .6f, y + r * .85f}, {x - seit[i] * .3f, y + r * 1.75f}, {x + r * .6f, y + r * .85f}, {40, 30, 62, 255});
        tiefeRing(w, i, {x, y}, r);
        spielerForm(i, x, y, r);
    }
}
static void waffenRing(const Welt& w, int i) {
    auto& p = w.sp[i];
    float z = ringZeit[i], a = std::min(1.f, z / 10), auf = std::min(1.f, (50 - z) / 5 + .55f);
    Vector2 m = bildOrt({p.pos.x, .8f, p.pos.z}, kam);
    m.x = std::clamp(m.x, 120.f, 1160.f), m.y = std::clamp(m.y, 120.f, 510.f);
    DrawRing(m, 50 * auf, 112 * auf, 0, 360, 48, mitA({40, 30, 62, 95}, a));
    DrawRing(m, 110 * auf, 114 * auf, 0, 360, 48, mitA(SPF[i], a));
    int gew = p.wahl;
    const float dx[4] = {0, .87f, -.87f, 0}, dy[4] = {-1, .5f, .5f, 0};
    for (int k = 0; k < RICHTUNGEN; k++) {
        Spieler q = p;
        q.wahl = k;
        float x = m.x + dx[k] * 81 * auf, y = m.y + dy[k] * 81 * auf, g = (k == gew ? 62 : 42) * auf;
        DrawCircleV({x, y}, (k == gew ? 35 : 27) * auf, mitA(k == gew ? SPF[i] : Color{40, 30, 62, 200}, a));
        DrawTexturePro(tSymbol, sym(symbolWahl(q)), {x - g / 2, y - g / 2, g, g}, {}, 0,
                       mitA(WHITE, k == gew ? a : p.held != Held::Schnitzer && k >= p.waffen ? a * .25f : a * .8f));
        if (p.held != Held::Schnitzer && k >= p.waffen) DrawTexturePro(tWelt, wfeld(11), {x - 13, y - 13, 26, 26}, {}, 0, mitA(WHITE, a));
    }
}
struct Tafel {
    const char *name, *was;
};
static const Tafel WEG[HELDEN][3] = {{{"Klinge", "Voller Schlag wirbelt\nrund um dich herum"},
                                      {"Hammer", "Volles Erdbeben\nbetäubt ringsum"},
                                      {"Wächterin", "Schützt Freunde weit,\nlanger Speerstoß"}},
                                     {{"Feuer", "Gegner brennen nach,\nvoll: Feuerball"},
                                      {"Eis", "Friert Gegner ein,\nFreunde zerschlagen sie"},
                                      {"Licht", "Heilt Freunde und\nweckt sie viel schneller"}},
                                     {{"Scharfschütze", "Weiter Schuss, markiert\nGegner für alle"},
                                      {"Netzwerfer", "Netze halten Gegner\nfest, auch als Falle"},
                                      {"Bombenwerfer", "Große Bomben, die\nin drei zerspringen"}},
                                     {{"Donner", "Trommeln: Totems betäuben\nalle Gegner um sie herum"},
                                      {"Herz", "Totems heilen Freunde\nmitten im Kampf"},
                                      {"Kraft", "Totems machen Freunde\nstärker und schneller"}},
                                     {{"Werfer", "Voll geladen fliegen\nbeide Arme weit"},
                                      {"Schelm", "Der Haufen lockt weiter,\ndann ruft er: Buh!"},
                                      {"Kegler", "Voll geladen kegelt\nder Kopf geradeaus"}}};
#include "kammer.h"
static void ordenBild(const Welt& w) {
    static const struct {
        const char *name, *was;
        int bild;
    } O[9] = {{"Schild-Orden", "%d-mal geblockt", 10},       {"Retter-Orden", "%d-mal befreit", 17},
              {"Heil-Orden", "%d-mal geheilt", 21},          {"Staub-Orden", "%d Gegner besiegt", 19},
              {"Kombi-Orden", "%d Kombis im Team", 20},      {"Wurf-Orden", "%d-mal gut geworfen", 6},
              {"Herz-Orden", "Kaum getroffen worden", 13},   {"Team-Orden", "Immer dabei gewesen", 18},
              {"Trommel-Orden", "%d-mal gut getrommelt", 24}};
    auto a = auszeichnungen(w);
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv) continue;
        const int v[9] = {p.geblockt, p.befreit, p.geheilt, p.besiegt, p.kombis, p.fallen, 0, 0, p.pfahl};
        auto& o = O[a[i]];
        float x = 162 + i * 312.f, y = w.level ? 384 : 396;
        DrawRectangleRounded({x - 146, y, 292, 226}, .14f, 8, {40, 30, 62, 225});
        DrawRectangleRounded({x - 146, y, 292, 10}, 1, 6, SPF[i]);
        float g = 92 + 4 * sinf(w.takt * .08f + i);
        DrawTexturePro(tSymbol, sym(o.bild), {x - g / 2, y + 64 - g / 2, g, g}, {}, 0, WHITE);
        viewText(o.name, x, y + 114, 34, {255, 238, 170, 255}, 1);
        viewText(TextFormat(o.was, v[a[i]]), x, y + 152, 24, WHITE, 1);
        viewText(TextFormat("%d Punkte", w.punkte(i)), x, y + 184, 27, SPF[i], 1);
    }
}
static void herzen(int hp, int max, float x, float y, float g) {
    for (int k = 0; k < max / 2; k++) {
        int v = hp - k * 2;
        DrawTexturePro(tZeichen, zei(v >= 2 ? 0 : v == 1 ? 1 : 2), {x + k * g * .92f, y, g, g}, {}, 0, WHITE);
    }
}
// Halber Controller quer: vier Tasten, eine ist gemeint. 0 rechts, 1 links, 2 unten, 3 oben
static void punkte(float x, float y, int welche, Color c, float g = 1) {
    const float dx[4] = {10, -10, 0, 0}, dy[4] = {0, 0, 10, -10};
    for (int q = 0; q < 4; q++)
        DrawCircleV({x + dx[q] * g, y + dy[q] * g}, (q == welche ? 6.5f : 3.5f) * g,
                    q == welche ? c : Color{150, 140, 170, 255});
}
#include "ringe.h"
// Tamo erklärt sich beim Spielen: Womit er ein Totem baut, wann Trommeln es weckt, und dass Freunde draufhauen dürfen
static void totemZeichen(const Welt& w) {
    if (w.wahlZeit || w.wellenPause > 0 || !w.gegnerzahl()) return;
    auto ring = [](V2 pos, float hoch, int i, const char* text, int takt, int welche = 1) {
        const Vector2 m = bildOrt({pos.x, hoch, pos.z}, kam);
        tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 26, 190.f, 560.f)}, 0, viewArt[i] == 2, text, takt, false, welche);
    };
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        if (p.held == Held::Schnitzer) {
            if (totemRufe[i] >= 4 && !wechselTipp && !meldungZeit && !bossImBild(w))
                wechselTipp = true, melden(viewArt[i] == 2 ? "Tamo: SL holt ein anderes Totem!" : "Tamo: Steuerkreuz hoch, runter holt ein anderes Totem!", SPF[i], 260);
            if (totemRufe[i] >= 5 || p.last >= 0 || w.spiel.art != SA::Keins) continue;  // im Minispiel zählt nur dessen Regel
            bool nah = false;
            for (auto& g : w.ge)
                nah |= g.lebt && g.z != GZ::Schlaeft && g.z != GZ::Entsteht && !steht(g.art) && laenge(g.pos - p.pos) < w.w.k.pfahl_weit;
            if (!nah) continue;
            const int k = w.totemNah(i);
            const bool baut = k < 0 && !p.abwehrPause;  // noch keins da
            if (baut) ring(p.pos, 2.7f, i, "Totem bauen", int(w.takt), 3);
            if (!baut && k >= 0 && w.pf[size_t(k)].ruhe <= 0) ring(p.pos, 2.7f, i, "trommeln!", int(w.takt));
        } else if (totemHiebe[i] < 3)
            for (auto& q : w.pf)
                if (q.lebt && q.ruhe <= 0 && laenge(q.pos - p.pos) < 2.6f) {
                    ring(q.pos, q.riese ? 4.4f : 2.9f, i, "draufhauen!", int(w.takt));
                    break;
                }
    }
}
// Über jeder Blase steht, was zu tun ist: Hilferuf, in der Nähe die Taste Y mit rundem Balken
static void blasenBild(const Welt& w) {
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv || (p.z != SZ::Blase && p.fest <= 0)) continue;
        Vector2 m = bildOrt({p.pos.x, 3.1f, p.pos.z}, kam);
        m.x = std::clamp(m.x, 90.f, 1190.f), m.y = std::clamp(m.y - 16, 110.f, 560.f);
        if (p.z != SZ::Blase) {  // Wurzeln halten ihn: selbst losschlagen, oder ein Freund hilft
            if (p.computer)
                viewText("Hilfe!", m.x, m.y - 14 + sinf(w.takt * .12f) * 5, 38, SPF[i], 1);
            else
                tastenRing(m, 1 - p.fest / 180.f, viewArt[i] == 2, "schnell!", w.takt * 2, false, true);
            continue;
        }
        int helfer = -1;
        for (int k = 0; k < 4; k++)
            if (w.sp[k].aktiv && w.rettbar(k) == i && (helfer < 0 || w.sp[k].rettet == i)) helfer = k;
        bool frei = false;  // kann überhaupt jemand helfen?
        for (auto& q : w.sp) frei |= q.aktiv && q.z != SZ::Blase;
        if (helfer < 0 && p.rettung <= 0) {
            if (frei) viewText("Hilfe!", m.x, m.y - 14 + sinf(w.takt * .12f) * 5, 38, SPF[i], 1);
            continue;
        }
        tastenRing(m, p.rettung, helfer >= 0 && viewArt[helfer] == 2, p.hilfe > 0 ? "gleich!" : "halten!", w.takt,
                   p.hilfe > 0);
    }
}
void viewTasten(const char* t, float x, float y, float g, Color f, int a, int art) {
    if (!art)
        for (int v : viewArt) art |= v;
    if (!art) art = 1;
    std::vector<std::string> teile{""};
    for (const char* c = t; *c; c++)
        if (*c == ' ')
            teile.push_back("");
        else
            teile.back() += *c;
    const float L = g * .24f, R = g * .54f;
    auto taste = [](const std::string& q) {         // Reihenfolge wie in punkte()
        if (q == "Plus" || q == "Plus:") return 4;  // Starttaste
        if (q == "ZL") return 5;                    // Schulter: am halben Controller SR
        if (q.empty() || q.size() > 2 || (q.size() == 2 && q[1] != ':')) return -1;
        return q[0] == 'A' ? 0 : q[0] == 'Y' ? 1 : q[0] == 'B' ? 2 : q[0] == 'X' ? 3 : -1;
    };
    auto breit = [&](const std::string& q) {
        if (taste(q) == 4) return 2 * R + (viewPlus == 3 ? 2.2f * R : 0);
        if (taste(q) == 5) return 2.8f * R + (art == 3 ? 3 * R : 0);
        return taste(q) < 0 ? MeasureTextEx(schrift, q.c_str(), g, 0).x : 2 * R + (art == 3 ? 2.2f * R : 0);
    };
    float b = -L;
    for (auto& q : teile) b += breit(q) + L;
    if (a) x -= a == 1 ? b / 2 : b;
    if (viewTextSpur && !spurStumm) viewTextSpur->push_back({t, {x, y, b, g}, g, f.a});
    const struct Stumm { Stumm() { spurStumm++; } ~Stumm() { spurStumm--; } } stumm;
    for (auto& q : teile) {
        int k = taste(q);
        if (k < 0)
            viewText(q.c_str(), x, y, g, f);
        else if (k == 5)
            for (int s = 0, n = 0; s < 2; s++) {
                if (!(art & (s + 1))) continue;
                const Rectangle r{x + 3 * R * n++, y + g * .5f - R * .85f, 2.8f * R, 1.7f * R};
                DrawRectangleRounded({r.x - 2, r.y - 2, r.width + 4, r.height + 4}, .5f, 6, {235, 228, 250, 255});
                DrawRectangleRounded(r, .5f, 6, {72, 56, 110, 255});
                viewText(s ? "SR" : "ZL", r.x + r.width / 2, y + g * .13f, g * .74f, WHITE, 1);
            }
        else if (k == 4)
            for (int s = 0, n = 0; s < 2; s++) {
                if (!(viewPlus & (s + 1))) continue;
                const Vector2 m{x + R + 2.2f * R * n++, y + g * .5f};
                const float l = R * .52f, d = R * .16f;
                DrawCircleV(m, R + 2, {235, 228, 250, 255});
                DrawCircleV(m, R, {72, 56, 110, 255});
                DrawRectangleRec({m.x - l, m.y - d, 2 * l, 2 * d}, WHITE);
                if (!s) DrawRectangleRec({m.x - d, m.y - l, 2 * d, 2 * l}, WHITE);
            }
        else
            for (int s = 0, n = 0; s < 2; s++) {
                if (!(art & (s + 1))) continue;
                Vector2 m{x + R + 2.2f * R * n++, y + g * .5f};
                DrawCircleV(m, R + 2, {235, 228, 250, 255});
                DrawCircleV(m, R, {72, 56, 110, 255});
                if (s)
                    punkte(m.x, m.y, k, WHITE, R / 20);
                else {
                    Vector2 w = MeasureTextEx(schrift, q.substr(0, 1).c_str(), g * .84f, 0);
                    DrawTextEx(schrift, q.substr(0, 1).c_str(), {m.x - w.x / 2, m.y - g * .44f}, g * .84f, 0, WHITE);
                }
            }
        x += breit(q) + L;
    }
}
// Schilder: der Text steht über dem Schild, sobald jemand in der Nähe ist. Einzelne Großbuchstaben sind Tasten.
static void schilder(const Welt& w) {
    for (int i = 0; i < 4; i++)  // an Truhe und Laterne zählt nur der Ring mit der Taste
        if (w.sp[i].aktiv && w.dingBei(i) >= 0) return;
    const Ding* naechstes = nullptr;  // nur eines zugleich, sonst verdecken sie sich
    float weit = 5.5f;
    for (auto& d : w.dinge)
        for (int i = 0; i < 4 && d.art == DA::Schild; i++)
            if (w.sp[i].aktiv && laenge(w.sp[i].pos - d.pos) < weit) weit = laenge(w.sp[i].pos - d.pos), naechstes = &d;
    for (auto& d : w.dinge) {
        if (&d != naechstes || w.kampf >= 0 || meldungZeit > 0) continue;  // eine Meldung steht an derselben Stelle
        bool nah = false, quer = false, voll = false;
        for (int i = 0; i < 4; i++)
            if (w.sp[i].aktiv && laenge(w.sp[i].pos - d.pos) < 5.5f)
                nah = true, quer |= viewArt[i] == 2, voll |= viewArt[i] == 1;
        if (!nah) continue;
        std::vector<std::string> teile;
        std::string wort;
        for (char c : d.text + " ")
            if (c == ' ')
                teile.push_back(wort), wort.clear();
            else
                wort += c;
        auto taste = [](const std::string& t) {
            return t == "A" ? 0 : t == "Y" ? 1 : t == "B" ? 2 : t == "X" ? 3 : -1;
        };
        const float G = 34, L = 9;
        auto breit = [&](const std::string& t) {
            return taste(t) < 0 ? MeasureTextEx(schrift, t.c_str(), G, 0).x : 40.f + (quer && voll ? 44 : 0);
        };
        float ganz = -L;
        for (auto& t : teile) ganz += breit(t) + L;
        const float je = ganz > 1100 ? ganz / std::ceil(ganz / 1000) + 120 : ganz + 1;  // lange Texte auf mehrere Zeilen, alle etwa gleich lang
        std::vector<int> zeile;
        std::vector<float> lang{-L};
        for (auto& t : teile) {
            if (lang.back() > 0 && lang.back() + L + breit(t) > je) lang.push_back(-L);
            zeile.push_back(int(lang.size()) - 1), lang.back() += breit(t) + L;
        }
        const float b = *std::max_element(lang.begin(), lang.end()), h = float(lang.size() - 1) * 42;
        Vector2 m = bildOrt({d.pos.x, 2.1f, d.pos.z}, kam);
        m.x = std::clamp(m.x, b / 2 + 40, 1240 - b / 2), m.y = std::clamp(m.y - 34 - h, 112.f, 560.f);
        DrawRectangleRounded({m.x - b / 2 - 22, m.y - 30, b + 44, 60 + h}, .5f, 8, {96, 62, 40, 255});
        DrawRectangleRounded({m.x - b / 2 - 18, m.y - 26, b + 36, 52 + h}, .5f, 8, {255, 244, 214, 255});
        float x = 0;
        for (size_t n = 0; n < teile.size(); n++) {
            const auto& t = teile[n];
            if (!n || zeile[n] != zeile[n - 1]) x = m.x - lang[size_t(zeile[n])] / 2, m.y += n ? 42.f : 0.f;
            int k = taste(t);
            if (k < 0)
                DrawTextEx(schrift, t.c_str(), {x, m.y - 18}, G, 0, {72, 46, 40, 255});
            else {
                float kx = x + 20;
                if (voll || !quer) {
                    DrawCircleV({kx, m.y}, 20, {72, 56, 110, 255});
                    Vector2 g = MeasureTextEx(schrift, t.c_str(), 32, 0);
                    DrawTextEx(schrift, t.c_str(), {kx - g.x / 2, m.y - 17}, 32, 0, WHITE);
                    kx += 44;
                }
                if (quer) {
                    DrawCircleV({kx, m.y}, 20, {72, 56, 110, 255});
                    punkte(kx, m.y, k, WHITE);
                }
            }
            x += breit(t) + L;
        }
    }
}
// Truhe in Reichweite: dieselbe Taste und derselbe Ring wie beim Befreien
static void truhenBild(const Welt& w) {
    for (size_t k = 0; k < w.dinge.size(); k++) {
        auto& d = w.dinge[k];
        if (d.fertig) continue;
        int wer = -1;
        for (int i = 0; i < 4; i++)
            if (w.sp[i].aktiv && viewArt[i] && w.dingBei(i) == int(k) && (wer < 0 || w.sp[i].oeffnet == int(k)))
                wer = i;
        if (wer < 0 || (w.spiel.art == SA::Krake && (w.krake.frei || w.krake.niest > 0))) continue;  // satt: mehr Pfeffer braucht er nicht
        Vector2 m = bildOrt({d.pos.x, 2.1f, d.pos.z}, kam);
        m.x = std::clamp(m.x, 90.f, 1190.f), m.y = std::clamp(m.y - 16, 130.f, 560.f);
        tastenRing(m, d.auf, viewArt[wer] == 2, d.art == DA::Steine ? w.spiel.art == SA::Krake ? "Pfeffer holen!" : "Stein holen!" : d.art == DA::Katapult ? "laden!" : "halten!", w.takt, d.auf > 0);
    }
}
// Eine Laterne mit ihrem Loch. hell: 0 aus, 1 brennt
static void laterne(const Ding& d, float hell, float takt, bool loch) {
    float schwing = sinf(takt * .03f + d.pos.x) * .02f;
    stelle(hell > 0 ? T_LATERNE_AN : T_LATERNE, d.pos, 0, .35f + schwing, 1.2f, 0, {255, 240, 190, 255},
           hell > 0 ? .25f : 0);
    if (loch) stelle(hell > 0 ? T_LOCH_ZU : T_LOCH, d.loch, 0, d.pos.x, hell > 0 ? 1.f : 1.12f);
    if (hell > 0) leuchte(d.pos + V2{.5f, .3f}, 7.5f, hell * (.95f + .04f * sinf(takt * .13f + d.pos.z)));
}
static void uhr() {
    if (bPlan.uhr) stelle(T_UHR, bPlan.uhrOrt, 0, 0, 1.25f);
}
// Im Kampf: wie viele Laternen brennen, und über jeder dunklen hüpft ein Zeichen
static void laternenZahl(const Welt& w) {
    int alle = 0, an = 0;
    for (auto& d : w.dinge)
        if (d.art == DA::Laterne && d.platz == w.kampf && w.gilt(d)) alle++, an += d.fertig;
    if (!alle || (w.spiel.art == SA::Wuermchen && bannerZeit > 0 && bannerOben)) return;  // erst die Überschrift
    for (int i = 0; i < alle; i++)
        DrawTexturePro(tWelt, wfeld(9), {640 + (i - alle * .5f) * 42.f, 66, 40, 40}, {}, 0,
                       i < an ? WHITE : Color{120, 116, 160, 210});
    if (w.wellenPause > 0 || w.wahlZeit || w.spiel.art == SA::Wuermchen) return;
    for (size_t k = 0; k < w.dinge.size(); k++) {
        auto& d = w.dinge[k];
        if (d.art != DA::Laterne || d.platz != w.kampf || d.fertig || !w.gilt(d) || d.auf > 0) continue;
        bool nah = false;
        for (int i = 0; i < 4; i++) nah |= w.sp[i].aktiv && viewArt[i] && w.dingBei(i) == int(k);
        if (nah) continue;
        Vector2 m = bildOrt({d.pos.x + .3f, 3.1f, d.pos.z}, kam);
        float x = std::clamp(m.x, 50.f, 1230.f), y = std::clamp(m.y - 14, 130.f, 590.f) + 6 * sinf(w.takt * .1f);
        DrawCircleV({x, y}, 27, {255, 214, 84, 235});
        DrawCircleV({x, y}, 23, {52, 42, 92, 245});
        DrawTexturePro(tWelt, wfeld(9), {x - 19, y - 20, 38, 38}, {}, 0, WHITE);
    }
}
static void dingeBild(const Welt& w) {  // alles, was im Level steht
    uhr();
    lampenZahl = 0;
    if (dunkel > 0 && !w.plan.rund)
        for (auto& p : w.sp)  // jeder Held trägt ein kleines Licht, damit ihn niemand aus den Augen verliert (die Drehscheibe ist hell genug)
            if (p.aktiv) leuchte(p.pos, 4.4f, .34f);
    burgFackeln(kMitte, w.takt), tafelKerzen(kMitte, w.takt);
    int nr = 0;
    for (auto& d : w.dinge) {
        float dr = d.dreh * DEG2RAD;
        if (d.art == DA::Krake) {
            krakeBild(w, d);
            continue;
        }
        if (laenge(d.pos - V2{kam.target.x, kam.target.z}) > 34 && !d.pendelt) {
            nr += d.art == DA::Platte;
            continue;
        }
        if (oaDing(w, d) || bruchDing(w, d) || fallenDing(w, d) || podestDing(w, d) || schneeDing(w, d) || lichtDing(w, d) || rollenDing(w, d) || schlachtDing(w, d) || yetiDing(w, d) ||
            riesenDing(w, d) || waldDing(w, d) || ballDing(w, d) || katapultDing(w, d))
            continue;
        switch (d.art) {
            case DA::Haufen:
                if (!d.fertig) {
                    float p = 1 + .035f * sinf(w.takt * .06f + d.pos.x * 3 + d.pos.z);
                    stelle(T_HAUFEN, d.pos, 0, d.pos.x * 1.7f + d.pos.z, p);
                }
                break;
            case DA::Laterne:
                if (w.gilt(d))
                    laterne(d, d.fertig ? std::min(1.f, .4f + d.t / 24.f) + std::max(0.f, .9f - d.t / 22.f) : 0,
                            float(w.takt), d.platz >= 0);
                break;
            case DA::Keks:
                if (!d.fertig)
                    stelle(T_KEKS, d.pos, .12f + .08f * sinf(w.takt * .06f), sinf(w.takt * .025f) * .7f, 1.05f);
                break;
            case DA::Baum:
                baumBild(w, d);
                break;
            case DA::Busch:
                buschBild(w, d);
                break;
            case DA::Schild:
                stelle(T_SCHILD, d.pos, 0, dr, 1.15f);
                break;
            case DA::Platte: {
                bool gilt = nr++ < w.platten(), an = d.wer >= 0 || (d.fertig && gilt);
                if (gilt || w.torOffen)
                    stelle(an ? T_PLATTE_AN : T_PLATTE, d.pos, an ? -.05f : 0, 0, 1, 0, SPF[std::max(0, d.wer)],
                           d.wer >= 0 ? .25f : 0);
                break;
            }
            case DA::Tor:
                if (!d.fertig || d.t < 100) {
                    float t = d.fertig ? d.t / 100.f : 0;
                    stelle(T_TOR, d.pos, -4.6f * t * t, PI / 2, 1.42f);
                }
                break;
            case DA::Saft:
                if (!d.fertig) stelle(T_FLASCHE, d.pos, .05f, w.takt * .02f, 1.55f, 0, {250, 80, 110, 255}, .62f);
                break;
            default: {
                bool gold = d.art == DA::Goldtruhe, klang = d.art == DA::Klangkiste;
                Color t{80, 170, 255, 255};
                float g = gold    ? 1.12f
                          : klang ? .92f
                                  : 1,
                      wippe = d.fertig || d.auf <= 0 ? 0 : sinf(w.takt * .9f) * .05f,
                      auf = d.fertig ? std::min(1.f, d.t / 16.f) : d.auf * .12f;
                auf = auf * (2 - auf);
                stelle(gold ? T_GOLD : T_TRUHE, d.pos, 0, dr + wippe, g, 0, t, klang ? .38f : 0);
                V2 s{sinf(dr + wippe) * -.565f * g, cosf(dr + wippe) * -.565f * g};
                stelle(gold ? T_GOLDDECKEL : T_DECKEL, d.pos + s, .5f * g, dr + wippe, g, -1.75f * auf, t,
                       klang ? .38f : 0);
            }
        }
    }
}
void viewZeichne(const Welt& w, const Einstellung& e, bool anzeige) {
    ringWelt = &w, rufe.clear();
    kulissenWeg = sfSegelt(w) || tpFliegt(w) || lrFaehrt(w) || dfFliegt(w) || stkEng(w) || hsInnen(w) || gmInnen(w) || dnInnen(w) || vonVorn(w), bodenWeg = dfFliegt(w) || dnInnen(w) || vonVorn(w);
    auf.clear();
    baender.clear();
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv) {
            const size_t von = auf.size();
            spielerBild(w, i);
            for (size_t q = von; q < auf.size(); q++) auf[q].held = i + 1;
            if (viewOhne >> i & 1) auf.erase(auf.begin() + long(von), auf.end());
        } else
            bSp[i].anim = -1;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        auto& b = bGe[i];
        if (!g.lebt || steht(g.art) || g.art > Art::Zauberer || g.steckt > 0 || w.imDorf()) {  // die Puppe steht in dorf.h
            b.anim = -1;
            continue;
        }
        const bool zwilling = stkZwilling(w);  // sieht aus wie ein Held, aber aus Staub
        auto& f = zwilling ? figurVon(std::array{2, 0, 1}[size_t(g.art)]) : fig[3 + int(g.art)];
        auto A = [&](const char* n) { return f.finde(n); };
        float gr = (g.art == Art::Krieger ? 1.22f : .88f) * (g.riese ? 1 + g.dick * 1.9f : 1.f) * g.mal;
        if (zwilling) {
            const bool haut = g.z == GZ::Ansage || (g.z == GZ::Pause && g.t < 22 && g.dauer >= 30), zaubert = g.art == Art::Zauberer;
            const float rel = g.z == GZ::Ansage ? float(g.t - g.dauer) : float(g.t);
            if (haut && g.art == Art::Knochling) pose(f, b, A("Throw"), std::clamp(9 + rel * 1.1f, 0.f, 22.f), false, .6f);
            else if (haut) pose(f, b, A(zaubert ? "Spellcast_Shoot" : "1H_Melee_Attack_Chop"), zaubert ? (rel < 0 ? 8.f * float(g.t) / float(g.dauer) : 8 + rel * .6f) : gegnerHieb(rel, g.z == GZ::Ansage ? g.dauer : 40), false);
            else if (g.z == GZ::Betaeubt || (g.z == GZ::Pause && g.dauer < 30)) pose(f, b, A("Hit_A"), 5 + sinf(g.t * .2f) * 2, false);
            else if (entsteht(g) || g.z == GZ::Pause || g.z == GZ::Schlaeft) pose(f, b, A("Idle"), w.takt * .4f + i * 5, true);
            else pose(f, b, A("Running_A"), schritt[4 + i] * .8f + i * 5, true);
        } else if (g.z == GZ::Schlaeft) {  // liegt halb in der Erde und klappert im Schlaf
            int a = A("Spawn_Ground_Skeletons");
            pose(f, b, a, f.a[a].n * (.3f + .012f * sinf(w.takt * .05f + i)), false);
        } else if (entsteht(g)) {
            int a = A("Spawn_Ground_Skeletons");
            pose(f, b, a, f.a[a].n * g.t / 46.f, false);
        } else if (g.z == GZ::Ansage) {
            int a = A(g.art == Art::Zauberer ? "Spellcast_Shoot" : "1H_Melee_Attack_Chop");
            float rel = g.t - g.dauer;
            pose(f, b, a, g.art == Art::Zauberer ? 8.f * g.t / g.dauer : gegnerHieb(rel, g.dauer), false);
            if (g.art != Art::Zauberer && rel > -5)
                spur(f, a, g.pos, g.blick, gr, -5, rel, .8f, {255, 110, 80, 255},
                     [&](float x) { return gegnerHieb(x, g.dauer); });
        } else if (g.z == GZ::Betaeubt)
            pose(f, b, A("Hit_A"), 5 + sinf(g.t * .2f) * 2, false);
        else if (g.z == GZ::Pause) {
            if (g.dauer < 30)
                pose(f, b, A("Hit_A"), g.t * .8f, false, .5f);
            else if (g.t < 22) {
                int a = A(g.art == Art::Zauberer ? "Spellcast_Shoot" : "1H_Melee_Attack_Chop");
                pose(f, b, a, g.art == Art::Zauberer ? 8 + g.t * .6f : gegnerHieb(g.t, 40), false, .6f);
                if (g.art != Art::Zauberer)
                    spur(f, a, g.pos, g.blick, gr, std::max(-5.f, g.t - 6.f), std::min(g.t, 3), (9 - g.t) / 7.f,
                         {255, 110, 80, 255}, [](float x) { return gegnerHieb(x, 40); });
            } else
                pose(f, b, A("Idle"), w.takt * .4f + i * 5, true);
        } else
            pose(f, b, A("Walking_D_Skeletons"), schritt[4 + i] + i * 5, true);
        bool ans = g.z == GZ::Ansage && g.dauer - g.t < 14 && g.eis <= 0;
        if (g.blitz > 0) gr *= 1 + .16f * sinf(g.blitz * .39f);  // Treffer: Gegner bläht sich kurz auf
        auto& a = ein(f, b, g.pos, hopsHoch(g) - wsTief(g), g.blick, gr,
                      g.blitz > 0                     ? WHITE
                      : ans                           ? Color{255, 110, 80, 255}
                      : g.brand && !g.frost && !g.eis ? Color{255, 130, 50, 255}
                                                      : Color{130, 200, 255, 255},
                      g.blitz > 0   ? .85f * g.blitz / 8
                      : ans         ? .35f
                      : g.eis > 0   ? .68f
                      : g.brand > 0 ? .22f
                      : g.frost > 0 ? .35f
                                    : 0);
        if (const float k = plattheit(g); k > 0) a.form[0] = a.form[2] = 1 + .5f * k, a.form[1] = 1 - .8f * k;
        if (nurLuft(g)) a.luft = true, a.form[0] *= 1 + .05f * sinf(w.takt * .13f + i) + .04f * sinf(w.takt * .31f + i * 2);  // flimmert, ohne Schatten
        if (g.riese) a.ton[3] = std::min(a.ton[3], .42f);
        if (zwilling && a.ton[3] < .3f) a.ton[0] = .66f, a.ton[1] = .54f, a.ton[2] = .8f, a.ton[3] = .62f;
        if (zwilling && g.z == GZ::Entsteht) a.form[1] = std::min(1.f, .05f + g.t / 40.f), a.form[0] = a.form[2] = 1.3f - .3f * std::min(1.f, g.t / 40.f);
        if (g.riese && g.z == GZ::Betaeubt) {  // sitzt nach dem Plumps gestaucht da und wackelt
            a.form[1] = .74f + .05f * sinf(g.t * .25f), a.form[0] = a.form[2] = 1.14f;
        }
    }
    meisterFigur(w), ritterFigur(w);
    takteSeit = 0;
    lagen.clear();
    klTeile(w), kfTeile(w);
    pfahlBild(w), kraftBild(w), rollBild(w);
    if (w.level) {
        sperrenBild(w);
        dingeBild(w);
        rittBild(w);
        buschBild(w);
        brueckeBild(w);
        tauBild(w);
        schneeBild(w);
        lichtBild(w);
        rollenBild(w);
        schlachtBild(w);
        glockenBild(w);
        fussBild(w);
        fussFiguren(w);
        wuBild(w);
        dsBild(w), gwBild(w), suBildAlles(w), teBild(w), loBild(w), mbBild(w), gaBild(w);
        skBild(w), juBild(w), kristallBild(w);
        krBild(w), ogBild(w), hofBild(w), abBild(w);
        scherbenBild();
        yetiGefahren(w), pjBild(w), ritterBild(w), leuchterBild(w), schildflugBild(), strandBild(w), tiefeBild(w), leuchtBild(w), sfBild(w), goKugeln(w), sandburgBild(w), glBild(w), wsBild(w), moBild(w), lohnBild(w), nbBild(w), hsBild(w), qkBild(w), hlBild(w), gmSzene(w);
        schlBild(w);
        if (w.spiel.art == SA::Talfahrt)
            fahrtBild(w);
        else
            karrenLage(w);
        for (int i = 0; i < MAX_GEGNER; i++) {
            const size_t vorher = lagen.size();
            if (w.ge[i].lebt && w.ge[i].steckt > 0) continue;  // davon sieht man nur die Beine
            versunken = w.ge[i].lebt ? wsTief(w.ge[i]) : 0;
            if (w.ge[i].lebt && (w.ge[i].art == Art::Robbe || w.ge[i].art == Art::Wicht))
                schneeGegner(w, i);
            else if (w.ge[i].lebt && w.ge[i].frosch)
                froschBild(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Schleim)
                schleimBild(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Kobold)
                koboldBild(w, i);
            else if (w.ge[i].lebt && (w.ge[i].art == Art::Krabbe || w.ge[i].art == Art::Buddler))
                strandTier(w, i);
            else if (w.ge[i].lebt && (w.ge[i].art == Art::Murmel || w.ge[i].art == Art::Kaefer))
                glTier(w, i);
            else if (w.ge[i].lebt && (w.ge[i].art == Art::Skorpion || w.ge[i].art == Art::Loewe || w.ge[i].art == Art::Mumie))
                wsTier(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Kroko)
                moTier(w, i);
            else if (w.ge[i].lebt && (nbTierBild(w, i) || qkTierBild(w, i) || zpTierBild(w, i) || hlTierBild(w, i) || pgTierBild(w, i) || gbTierBild(w, i) || psTierBild(w, i) || woTierBild(w, i))) {}
            else if (w.ge[i].lebt && w.ge[i].art >= Art::Troll && w.ge[i].art <= Art::Schatz)
                grosseTier(w, i);
            else if (w.ge[i].lebt && w.ge[i].art >= Art::Lunte && w.ge[i].art <= Art::Golem)
                wildeTier(w, i);
            else if (w.ge[i].lebt && w.ge[i].art > Art::Kobold && int(w.ge[i].art) < ARTEN)
                bandeBild(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Wurzel)
                wurzelBild(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Berg)
                bergBild(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Ball)
                ballBild(w, i);
            else if (w.ge[i].lebt && w.ge[i].art == Art::Wagen)
                wagenBild(w, i);
            if (w.ge[i].lebt) plattDruecken(w.ge[i], vorher), gegnerMal(w.ge[i], vorher);
        }
        versunken = 0;
        steinBild(w);
        lastBild(w);
        lagerBild(w);
        torLage(w);
        riesenGefahr(w);
        size_t ab = lagen.size();
        bossBild(w);
        bossDurch(w, ab);
        zielHelfer(w), astflugBild();
        kroneFrei(w);
        aepfelBild(w);
        sternschnuppen(w), klTorten(w);
        arenaLicht(w), portalBild(w), starkBild(w), grosseFlug(w), diamanten(w), kraftsteine(w);
    }
    helferBild(w);
    if (w.imDorf()) dorfLeute(w);
    szene(&w, e);
    if (!anzeige) return;
    int n = 0;
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv) continue;
        n++;
        float x = 24 + i * 312.f, y = 640;
        DrawRectangleRounded({x - 8, y - 8, 292, 76}, .45f, 8, {40, 30, 62, 165});
        DrawRectangleRounded({x - 8, y - 8, 12, 76}, 1, 6, SPF[i]);
        spielerForm(i, x + 27, y + 9, 11);
        viewText(viewAbgegeben[i] ? "Computer" : HN[int(p.held)], x + 48, y - (viewAbgegeben[i] ? 1.f : 5.f), viewAbgegeben[i] ? 18 : 25,
                 SPF[i]);
        float hg = std::min(33.f, 198.f / (p.maxLeben / 2 * .92f));
        if (p.z == SZ::Blase) {
            viewText(p.hilfe > 0 ? "Gleich frei!" : "In der Blase", x + 14, y + 26, 27, {190, 230, 255, 255});
            DrawRectangleRounded({x + 14, y + 54, 180, 8}, 1, 6, {100, 92, 128, 255});
            if (p.rettung > .03f)
                DrawRectangleRounded({x + 14, y + 54, 180 * std::min(1.f, p.rettung), 8}, 1, 6, {130, 255, 150, 255});
        } else if (p.maxLeben > 24) {  // so viele kleine Herzen kann keiner mehr zählen: ein Balken
            herzen(2, 2, x + 8, y + 28, 32);
            DrawRectangleRounded({x + 42, y + 34, 150, 20}, 1, 8, {92, 70, 92, 255});
            if (p.leben > 0) DrawRectangleRounded({x + 42, y + 34, std::max(20.f, 150.f * p.leben / p.maxLeben), 20}, 1, 8, {240, 74, 92, 255});
            viewText(TextFormat("%d", (p.leben + 1) / 2), x + 117, y + 29, 26, WHITE, 1);
        } else
            herzen(p.leben, p.maxLeben, x + 10, y + 44 - hg / 2, hg);
        bool ein = viewArt[i] == 2, mensch = viewArt[i] != 0;
        float ruck = leerZeit[i] > 0 ? sinf(leerZeit[i] * 1.3f) * 4 : 0;
        for (int s = 0; s < 2; s++) {  // Sterne füllen sich von unten nach oben
            float v = std::clamp((p.energie - 50 * s) / 50.f, 0.f, 1.f), g = v >= 1 ? 34 + 3 * sinf(w.takt * .12f) : 30,
                  mx = x + 148 + s * 33.f + ruck, my = y + 9, h = v >= 1 ? 1 : .12f + v * .76f;
            DrawTexturePro(tZeichen, zei(4), {mx - g / 2, my - g / 2, g, g}, {}, 0, WHITE);
            auto q = zei(3);
            q.y += q.height * (1 - h);
            q.height *= h;
            DrawTexturePro(tZeichen, q, {mx - g / 2, my - g / 2 + g * (1 - h), g, g * h}, {}, 0,
                           v >= 1 ? WHITE : Color{225, 190, 150, 255});
        }
        // Rechts: die eigene Richtung mit A, daneben Schild, Kuppel oder Wurf mit B und Wartezeit
        float wg = 36 + wechselZeit[i] * .25f;
        if (p.kraft != Kr::Keine)
            kraftRing(x + 230, y + 10, 19, p, w.takt);
        else
            DrawTexturePro(tSymbol, sym(symbolAngriff(p)), {x + 230 - wg / 2, y + 10 - wg / 2, wg, wg}, {}, 0, WHITE);
        float rest = p.schildAus ? float(p.schildAus) / w.w.k.schild_aus : std::clamp(float(p.abwehrPause) / w.abwehrZeit(i), 0.f, 1.f);
        auto q = sym(symbolAbwehr(p));
        DrawTexturePro(tSymbol, q, {x + 247, y - 8, 36, 36}, {}, 0, rest > 0 ? Color{110, 100, 130, 200} : WHITE);
        q.y += q.height * rest;
        q.height *= 1 - rest;
        DrawTexturePro(tSymbol, q, {x + 247, y - 8 + 36 * rest, 36, 36 * (1 - rest)}, {}, 0, WHITE);
        rucksackFach(w, i, x, y);
        if (mensch) {
            Color c{255, 236, 170, 255}, t = rest > 0 ? Color{150, 140, 170, 255} : c;
            if (ein)
                punkte(x + 230, y + 45, 0, c), viewText("SR", x + 265, y + 31, 24, t, 1);
            else
                viewText("A", x + 230, y + 31, 24, c, 1), viewText("ZL", x + 265, y + 31, 24, t, 1);
        }
    }
    if (!w.dauerbetrieb) {
        if (w.level && w.kampf < 0 && w.plan.arena)
            arenaKopf(w);
        else if (w.wertung.an && w.gewonnen)
            ;  // Minispiel vorbei: kein Levelname, das Spiel steht für sich
        else if (w.level && w.kampf < 0)
            viewText(TextFormat("%s  %s", w.plan.nummer.c_str(), w.plan.name.c_str()), 640, 8, 30, WHITE, 1);
        else if (w.fahnenZahl())
            viewText("Bringt die Fahnen zum Mast!", 640, 8, 30, WHITE, 1);
        else if (paradeZeile(w) || [&] { zeileOben = true; const bool da = spielZeile(w); zeileOben = false; return da; }())
            ;
        else if (w.arenaDa() && !bossDa(w))
            arenaKopf(w);
        else if (w.amTor() && !bossDa(w))
            viewText("Haltet das Tor!", 640, 8, 30, WHITE, 1);
        else if (w.level && !bossDa(w))
            viewText(TextFormat("%s  %s", w.plan.nummer.c_str(), w.plan.name.c_str()), 640, 8, 30, WHITE, 1);
        if (w.wertung.an && !w.gewonnen) {
            wertKopf(w);
        } else if (w.level && !w.gewonnen && !w.plan.arena) {  // gemeinsame Ziele: Staubhaufen und Notenblatt
            DrawTexturePro(tWelt, wfeld(viewZeichen(w.plan.sammeln)), {1106, 6, 46, 46}, {}, 0, WHITE);
            int da = w.karren.da ? w.karren.kuchen : w.gesammelt;
            viewText(TextFormat("%d/%d", da, w.zuSammeln), 1156, 14, 30,
                     da >= w.zuSammeln ? Color{160, 255, 160, 255} : WHITE);
            DrawTexturePro(tWelt, wfeld(4), {1226, 6, 44, 44}, {}, 0, w.note ? WHITE : Color{168, 158, 205, 190});
        }
        beuteAnzeige(w);
        if (w.kampf >= 0) laternenZahl(w);
        bossLeiste(w);
        torLeiste(w);
        if (!w.bossKampf() && w.parade.z != PZ::Riese && !w.plan.arena && !w.wertung.an) {  // Herzleiste: füllt sich gemeinsam, ist sie voll, bekommen alle ein Herz dazu
            float v = std::clamp(w.teamPunkte / w.teamZiel(), 0.f, 1.f), x = 520, y = 46;
            DrawRectangleRounded({x, y, 260, 16}, 1, 8, {40, 30, 62, 190});
            if (v > .03f) DrawRectangleRounded({x + 3, y + 3, std::max(10.f, 254 * v), 10}, 1, 8, {255, 214, 84, 255});
            const float g = 48 + (herzHuepft > 0 ? 22 * sinf(float(herzHuepft) * .0785f) : 0);
            DrawTexturePro(tZeichen, zei(0), {x - 6 - g / 2, y + 8 - g / 2, g, g}, {}, 0, WHITE);
        }
    }
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv && ringZeit[i] > 0 && !w.gewonnen && !w.wahlZeit && w.sp[i].z != SZ::Blase) waffenRing(w, i);
    if (!w.wahlZeit && !w.gewonnen) {
        if (w.level && w.zielZeit > 20) {
            Vector2 m = bildOrt({w.plan.ziel.x, 3.2f, w.plan.ziel.z}, kam);
            viewText("Alle ins Ziel!", std::clamp(m.x, 160.f, 1120.f),
                     std::clamp(m.y - 30, 110.f, 520.f) + 4 * sinf(w.takt * .1f), 44, {255, 238, 170, 255}, 1);
        }
        zielZeichen(w);
        ichZeichen(w);
        if (w.level)
            schilder(w), truhenBild(w), kuchenZeichen(w), waldZeichen(w), torZeichen(w), katapultZeichen(w),
                fahrtZeichen(w), rittZeichen(w), krakeZeichen(w), buschZeichen(w), brueckeZeichen(w), tauZeichen(w),
                schlZeichen(w), kroneZeichen(w), lichtZeichen(w), rollenZeichen(w), schlachtZeichen(w),
                glockenZeichen(w), fussZeichen(w), wuZeichen(w), dsZeichen(w), gwZeichen(w), suZeichen(w), teZeichen(w), loZeichen(w), mbZeichen(w), gaZeichen(w), skZeichen(w), krZeichen(w), ogZeichen(w), hofZeichen(w), abZeichen(w), yetiZeichen(w), arenaZeichen(w), ansturmZeichen(w), juZeichen(w), wildeZeichen(w), grosseZeichen(w), pjZeichen(w), ritterZeichen(w), strandZeichen(w), tiefeZeichen(w), turmZeichen(w), sfZeichen(w), golemZeichen(w), sandburgZeichen(w), esZeichen(w), glZeichen(w), wsZeichen(w), moZeichen(w), nbZeichen(w), hsZeichen(w), qkZeichen(w), gmZeichen(w), hlZeichen(w);
        totemZeichen(w);
        lastZeichen(w), ringZahl(w);
        zielPfeile(w);
        ratZeichen(w);
    rufImmer = true, blasenBild(w), rufImmer = false;
        rucksackZeichen(w);
        wgZahlenBild(w);
        float meldungY = w.plan.wolke ? 114 : w.steinkugel.da || w.spiel.art == SA::Garten || w.spiel.art == SA::Loecher || w.spiel.art == SA::Mauer || w.spiel.art == SA::Scheibe ? 122 : w.spiel.art == SA::Pst ? 160 : w.suLaeuft() ? 212 : ratZeigt ? 148 : w.spiel.art == SA::Katapult ? 118 : w.spiel.art == SA::Fussball ? 128 : 84;
        belege(w);
        static bool meldungTief = false;  // steht oben gerade jemand, kommt sie nach unten
        if (meldungZeit > 0 && bannerZeit <= 0 && std::exchange(meldungNeu, false)) {
            const float b = MeasureTextEx(schrift, meldung, 38, 0).x;
            meldungTief = heldImText(w, {640 - b / 2 - 20, meldungY - 14, b + 40, 74}) && !heldImText(w, {640 - b / 2, 540, b, 44});
        }
        if (const float b = MeasureTextEx(schrift, meldung, 38, 0).x; meldungZeit > 0 && bannerZeit <= 0 && !meldungTief && heldImText(w, {640 - b / 2, meldungY, b, 40}) && !heldImText(w, {640 - b / 2, 540, b, 44})) meldungTief = true;
        if (meldungTief) meldungY = 540;
        if (meldungZeit > 0 && bannerZeit <= 0)
            if (const float b = MeasureTextEx(schrift, meldung, 38, 0).x; b > 0) belegt.push_back({640 - b / 2, meldungY, b, 38});
        antwortPlatz(w), ringeBild(w), kraftMarken(w), pfahlZeichen(w), freiBild(w);
        const float wm = std::max(rufMass(), .8f);
        for (size_t n = 0; n < worte.size(); n++) {
            auto& t = worte[n];
            Vector2 m = vonVorn(w) ? bildOrt({t.p.x, t.p.z, kMitte.z}, kam) : bildOrt({t.p.x, 2.2f + (w.steinkugel.da && !w.steinkugel.platzt ? w.steinkugel.r * 2 : 0.f) + t.zeit * .025f, t.p.z}, kam);
            if (antwortDeckt(m)) continue;
            bool doppelt = false;  // dasselbe Wort daneben liest niemand zweimal
            for (size_t k = n + 1; k < worte.size(); k++) doppelt |= !strcmp(worte[k].t, t.t) && laenge(worte[k].p - t.p) < 5;
            if (doppelt) continue;
            const float auf = std::min(1.f, .6f + t.zeit * .08f), br = MeasureTextEx(schrift, t.t, 38 * wm, 0).x, x = std::clamp(m.x, br / 2 + 10, 1270 - br / 2);
            const Rectangle platz{x - br / 2, std::clamp(m.y - 20, rufOben(), 580.f), br, 36 * wm};
            t.ab = freierFleck(platz, t.ab, rufOben());
            belegt.push_back({platz.x + t.ab.x, platz.y + t.ab.y, br, 36 * wm});
            viewText(t.t, x + t.ab.x, platz.y + t.ab.y, 38 * wm * auf, mitA(t.f, (60 - t.zeit) / 14.f), 1);
        }
        ratBand(w);
        antwortBild(w);
        if (meldungZeit > 0 && bannerZeit <= 0)
            viewText(meldung, 640, meldungY, 38, mitA(meldungFarbe, meldungZeit / 16.f), 1);
    }
    if (w.wahlZeit > 0) wgKarten(w);
    if (w.gewonnen && w.level) {
        if (bannerZeit > 0) viewText(w.frist() ? "Die Zeit ist um!" : "Geschafft!", 640, 190, 104, {255, 244, 190, 255}, 1);
    } else if (w.gewonnen) {
        ordenBild(w);
        viewText("Geschafft!", 640, 170, 104, {255, 244, 190, 255}, 1);
        viewTasten("Weiter mit A", 640, 290, 36, WHITE, 1);
    } else if (countdownBild(w)) {
        ;  // die Überschrift steht klein unter der Zahl
    } else if (bannerZeit > 0 && !w.wahlZeit && !viewRuhig) {
        float a = std::min(1.f, bannerZeit / 20.f);
        int ju = 0;
        float y = bossImBild(w) ? 470 : juMitte(w, ju) ? 116 : 200;                                 // beim Boss unten, damit man ihn sieht
        const bool oben = bannerOben && w.kampf >= 0 && w.wellenPause <= 0;  // rückt hoch, sobald sie kommen
        if (oben) y = w.suLaeuft() ? 506 : 68;  // beim Kochen unten, oben hängt das Rezept
        static bool tief = false;  // steht gerade jemand dort, kommt sie nach unten
        static float frei = 0;     // die große Überschrift sucht sich einmal einen Platz, der niemanden verdeckt
        static float war = 0;
        if (bannerZeit > war || w.takt < 3) tief = false, frei = 0;
        if (!oben && y == 200 && frei == 0) {
            const float b = std::max(MeasureTextEx(schrift, banner, 92, 0).x, MeasureTextEx(schrift, banner2, 36, 0).x);
            float wenig = 1e9f;
            for (float q : {200.f, 78.f, 462.f}) {
                float deckt = 0;
                for (int i = 0; i < 4; i++)
                    if (heldDa(w, i)) {
                        const Rectangle r = GetCollisionRec({640 - b / 2, q, b, banner2[0] ? 134.f : 92.f}, heldFlaeche(w, i));
                        deckt += r.width * r.height;
                    }
                if (deckt < wenig) wenig = deckt, frei = q;
            }
        }
        if (!oben && y == 200) y = frei;
        if (oben && !tief) {
            const float b = std::max(MeasureTextEx(schrift, banner, 54, 0).x, MeasureTextEx(schrift, banner2, 32, 0).x);
            tief = heldImText(w, {640 - b / 2 - 10, 60, b + 20, 130}) && !heldImText(w, {640 - b / 2, 470, b, 100});
        }
        war = bannerZeit;
        if (oben && tief && !w.suLaeuft()) y = 476;
        viewText(banner, 640, y, oben ? 54 : 92, mitA({255, 244, 190, 255}, a), 1);
        if (banner2[0]) viewText(banner2, 640, y + (oben ? 58 : 96), oben ? 32 : 36, mitA(WHITE, a), 1);
    }
}
void viewHilfe(const Welt& w) {
    const char* ab[HELDEN] = {"Schild, dazu A: Stoß", "Schutzkuppel", "Bombe zielen, werfen", "Totem bauen", "halten: lockt alle an"};
    const char* hu[HELDEN] = {"Ansturm, halten: rennen", "Teleport, halten: rennen", "Rolle, halten: rennen",
                              "Rolle, halten: rennen", "graben, B, B, R: tauchen"};
    const char* luft[HELDEN] = {"springen, +A: Sturzhieb", "springen, lang: schweben", "springen, +A: Pfeilhagel", "springen, +A: Stampfer", "springen, +A: Hüpfkopf"};
    const char* kf[HELDEN] = {"geladen: Wirbelwind", "geladen: Zauberspur", "geladen: Pfeilrolle", "geladen: rollendes Totem", "geladen: Knochengraben"};
    const char* sp[HELDEN] = {"Wirbel (Stern)", "Zauberkreis (Stern)", "Pfeilregen (Stern)", "großes Totem (Stern)", "Kopf-Kegeln (Stern)"};
    for (int i = 0; i < 4; i++) {
        if (!w.sp[i].aktiv || !viewArt[i]) continue;
        int h = int(w.sp[i].held);
        bool e = viewArt[i] == 2;
        const int zeilen = w.taschen ? 9 : 8;  // ohne Rucksack ist ZR frei
        float x = 24 + i * 312.f, y = 620 - 28.f * zeilen;
        DrawRectangleRounded({x - 8, y - 10, 292, 14 + 28.f * zeilen}, .14f, 8, {40, 30, 62, 225});
        const bool tamo = w.sp[i].held == Held::Schnitzer;
        const char* voll[9] = {"A", "A+R", "B", "X", "Y", "R", "ZL", tamo ? "Kreuz" : "L", "ZR"};
        const char* quer[9] = {"rechts", "+ links", "unten", "oben", "links", "links", "SR", "SL", "Stick"};
        const char* was[9] = {w.sp[i].held == Held::Schnitzer ? "trommeln, halten: laden" : w.sp[i].held == Held::Klapper ? "Arm werfen, halten: laden" : "Angriff, halten: laden", kf[h], luft[h], sp[h], "helfen, öffnen, heben", e && h == 4 ? "graben, halten: weiter" : hu[h],
                              symbolAbwehr(w.sp[i]) == 7 ? "Netz zielen, werfen" : ab[h], tamo ? "anderes Totem" : "Ziel anvisieren", e ? "Item, lang: nächstes" : "Item, Steuerkreuz wählt"};
        wgPause = w.takt;
        if (w.plan.arena) wgStand(w, i, x, y - 58);
        for (int n = 0; n < w.sp[i].lernt && !w.plan.arena; n++) DrawTexturePro(tSymbol, sym(wgZeichen(LERNT[h][n])), {x + float(n) * 46.f, y - 58, 42, 42}, {}, 0, WHITE);
        for (int n = 0; n < zeilen; n++) {
            viewText(e ? quer[n] : voll[n], x + 6, y + n * 28.f, 25, {255, 220, 110, 255});
            viewText(was[n], x + (e ? 76 : n == 1 ? 56 : n == 7 && tamo ? 84 : 44), y + n * 28.f + (e ? 3 : 1), e ? 20 : 23, WHITE);
        }
    }
}
static void titelReihe(int von, int bis, Vector2 m, float g, float bogen, float zeit, float ab);
static const char* const SN[STUFEN] = {"Leicht", "Mittel", "Schwer", "Hardcore"};
void viewMenue(const std::array<Platz, 4>& p, Stufe s, const std::string& abenteuer, int modus,
               const std::array<bool, 4>& da, const Einstellung& e, float zeit, int waehlt) {
    auf.clear();
    baender.clear();
    eff.clear();
    memset(bereitZeit, 0, sizeof bereitZeit);
    memset(leerZeit, 0, sizeof leerZeit);
    memset(wechselZeit, 0, sizeof wechselZeit);
    memset(ringZeit, 0, sizeof ringZeit);
    rucksackLeer();
    worte.clear();
    meldungZeit = 0;
    kam.up = {0, 1, 0};
    kam.target = {0, 1.55f, 1.2f};
    kam.position = {0, 7.2f, 15.4f};
    for (int i = 0; i < 4; i++)
        if (p[i].dabei) {
            auto& f = figurVon(p[i].held);
            static int alt[4] = {-1, -1, -1, -1};
            if (alt[i] != p[i].held) bSp[i].anim = -1, alt[i] = p[i].held;
            pose(f, bSp[i], f.finde(p[i].bereit ? "Cheer" : "Idle"), zeit * 24 + i * 7, true);
            ein(f, bSp[i], {-4.8f + i * 3.2f, 1.4f}, 0, {0, 1}, 1.2f, WHITE, 0, p[i].kostuem);
        }
    lagen.clear();
    uhr();
    lampenZahl = 0;
    const float alt = front[SCHLEIER - 1];
    front[SCHLEIER - 1] = 60;  // hier ist der Staub schon weg, wie am Ende des Startbilds
    szene(nullptr, e);
    front[SCHLEIER - 1] = alt;
    kMitte = {};
    titelReihe(0, 11, {640, 74}, .46f, .05f, zeit, -9);
    for (int i = 0; i < 4; i++) {
        float x = 640 + (i - 1.5f) * 294;
        DrawRectangleRounded({x - 134, 516, 268, 136}, .22f, 8, {40, 30, 62, 185});
        DrawRectangleRounded({x - 134, 516, 268, 10}, 1, 6, SPF[i]);
        if (i == waehlt) {  // hier wird gerade ausgesucht, wer mitkommt
            DrawRectangleRoundedLinesEx({x - 137, 513, 274, 142}, .22f, 8, 4 + 2 * sinf(zeit * 6), GOLDGELB);
        }
        if (i == waehlt) viewText("Wer kommt mit?", x, 532, 30, GOLDGELB, 1);
        else viewText(TextFormat(p[i].computer ? "Computer %d" : "Spieler %d", i + 1), x, 532, 30, SPF[i], 1);
        if (!p[i].dabei)
            viewTasten(da[i] ? "A mitspielen" : "Controller verbinden", x, 582, 27, {225, 220, 240, 255}, 1,
                       viewArt[i]);
        else {
            viewText(TextFormat("<  %s, %s  >", HN[p[i].held], BERUF[p[i].held]), x, 568, 31, WHITE, 1);
            if (p[i].engel && s != Stufe::Hardcore)
                DrawTexturePro(tWelt, wfeld(10), {x + 84, 522, 44, 44}, {}, 0, WHITE);
            viewTasten(i == waehlt ? "A fertig   B weg" : p[i].computer || p[i].bereit ? "Bereit!" : "A bereit   B zurück", x, 612, 25,
                       p[i].computer || p[i].bereit ? Color{160, 255, 160, 255} : Color{225, 220, 240, 255}, 1,
                       viewArt[i]);
        }
    }
    const char* was[MENUE] = {abenteuer.c_str(), "Minispiele", "Arena: 31 Wellen", "Erfolge", "Optionen"};
    for (int i = 0; i < MENUE; i++) {  // hoch und runter wählt, was gespielt wird
        const bool hier = modus == i;
        DrawRectangleRounded({640 - 206, 126 + i * 41.f, 412, 37}, .5f, 8,
                             hier ? Color{92, 70, 150, 235} : Color{40, 30, 62, 130});
        viewText(was[i], 640, 128 + i * 41.f, 30, hier ? WHITE : Color{200, 192, 220, 255}, 1);
    }
    if (s == Stufe::Hardcore) {
        DrawRectangleRounded({640 - 390, 434, 780, 74}, .3f, 8, {120, 32, 44, 225});
        viewText("Hardcore: fast nicht zu schaffen!", 640, 440, 32, {255, 226, 130, 255}, 1);
        viewText("Fallt ihr alle, beginnt das Level von vorn. Kein Schutzengel, keine Glühwürmchen.", 640, 475, 24,
                 WHITE, 1);
    }
    const bool leer = std::none_of(p.begin(), p.end(), [](auto& q) { return q.dabei; });
    const bool helfer = std::any_of(p.begin(), p.end(), [](auto& q) { return q.dabei && q.computer; });
    viewTasten(waehlt >= 0 ? "Links, rechts: Held wählen    A fertig    Y noch einen    B wieder weg"
               : helfer    ? TextFormat("Hoch, runter: Spiel    X %s    Y noch ein Computer    B einen weg    %s: Schutzengel", SN[int(s)], *viewHalbe ? "R oder SR" : "R")
                           : TextFormat("Hoch, runter: Spiel    X %s    Y Computer-Mitspieler wählen    %s: Schutzengel%s",
                                        SN[int(s)], *viewHalbe ? "R oder SR" : "R", leer ? "    Plus beenden" : ""),
               640, 658, 26, {235, 230, 245, 255}, 1);
    viewText(viewHalbe, 640, 688, 22,
             {215, 210, 230, 255}, 1);
}

// ---------- Bilderbuch ----------
static void tinte(const char* t, float y, float g, Color c) {
    Vector2 m = MeasureTextEx(schrift, t, g, 0);
    if (m.x > 1130) g *= 1130 / m.x, m = MeasureTextEx(schrift, t, g, 0);
    DrawTextEx(schrift, t, {640 - m.x / 2, y}, g, 0, c);
}
void viewBuch(const Seite& s, int nr, int von, float zeit, const Einstellung& e) {
    static Bild b[8];
    static const Seite* war = nullptr;
    if (war != &s) {
        for (auto& q : b) q.anim = -1;
        war = &s;
        eff.clear();
    }
    auf.clear();
    baender.clear();
    lagen.clear();
    // Die Kamera schwebt ganz langsam auf das Bild zu
    float z = std::min(zeit, 12.f) * .012f;
    Vector3 a{s.kamera[0], s.kamera[1], s.kamera[2]}, n{s.kamera[3], s.kamera[4], s.kamera[5]};
    kam.up = {0, 1, 0};
    kam.position = Vector3Lerp(a, n, z);
    kam.target = n;
    kam.fovy = 44;
    takteSeit = 1;
    uhr();
    if (auto* k = torPlatz(bPlan.kampf)) torBild(k->tor, 0, 0, 1, 0);
    lampenZahl = 0;
    if (bPlan.nacht > 0) {
        for (auto& d : bPlan.dinge)
            if (d.art == DA::Laterne && laenge(d.pos - V2{n.x, n.z}) < 26)
                laterne(d, s.licht ? 1 : 0, zeit * 60, d.platz >= 0);
        leuchte({n.x, n.z + 1}, 7, s.licht ? .3f : .55f);
    }
    for (size_t i = 0; i < s.figuren.size() && i < 8; i++) {
        auto& f = s.figuren[i];
        if (dorfBild(f.wer, f.tut, f.pos, f.dreh * DEG2RAD, zeit)) continue;
        const char* wer[8] = {"runa", "pimm", "finn", "knochling", "krieger", "zauberer", "tamo", "klapper"};
        int w = 0;
        while (w < 7 && f.wer != wer[w]) w++;
        const bool knochig = w > 2 && w != 6;
        auto& g = w > 5 ? figurVon(w - 3) : fig[w];
        float t = zeit * 24 + i * 9, y = 0;
        const char* an = "Idle";
        bool rund = true;
        V2 p = f.pos, blick{sinf(f.dreh * DEG2RAD), cosf(f.dreh * DEG2RAD)};
        if (f.tut == "jubelt") an = "Cheer";
        if (f.tut == "winkt") an = knochig ? "Taunt" : "Cheer";  // nur die Knochlinge haben ein Winken
        if (f.tut == "hockt") an = "Sit_Floor_Idle";
        if (f.tut == "zittert") p.x += sinf(zeit * 46) * .018f, blick = {blick.x + sinf(zeit * 40) * .05f, blick.z};
        if (f.tut == "erschrickt") {  // etwas fällt von oben auf den Hut
            float q = fmodf(zeit, 2.6f);
            if (q > .5f && q < 1.4f) an = "Hit_A", t = (q - .5f) * 26, rund = false;
        }
        if (f.tut == "rutscht")  // auf dem Hosenboden im Kreis
            an = "Sit_Floor_Idle", p = p + V2{1.5f * sinf(zeit * .9f), .3f * cosf(zeit * .9f)},
            blick = {sinf(zeit * 1.7f), cosf(zeit * 1.7f)};
        if (f.tut == "läuft") an = "Walking_D_Skeletons", p = p + blick * (-zeit * .5f), blick = blick * -1.f;
        if (f.tut == "niest") {  // Luft holen, dann ein kräftiger Nieser
            float q = fmodf(zeit + 1.6f, 3.2f);
            if (q > 2) an = "Hit_A", t = (q - 2) * 26, rund = false;
            static float letzte = 0;
            if (q > 2.1f && letzte <= 2.1f)
                for (int k = 0; k < 9; k++)
                    plus(FA::Staub, p + blick * .5f, 1.15f, .5f + zf() * .4f, 34, {206, 176, 246, 255},
                         {blick.x * (.05f + zf() * .05f) + zf() * .04f - .02f, zf() * .02f,
                          blick.z * (.05f + zf() * .05f)},
                         zf() * 360);
            letzte = q;
        }
        pose(g, b[i], g.finde(an), t, rund, .12f);
        ein(g, b[i], p, y, blick, knochig ? .88f : .92f, WHITE, 0);
    }
    for (auto& q : eff) q.t++, q.p = Vector3Add(q.p, q.v), q.v = Vector3Scale(q.v, .95f);
    eff.erase(std::remove_if(eff.begin(), eff.end(), [](auto& q) { return q.t >= q.dauer; }), eff.end());
    float alt[SCHLEIER];
    memcpy(alt, front, sizeof alt);
    if (!s.staub)
        for (float& f : front) f = 99;
    // Im Nachtlevel macht das Licht selbst die Nacht, sonst eine Tönung über dem ganzen Bild
    float war_ = dunkel;
    if (bPlan.nacht > 0)
        dunkel = s.nacht;
    else
        nacht = s.nacht;
    Einstellung ohne = e;
    ohne.unschaerfe = false;
    buchGrau = s.grau;
    szene(nullptr, ohne);
    nacht = buchGrau = 0;
    dunkel = war_;
    memcpy(front, alt, sizeof alt);
    kam.fovy = 30;
    DrawTexture(tBuch, 0, 0, WHITE);
    float g = s.text.size() > 2 ? 36 : 46, y = 590 - (g + 5) * s.text.size() / 2.f;
    for (size_t i = 0; i < s.text.size(); i++) {  // Zeile für Zeile, zum Mitlesen
        float da = std::clamp((zeit - .3f - i * .9f) * 2, 0.f, 1.f);
        tinte(s.text[i].c_str(), y + i * (g + 5) + (1 - da) * 8, g, mitA({74, 46, 56, 255}, da));
    }
    float pf = 1136 + 5 * sinf(zeit * 4);
    viewTasten("A", pf, 655, 38, WHITE);
    DrawTexturePro(tWelt, wfeld(3), {pf + (std::count(viewArt, viewArt + 4, 2) ? 50 : 26), 654, 42, 42}, {}, 0, WHITE);
    viewTasten("Plus", 106, 662, 24, WHITE, 0);
    DrawTextEx(schrift, "überspringen", {viewPlus == 3 ? 170.f : 142.f, 662}, 24, 0, {140, 108, 96, 255});
    for (int i = 0; i < von; i++)
        DrawCircleV({640 + (i - (von - 1) * .5f) * 24, 676}, i == nr ? 7 : 4, {150, 104, 84, 255});
}
// Schlussseite: drei gemeinsame Ziele, für jeden ein Orden
static void kleidBanner(int kleid, float y) {
    DrawRectangleRounded({640 - 330, y, 660, 42}, .5f, 8, {92, 70, 150, 240});
    viewText(("Neues Kostüm im Dorf: " + std::string(KLEIDNAME[kleid]) + "!").c_str(), 640, y + 6, 30, {255, 238, 170, 255}, 1);
}
void viewNeuesKleid(int kleid, float zeit) {
    if (kleid > 0 && zeit > 1) kleidBanner(kleid, 526 - 60 * std::max(0.f, 1.3f - zeit));
}
void viewErgebnis(const Welt& w, const Einstellung& e, float zeit, int gespeichert, const std::string& neu,
                  const std::string& held, int kleid) {
    viewZeichne(w, e, false);
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 95});
    viewText(TextFormat("%s  %s", w.plan.nummer.c_str(), w.plan.name.c_str()), 640, 20, 40, WHITE, 1);
    viewText("Geschafft!", 640, 58, 92, {255, 238, 170, 255}, 1);
    auto z = w.ziele();
    const int bild[3] = {8, 4, viewZeichen(w.plan.sammeln)};
    for (int i = 0; i < 3; i++) {
        float x = 640 + (i - 1) * 404.f, y = 180, da = std::clamp((zeit - .4f - i * .5f) * 3, 0.f, 1.f),
              g = 78 * (1.5f - .5f * da);
        DrawRectangleRounded({x - 194, y, 388, 176}, .16f, 8, z[i] ? Color{54, 92, 78, 235} : Color{40, 30, 62, 225});
        if (i)
            DrawTexturePro(tWelt, wfeld(bild[i]), {x - 150, y + 24, 78, 78}, {}, 0,
                           z[i] ? WHITE : Color{130, 120, 160, 160});
        else
            DrawTexturePro(tZeichen, zei(3), {x - 150, y + 24, 78, 78}, {}, 0, WHITE);
        if (da > 0)
            DrawTexturePro(tWelt, wfeld(z[i] ? 5 : 6), {x + 70 - g / 2, y + 63 - g / 2, g, g}, {}, 0, mitA(WHITE, da));
        viewText(w.plan.ziele[i].c_str(), x, y + 122, 31, z[i] ? WHITE : Color{190, 182, 214, 255}, 1);
        if (i == 2 && !z[2])
            viewText(TextFormat("%d von %d", w.gesammelt, w.zuSammeln), x - 20, y + 46, 34, {190, 182, 214, 255}, 1);
    }
    ordenBild(w);
    if (!held.empty()) {  // Banner über den Zielen
        float g = std::min(1.f, zeit * 2);
        DrawRectangleRounded({640 - 330 * g, 136, 660 * g, 42}, .5f, 8, {214, 88, 80, 240});
        if (g >= 1) viewText(("Neuer Held: " + held + "!").c_str(), 640, 141, 31, {255, 244, 200, 255}, 1);
    } else if (w.plan.grau) {  // das Ende der Geschichte
        const float g = std::min(1.f, zeit * 2);
        DrawRectangleRounded({640 - 400 * g, 136, 800 * g, 42}, .5f, 8, {214, 88, 80, 240});
        if (g >= 1) viewText("Lichtental singt wieder. Danke, ihr Staubhelden!", 640, 141, 31, {255, 244, 200, 255}, 1);
    } else if (kleid) {
        kleidBanner(kleid, 136);
    }
    viewTasten("A zur Karte      Y noch einmal      B zum Menü", 640, 628, 34, WHITE);
    std::string t = gespeichert > 0    ? "Gespeichert! Hier ist ein guter Platz zum Aufhören."
                    : gespeichert == 0 ? "Speichern ging leider nicht. Ist die SD-Karte voll?"
                                       : "Hier ist ein guter Platz zum Aufhören.";
    if (!neu.empty()) t = "Neu auf der Karte: " + neu + "      " + t;
    viewText(t.c_str(), 640, 676, 26, gespeichert == 0 ? Color{255, 190, 150, 255} : Color{225, 220, 240, 255}, 1);
}

#include "spiele.h"
#include "erfolge.h"
#include "arenawahl.h"
#include "optionen.h"
#include "smiley.h"
#include "testen.h"
#include "titel.h"
// ---------- Levelkarte ----------
void viewKarte(const Karte& k, const std::vector<KartenFeld>& f, int wahl, const std::array<Platz, 4>& p,
               const Einstellung& e, float zeit, float dt, bool sofort, int dorf, float schloss, float torAuf) {
    static float wo = 0, blickX = 0;     // wo: Meter auf dem Weg, blickX: Mitte des Bildes
    static std::array<float, 64> licht;  // so weit ist der Staub je Station weg
    static bool laeuft = false, links = false;
    const auto& weg = k.plan.weg;
    kartenZeit = zeit;
    auto bis = [&](V2 q) {  // Meter bis zu diesem Wegpunkt
        float l = 0;
        for (size_t i = 0; i + 1 < weg.size() && laenge(weg[i] - q) > .01f; i++) l += laenge(weg[i + 1] - weg[i]);
        return l;
    };
    auto punktBei = [&](float m) {
        for (size_t i = 0; i + 1 < weg.size(); i++) {
            float l = laenge(weg[i + 1] - weg[i]);
            if (m <= l || i + 2 == weg.size()) return weg[i] + (weg[i + 1] - weg[i]) * std::clamp(m / l, 0.f, 1.f);
            m -= l;
        }
        return weg[0];
    };
    float ziel = bis(k.stationen[wahl].ort);
    if (sofort) {
        wo = ziel;
        eff.clear();
        worte.clear();
        for (auto& b : bSp) b.anim = -1;
    }
    float d = std::clamp(ziel - wo, -9 * dt, 9 * dt);
    laeuft = std::fabs(d) > 1e-4f;
    if (laeuft) links = d < 0;
    wo += d;
    // Der Blick gilt der Welt, in der die Gruppe steht
    const std::string& welt = k.stationen[wahl].welt;
    float links_ = 1e9f, rechts = -1e9f;
    for (auto& q : k.stationen)
        if (q.welt == welt) links_ = std::min(links_, q.ort.x), rechts = std::max(rechts, q.ort.x);
    if (const size_t n = size_t(wahl) + 1; n < f.size() && f[n].tor.da) rechts = std::max(rechts, (k.stationen[n].ort.x + k.stationen[n - 1].ort.x) * .5f + 1);  // vor einem Sterntor ist auch das Tor zu sehen
    float mitte = (links_ + rechts) * .5f - .6f;
    if (rechts - links_ > 33) mitte = std::clamp(k.stationen[wahl].ort.x, links_ + 14, rechts - 14);  // breite Welten passen nicht ganz ins Bild: mitgehen
    blickX = sofort ? mitte : blickX + std::clamp((mitte - blickX) * std::min(1.f, dt * 3), -30 * dt, 30 * dt);
    // Staub liegt über allem, was noch nicht offen ist. Gezeichnet werden die Wolken, die am nächsten liegen.
    std::vector<std::pair<float, size_t>> wolken;
    for (size_t i = 1; i < f.size() && i < licht.size(); i++) {
        if (!f[i].offen)
            licht[i] = 0;
        else
            licht[i] = sofort ? (f[i].frisch ? 0 : 60) : std::min(60.f, licht[i] + dt * 3.6f);
        if (licht[i] < 60) wolken.push_back({std::fabs(k.stationen[i].ort.x - blickX), i});
    }
    std::sort(wolken.begin(), wolken.end());
    bPlan.kampf.clear();
    std::fill(front, front + SCHLEIER, 60.f);  // wo keine Wolke mehr liegt, ist die Karte sauber
    for (size_t n = 0; n < wolken.size() && n < SCHLEIER; n++) {
        V2 o = k.stationen[wolken[n].second].ort;
        Kampfplatz q;
        q.f = {o - V2{4.2f, 4.2f}, o + V2{4.2f, 4.2f}};
        bPlan.kampf.push_back(q);
        front[n] = licht[wolken[n].second];
    }
    auf.clear(), baender.clear(), lagen.clear();
    takteSeit = 1;
    kam.up = {0, 1, 0};
    kam.target = {blickX, 0, 4.4f};
    kam.position = {blickX, 34.5f, 30.f};
    int n = 0, alle = 0;
    for (auto& q : p) alle += q.dabei;
    for (int i = 0; i < 4; i++) {
        if (!p[i].dabei) continue;
        float ab = (n - (alle - 1) * .5f) * 1.15f;
        V2 o =
            laeuft ? punktBei(wo + (links ? 1 : -1) * n * 1.f) : k.stationen[wahl].ort + V2{ab, -.2f + .35f * (n % 2)};
        V2 r = laeuft ? norm(punktBei(wo + (links ? -.6f : .6f)) - punktBei(wo + (links ? .6f : -.6f))) : V2{0, 1};
        auto& g = figurVon(p[i].held);
        pose(g, bSp[i], g.finde(laeuft ? "Running_A" : "Idle"), zeit * (laeuft ? 26 : 24) + i * 7, true, .15f);
        ein(g, bSp[i], o, 0, r, 1.15f, WHITE, 0, p[i].kostuem).gold = viewGold[i];
        n++;
    }
    uhr();
    lampenZahl = 0;
    for (size_t i = 0; i < f.size(); i++)
        stelle(f[i].ziele[0] ? T_PLATTE_AN : T_PLATTE, k.stationen[i].ort, 0, 0, 1.5f);
    for (size_t i = 1; i < f.size(); i++)
        if (f[i].tor.da) torAufKarte(f[i].tor.nr, punktBei(bis(k.stationen[i].ort) * .5f + bis(k.stationen[i - 1].ort) * .5f), .62f, f[i].tor.offen, sofort && torAuf > 90, zeit, torAuf < 1 ? 0 : dt);
    Einstellung ohne = e;
    ohne.unschaerfe = false;
    szene(nullptr, ohne);
    viewText(welt.empty() ? k.name.c_str() : welt.c_str(), 640, 14, 64, {255, 238, 170, 255}, 1);
    for (size_t i = 1; i < f.size(); i++)
        if (f[i].tor.da && !f[i].tor.offen) torSchild(f[i].tor, punktBei(bis(k.stationen[i].ort) * .5f + bis(k.stationen[i - 1].ort) * .5f));
    for (size_t i = 0; i < f.size(); i++) {
        auto& s = f[i];
        bool hier = int(i) == wahl;
        Vector2 m =
            bildOrt({k.stationen[i].ort.x, hier ? 5.6f : 3.f, k.stationen[i].ort.z}, kam);  // über den Köpfen
        m.y += hier ? 5 * sinf(zeit * 4) : 0;
        if (m.x < -60 || m.x > 1340) continue;
        if (!s.offen) {
            const bool naechst = int(i) == wahl + 1 && schloss < 2.4f;  // das hier war gemeint
            const float r = naechst ? 26 + 12 * std::max(0.f, 1 - schloss * 2) : 26;
            if (naechst) m.x += 9 * sinf(schloss * 38) * std::max(0.f, 1 - schloss * 1.8f);
            DrawTexturePro(tWelt, wfeld(11), {m.x - r, m.y - r, 2 * r, 2 * r}, {}, 0,
                           s.gebaut ? WHITE : Color{200, 190, 225, 200});
            if (naechst) {
                const bool tor = s.tor.da && !s.tor.offen && f[size_t(wahl)].ziele[0];
                const std::string t = tor ? "Das Sterntor ist zu!" : !s.gebaut ? "Kommt bald!" : s.nummer == "W-6" ? "Erst alle fünf Goldteile!" : "Erst " + f[size_t(wahl)].nummer + " schaffen!";
                const float x = std::clamp(m.x, 150.f, 1130.f), v = std::min(1.f, (2.4f - schloss) * 3), y = m.y < 180 ? m.y + 92 : m.y - 84;  // oben steht der Name der Welt
                DrawRectangleRounded({x - 136, y, 272, 46}, .5f, 8, mitA({214, 88, 80, 255}, v * .95f));
                viewText(t.c_str(), x, y + 6, 31, mitA(WHITE, v), 1);
            }
            continue;
        }
        float b = hier ? 1.18f : 1;
        DrawRectangleRounded({m.x - 44 * b, m.y - 25 * b, 88 * b, 48 * b}, .5f, 8,
                             hier ? Color{255, 238, 170, 255} : WHITE);
        DrawRectangleRounded(
            {m.x - 40 * b, m.y - 21 * b, 80 * b, 40 * b}, .5f, 8,
            s.stufe == 3 && !s.wolke ? Color{176, 40, 52, 255} : Color{72, 56, 110, 255});  // rot: Hardcore geschafft
        viewText(s.nummer.c_str(), m.x, m.y - 19 * b, 34 * b, WHITE, 1);
        for (int z = 0; z < 3; z++)
            DrawTexturePro(tZeichen, zei(s.ziele[z] ? 3 : 4), {m.x + (z - 1.5f) * 26 * b, m.y + 18 * b, 26 * b, 26 * b},
                           {}, 0, WHITE);
    }
    if (torAuf < 6) {  // gerade aufgegangen
        const float v = std::min(1.f, torAuf * 2) * std::min(1.f, 6 - torAuf);
        DrawRectangleRounded({640 - 400, 96, 800, 100}, .4f, 8, mitA({92, 70, 150, 255}, v * .95f));
        viewText("Das Sterntor ist offen!", 640, 98, 54, mitA({255, 238, 170, 255}, v), 1);
        int nr = 0;
        for (auto& q : f)
            if (q.tor.da && q.tor.offen) nr = q.tor.nr;
        viewText(nr == 2 ? "Dahinter klingelt es im Dunkeln: Die Funkelhöhle wartet!" : nr ? "Dahinter gluckst und quakt es: Das Blubbermoor wartet!" : "Überall gibt es jetzt Diamanten. Im Dorf wartet Fips mit seinem Laden!", 640, 156, 27, mitA(WHITE, v), 1);
    }
    if (const size_t n = size_t(wahl) + 1; n < f.size() && f[n].tor.da && !f[n].tor.offen && f[size_t(wahl)].ziele[0] && schloss < 9) return torTafel(f[n].tor);  // wer davorsteht, sieht, was noch fehlt
    auto& s = f[wahl];
    DrawRectangleRounded({150, 528, 980, 178}, .16f, 8, {40, 30, 62, 225});
    viewText(TextFormat("%s  %s", s.nummer.c_str(), s.name.c_str()), 640, 536, 46, {255, 238, 170, 255}, 1);
    if (!s.gebaut)
        viewText("Dieses Level kommt bald.", 640, 602, 32, {225, 220, 240, 255}, 1);
    else if (!s.offen)
        viewText("Noch verstaubt. Schafft zuerst das Level davor!", 640, 602, 32, {225, 220, 240, 255}, 1);
    else
        for (int z = 0; z < 3; z++) {
            const int bild[3] = {-1, 4, s.bild};
            float x = 180 + z * 312.f;
            if (z)
                DrawTexturePro(tWelt, wfeld(bild[z]), {x, 592, 44, 44}, {}, 0, WHITE);
            else
                DrawTexturePro(tZeichen, zei(3), {x, 592, 44, 44}, {}, 0, WHITE);
            float gr = std::min(27.f, 27 * 214 / std::max(1.f, MeasureTextEx(schrift, s.text[z].c_str(), 27, 0).x));
            viewText(s.text[z].c_str(), x + 50, 614 - gr / 2, gr, s.ziele[z] ? WHITE : Color{190, 182, 214, 255});
            DrawTexturePro(tWelt, wfeld(s.ziele[z] ? 5 : 6), {x + 266, 594, 38, 38}, {}, 0, WHITE);
        }
    viewTasten(TextFormat("Links, rechts: Level%s%s      B zurück", s.offen ? "      A Los geht's!" : "",
                          !dorf ? "" : *viewHalbe ? "      Y ins Dorf      R oder SR Rüstkammer" : "      Y ins Dorf      R Rüstkammer"),
               640, 660, 28, WHITE);
    if (dorf == 2) {  // in der Rüstkammer hängt etwas, das noch niemand gesehen hat
        DrawRectangleRounded({640 - 236, 474, 472, 46}, .5f, 8, {92, 70, 150, 240});
        viewText("In der Rüstkammer hängt etwas Neues!", 640, 481 + 2 * sinf(zeit * 4), 29, {255, 238, 170, 255}, 1);
    }
    if (s.wolke) {
        viewText(s.nummer == "W-6" ? "Nur zu viert!" : "Nur zu dritt!", 174, 546, 26, {150, 214, 255, 255});
        viewText(s.stufe >= 0 ? "geschafft!" : s.weit ? TextFormat("bester Versuch: %d %%", s.weit) : "noch nie versucht", 1106, 546, 26, s.stufe >= 0 ? Color{160, 255, 160, 255} : Color{255, 238, 170, 255}, 2);
    } else if (s.offen && s.stufe >= 0)
        viewText(TextFormat("geschafft: %s", SN[s.stufe]), 1106, 546, 26,
                 s.stufe == 3 ? Color{255, 150, 120, 255} : Color{160, 255, 160, 255}, 2);
}

void viewWesen(bool bande) {
    auf.clear(), baender.clear(), lagen.clear(), eff.clear();
    lampenZahl = 0;
    kam.up = {0, 1, 0};
    kam.target = {0, 1.2f, -1.4f};
    kam.position = {0, 9.5f, 15};
    Einstellung ohne;
    ohne.unschaerfe = false;
    if (bande) {  // die Staubbande von vorn und von der Seite
        kam.target = {0, .8f, 0}, kam.position = {0, 7, 10.5f};
        for (int k = 0; k < 2; k++) {
            float d = k ? -1.1f : 0, z = k ? -1.8f : 1.2f;
            topflingLage({-4.4f, z}, d, 0, 0, k ? 0 : 1, 0);
            guckguckLage({-6.2f, z}, 0, d, k, 0, 0);
            stelle(T_TROMMELMAUS, {-2.6f, z}, 0, d, 1.15f);
            flatterlingLage({-.6f, z}, k ? 1.2f : .9f, d, k ? .6f : -.1f, 0);
            auto& l = stelle(T_PUSTEPILZ, {1.4f, z}, 0, d, 1.12f);
            if (k) l.form[0] = l.form[2] = 1.45f, l.form[1] = 1.28f;
            stelle(T_SOCKE_ROT, {3.2f, z}, 0, d, 1.2f);
            stelle(T_SOCKE_BLAU, {4.5f, z}, k ? .18f : 0, d, 1.2f, k ? -1.35f : 0);
        }
        szene(nullptr, ohne);
        return;
    }
    const int D[4] = {T_APFELBAUM_STAUB, T_APFELBAUM, T_APFEL, T_OMA};
    for (int i = 0; i < 4; i++) stelle(D[i], {-6.5f + i * 2.9f, 2}, 0, 0, i == 2 ? 1.5f : 1);
    Haltung h;
    schuettelbaumBild({-5.5f, -3}, T_SB_KRONE, h);
    schuettelbaumBild({0, -3}, T_SB_KAHL, h);
    schuettelbaumBild({5.5f, -3}, T_SB_FREI, h);
    karrenBild({-10.5f, 2}, {.5f, .87f}, 0, KUCHEN, 0);
    stelle(T_BRUNNEN, {11, 2}, 0, 0, 1);
    weich(T_SCHLEIM, {5, 2.4f}, 0, 0, 1.12f, 1), weich(T_SCHLEIM_FREI, {6.8f, 2.4f}, 0, 0, 1.12f, 1);
    stelle(T_BUSCHAUGEN, {8.6f, 2.4f}, 0, 0, 1.35f);
    weich(T_SK, {-10.5f, -3}, 0, 0, KOENIG_GROSS, 1), stelle(T_KRONE, {-10.5f, -3}, 2.2f, 0, 1.5f);
    weich(T_SK_FREI, {10.5f, -3}, 0, 0, KOENIG_GROSS, 1), stelle(T_KRONE, {10.5f, -3}, 2.2f, 0, 1.5f);
    szene(nullptr, ohne);
}

void viewKleider(int seite) {  // alle Kostüme zum Prüfen, seite 1: von hinten
    auf.clear(), baender.clear(), lagen.clear(), eff.clear();
    static Bild b[HELDEN * (KOSTUEME + 1)];
    lampenZahl = 0;
    kam.up = {0, 1, 0};
    kam.target = {0, .6f, .2f}, kam.position = {0, 9.5f, 12.5f};
    if (seite >= 10) {  // eins allein, für die Seite „Kostüme"
        static const int WER[KOSTUEME + 1] = {0, 0, 2, 1, 4, 3, 1, 2, 0, 4, 3};
        const int k = seite - 10, h = WER[k];
        auto& q = b[0];
        auto& f = figurVon(h);
        q.anim = -1;
        pose(f, q, f.finde("Idle"), 8, true, 1);
        kam.target = {0, 1.15f, 0}, kam.position = {0, 3.2f, 5.6f};
        ein(f, q, {0, 0}, 0, norm(V2{.35f, 1}), 1, WHITE, 0, k);
    }
    for (int h = 0; h < HELDEN && seite > 2 && seite < 10; h++)  // 3, 4, 5: die besonderen von vorn, von hinten, im Lauf
        for (int k = 5; k <= KOSTUEME; k++) {
            auto& q = b[h * (KOSTUEME + 1) + k];
            auto& f = figurVon(h);
            q.anim = -1;
            pose(f, q, f.finde(seite == 5 ? "Running_A" : "Idle"), 8, true, 1);
            ein(f, q, {(k - 7.5f) * 2.7f + (h % 2 ? .35f : -.35f), -5.2f + h * 2.75f}, 0, {seite == 4 ? .3f : -.15f, seite == 4 ? -1.f : 1.f}, 1.05f, WHITE, 0, k);
        }
    for (int h = 0; h < HELDEN && seite < 3; h++)
        for (int k = 0; k <= 4; k++) {
            auto& q = b[h * (KOSTUEME + 1) + k];
            auto& f = figurVon(h);
            pose(f, q, f.finde(seite == 2 ? "Running_A" : "Idle"), 8, true, 1);
            ein(f, q, {(k - 2) * 1.55f + (h > 3 ? 0 : h % 2 ? 3.9f : -3.9f), h > 3 ? .1f : h < 2 ? -3.f : 2.6f}, 0,
                {seite ? .35f : -.15f, seite == 1 ? -1.f : 1.f}, 1.05f, WHITE, 0, k);
        }
    Einstellung ohne;
    ohne.unschaerfe = false;
    szene(nullptr, ohne);
}

void viewNurErster(float an) {
    DrawRectangleRounded({390, 658, 500, 46}, .5f, 8, Fade({44, 32, 58, 255}, .88f * an));
    viewText("Hier wählt nur der erste Controller", 640, 668, 25, Fade({255, 236, 190, 255}, an), 1);
}
void viewFrage(float zeit) {
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 130});
    DrawRectangleRounded({250, 210, 780, 270}, .16f, 8, {40, 30, 62, 235});
    for (int i = 0; i < 9; i++) {
        float w = i * .7f + zeit * (.6f + i % 3 * .2f);
        Vector2 o{640 + cosf(w) * (455 + i % 2 * 40), 345 + sinf(w) * (195 + i % 2 * 16)};
        DrawCircleGradient(o, 26 + 5 * sinf(zeit * 5 + i), {255, 236, 130, 150}, {255, 236, 130, 0});
        DrawCircleV(o, 5, {255, 250, 200, 255});
    }
    viewText("Das ist ganz schön knifflig!", 640, 236, 52, {255, 238, 170, 255}, 1);
    viewText("Sollen euch die Glühwürmchen helfen?", 640, 306, 38, WHITE, 1);
    if (zeit > .8f) viewTasten("A Ja, gerne!      B Nein, wir schaffen das", 640, 392, 36, WHITE);
}
void viewNeu(float halten) {
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 150});
    DrawRectangleRounded({250, 210, 780, 270}, .16f, 8, {40, 30, 62, 240});
    viewText("Alles neu anfangen?", 640, 232, 52, {255, 238, 170, 255}, 1);
    viewText("Dann sind alle Level wieder zu, und die Kostüme sind weg.", 640, 300, 31, WHITE, 1);
    DrawRectangleRounded({440, 356, 400, 22}, 1, 8, {92, 76, 122, 255});
    if (halten > .04f) DrawRectangleRounded({440, 356, 400 * halten, 22}, 1, 8, {255, 150, 120, 255});
    viewTasten("X halten: Ja      B Nein", 640, 402, 36, WHITE);
}

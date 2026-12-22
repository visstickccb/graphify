import { COMMUN } from './plan-nuances.js';

// Programmes graphiques de l'île en 3D (WebGL2). Repère commun : x vers l'est, y vers le haut, z vers le nord, en mètres.
const TETE = `#version 300 es
precision highp float;precision highp int;precision highp isampler2D;precision highp sampler2DShadow;
layout(std140) uniform Cadre{mat4 vp;mat4 pres;vec4 oeil;vec4 astre;vec4 lum;vec4 haut;vec4 loin;vec4 bas;vec4 reg;vec4 reg2;};
uniform isampler2D tH;uniform sampler2D tN,tO,tSol,tMat,tBruit,tCalque;uniform sampler2DShadow tP;
#define TAILLE oeil.w
#define EXPO lum.w
#define BRUME haut.w
#define TEMPS loin.w
#define MAILLES bas.w
float altb(ivec2 k){return float(texelFetch(tH,clamp(k,ivec2(0),ivec2(MAILLES)),0).r)*.030519441-500.;}
float altp(vec2 p){return altb(ivec2((p/TAILLE+.5)*MAILLES+.5));}
float alt(vec2 p){vec2 g=(p/TAILLE+.5)*MAILLES,f=fract(g);ivec2 k=ivec2(floor(g));return mix(mix(altb(k),altb(k+ivec2(1,0)),f.x),mix(altb(k+ivec2(0,1)),altb(k+ivec2(1,1)),f.x),f.y);}
vec3 ciel(vec3 d){float y=max(d.y,0.),s=max(dot(d,astre.xyz),0.);return mix(haut.rgb,loin.rgb,exp(-y*5.))+lum.rgb*(pow(s,6.)*.1+pow(s,90.)*.2)*step(.001,astre.w);}
vec3 ambiante(vec3 n){return mix(bas.rgb,haut.rgb*.95+loin.rgb*.34,n.y*.5+.5);}
// Rapproche un peu la profondeur : ce qui est posé sur le sol ne se fait pas avaler par le relief simplifié du lointain.
vec4 poser(vec3 p,float k){vec4 g=vp*vec4(p,1.),h=vp*vec4(mix(p,oeil.xyz,k),1.);return vec4(g.xy,h.z/h.w*g.w,g.w);}
vec3 brumer(vec3 c,vec3 p){vec3 v=p-oeil.xyz;float d=length(v),f=1.-exp(-d*BRUME*exp(-max(p.y,0.)*.003));return mix(c,ciel(normalize(vec3(v.x,d*.045,v.z))),f);}
vec3 sortie(vec3 c){c*=EXPO;c=clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.);return pow(c,vec3(.4545));}
vec3 lineaire(vec3 c){return pow(c,vec3(2.2));}
float ombreP(vec3 p){if(reg.x<.5)return 1.;vec3 q=(pres*vec4(p,1.)).xyz*.5+.5;vec2 b=abs(q.xy-.5);float f=smoothstep(.5,.43,max(b.x,b.y));if(f<=0.||q.z>1.)return 1.;float e=1.3/2048.,s=texture(tP,q)+texture(tP,q+vec3(e,e*.4,0.))+texture(tP,q+vec3(-e*.4,e,0.))+texture(tP,q+vec3(-e,-e*.4,0.))+texture(tP,q+vec3(e*.4,-e,0.));return mix(1.,s*.2,f);}
`;
const PLEIN = `out vec2 s;void main(){s=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(s,1.,1.);}`;

export const NUANCES = {
  // Pente du sol et creux abrités, calculés une fois.
  normales: [PLEIN, `in vec2 s;out vec4 o;void main(){vec2 p=s*.5*TAILLE;float e=TAILLE/MAILLES,h=alt(p)+.4,k=0.;vec2 g=vec2(altp(p+vec2(e,0.))-altp(p-vec2(e,0.)),altp(p+vec2(0.,e))-altp(p-vec2(0.,e)))/(2.*e);
for(int i=0;i<8;i++){float a=float(i)*.7854+.3,m=0.;vec2 d=vec2(cos(a),sin(a));for(int j=1;j<7;j++){float r=e*1.4*float(j*j);m=max(m,(altp(p+d*r)-h)/r);}k+=m/sqrt(1.+m*m);}
vec3 n=normalize(vec3(-g.x,1.,-g.y));o=vec4(n.xz*.5+.5,1.-k/8.,1.);}`],
  // Ombre portée par les montagnes : on suit le rayon vers le soleil.
  ombres: [PLEIN, `in vec2 s;out vec4 o;void main(){vec2 p=s*.5*TAILLE,d=normalize(astre.xz);float e=TAILLE/MAILLES,h=alt(p)+.3,m=astre.y/length(astre.xz),v=1.,r=e*1.5;
for(int i=0;i<72;i++){float y=h+m*r;v=min(v,.5+(y-altp(p+d*r))/(r*.05+.6));if(v<=0.||y>420.)break;r+=max(e,r*.08);}
o=vec4(vec3(smoothstep(0.,1.,v)),1.);}`],
  terrain: [`layout(location=0)in vec2 a;layout(location=1)in vec4 i;out vec3 p;
void main(){vec2 g=i.xy+a*i.z,q=(g/MAILLES-.5)*TAILLE;float d=distance(vec3(q.x,altb(ivec2(g)),q.y),oeil.xyz),m=clamp((d/i.w-.7)/.28,0.,1.);g-=fract(a*.5)*2.*i.z*m;q=(g/MAILLES-.5)*TAILLE;p=vec3(q.x,alt(q),q.y);gl_Position=vp*vec4(p,1.);}`, `in vec3 p;out vec4 o;
void main(){vec2 uv=p.xz/TAILLE+.5;vec3 v=p-oeil.xyz;float d=length(v);vec4 nt=texture(tN,uv),mt=texture(tMat,uv);vec3 n;n.xz=nt.rg*2.-1.;n.y=sqrt(max(.01,1.-dot(n.xz,n.xz)));
float pr=exp(-d*d*1.6e-4),mo=exp(-d*d*3e-6);vec3 b1=texture(tBruit,p.xz*.0117).rgb-.5,b2=texture(tBruit,p.xz*.067+.3).rgb-.5,b3=texture(tBruit,p.xz*.41).rgb-.5;
vec3 c=texture(tSol,uv).rgb;c*=1.+b1.g*.42+b2.r*.5*mo+b3.b*.62*pr;c=mix(c,c*vec3(1.16,1.04,.8),clamp(b1.r*1.3,0.,.5));
float pente=1.-n.y,roc=smoothstep(.2,.4,pente+b1.b*.14+b2.g*.13*mo);roc=max(roc,mt.g*.45*smoothstep(.06,.2,pente));
vec2 t=abs(n.x)>abs(n.z)?p.zy:p.xy;vec3 r1=texture(tBruit,t*vec2(.021,.055)).rgb-.5,r2=texture(tBruit,t*vec2(.12,.23)).rgb-.5;float g=dot(c,vec3(.33));
c=mix(c,mix(vec3(g),c,.45)*1.06*(1.+r1.r*.8+r2.g*.7*mo+sin(p.y*1.7+r1.b*7.)*.07*mo),roc);
n=normalize(n+vec3(b2.r,0.,b2.g)*.38*mo+vec3(b3.r,0.,b3.g)*.55*pr+roc*(vec3(r1.g,r1.b,r1.r)*.75+vec3(r2.b,r2.r,r2.g)*.95*mo));
c*=mix(.52,1.,smoothstep(-.1,1.3,p.y+b2.b*1.2));c*=mix(vec3(1.),vec3(.6,.66,.5),mt.r*exp(-d*d*9e-4));
float so=texture(tO,uv).r*ombreP(p),ao=nt.b*nt.b;vec3 l=lum.rgb*max(dot(n,astre.xyz),0.)*so;
if(reg.y>0.){vec4 k=texture(tCalque,uv);c=mix(c,lineaire(k.rgb)*(.35+g*2.2),min(1.,k.a*reg.y));}
c=c*(l+ambiante(n)*ao*(1.-mt.b*.42));
if(reg2.z>0.){float w=max(fwidth(p.y),.001),q=abs(fract(p.y/10.-.5)-.5)*10./w;vec3 x=vec3(.006,.011,.009)+vec3(.09,.17,.05)*(1.-min(q*.7,1.))*.5+vec3(.05,.09,.05)*pente;c=mix(c,x/EXPO*1.4,reg2.z*.94);}
if(reg.z>0.){vec2 q=vec2(p.x+TAILLE*.5,TAILLE*.5-p.z)/146.285714,f=abs(fract(q-.5)-.5)/fwidth(q);c=mix(c,vec3(.8)/EXPO,(1.-min(min(f.x,f.y)*.8,1.))*.1*reg.z*exp(-pr*2.));}
o=vec4(sortie(brumer(c,p)),1.);}`],
  mer: [`out vec3 p;void main(){p=vec3(oeil.x+(gl_VertexID%2==0?-32e3:32e3),0.,oeil.z+(gl_VertexID<2?-32e3:32e3));gl_Position=vp*vec4(p,1.);}`, null],
  // Lacs et rivières : une surface construite d'avance, au vrai niveau de l'eau.
  nappe: [`layout(location=0)in vec3 a;out vec3 p;void main(){p=a;gl_Position=poser(a,.004);}`, null],
  ciel: [PLEIN, `in vec2 s;uniform mat4 inv;out vec4 o;float fbm(vec2 q){return texture(tBruit,q).r*.5+texture(tBruit,q*2.3+.2).g*.27+texture(tBruit,q*5.1+.7).b*.15+texture(tBruit,q*11.).r*.08;}
void main(){vec4 w=inv*vec4(s,1.,1.);vec3 d=normalize(w.xyz/w.w-oeil.xyz),c=ciel(d);float k=dot(d,astre.xyz);c+=(astre.w>0.?lum.rgb*40.:vec3(1.1,1.2,1.4))*smoothstep(astre.w>0.?.99955:.99985,astre.w>0.?.9998:.99992,k);
if(astre.w<.5&&d.y>0.){vec2 q=d.xz/(d.y+.35)*26.;vec4 r=texelFetch(tBruit,ivec2(floor(q*5.))&255,0);vec2 f=fract(q*5.)-.5;c+=vec3(.75,.85,1.)*step(.93,r.r)*smoothstep(.22,.0,length(f-(r.gb-.5)*.6))*r.a*(1.-astre.w*2.)*smoothstep(0.,.25,d.y)*.8;}
if(d.y>.005){vec2 q=d.xz/(d.y+.12)*.055+TEMPS*.00022;float n=fbm(q),m=smoothstep(.46,.72,n),e=smoothstep(.46,.72,fbm(q+astre.xz*.012));vec3 b=mix(loin.rgb*.75+haut.rgb*.35,lum.rgb*.42+loin.rgb*.6,clamp(1.-e*.75+.12,0.,1.)*1.6);c=mix(c,b,m*.8*smoothstep(.005,.2,d.y));}
o=vec4(sortie(c),1.);}`],
  arbres: [`layout(location=0)in vec4 a;layout(location=1)in vec4 b;layout(location=2)in vec3 i;layout(location=3)in vec4 j;layout(location=4)in vec4 k;out vec3 p,n,c;out float so;
void main(){float r=j.y*6.2832,e=mix(.55,1.6,j.x),x=cos(r),y=sin(r);mat2 R=mat2(x,y,-y,x);vec3 q=a.xyz*e;q.xz=R*q.xz;n=b.xyz;n.xz=R*n.xz;q.xz+=vec2(sin(TEMPS*1.3+i.x*.31),cos(TEMPS*1.1+i.z*.27))*.0022*q.y*q.y;p=i+q;
c=(b.w<.5?vec3(.055,.038,.024):lineaire(k.rgb)*(.6+.36*a.y/9.))*a.w;c=mix(c,vec3(.72,.78,.85)*a.w,b.w*j.z*smoothstep(.05,.6,n.y+a.w-.8));so=texture(tO,p.xz/TAILLE+.5).r;gl_Position=vp*vec4(p,1.);}`, `in vec3 p,n,c;in float so;out vec4 o;
void main(){vec3 N=normalize(n);float l=max(dot(N,astre.xyz)*.78+.22,0.)*mix(.62,1.,min(astre.y*1.6,1.));o=vec4(sortie(brumer(c*(lum.rgb*l*so*ombreP(p+N*.25)+ambiante(N)*1.15),p)),1.);}`],
  rochers: [`layout(location=0)in vec4 a;layout(location=1)in vec4 b;layout(location=2)in vec3 i;layout(location=3)in vec3 j;layout(location=4)in vec2 k;out vec3 p,n;out vec4 c;out float so;
void main(){vec3 r=radians(j/90.),q,s=sin(r),t=cos(r);float g=mod(k.y,4.),h=floor(k.y/4.)/100.;q=a.xyz*vec3(k.x*.01,h,k.x*.0092);n=b.xyz;
mat3 M=mat3(t.z,s.z,0.,-s.z,t.z,0.,0.,0.,1.);M=mat3(1.,0.,0.,0.,t.x,s.x,0.,-s.x,t.x)*M;M=mat3(t.y,0.,-s.y,0.,1.,0.,s.y,0.,t.y)*M;n=M*n;p=i*.1+M*q;
vec2 uv=i.xz*.1/TAILLE+.5;vec3 sol=texture(tSol,uv).rgb;float l=dot(sol,vec3(.33));c=vec4(g>2.5?vec3(.62,.74,.82):mix(vec3(l),sol,.4)*.9+.02,g);so=texture(tO,p.xz/TAILLE+.5).r;gl_Position=vp*vec4(p,1.);}`, `in vec3 p,n;in vec4 c;in float so;out vec4 o;
void main(){vec3 N=normalize(n),e=abs(N);vec2 t=e.y>.6?p.xz:e.x>e.z?p.zy:p.xy;float d=distance(p,oeil.xyz),k=exp(-d*.004);vec3 b=texture(tBruit,t*.05).rgb-.5,f=texture(tBruit,t*.31).rgb-.5;vec3 q=c.rgb*(1.+b.r*.7+f.g*.8*k);
N=normalize(N+(vec3(b.g,b.b,b.r)*.5+vec3(f.b,f.r,f.g)*.8*k));float h=p.y-alt(p.xz);q=mix(q,texture(tSol,p.xz/TAILLE+.5).rgb,c.a>1.5?0.:smoothstep(.55,.9,N.y+b.b*.6)*.55);q*=mix(.55,1.,smoothstep(-.2,1.6,h));
o=vec4(sortie(brumer(q*(lum.rgb*max(dot(N,astre.xyz),0.)*so*ombreP(p+N*.3)+ambiante(N)),p)),1.);}`],
  herbe: [`layout(location=0)in vec4 a;uniform vec2 champ;out vec3 p,c;out float so;
void main(){int G=int(champ.x);vec2 q=floor(oeil.xz/champ.y)+vec2(gl_InstanceID%G,gl_InstanceID/G)-champ.x*.5;ivec2 w=ivec2(q);vec4 r=texelFetch(tBruit,w&255,0),s=texelFetch(tBruit,(w*7+13)&255,0);vec2 z=(q+r.xy)*champ.y,uv=z/TAILLE+.5;
float d=distance(z,oeil.xz),m=texture(tMat,uv).r*smoothstep(champ.x*champ.y*.5,champ.x*champ.y*.36,d);if(m<.12+r.z*.5){gl_Position=vec4(2.,2.,2.,1.);return;}
float h=mix(.2,.62,s.x*m)*(.7+.6*fract(a.z*.37+s.w)),t=a.z*2.4+s.y*6.28,b=a.y*a.y*(.2+s.z*.45)+sin(TEMPS*1.8+z.x*.6+z.y*.4+s.y*3.)*.09*a.y,e=a.x*(.011+d*.0011);vec2 f=vec2(cos(t),sin(t)),o=vec2(cos(t*1.7+s.x*9.),sin(t*1.7+s.x*9.))*(.05+.24*fract(a.z*.618+s.w));
p=vec3(z.x+o.x+f.x*e-f.y*b*h,alt(z+o)+a.y*h-.03,z.y+o.y+f.y*e+f.x*b*h);c=texture(tSol,uv).rgb*mix(.42,1.35,a.y)*mix(vec3(.66,.86,.62),vec3(1.02,.9,.68),fract(s.w*3.7+a.z*.21))*(.82+.4*r.w);so=texture(tO,uv).r;gl_Position=vp*vec4(p,1.);}`, `in vec3 p,c;in float so;out vec4 o;
void main(){vec3 n=vec3(0.,1.,0.);o=vec4(sortie(brumer(c*(lum.rgb*(max(astre.y,0.)*.62+.16)*so*ombreP(p)+ambiante(n)),p)),1.);}`],
  routes: [`layout(location=0)in vec3 a;layout(location=1)in vec3 r;out vec3 p,u;void main(){p=a;u=r;gl_Position=poser(a,.0025);}`, `in vec3 p,u;out vec4 o;
void main(){float d=distance(p,oeil.xyz),f=1.-smoothstep(300.,520.,d);if(f<.01)discard;vec3 b=texture(tBruit,p.xz*.37).rgb,g=texture(tBruit,p.xz*.05).rgb;float x=abs(u.x),a;vec3 c;vec2 uv=p.xz/TAILLE+.5;
if(u.z<0.){c=vec3(.13,.12,.105)*(.6+b.r*.8);a=smoothstep(1.,.8,x+(b.g-.5)*.3);if(fract(u.y/.66)<.4&&x<.66)c=vec3(.07,.048,.032)*(.7+b.b*.6);if(abs(x-.4)<.035)c=vec3(.3,.27,.25);}
else if(u.z>6.){c=vec3(.052,.054,.055)*(.65+b.r*.5+g.g*.5);a=smoothstep(1.,.9,x+(b.g-.5)*.12+(g.r-.5)*.14);if(x*u.z<.2&&fract(u.y/8.)<.42)c=mix(c,vec3(.42,.36,.16),.8*step(.3,b.b));if(abs(x-.86)*u.z<.11)c=mix(c,vec3(.4),.55*step(.4,b.b));}
else{c=vec3(.19,.135,.085)*(.65+b.r*.6);a=smoothstep(1.,.45,x+(b.g-.5)*.5)*.85;}
vec3 n=normalize(vec3(b.r-.5,2.4,b.g-.5));float so=texture(tO,uv).r*ombreP(p+vec3(0.,.1,0.));o=vec4(sortie(brumer(c*(lum.rgb*max(dot(n,astre.xyz),0.)*so+ambiante(n)*texture(tN,uv).b),p)),a*f);}`],
  // Bases, pylônes : sommets avec leur couleur, posés par x, y, z et un angle.
  solide: [`layout(location=0)in vec3 a;layout(location=1)in vec3 b;layout(location=2)in vec3 k;layout(location=3)in float m;uniform vec4 place;out vec3 p,n,c,l,ln;flat out float mt;void main(){float x=cos(place.w),y=sin(place.w);mat2 R=mat2(x,-y,y,x);mt=m;l=a;ln=b;p=a;p.xz=R*p.xz;p+=place.xyz;n=b;n.xz=R*n.xz;c=k;gl_Position=vp*vec4(p,1.);}`, `in vec3 p,n,c,l,ln;flat in float mt;uniform vec4 place;uniform float eclat;out vec4 o;
${COMMUN}void main(){vec3 N=normalize(n),e=abs(N);int m=int(mt+.5);float loinB=distance(p,oeil.xyz);
if(m!=8&&loinB<420.){vec3 L=normalize(ln);vec2 u=patron(l,L);vec3 t=matiere(m,u);if(t.z<0.)discard;float b;vec3 q=teinte(m,lineaire(c),t,u,l.y,b),h=creuser(m,L,u,t.x,max(.004,loinB*.0007));float x=cos(place.w),y=sin(place.w);h.xz=mat2(x,-y,y,x)*h.xz;h=normalize(mix(h,N,smoothstep(60.,240.,loinB)));if(m==9){o=vec4(sortie(q*3.),1.);return;}
vec3 v=normalize(oeil.xyz-p),r=reflect(-v,h);float so=texture(tO,p.xz/TAILLE+.5).r*ombreP(p+N*.08);vec3 k=q*(lum.rgb*max(dot(h,astre.xyz),0.)*so+ambiante(h)*mix(.6,1.,h.y*.5+.5));k+=mix(vec3(.04),q*1.6,b)*(lum.rgb*so*pow(max(dot(normalize(v+astre.xyz),h),0.),mix(14.,58.,b))*b+ciel(r)*b*.4);o=vec4(sortie(brumer(k+eclat*q,p)),1.);return;}
vec2 t=e.y>.6?p.xz:e.x>e.z?p.zy:p.xy;float g=texture(tBruit,t*.6).r*.35+texture(tBruit,t*.09).g*.35+.65;float so=texture(tO,p.xz/TAILLE+.5).r*ombreP(p+N*.08);vec3 q=lineaire(c)*g;o=vec4(sortie(brumer(q*(lum.rgb*max(dot(N,astre.xyz),0.)*so+ambiante(N)*mix(.6,1.,N.y*.5+.5))+eclat*q,p)),1.);}`],
  // Traits lumineux : trajet, métro, câbles, faisceaux. Toujours assez épais pour être vus de loin.
  traits: [`layout(location=0)in vec2 c;layout(location=1)in vec3 a;layout(location=2)in vec3 b;layout(location=3)in vec3 l;layout(location=4)in vec4 k;uniform vec3 ecran;out vec4 col;out vec3 s;
void main(){vec4 A=vp*vec4(a,1.),B=vp*vec4(b,1.);if(A.w<.1&&B.w<.1){gl_Position=vec4(2.,2.,2.,1.);return;}if(A.w<.1)A=mix(A,B,(.1-A.w)/(B.w-A.w));else if(B.w<.1)B=mix(B,A,(.1-B.w)/(A.w-B.w));
vec2 d=(B.xy/B.w-A.xy/A.w)*ecran.xy;float L=length(d);d=L>1e-3?d/L:vec2(1.,0.);vec4 P=mix(A,B,c.y);P.xy+=vec2(-d.y,d.x)*c.x*max(l.x*ecran.z/P.w,l.y)/ecran.xy*P.w;col=k;s=vec3(c.x,distance(a,b)*c.y,l.z);if(l.z<0.)s.y=c.y;gl_Position=P;}`, `in vec4 col;in vec3 s;uniform float force;out vec4 o;
void main(){float a=1.-smoothstep(.55,1.,abs(s.x));if(s.z>0.)a*=.35+.65*smoothstep(.0,.12,abs(fract(s.y/s.z-TEMPS*.6)-.5)-.18);if(s.z<0.)a*=pow(1.-s.y,1.6)*(.75+.25*sin(TEMPS*2.4));o=vec4(col.rgb,col.a*a*force);}`],
};
NUANCES.mer[1] = NUANCES.nappe[1] = `in vec3 p;uniform float nappe;out vec4 o;
void main(){vec3 v=p-oeil.xyz;float d=length(v);v/=d;vec2 q=p.xz,uv=q/TAILLE+.5;bool la=max(abs(q.x),abs(q.y))<TAILLE*.5;float z=p.y-(la?alt(q):-60.);if(z<=0.)discard;float t=TEMPS,k=exp(-d*.0035);
vec3 b=texture(tBruit,q*.0091+t*vec2(.0021,.0016)).rgb+texture(tBruit,q*.029-t*vec2(.0045,-.0037)).gbr+texture(tBruit,q*.21+t*vec2(.019,.013)).brg*k-1.-.5*k;float m=.05+.2*exp(-d*.0016);vec3 n=normalize(vec3(b.r*m,1.,b.g*m));
float f=.02+.98*pow(1.-max(dot(-v,n),0.),5.),so=la?texture(tO,uv).r:1.;vec3 r=reflect(v,n);r.y=abs(r.y);
vec3 c=nappe>.5?mix(vec3(.10,.17,.12),vec3(.014,.045,.045),1.-exp(-z*.7)):mix(vec3(.09,.38,.36),vec3(.006,.052,.085),1.-exp(-z*.13));c*=1.+b.b*.18;
c*=lum.rgb*max(astre.y,0.)*.8*(so*.7+.3)+haut.rgb*.8+loin.rgb*.22;c=mix(c,ciel(r)*.92,f)+lum.rgb*pow(max(dot(r,astre.xyz),0.),260.)*4.*so*step(.001,astre.w+.002);
float e=texture(tBruit,q*.043+t*.004).b,w=nappe>.5?0.:smoothstep(.5,.05,z+(e-.5)*.7+sin(t*.8+e*11.)*.12)*mix(.45,smoothstep(.3,.7,texture(tBruit,q*.083).r+.1),k);c=mix(c,(lum.rgb*max(astre.y,.06)*.9+haut.rgb)*.62,w*.75);
o=vec4(sortie(brumer(c,p)),clamp(max(max(1.-exp(-z*(nappe>.5?1.6:.62)),f),w*.8),0.,1.));}`;
export const source = ([v, f]) => [TETE + v, TETE + f];

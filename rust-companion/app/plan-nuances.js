// Programmes graphiques des bases (WebGL2). Matières dessinées par calcul : aucune image à télécharger.
// Repère : x et z au sol, y vers le haut, en mètres.
// Partagé avec l'île en 3D : une base posée sur la carte garde ses matières.
export const COMMUN = `vec4 br(vec2 u){return texture(tBruit,u);}
float h1(float x){return fract(sin(x*127.1)*43758.5453);}
float h2(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
// Relief, nuance et usure d'une matière au point u (mètres). Usure < 0 : un trou entre deux branches.
vec3 matiere(int m,vec2 u){
if(m==0){float k=u.x*6.2+sin(u.y*1.7+floor(u.x*6.2)*2.)*.09,s=fract(k)-.5,r=h1(floor(k)+3.),l=.31+.15*r,t=1.-s*s/(l*l);return vec3(sqrt(max(t,0.))*.035,.66+.5*r,t>0.?0.:-1.);}
if(m==1||m==6){vec2 q=m==1?u:u.yx;float w=m==1?.27:.18,k=q.x/w,i=floor(k),f=abs(fract(k)-.5)*2.,g=br(vec2(q.x*.9+i*.37,q.y*.06+i*.21)).r*.65+br(vec2(q.x*3.1,q.y*.2+i*.5)).g*.35,j=smoothstep(0.,.012,abs(fract(q.y/2.4+h1(i))-.5)*2.4);return vec3((1.-smoothstep(.86,1.,f))*j*.02+g*.009,.7+.36*h1(i+7.)+(g-.5)*.62,1.-(1.-smoothstep(.88,1.,f))*j);}
if(m==2){vec2 w=u+(br(u*.13).rg-.5)*.12;float y=w.y/.43,r=floor(y),x=w.x/(.6+.34*h1(r))+h1(r+9.)*4.,i=floor(x);vec2 d=vec2(abs(fract(x)-.5),abs(fract(y)-.5));float e=min((.5-d.x)*.7,(.5-d.y)*.43),b=br(u*.31).b;return vec3(smoothstep(.0,.05,e)*.034+b*.016,.72+.38*h2(vec2(i,r))+(b-.5)*.34,1.-smoothstep(.004,.03,e));}
if(m==3){float s=sin(u.x*41.888)*.5+.5,p=.5-abs(fract(u.x)-.5),j=smoothstep(.0,.012,p),v=smoothstep(.022,.014,length(vec2(fract(u.x*4.)-.5,(fract(u.y/1.38)-.12)*5.5)*.25));return vec3(s*.015*j+v*.012,.9+.18*h1(floor(u.x))-.2*(1.-j),smoothstep(.5,.8,br(u*.11).r+br(u*.6).g*.28));}
if(m==4){vec2 f=abs(fract(u)-.5);float e=.5-max(f.x,f.y),v=length(f-.42);return vec3(smoothstep(0.,.03,e)*.02+smoothstep(.03,.018,v)*.012,.84+.22*h2(floor(u))+(br(u*.8).a-.5)*.1-.4*(1.-smoothstep(0.,.02,e)),smoothstep(.6,.82,br(u*.23).r));}
if(m==5)return vec3(br(u*.35).r*.012+br(u*1.3).g*.004,.86+(br(u*.5).b-.5)*.4,smoothstep(.52,.8,br(u*.17).g+br(u*.9).r*.24));
if(m==7)return vec3(br(u*1.7).r*.02,.8+br(u*.7).g*.36,0.);
return vec3(0.,1.,0.);}
vec2 patron(vec3 p,vec3 n){return abs(n.y)>.6?p.xz:vec2(dot(p,normalize(vec3(n.z,0.,-n.x))),p.y);}
// Couleur finale : usure, rouille, mousse. b : brillance (0 mat, 1 métal poli).
vec3 teinte(int m,vec3 a,vec3 t,vec2 u,float y,out float b){a*=t.y;b=0.;
if(m==1||m==6)a*=1.-t.z*.6;
if(m==2){a=mix(a,vec3(.05,.046,.038),t.z*.85);a=mix(a,vec3(.07,.1,.03),smoothstep(.55,.8,br(u*.19).g)*smoothstep(1.2,-.32,y)*.55);}
if(m==3){a=mix(a,vec3(.2,.075,.028)*(.7+br(u*.9).b*.6),t.z*.72);b=.42*(1.-t.z);}
if(m==4){a=mix(a,a*1.9,t.z*.35);b=.62;}
if(m==5){a=mix(a,vec3(.12,.048,.022),t.z*.62);b=.22*(1.-t.z);}return a;}
// Normale creusée par le relief de la matière. T et B : les deux axes de la face.
vec3 creuser(int m,vec3 N,vec2 u,float r,float e){vec3 T=abs(N.y)>.6?vec3(1.,0.,0.):normalize(vec3(N.z,0.,-N.x)),B=abs(N.y)>.6?vec3(0.,0.,1.):vec3(0.,1.,0.);return normalize(N-(T*(matiere(m,u+vec2(e,0.)).x-r)+B*(matiere(m,u+vec2(0.,e)).x-r))/e*(m==8?0.:.75));}
`;
const TETE = `#version 300 es
precision highp float;precision highp int;precision highp sampler2DShadow;
uniform mat4 vp,vpo;uniform vec3 oeil,soleil;uniform vec4 reg,flash,voile;uniform vec3 flashC;uniform vec2 ecran;
uniform sampler2D tBruit,tAO;uniform sampler2DShadow tOmbre;
${COMMUN}vec3 lin(vec3 c){return pow(c,vec3(2.2));}
vec3 sortie(vec3 c){c=clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.);return pow(c,vec3(.4545));}
const float SOL=-.32;   // l'herbe est plus basse que le dessus des fondations
// Distance au bord le plus proche d'un pavage irrégulier : les lignes de cassure.
float fente(vec2 u){vec2 g=floor(u),f=fract(u),m=vec2(0.),a=vec2(0.);float d=9.,e=9.;for(int i=0;i<9;i++){vec2 o=vec2(i%3-1,i/3-1),r=o+.1+.8*vec2(h2(g+o),h2(g+o+7.3))-f;float t=dot(r,r);if(t<d){d=t;a=r;m=o;}}for(int i=0;i<9;i++){vec2 o=m+vec2(i%3-1,i/3-1),r=o+.1+.8*vec2(h2(g+o),h2(g+o+7.3))-f,q=r-a;if(dot(q,q)>1e-4)e=min(e,dot(.5*(a+r),normalize(q)));}return e;}
float ombre(vec3 p){vec3 q=(vpo*vec4(p,1.)).xyz*.5+.5;if(max(abs(q.x-.5),abs(q.y-.5))>.5||q.z>1.)return 1.;float s=0.;for(int i=0;i<9;i++)s+=texture(tOmbre,q+vec3(vec2(i%3-1,i/3-1)*vec2(.9/2048.,.75/2048.),0.));return s/9.;}
// a : couleur, b : brillance (0 mat, 1 métal poli)
vec3 eclairer(vec3 p,vec3 n,vec3 g,vec3 a,float b,float ao){
vec3 v=normalize(oeil-p),h=normalize(v+soleil);float s=ombre(p+g*.035)*max(dot(n,soleil),0.);
vec3 c=a*(vec3(1.98,1.74,1.4)*s+mix(vec3(.13,.125,.1),vec3(.25,.32,.44),n.y*.5+.5)*ao+vec3(.07,.085,.12)*max(dot(n,normalize(vec3(-soleil.x,.3,-soleil.z))),0.)*ao);
float f=pow(1.-max(dot(n,v),0.),4.);vec3 r=reflect(-v,n);
c+=mix(vec3(1.),a*2.4,b)*(vec3(2.,1.7,1.3)*s*pow(max(dot(n,h),0.),mix(14.,58.,b))*b*1.1+mix(vec3(.08,.075,.06),vec3(.34,.43,.57),smoothstep(-.3,.5,r.y))*ao*(b*.38+f*.12*(1.-b)));
vec3 e=flash.xyz-p;c+=a*flashC*max(dot(n,normalize(e))*.8+.2,0.)/(1.+dot(e,e)*.12);return c;}
`;
// Les pièces cachées (étage ou étape au-dessus) sortent de l'image d'un bloc.
const PIECE = `layout(location=0)in vec3 a;layout(location=1)in vec3 b;layout(location=2)in vec3 k;layout(location=3)in vec3 e;out vec3 p,n,c;flat out vec2 g;
void main(){p=a;n=b;c=k;g=vec2(e.x,e.z);gl_Position=e.x>reg.x+.5||e.y>reg.y+.4?vec4(2.,2.,2.,1.):vp*vec4(a,1.);}`;
const MATIERE = `in vec3 p,n,c;flat in vec2 g;out vec4 o;
void main(){int m=int(g.y+.5);vec3 N=normalize(n);vec2 u=patron(p,N);float d=distance(p,oeil);
vec3 t=matiere(m,u);if(t.z<0.)discard;
if(voile.a>1.5){float k=voile.a-2.;vec2 w=u+(br(u*.3).rg-.5)*.35;float z=br(u*.17+.3).b,f=smoothstep(.012+.045*k,.0,fente(w*.95))*smoothstep(1.02-k*1.05,1.22-k*1.05,z+.28)+smoothstep(.05*k,0.,fente(w*2.6+4.))*smoothstep(.95,1.25,z+k*.75)*.85;o=vec4(vec3(.012,.01,.008)*.0,min(f+k*.62*smoothstep(.3,.75,br(u*.11).g*.7+br(u*.45).r*.3+k*.12),.94));return;}
if(voile.a>0.){float f=.45+.55*pow(1.-abs(dot(N,normalize(oeil-p))),2.)+.25*N.y;o=vec4(voile.rgb*voile.a*(.6+f),voile.a);return;}
vec3 q=creuser(m,N,u,t.x,max(.004,d*.0007));
if(m==9){o=vec4(sortie(lin(c)*t.y*2.6),1.);return;}
float b;vec3 a=teinte(m,lin(c),t,u,p.y,b);
if(reg.z>.5&&abs(g.x-reg.x)<.5)a=mix(a,vec3(.42,.78,.07)*(.45+.55*t.y),.6);
float ao=texture(tAO,gl_FragCoord.xy/ecran).r;ao*=mix(.72,1.,smoothstep(0.,.5,abs(N.y)>.6?1.:mod(p.y+.001,3.)));
o=vec4(sortie(eclairer(p,q,N,a,b,ao)),1.);}`;
const PLEIN = `out vec2 s;void main(){s=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(s,0.,1.);}`;
const DISQUE = `uniform vec4 disque;out vec3 p;out vec2 s;void main(){s=vec2(gl_VertexID%2==0?-1.:1.,gl_VertexID<2?-1.:1.);p=vec3(disque.x+s.x*disque.z,SOL,disque.y+s.y*disque.z);gl_Position=vp*vec4(p,1.);}`;

const NUANCES = {
  piece: [PIECE, MATIERE],
  profondeur: [PIECE, `in vec3 p,n,c;flat in vec2 g;void main(){if(g.y<.5&&matiere(0,patron(p,normalize(n))).z<0.)discard;}`],
  // Débris : un cube par éclat, tourné et placé à chaque image.
  eclat: [`layout(location=0)in vec3 a;layout(location=1)in vec3 b;layout(location=4)in vec3 i;layout(location=5)in vec3 t;layout(location=6)in vec4 r;layout(location=7)in vec4 k;out vec3 p,n,c;flat out vec2 g;
vec3 tourne(vec3 v){return v+2.*cross(r.xyz,cross(r.xyz,v)+r.w*v);}void main(){p=i+tourne(a*t);n=tourne(b);c=k.rgb;g=vec2(-9.,k.a);gl_Position=vp*vec4(p,1.);}`, MATIERE],
  sol: [DISQUE, `in vec3 p;in vec2 s;uniform vec4 disque,pointeur;out vec4 o;
void main(){vec4 b=br(p.xz*.021),f=br(p.xz*.17),g=br(p.xz*.83);float r=length(s),bord=1.-smoothstep(.58,.97,r+(b.r-.5)*.34);if(bord<=.004)discard;
vec3 c=mix(vec3(.05,.082,.022),vec3(.1,.105,.036),smoothstep(.42,.7,b.g+f.r*.25));c=mix(c,vec3(.105,.08,.05),smoothstep(.62,.84,b.b+f.g*.22));c*=.55+.62*f.b+.7*(g.r-.4);
vec3 n=normalize(vec3((f.r-.5)*.5+(g.g-.5)*.7,1.,(f.b-.5)*.5+(g.b-.5)*.7));c=eclairer(p,n,vec3(0.,1.,0.),max(c,0.),0.,texture(tAO,gl_FragCoord.xy/ecran).r);
if(pointeur.z>0.){vec2 q=(p.xz-1.5)/3.,l=abs(fract(q-.5)-.5)/fwidth(q);vec2 e=p.xz-pointeur.xy;c+=vec3(.45,.68,.12)*(1.-min(min(l.x,l.y),1.))*pointeur.z*exp(-dot(e,e)*.022);}
o=vec4(sortie(c)*bord,bord);}`],
  solProf: [DISQUE, `void main(){}`],
  brin: [`layout(location=0)in vec2 a;layout(location=1)in vec4 i;uniform vec4 disque;out vec3 p,c;out float t;
void main(){float k=float(gl_VertexID/3),w=i.w+k*2.4,h=(.16+.3*h1(i.x*3.+k))*i.z;vec2 d=vec2(cos(w),sin(w));p=vec3(i.x,SOL,i.y);p.xz+=d*(.05+a.y*a.y*h*.5)+vec2(-d.y,d.x)*a.x*.022;p.y=SOL+a.y*h;t=a.y;
float b=br(i.xy*.021).g,r=length(i.xy-disque.xy)/disque.z;c=mix(vec3(.07,.125,.03),vec3(.16,.165,.055),smoothstep(.35,.7,b+h1(k+i.x)*.25));gl_Position=r>.86?vec4(2.,2.,2.,1.):vp*vec4(p,1.);}`, `in vec3 p,c;in float t;out vec4 o;void main(){o=vec4(sortie(eclairer(p,vec3(0.,1.,0.),vec3(0.,1.,0.),c*mix(.35,1.15,t),0.,texture(tAO,gl_FragCoord.xy/ecran).r)),1.);}`],
  // Fumée, feu et étincelles : des taches molles face à l'œil. k.a = 1 : lumière pure, 0 : fumée.
  tache: [`layout(location=4)in vec3 i;layout(location=5)in vec3 t;layout(location=6)in vec4 k;uniform vec3 droite,dessus;out vec2 s;out vec4 c;out float r;
void main(){s=vec2(gl_VertexID%2==0?-1.:1.,gl_VertexID<2?-1.:1.);r=t.y;vec2 q=mat2(cos(r),sin(r),-sin(r),cos(r))*s*t.x;c=vec4(k.rgb,k.a);gl_Position=vp*vec4(i+droite*q.x+dessus*q.y,1.);s.x+=0.;r=t.z;}`, `in vec2 s;in vec4 c;in float r;out vec4 o;
void main(){float d=length(s);if(d>1.)discard;float n=br(s*.13+r*.7).r*.6+br(s*.31+r).g*.4,a=smoothstep(1.,.15,d+(n-.5)*.9)*r;o=vec4(sortie(c.rgb)*a,a*(1.-c.a));}`],
  // Occlusion : les coins et le pied des murs reçoivent moins de ciel.
  ao: [PLEIN, `in vec2 s;uniform sampler2D tProf;uniform vec4 proj;uniform vec2 pas,dec;out vec4 o;
vec3 vue(vec2 q){float d=texture(tProf,q).r*2.-1.,z=2.*proj.z*proj.w/(proj.w+proj.z-d*(proj.w-proj.z));return vec3((q*2.-1.-dec)*proj.xy*z,-z);}
void main(){vec2 q=gl_FragCoord.xy*pas;if(texture(tProf,q).r>=1.){o=vec4(1.);return;}vec3 P=vue(q),x=vue(q+vec2(pas.x,0.))-P,X=P-vue(q-vec2(pas.x,0.)),y=vue(q+vec2(0.,pas.y))-P,Y=P-vue(q-vec2(0.,pas.y));if(abs(X.z)<abs(x.z))x=X;if(abs(Y.z)<abs(y.z))y=Y;
vec3 N=normalize(cross(x,y));const float R=.95;float a=texelFetch(tBruit,ivec2(gl_FragCoord.xy)&255,0).a*6.283,t=0.;
for(int i=0;i<16;i++){float k=(float(i)+.5)/16.,w=a+float(i)*2.4;vec3 v=vue(q+vec2(cos(w),sin(w))*k*R/(-P.z)/proj.xy*.5)-P;float l=dot(v,v),f=max(R*R-l,0.);t+=f*f*f*max((dot(v,N)-.012+P.z*.0006)/(l+.01),0.);}
o=vec4(max(0.,1.-t*4./(R*R*R*R*R*R*16.)));}`],
  flou: [PLEIN, `in vec2 s;uniform sampler2D tProf;uniform vec2 pas;out vec4 o;void main(){vec2 q=gl_FragCoord.xy*pas;float t=0.;for(int i=0;i<16;i++)t+=texture(tProf,q+(vec2(i%4,i/4)-1.5)*pas).r;o=vec4(t/16.);}`],
};
export const programmes = Object.fromEntries(Object.entries(NUANCES).map(([k, l]) => [k, l.map(s => TETE + s)]));

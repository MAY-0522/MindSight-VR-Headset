// MindSight VR Headset
#define NOMINMAX
#include <windows.h>  // for MS Windows
#include <GL/glut.h>
#include <GL/freeglut_ext.h>  // FreeGLUT extensions
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

const double pi=3.14159265359, rad=pi/180;
const int white=0xeaf2f7, steel=0x8b9eae, ink=0x182636, black=0x091423;
const int blue=0x00c4ec, pad=0x99afc1, silver=0xb8c9d7;
int w=1000,h=900, dragX,dragY;
double yaw=45, pitch=16, zoom=1;
GLint stencilBits;
bool shadow=false, test=false, wire=false, labels=true;
GLuint fabric,baseList;
bool perspective=false;

void finishPart(int col)  // material properties
{
    if(shadow) return;
    bool metal=col==steel || col==silver;
    bool soft=col==pad || col==ink;
    float k=metal?.76f:soft?.065f:.24f;
    GLfloat reflection[]={k,k,k,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,reflection);  // specular reflection
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,metal?78.f:soft?10.f:36.f);  // shininess
}

void colour(int c)
{
    if(!shadow) glColor3ub(c>>16,(c>>8)&255,c&255);
}

void place(double x,double y,double z)
{
    glPushMatrix();  // save the current matrix
    glTranslated(x,y,z);
}

double power(double a,double b)
{
    return a<0 ? -pow(-a,b) : pow(a,b);
}

// For the rounded panels
void panel(double x,double y,double z,double a,double b,double c,int col,double e=.32)
{
    place(x,y,z);
    colour(col);
    finishPart(col);
    glScalef(a,b,c);  // scale the part
    for(int i=0;i<24;i++){
        glBegin(GL_QUAD_STRIP);
        for(int j=0;j<=48;j++)
            for(int k=0;k<2;k++){
                double t=(i+k-12)*pi/24, u=j*pi/24;
                double X=cos(t)*cos(u), Y=sin(t), Z=cos(t)*sin(u);
                glNormal3f(power(X,2-e),power(Y,2-e),power(Z,2-e));  // normal at each vertex
                double px=power(X,e),py=power(Y,e),pz=power(Z,e);
                glTexCoord2f(3.6*a*px,3.6*(b*py+c*pz));  // texture coordinates
                glVertex3d(px,py,pz);
            }
        glEnd();
    }
    glPopMatrix();  // restore the matrix
}

void cube(double x,double y,double z,double a,double b,double c,int col)
{
    place(x,y,z);
    colour(col);
    finishPart(col);
    glScalef(a,b,c);
    glShadeModel(GL_FLAT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);  // cull back faces
    glutSolidCube(1);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    glPopMatrix();
}

void rod(double x,double y,double z,double X,double Y,double Z,double r,int col)
{
    place(x,y,z);
    colour(col);
    finishPart(col);
    X-=x; Y-=y; Z-=z;
    double len=sqrt(X*X+Y*Y+Z*Z);
    if(X || Y) glRotated(acos(Z/len)/rad,-Y,X,0);  // rotate the cylinder into position
    else if(Z<0) glRotatef(180,1,0,0);
    glutSolidCylinder(r,len,48,2);
    glPopMatrix();
}

void ball(double x,double y,double z,double r,int col)
{
    place(x,y,z);
    colour(col);
    glutSolidSphere(r,28,18);
    glPopMatrix();
}

void ring(double x,double y,double z,double r,double tube,int col)
{
    place(x,y,z);
    colour(col);
    glutSolidTorus(tube,r,16,64);
    glPopMatrix();
}

void hinge(double x,double y,double z,double r)
{
    place(x,y,z);
    glRotatef(90,0,1,0);
    rod(0,0,-r*.72,0,0,r*.72,r,ink);
    for(int s=-1;s<=1;s+=2){
        rod(0,0,s*r*.72,0,0,s*r*.85,r*.86,silver);
        ring(0,0,s*r*.85,r*.63,r*.07,blue);
        rod(0,0,s*r*.85,0,0,s*r*.89,r*.38,steel);
    }
    glPopMatrix();
}

int mode=0, scene=0, lastTick=0;
bool paused=false;
double clockSec=0, relax=0, lift=0, lean=0, roll=0, stepPhase=0;
double startRest=0,startLift=0,startLean=0,startRoll=0;

double smooth(double t)
{
    if(t<=0) return 0;
    if(t>=1) return 1;
    return t*t*(3-2*t);
}

// #define WITH_VR_PANEL
#ifdef WITH_VR_PANEL
#include "VRPanel.inc"
#endif

void pose(double time)
{
    double t=time;
    scene=mode;
    if(mode==4){  // automatic animation
        t=fmod(time,21);
        scene=t<6 ? 1 : t<15 ? 2 : 3;
        if(scene==2) t-=6;
        if(scene==3) t-=15;
    }
    double fade=smooth(t/1.2);
    if(mode==4) fade*=smooth(((scene==2?9:6)-t)/1.2);
    double rest=scene==2 ? smooth(t/3.4) : 0;  // 3.4 seconds to recline
    if(mode==4 && scene==2) rest*=smooth((9-t)/3.4);
    double blend=1-smooth(time/3.4);
    relax=startRest*blend+(1-blend)*rest;
    if(startRest==0) relax=rest;
    if(scene==2 && startRest>0 && time<3.4) relax=startRest+(1-startRest)*rest;
    if(startRest>0 && scene!=2) fade*=1-blend;
    stepPhase=2*pi*2.3*t;
#ifdef WITH_VR_PANEL
    travel=t;
    updatePulse(time);
#endif
    lift=startLift*(1-smooth(time/1.2));
    lean=startLean*(1-smooth(time/1.2));
    roll=startRoll*(1-smooth(time/1.2));
    if(scene==1){  // running
        lift+=fade*(.174-.083*cos(stepPhase));
        lean+=fade*(2.2+.69*sin(stepPhase));
        roll+=fade*1.45*sin(stepPhase*.5);
    }
    if(scene==3){  // wave motion
        lift+=fade*(.12+.085*sin(t*2.4));
        lean+=fade*1.7*sin(t*2.4+.4);
        roll+=fade*5*sin(t*1.8);
    }
}

void changeMode(int n)
{
    startRest=relax; startLift=lift; startLean=lean; startRoll=roll;
    clockSec=0;
#ifdef WITH_VR_PANEL
    previousTime=0;
#endif
    mode=n;
    paused=false;
    lastTick=glutGet(GLUT_ELAPSED_TIME);
    pose(0);
}

void update(int)
{
    int now=glutGet(GLUT_ELAPSED_TIME);
    if(!paused && !test && (mode || clockSec<3.5)){
        clockSec+=(now-lastTick)*.001;
        pose(clockSec);
        glutPostRedisplay();  // redraw the scene
    }
    lastTick=now;
    glutTimerFunc(16,update,0);  // call update again after 16 ms
}

void tilt()
{
    glPushMatrix();
    glTranslated(0,1.10+lift,0);
    glRotated(roll,0,0,1);
    glRotated(lean,1,0,0);
    glTranslated(0,-1.10,0);
}

void recline()
{
    glPushMatrix();
    glTranslated(0,1.57,-.84);  // backrest pivot
    glRotated(-66*relax,1,0,0);
    glTranslated(0,-1.57,.84);
}


void platform()
{
    rod(0,.01,0,0,.10,0,1.42,ink);
    rod(0,.10,0,0,.14,0,1.41,blue);
    rod(0,.14,0,0,.23,0,1.43,white);
    rod(0,.23,0,0,.26,0,1.32,steel);
    rod(0,.26,0,0,.28,0,1.22,ink);
}

// Three pairs of pistons
void pistons()
{
    tilt();
    rod(0,1.12,0,0,1.25,0,.92,steel);
    rod(0,1.25,0,0,1.31,0,.86,black);
    glPopMatrix();
    for(int i=0;i<3;i++)
        for(int s=-1;s<=1;s+=2){
            double a=(120*i+s*12)*rad,b=(120*i+s*48)*rad;
            double x=1.08*sin(a),z=1.08*cos(a),X=.75*sin(b),Z=.75*cos(b);
            double Y=1.10+lift+X*sin(roll*rad)-Z*sin(lean*rad)*cos(roll*rad);
            X=X*cos(roll*rad)+Z*sin(lean*rad)*sin(roll*rad);
            Z*=cos(lean*rad);
            double len=sqrt((X-x)*(X-x)+(Y-.34)*(Y-.34)+(Z-z)*(Z-z));
            double dx=(X-x)/len,dy=(Y-.34)/len,dz=(Z-z)/len;
            ball(x,.34,z,.128,steel);
            ball(X,Y,Z,.115,ink);
            rod(x,.34,z,X,Y,Z,.063,silver);
            rod(x,.34,z,x+.58*dx,.34+.58*dy,z+.58*dz,.112,white);
            rod(x+.51*dx,.34+.51*dy,z+.51*dz,x+.60*dx,.34+.60*dy,z+.60*dz,.119,ink);
            rod(x+.46*dx,.34+.46*dy,z+.46*dz,x+.49*dx,.34+.49*dy,z+.49*dz,.115,blue);
        }
}

GLuint webbing,trim;
GLUquadric* lensBody;
GLUnurbs* brow;
// Texture mapping
void makeTextures()
{
    GLubyte beltTex[16][16],stripe[64];
    for(int i=0;i<16;i++)
        for(int j=0;j<16;j++)
            beltTex[i][j]=((i+j)%4<2) == ((i-j+16)%4<2)?188:248;
    glGenTextures(1,&webbing);
    glBindTexture(GL_TEXTURE_2D,webbing);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D,0,GL_LUMINANCE,16,16,0,GL_LUMINANCE,GL_UNSIGNED_BYTE,beltTex);  // 2D texture for the belt
    for(int i=0;i<64;i++) stripe[i]=GLubyte(170+80*pow(cos(pi*i/32),4));
    glGenTextures(1,&trim);
    glBindTexture(GL_TEXTURE_1D,trim);
    glTexParameteri(GL_TEXTURE_1D,GL_TEXTURE_WRAP_S,GL_CLAMP);
    gluBuild1DMipmaps(GL_TEXTURE_1D,GL_LUMINANCE,64,GL_LUMINANCE,GL_UNSIGNED_BYTE,stripe);  // 1D texture for the lens rim
    glTexParameteri(GL_TEXTURE_1D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
}

void beltMapping()
{
    GLfloat s[]={3,0,0,0}, blend[]={.32f,.44f,.55f,1};
    GLdouble t[]={0,5,0,0};
    glBindTexture(GL_TEXTURE_2D,webbing);
    glTexGeni(GL_S,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);
    glTexGenf(GL_T,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);
    glTexGenfv(GL_S,GL_OBJECT_PLANE,s);
    glTexGendv(GL_T,GL_OBJECT_PLANE,t);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_BLEND);
    glTexEnvfv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_COLOR,blend);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    glEnable(GL_TEXTURE_2D);
}

void barrel()
{
    place(0,0,-.294);
    colour(black);
    gluCylinder(lensBody,.221,.221,.12,64,2);  // lens housing
    glRotatef(180,0,1,0);
    if(!shadow){
        GLint plane[]={2,1,0,0};
        glBindTexture(GL_TEXTURE_1D,trim);
        glTexGend(GL_S,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);
        glTexGeniv(GL_S,GL_OBJECT_PLANE,plane);
        glEnable(GL_TEXTURE_GEN_S);
        GLint trimMode=GL_MODULATE;
        glTexEnviv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,&trimMode);
        glEnable(GL_TEXTURE_1D);
        colour(0x374b61);
    }
    gluDisk(lensBody,.141,.221,64,4);  // ring around the lens
    glDisable(GL_TEXTURE_1D);
    glDisable(GL_TEXTURE_GEN_S);
    glPopMatrix();
}

// NURBS surface for the forehead pad
void forehead()
{
    GLfloat knot[]={0,0,0,0,1,1,1,1};
    GLfloat p[4][4][3];
    for(int i=0;i<4;i++)
        for(int j=0;j<4;j++){
            p[i][j][0]=(j-1.5f)*.094f;
            p[i][j][1]=.155f+.027f*i-.024f*(j-1.5f)*(j-1.5f);
            p[i][j][2]=-.215f-((i==1||i==2)?.057f:0);
        }
    colour(0x304559);
    glEnable(GL_AUTO_NORMAL);
    gluBeginSurface(brow);
    gluNurbsSurface(brow,8,knot,8,knot,12,3,&p[0][0][0],4,4,GL_MAP2_VERTEX_3);
    gluEndSurface(brow);
    glDisable(GL_AUTO_NORMAL);
}

void cushion(double x,double y,double z,double a,double b,double c)
{
    if(!shadow){
        glBindTexture(GL_TEXTURE_2D,fabric);
        glEnable(GL_TEXTURE_2D);
    }
    panel(x,y,z,a,b,c,pad,.42);
    glDisable(GL_TEXTURE_2D);
}

// Bezier surface for the seat belt
void belt()
{
    GLfloat strap[2][4][3];
    for(int i=0;i<2;i++){
        GLfloat p[4][3]={{-.94f,1.58f,-.38f},{-.75f,2.18f,.21f},
                         {.75f,2.18f,.21f},{.94f,1.58f,-.38f}};
        for(int j=0;j<4;j++){
            p[j][1]+=.15f*i;
            for(int k=0;k<3;k++) strap[i][j][k]=p[j][k];
        }
    }
    colour(ink);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_MAP2_VERTEX_3);
    if(!shadow) beltMapping();
    glMap2f(GL_MAP2_VERTEX_3,0,1,3,4,0,1,12,2,&strap[0][0][0]);  // 4 by 2 control points
    glMapGrid2f(48,0,1,4,0,1);
    glEvalMesh2(GL_FILL,0,48,0,4);  // draw the surface
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glTexEnvf(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    colour(steel);
    glBegin(GL_POINTS);
    for(int i=1;i<64;i++) glEvalCoord2f(i/64.f,.5f);
    glEnd();
    glDisable(GL_MAP2_VERTEX_3);
    glDisable(GL_AUTO_NORMAL);
    glEnable(GL_MAP1_VERTEX_3);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(1,0x3333);  // dashed line for the stitches
    for(int i=0;i<2;i++){
        glMap1f(GL_MAP1_VERTEX_3,0,1,3,4,&strap[i][0][0]);
        glMapGrid1d(64,0,1);
        glEvalMesh1(GL_LINE,0,64);
        glPointSize(4);
        glBegin(GL_POINTS);
        glEvalCoord1d(.04);
        glEvalCoord1f(.96f);
        glEnd();
        glPointSize(1);
    }
    glDisable(GL_LINE_STIPPLE);
    glDisable(GL_MAP1_VERTEX_3);
    panel(0,2.105,.089,.165,.115,.043,silver);
    panel(0,2.105,.134,.106,.074,.015,black);
    colour(blue);
    glNormal3f(0,0,1);
    glBegin(GL_POLYGON);  // belt buckle
    glVertex3f(-.067f,2.105f,.153f); glVertex3f(-.044f,2.083f,.153f);
    glVertex3f(.044f,2.083f,.153f); glVertex3f(.067f,2.105f,.153f);
    glVertex3f(.044f,2.127f,.153f); glVertex3f(-.044f,2.127f,.153f);
    glEnd();
}

// For the lumbar support, 16 control points
void lumbar()
{
    GLfloat patch[4][4][3];
    for(int j=0;j<4;j++)
        for(int i=0;i<4;i++){
            bool edge=i==0 || i==3;
            patch[j][i][0]=(i-1.5f)*.57f;
            patch[j][i][1]=.53f+(j-1.5f)*(edge?.30f:.34f);
            patch[j][i][2]=(j==0||j==3)?.19f:(edge?.178f:.376f);
        }
    colour(0x94a9bc);
    if(!shadow){
        GLfloat u[]={3.6f,0,0,0},v[]={0,3.6f,0,0};
        glTexGeni(GL_S,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);
        glTexGeni(GL_T,GL_TEXTURE_GEN_MODE,GL_OBJECT_LINEAR);
        glTexGenfv(GL_S,GL_OBJECT_PLANE,u);
        glTexGenfv(GL_T,GL_OBJECT_PLANE,v);
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glEnable(GL_TEXTURE_2D);
    }
    finishPart(pad); glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_FALSE);
    glEnable(GL_AUTO_NORMAL);
    glEnable(GL_MAP2_VERTEX_3);
    glMap2f(GL_MAP2_VERTEX_3,0,1,3,4,0,1,12,4,&patch[0][0][0]);
    glMapGrid2f(24,0,1,16,0,1);
    glEvalMesh2(GL_FILL,0,24,0,16);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE); glDisable(GL_MAP2_VERTEX_3);
    glDisable(GL_AUTO_NORMAL);
}

// Seat, backrest and footrest
void seat()
{
    panel(0,1.39,0,.96,.129,.99,white);
    panel(0,1.51,0,.94,.052,.98,ink);
    cushion(0,1.67,0,.93,.155,.965);
    rod(-.91,1.55,-.84,.91,1.55,-.84,.097,steel);
    rod(-.89,1.48,1,.89,1.48,1,.081,steel);
    place(0,1.57,-.84);
    glRotatef(-24-66*relax,1,0,0);  // rotate the backrest
    panel(0,1.18,-.13,.91,1.22,.112,white);
    panel(0,1.18,-.036,.886,1.20,.068,ink);
    cushion(0,.53,.035,.865,.524,.16);
    lumbar();
    cushion(0,1.68,.09,.89,.605,.158);
    for(int s=-1;s<=1;s+=2){
        cushion(s*.765,1.26,.19,.123,.93,.125);
        rod(.22*s,2.28,-.09,.22*s,2.72,-.09,.052,steel);
    }
    panel(0,2.79,-.082,.596,.338,.115,white);
    cushion(0,2.79,.063,.585,.32,.176);
    panel(0,1.27,-.29,.205,1.12,.105,steel);
    for(int i=0;i<7;i++)
        panel(0,.45+i*.26,-.384,.167,.094,.04,ink);
    glPopMatrix();

    place(0,1.48+.08*relax,1);
    glRotatef(36*(1-relax),1,0,0);
    panel(0,-.06,.854,.825,.095,.84,white);
    cushion(0,.136,.854,.807,.128,.82);
    for(int s=-1;s<=1;s+=2)
        rod(s*.49,-.087,1.35,s*.49,-.087,1.92,.053,steel);
    panel(0,-.06,1.995,.765,.094,.224,ink);
    cushion(0,.097,1.995,.75,.086,.226);
    glPopMatrix();
    for(int s=-1;s<=1;s+=2){
        hinge(s*.85,1.48,1,.134);
        hinge(s*.89,1.55,-.84,.164);
    }
    belt();
}

void armrests()
{
    for(int s=-1;s<=1;s+=2){
        rod(.81*s,1.41,-.56,1.136*s,1.52,-.56,.089,ink);
        rod(1.136*s,1.52,-.56,1.136*s,2.18,-.30,.087,steel);
        hinge(1.136*s,1.52,-.56,.124);
        panel(1.136*s,2.19,.056,.195,.096,.813,white);
        panel(1.136*s,2.303,.056,.18,.059,.79,ink);
        if(s>0) for(int j=0;j<8;j++)
            cube(1.136*s,2.362,-.43+j*.049,.24,.009,.012,0x344658);
    }
    // Wrist strap and sensor
    place(1.136,2.345,.36);
    glTranslatef(0,.165f,0);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1,1);  // avoid overlapping surfaces at the wrist
    for(int j=0;j<2;j++){
        colour(j?ink:silver);
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=0;i<=48;i++){
            double t=i*pi/24,r=j?.153:.196;
            glNormal3f((1-2*j)*cos(t),(1-2*j)*sin(t),0);
            glVertex3d(r*cos(t),r*sin(t),-.093);
            glVertex3d(r*cos(t),r*sin(t),.093);
        }
        glEnd();
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    for(int j=-1;j<=1;j+=2){
        ring(0,0,j*.093,.175,.023,ink);
        ring(0,0,j*.111,.175,.008,blue);
    }
    panel(0,-.153,0,.087,.024,.074,black);
    for(int i=-1;i<=1;i++) ball(i*.045,-.128,0,.014,0x26ef92);
    panel(0,.196,0,.092,.025,.083,ink);
    glTranslated(0,.223,0);
    glRotatef(-90,1,0,0);
    colour(blue);
    GLfloat pulse[][3]={{-.074f,0,0},{-.04f,0,0},{-.02f,.025f,0},{0,-.048f,0},
                        {.02f,.054f,0},{.034f,0,0},{.074f,0,0}};
    glLineWidth(2);
    glBegin(GL_LINE_STRIP);  // pulse symbol
    for(int i=0;i<7;i++) glVertex3fv(pulse[i]);
    glEnd();
    glLineWidth(1);
    glPopMatrix();
    // Emergency stop button
    rod(-1.136,2.345,.65,-1.136,2.398,.65,.096,steel);
    rod(-1.136,2.398,.65,-1.136,2.44,.65,.076,0xef4738);
}

// One lens and camera for each eye
void eyepiece(int side)
{
    place(side*.252,.018,0);
    barrel();
    ring(0,0,-.29,.209,.013,steel);
    ring(0,0,-.297,.156,.014,ink);
    ring(0,0,-.304,.144,.005,blue);
    if(!shadow){
        glDisable(GL_LIGHTING);
        for(int i=0;i<24;i++){
            glBegin(GL_QUAD_STRIP);
            for(int j=0;j<=80;j++){
                double a=2*pi*j/80;
                for(int k=0;k<2;k++){
                    double r=(i+k)/24., x=r*cos(a), y=r*sin(a);
                    double v=exp(-9*((x+.35)*(x+.35)+(y+.71)*(y+.71)));
                    double b=exp(-11*((x-.28)*(x-.28)+(y-.58)*(y-.58)));
                    glColor3f(.023+.17*b,.065+.49*v+.20*b+.08*r,.14+.54*v+.34*b+.19*r);
                    glVertex3d(.143*x,.143*y,-.307-.022*(1-r*r));
                }
            }
            glEnd();
        }
        glLineWidth(2);
        colour(0xa1e7ff);
        glBegin(GL_LINE_STRIP);
        for(int i=0;i<=30;i++){
            double t=.53+i*.035;
            glVertex3d(.119*cos(t),.119*sin(t),-.319);
        }
        glEnd();
        glLineWidth(1);
        glEnable(GL_LIGHTING);
    }
    for(int j=0;j<16;j++){
        double a=j*pi/8;
        if(j==12) continue;
        double x=.184*cos(a), y=.184*sin(a);
        ring(x,y,-.296,.014,.003,steel);
        if(!shadow) glDisable(GL_LIGHTING);
        ball(x,y,-.299,.011,0x44edff);
        if(!shadow) glEnable(GL_LIGHTING);
    }
    glMateriali(GL_FRONT_AND_BACK,GL_SHININESS,82);
    rod(0,-.192,-.29,0,-.192,-.327,.044,ink);
    ring(0,-.192,-.328,.036,.005,blue);
    place(0,-.192,-.323);
    colour(0x152c50);
    gluSphere(lensBody,.026,24,16);  // eye camera
    glPopMatrix();
    ball(.008,-.182,-.347,.006,white);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,52);
    glPopMatrix();
}

// Head strap
void headband()
{
    for(int edge=-1;edge<=1;edge++){
        colour(edge==0 ? ink : 0x526679);
        finishPart(ink);
        glBegin(GL_QUAD_STRIP);  // join the upper and lower edges
        for(int i=0;i<=64;i++){
            double a=pi*i/64, u=sin(a), v=cos(a);
            double x=(.57+.32*u)*v, z=-.06-1.38*u;
            double y=.085*u*u;
            glNormal3f(1.38*v,0,-.57*u+.32*cos(2*a));
            glVertex3d(x,y+(edge<0?-.10:edge==0?-.086:.086),z);
            glVertex3d(x,y+(edge<0?-.086:edge==0?.086:.10),z);
        }
        glEnd();
    }
}

void visor()
{
    panel(0,.239,0,.123,.049,.10,steel);
    panel(0,0,0,.586,.269,.17,white,.50);
    panel(0,0,.115,.573,.251,.113,steel,.52);
    panel(0,0,.151,.562,.241,.117,black,.55);
    panel(0,.026,.269,.107,.009,.005,blue);
    for(int s=-1;s<=1;s+=2){
        place(s*.26,0,-.129);
        panel(0,0,0,.282,.264,.099,ink,.64);
        glPopMatrix();
        eyepiece(s);
        for(int i=-1;i<=1;i+=2){
            double x=.41*s,y=.093*i;
            rod(x,y,.191,x,y,.244,.043,ink);
            ring(x,y,.245,.032,.005,steel);
            ball(x,y,.243,.024,0x113050);
            ball(x+.006,y+.009,.265,.006,blue);
        }
        panel(.565*s,0,-.04,.036,.111,.072,ink);
        for(int j=0;j<6;j++)
            cube(s*(.174+.028*j),.263,0,.012,.009,.084,ink);
    }
    forehead();
    panel(0,.188,-.183,.133,.063,.055,ink);
    panel(0,-.16,-.217,.042,.071,.041,black,.78);
}

void headset()
{
    rod(0,3.31,-1.94,0,4.78,-2.44,.091,steel);
    rod(0,4.78,-2.44,0,5.08,-1.21,.092,white);
    rod(0,5.08,-1.21,0,4.95,-.18,.078,steel);
    rod(0,4.95,-.18,0,4.57,-.18,.057,ink);
    hinge(0,4.78,-2.44,.143);
    hinge(0,5.08,-1.21,.125);
    hinge(0,4.95,-.18,.11);
    place(0,4.39,-.18);
    headband();
    visor();
    glPopMatrix();
}
// Draw the chair and headset
void chair()
{
    glCallList(baseList+shadow);
    pistons();
    tilt();
    seat();
    armrests();
    recline();
    headset();
    glPopMatrix();
    glPopMatrix();
}

bool optics=false;
void targets()  // press T for wireframe and solid objects
{
    glDisable(GL_LIGHTING);
    glColor3d(.07,.27,.42);

    for(int pass=0;pass<2;pass++){
        if(pass){glEnable(GL_LIGHTING);colour(0x3388a7);}
        for(int i=0;i<10;i++){
            place((i%5-2)*1.22,2.04-1.23*(i/5)-2.85*pass,0);
            glRotatef(23,1,1,0);
            switch(i){
            case 0:
                if(pass) glutSolidCube(.66);
                else glutWireCube(.66);
                break;
            case 1:
                glRotatef(-65,1,0,0); glTranslatef(0,0,-.34f);
                if(pass) glutSolidCone(.44,.83,12,5);
                else glutWireCone(.44,.83,12,5);
                break;
            case 2:
                if(pass) glutSolidTorus(.12,.345,10,22);
                else glutWireTorus(.12,.345,10,22);
                break;
            case 3:
                if(pass) glutSolidTeapot(.34);
                else glutWireTeapot(.34);
                break;
            case 4:
                if(pass) glutSolidSphere(.45,16,10);
                else glutWireSphere(.45,16,10);
                break;
            case 5:
                glScalef(0.52f,0.52f,0.52f);
                if(pass) glutSolidTetrahedron();
                else glutWireTetrahedron();
                break;
            case 6:
                glScalef(0.48f,0.48f,0.48f);
                if(pass) glutSolidOctahedron();
                else glutWireOctahedron();
                break;
            case 7:
                glScalef(0.27f,0.27f,0.27f);
                if(pass) glutSolidDodecahedron();
                else glutWireDodecahedron();
                break;
            case 8:
                glScalef(0.45f,0.45f,0.45f);
                if(pass) glutSolidIcosahedron();
                else glutWireIcosahedron();
                break;
            case 9:
                glRotatef(-65,1,0,0); glTranslatef(0,0,-.34f);
                if(pass) glutSolidCylinder(.36,.64,14,3);
                else glutWireCylinder(.36,.64,14,3);
                break;
            }
            glPopMatrix();
        }
    }
}

GLuint headingTex;
void makeHeading()
{
    HDC dc=CreateCompatibleDC(NULL);
    BITMAPINFO info={};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=1024;
    info.bmiHeader.biHeight=128;
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    void* pixels=NULL;
    HBITMAP bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,NULL,0);
    HFONT face=CreateFontA(-96,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,
        0,0,ANTIALIASED_QUALITY,0,"Arial");
    HGDIOBJ oldBmp=SelectObject(dc,bmp), oldFont=SelectObject(dc,face);
    if(!bmp || !face || !pixels){ SelectObject(dc,oldFont); SelectObject(dc,oldBmp); DeleteObject(face); DeleteObject(bmp); DeleteDC(dc); return; }
    PatBlt(dc,0,0,1024,128,BLACKNESS);
    SetTextColor(dc,RGB(255,255,255));
    SetBkMode(dc,TRANSPARENT);
    TextOutA(dc,0,0,"MindSight VR Headset",20);
    GdiFlush();
    static GLubyte mask[1024*128];
    for(int i=0;i<1024*128;i++) mask[i]=((GLubyte*)pixels)[i*4];
    glGenTextures(1,&headingTex);
    glBindTexture(GL_TEXTURE_2D,headingTex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,1024,128,0,GL_ALPHA,GL_UNSIGNED_BYTE,mask);
    SelectObject(dc,oldFont); SelectObject(dc,oldBmp);
    DeleteObject(face); DeleteObject(bmp); DeleteDC(dc);
}

// Product title and caption
void title()
{
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,w,0,h);  // 2D projection for text
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if(test){
        colour(steel);
        glBegin(GL_TRIANGLES);
        for(int row=1;row<=3;row+=2){
            int y=h*row/4;
            glVertex2i(30,y-5); glVertex2i(39,y); glVertex2i(30,y+5);
        }
        glEnd();
        glRecti(20,h-78,52,h-74);
        glRectd(w-52,18,w-20,22);
        glBegin(GL_LINES);
        glVertex2i(w/2-6,20); glVertex2i(w/2-6,27);
        glVertex2i(w/2+6,20); glVertex2i(w/2+6,27);
        glEnd();
        glBegin(GL_LINE_LOOP);
        glVertex2i(20,20); glVertex2i(w-20,20);
        glVertex2i(w-20,h-76); glVertex2i(20,h-76);
        glEnd();
        {
            glBegin(GL_TRIANGLE_FAN);
            glVertex2f(38.f,h*.5f);
            for(int i=0;i<=36;i++)
                glVertex2d(38+5*cos(i*pi/18),h*.5+5*sin(i*pi/18));
            glEnd();
        }
    }
    if(!test){
        double width=w<1.65*h?w:1.65*h;
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        double x=w*.027, y=h-width*.013, length=width*.373;
        if(headingTex){
        glEnable(GL_TEXTURE_2D);
        glColor4d(.075,.17,.26,1);

        glBindTexture(GL_TEXTURE_2D,headingTex);
        glBegin(GL_QUADS);
        glTexCoord2f(0,1); glVertex2d(x,y);
        glTexCoord2f(1,1); glVertex2d(x+length,y);
        glTexCoord2f(1,0); glVertex2d(x+length,y-length/8);
        glTexCoord2f(0,0); glVertex2d(x,y-length/8);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        }else{
            glRasterPos2i(int(x),int(y-20));
            for(const char* p="MindSight VR Headset";*p;p++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18,*p);
        }
        colour(0x364f66);
        const char* line="Immersive Environments. Eye Tracking. Psychological Assessment.";
        void* font=w>=1160?GLUT_BITMAP_HELVETICA_18:GLUT_BITMAP_HELVETICA_12;
        int captionWidth=0;
        for(const char* p=line;*p;p++)
            captionWidth+=glutBitmapWidth(font,*p);  // width in pixels
        if(w>=820 && captionWidth<w*.49){
            glRasterPos2f(float(x),float(y-length/8));
            glBitmap(0,0,0,0,2,-18,NULL);
            while(*line) glutBitmapCharacter(font,*line++);  // display the caption
        }else{
            float scale=.44f*w/glutStrokeLength(GLUT_STROKE_ROMAN,(const unsigned char*)line);
            place(x+2,y-length/8-12,0);
            glScalef(scale,scale,1);
            while(*line) glutStrokeCharacter(GLUT_STROKE_ROMAN,*line++);
            glPopMatrix();
        }
        glDisable(GL_BLEND);
    }
    glEnable(GL_DEPTH_TEST);
}

double seed(int i)
{
    double n=sin(i*12.9898)*43758.5453;
    return n-floor(n);
}

void opticsView(int x,int y,int width,int height)
{
    glViewport(x,y,width,height);  // viewport for the lenses
    glEnable(GL_DEPTH_TEST);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double a=double(width)/height;
    double r=a<2.3?.67/a:.296;
    glOrtho(-r*a,r*a,-r,r,1,9);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0,.09,-4,0,0,0,0,1,0);
    GLfloat light[]={2,4,-5,0};
    glLightfv(GL_LIGHT0,GL_POSITION,light);
    visor();
}

// Shadow under the base
void contact()
{
    glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=80;i++){
        double a=i*pi/40;
        glColor4f(.06f,.12f,.20f,.33f);
        glVertex3d(1.34*cos(a),0,1.34*sin(a));
        glColor4f(.06f,.12f,.20f,0);
        glVertex3d(1.62*cos(a),0,1.62*sin(a));
    }
    glEnd();
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_STENCIL_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
#ifdef WITH_VR_PANEL
    if(optics || clean){
        if(optics){
            opticsView(0,h/10,w,4*h/5);
        }else{
            screen();
            int width=w>2*h?2*h:w;
            glViewport((w-width)/2,(h-width/2)/2,width,width/2);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            gluOrtho2D(0,200,0,100);
            glMatrixMode(GL_MODELVIEW);
            landscape();
        }
        glViewport(0,0,w,h);
        glEnable(GL_DEPTH_TEST);
        glutSwapBuffers();
        return;
    }
    bool split=mode && !test;
    int width=split?w/2:w;
    glViewport(0,0,width,labels && !test?int(h*.84):h);
    double ratio=double(width)/(labels && !test?int(h*.84):h), size=(3.36+.60*relax)*zoom/(ratio<1?ratio:1);
#else
    if(optics){
        opticsView(0,h/10,w,4*h/5);
        glViewport(0,0,w,h);
        glutSwapBuffers();
        return;
    }
    glViewport(0,0,w,h);
    double ratio=double(w)/h;
    double size=test?3.36:(3.48-.13*relax);
    size*=zoom/(ratio<1?ratio:1);
#endif
    if(test) glFrustum(-ratio*size/10,ratio*size/10,-size/10,size/10,1,40);
    else if(wire || perspective) gluPerspective(atan(size/10)*2/rad,ratio,1,45);  // perspective projection
    else glOrtho(-size*ratio,size*ratio,-size,size,1,45);  // orthographic projection
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    if(test){
        glTranslatef(0,0,-10);
        targets();
    }else{
        double a=yaw*rad,b=pitch*rad;
        // Set the viewing position
        gluLookAt(12*sin(a)*cos(b),2.54-.61*relax+12*sin(b),12*cos(a)*cos(b)-.58*relax,
                  0,2.54-.61*relax,-.58*relax,-sin(a)*sin(b),cos(b),-cos(a)*sin(b));
        GLfloat sun[]={3,10,2,0}, fill[]={-5,4,-3,1};
        glLightfv(GL_LIGHT0,GL_POSITION,sun);
        glLightfv(GL_LIGHT1,GL_POSITION,fill);
        if(!wire && stencilBits>0 && pitch>0){
            // Project the shadow onto y = 0
            GLfloat m[]={1,0,0,0,-.3f,0,-.2f,0,0,0,1,0,0,0,0,1};
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            contact();
            glEnable(GL_STENCIL_TEST);
            glStencilFunc(GL_EQUAL,0,255);  // skip pixels already in shadow
            glStencilOp(GL_KEEP,GL_KEEP,GL_INCR);
            glColor4f(.12f,.21f,.32f,.115f);
            glPushMatrix();
            glMultMatrixf(m);
            shadow=true;
            chair();
            shadow=false;
            glPopMatrix();
            glDisable(GL_BLEND);
            glDisable(GL_STENCIL_TEST);
        }
        glEnable(GL_LIGHTING);
        if(wire) glPolygonMode(GL_FRONT_AND_BACK,GL_LINE);  // wireframe
        chair();
        glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    }
    glViewport(0,0,w,h);
    if(labels) title();
#ifdef WITH_VR_PANEL
    if(split) preview();
#else
    if(!test){
        // Lower right corner
        int width=int(w*.265);
        if(width>h*.46) width=int(h*.46);
        opticsView(w-width-int(w*.025),int(h*.044),width,width/2);
        glViewport(0,0,w,h);
    }
#endif
    glFlush();
    glutSwapBuffers();  // swap the buffers

}

void resize(int width,int height)  // window reshape
{
    w=width>0?width:1;
    h=height>0?height:1;
    glViewport(0,0,w,h);
}

void key(unsigned char k,int,int)  // keyboard function
{
    if(k>='A' && k<='Z') k+='a'-'A';
    if(k!='e' && k!=' ') optics=false;
#ifdef WITH_VR_PANEL
    if(k!='v' && k!=' ') clean=false;
#endif
    // R, G, O for each motion, D for all three
    if(k=='r'||k=='g'||k=='o'||k=='d'||k=='0'){
        test=wire=false;
        changeMode(k=='r'?1:k=='g'?2:k=='o'?3:k=='d'?4:0);
    }
    if(k==' ' && mode){
        paused=!paused;
        lastTick=glutGet(GLUT_ELAPSED_TIME);
    }
    double views[][2]={{45,16},{0,0},{90,0},{180,0},{0,90},{-46,22}};
    if(k>='1' && k<='6'){
        yaw=views[k-'1'][0]; pitch=views[k-'1'][1];
        test=wire=false;
        zoom=1;
    }
    if(k=='t') test=!test;
    if(k=='e'){optics=!optics;test=false;}
#ifdef WITH_VR_PANEL
    if(k=='v' && mode){clean=!clean;optics=test=false;}
#endif
    if(k=='f') perspective=!perspective;
    if(k=='w'){wire=!wire; test=false;}
    if(k=='h') labels=!labels;
    if(k=='+' && zoom>.5) zoom*=.9;
    if(k=='-' && zoom<2) zoom*=1.1;
    if(k=='p'){  // save the current frame
        int stride=(3*w+3)&~3;
        GLubyte* pixels=new GLubyte[stride*h];
        glReadBuffer(GL_FRONT);
        glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
        char file[64];
        sprintf(file,"MindSight_%d.ppm",glutGet(GLUT_ELAPSED_TIME));
        FILE* fp=fopen(file,"wb");
        if(fp){
            fprintf(fp,"P6\n%d %d\n255\n",w,h);
            for(int i=h-1;i>=0;i--) fwrite(pixels+i*stride,1,w*3,fp);
            fclose(fp);
        }
        delete[] pixels;
    }
    if(k==27){
        gluDeleteQuadric(lensBody);
        gluDeleteNurbsRenderer(brow);
        glDeleteLists(baseList,2);
        exit(0);
    }
    glutPostRedisplay();
}

void arrows(int k,int,int)  // arrow keys
{
    if(k==GLUT_KEY_RIGHT) yaw+=5;
    if(k==GLUT_KEY_LEFT) yaw-=5;
    if(k==GLUT_KEY_UP && pitch<90) pitch+=5;
    if(k==GLUT_KEY_DOWN && pitch>0) pitch-=5;
    if(pitch>90) pitch=90;
    if(pitch<0) pitch=0;
    glutPostRedisplay();
}


void redraw()
{
    glutPostRedisplay();
    glutIdleFunc(NULL);
}

void mouse(int button,int state,int x,int y)
{
    if(button==GLUT_LEFT_BUTTON && state==GLUT_DOWN){
        dragX=x; dragY=y;
    }
}

void motion(int x,int y)  // rotate using the mouse
{
    yaw+=(dragX-x)*.4; pitch+=(y-dragY)*.35;
    if(pitch>90) pitch=90;
    if(pitch<0) pitch=0;
    dragX=x; dragY=y;
    glutIdleFunc(redraw);
}

void init()
{
    glClearColor(.921f,.946f,.965f,1);  // background color
    glGetIntegerv(GL_STENCIL_BITS,&stencilBits);
    glClearDepth(1);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);  // depth test
    glDrawBuffer(GL_BACK);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);  // smooth shading
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    // Lighting
    GLfloat amb[]={.41f,.43f,.47f,1}, keyLight[]={.67f,.65f,.61f,1};
    GLfloat rim[]={.39f,.43f,.51f,1},spec[]={.31f,.32f,.33f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,amb);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);
    glLightfv(GL_LIGHT0,GL_DIFFUSE,keyLight);  // main light
    glLightfv(GL_LIGHT1,GL_DIFFUSE,rim);  // fill light
    glLightfv(GL_LIGHT1,GL_SPECULAR,rim);
    glLightf(GL_LIGHT1,GL_CONSTANT_ATTENUATION,1.2f);
    glLighti(GL_LIGHT0,GL_SPOT_CUTOFF,180);
    glLightModelf(GL_LIGHT_MODEL_LOCAL_VIEWER,GL_TRUE);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,spec);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,52);
    glHint(GL_PERSPECTIVE_CORRECTION_HINT,GL_NICEST);
    GLubyte weave[32][32],tex[64][64];
    // For the seat texture
    for(int i=0;i<32;i++)
        for(int j=0;j<32;j++)
            weave[i][j]=211+int(43*seed(i*32+j));
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    gluScaleImage(GL_LUMINANCE,32,32,GL_UNSIGNED_BYTE,weave,64,64,GL_UNSIGNED_BYTE,tex);
    glGenTextures(1,&fabric);
    glBindTexture(GL_TEXTURE_2D,fabric);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_LUMINANCE,64,64,GL_LUMINANCE,GL_UNSIGNED_BYTE,tex);  // mipmaps for the seat fabric
    makeTextures();
    lensBody=gluNewQuadric();
    brow=gluNewNurbsRenderer();
    gluNurbsProperty(brow,GLU_SAMPLING_TOLERANCE,12);
    baseList=glGenLists(2);  // one list each for the base and its shadow
    for(int i=0;i<2;i++){
        shadow=i==1;
        glNewList(baseList+i,GL_COMPILE);
        platform();
        glEndList();
    }
    shadow=false;
}

int main(int argc,char**argv)
{
    glutInit(&argc,argv);  // initialize GLUT
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH|GLUT_STENCIL);  // set display mode
    glutInitWindowPosition(15,15);  // window position
    h=glutGet(GLUT_SCREEN_HEIGHT)*4/5;
    w=h*8/5;
    if(w>glutGet(GLUT_SCREEN_WIDTH)-60) w=glutGet(GLUT_SCREEN_WIDTH)-60;

    glutInitWindowSize(w,h);  // window size
    glutCreateWindow("MindSight VR Headset");  // create the window
    init();
    resize(w,h);
    makeHeading();
    glutDisplayFunc(display);  // register display function
    glutReshapeFunc(resize);  // register reshape function
    glutKeyboardFunc(key);  // register keyboard function
    glutSpecialFunc(arrows);  // register special keys
    glutMouseFunc(mouse);  // mouse button
    glutMotionFunc(motion);  // mouse motion
    changeMode(4);
    glutTimerFunc(16,update,0);
    glutMainLoop();  // start the event loop

    return 0;
}

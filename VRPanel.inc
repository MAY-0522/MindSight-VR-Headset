// Optional VR display. Enable WITH_VR_PANEL in AIT2409047.cpp.
double seed(int i);
void opticsView(int,int,int,int);
bool clean=false;
double travel=0;
// Keep the pulse continuous through scene changes
double pulseRate=76, phase=0, previousTime=0;
void updatePulse(double time)
{
    double dt=time-previousTime;
    previousTime=time;
    double target=(scene==1?97:scene==2?63:79)+2*sin(1.8*time);
    double old=pulseRate;
    pulseRate+=(target-pulseRate)*(1-exp(-dt*.95));
    phase+=dt*(old+pulseRate)/120;
}

// Lab 12 - centre the pulse reading
void pulseLabel(int x,int y,const char* text)
{
    void* font=GLUT_BITMAP_HELVETICA_18;
    int n=0;
    for(const char* p=text;*p;p++) n+=glutBitmapWidth(font,*p); // glutBitmapWidth - Measure heart rate
    glRasterPos2f(float(x),float(y)); // glRasterPos2f - Anchor the heart rate
    glBitmap(0,0,0,0,-n*.5f,0,NULL); // glBitmap - Centre the reading
    while(*text) glutBitmapCharacter(font,*text++); // glutBitmapCharacter - Draw heart rate
}

// Headset preview, drawn in a second viewport
void textAt(int x,int y,const char* s)
{
    glRasterPos2i(x,y); // glRasterPos2i - Place a caption
    while(*s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,*s++);
}

void oval(double x,double y,double a,double b,int col)
{
    colour(col);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(x,y);
    for(int i=0;i<=48;i++) glVertex2d(x+a*cos(i*pi/24),y+b*sin(i*pi/24));
    glEnd();
}

void gradient(double bottom,double top,int low,int high)
{
    glBegin(GL_QUADS);
    colour(low);
    glVertex2d(-35,bottom); glVertex2d(235,bottom);
    colour(high);
    glVertex2d(235,top); glVertex2d(-35,top);
    glEnd();
}

void tri(double x,double y,double a,double b,double u,double v,int col)
{
    colour(col);
    glBegin(GL_TRIANGLES);
    glVertex2d(x,y); glVertex2d(a,b); glVertex2d(u,v);
    glEnd();
}

void ridge(double base,double height,int col,int layer)
{
    colour(col);
    glBegin(GL_TRIANGLE_STRIP);
    for(int i=-35;i<=235;i++){
        double y=base+height*(.56*sin(.047*i+2*layer)+.25*cos(.098*i+layer)+.11*sin(.27*i)+.1*seed(i));
        glVertex2d(i,y); glVertex2d(i,-40);
    }
    glEnd();
}

void pine(double x,double y,double a,int dark,int light)
{
    colour(dark);
    glRectd(x-.023*a,y,x+.023*a,y+.64*a); // glRectd - Tree trunk
    for(int j=0;j<6;j++){
        double r=a*(.226-j*.027), b=y+a*(.12+j*.124);
        tri(x-r,b,x,b+.38*a,x+r,b+.014*a,dark);
        tri(x,b+.04*a,x,b+.38*a,x+r,b+.014*a,light);
    }
}

void trail()
{
    for(int i=0;i<85;i++) pine(i*2.8-16,38,6+seed(i)*12,0x406e6b,0x52807b);
    gradient(-20,43,0x345b32,0xadc56b);
    for(int j=0;j<3;j++){
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=0;i<=90;i++){
            double d=i/60.,x=100+6*sin(5*d+travel*1.4), y=43-44*d;
            double r=1+(43-j*5)*d+seed(i)*d;
            colour(j==0?0xb8ac62:j==1?0xc88a56:0xeab676);
            glVertex2d(x-r,y); glVertex2d(x+r,y);
        }
        glEnd();
    }
    for(int i=0;i<210;i++){
        double q=fmod(seed(i)+travel*.42,1),d=q*q;
        double x=100+6*sin(5*d+travel*1.4)+(seed(i+500)-.5)*148*d;
        oval(x,43-46*d,2*d,.37*d,fabs(x-100)>43*d?0xe6cc68:0xc88f5f);
    }
    // Painter order: distant trees on both sides first
    for(int i=0;i<22;i++)
        for(int j=0;j<2;j++){
            double advance=travel*3.2;
            int n=100*j+i-int(floor(advance));
            double u=(i+fmod(advance,1))/22;
            double d=1/(1.07-u);
            double x=100+(j?1:-1)*(14+(14+6*seed(n))*d);
            double y=46-8*d;
            oval(x,y,10*d,d,0x43663e);
            for(int k=0;k<5;k++){
                double u=x+(j?-1:1)*(3+seed(n+k)*6)*d;
                oval(u,y+seed(n+k)*2*d,d*(.4+seed(n-k)),d*.85,k%2?0x779947:0x4c7736);
            }
            pine(x,y,(12+9*seed(n+44))*d,d>2?0x103e3d:0x245950,d>2?0x196053:0x367963);
        }
}

void meadow()
{
    ridge(37,6,0x618e54,4);
    for(int i=0;i<44;i++){
        double x=seed(512+i)*210;
        if(x<46 || x>158) pine(x,32,6+14*seed(92+i),0x306755,0x498256);
    }
    gradient(-30,32,0x39733a,0xc3ce60);
    for(int i=0;i<600;i++){
        double x=seed(i+312)*230-15,y=seed(i)*32,a=(39-y)*.102;
        double dx=a*.6*sin(travel*1.7+x);
        tri(x-.35*a,y,x+dx,y+2*a,x+.26*a,y,i%2?0x759b38:0xb2c953);
        if(i%3) continue;
        for(int k=0;k<5;k++)
            oval(x+dx+.53*a*cos(1.257*k),y+2*a+.53*a*sin(1.257*k),a*.46,a*.41,i%4?0xfffbea:0xff9667);
        oval(x+dx,y+2*a,a*.34,a*.34,0xfec63c);
    }
    for(int j=0;j<4;j++){
        double x=41+8*j+travel*.65,y=85+3*sin(j*1.5);
        colour(0x254e63);
        glBegin(GL_LINE_STRIP);
        glVertex2d(x-3,y+1); glVertex2d(x-1,y+.9);
        glVertex2d(x,y); glVertex2d(x+1,y+.9); glVertex2d(x+3,y+1);
        glEnd();
    }
}

void ocean()
{
    gradient(-30,46,0x072f51,0x489da3);
    for(int i=0;i<790;i++){
        double y=46-seed(i)*66, x=seed(i+832)*240-20+2*sin(travel*2+i);
        double a=(50-y)/30;
        bool reflection=fabs(x-135)<(5+10*a)*seed(i+42);
        oval(x,y,.44+a*2.7,.13+.18*a,reflection?0xffcf86:i%2?0x78c5bf:0x287994);
    }
    tri(-10,66,61,42,-10,42,0x23465a);
    tri(15,41,31,48,70,41,0x163949);
    tri(29,49,34,72,38,49,0xfff0cf);
    colour(0xbb4837);
    glRectd(30,67,37,72);
    glRectd(31,56,36,59);
    colour(0xfff1ab); glRectd(31,68,36,71);
    tri(28,72,33.5,77,39,72,0x353448);
    place(97+2*sin(travel),37+sin(2.4*travel),0);
    glRotated(roll,0,0,1);
    tri(-9,0,9,0,4,-3,ink);
    tri(-8,1,0,1,0,19,0xfff4ce);
    tri(1,1,9,1,1,15,0xffae68);
    glPopMatrix();
}

void landscape()
{
    bool sea=scene==3;
    glPushMatrix();
    glTranslated(100,50-17*relax-18*lift,0);
    glRotated(-roll,0,0,1);
    glTranslated(-100,-50,0);
    gradient(32,140,sea?0xffb068:0xfff2c9,sea?0x51427a:0x1688d7);
    if(sea) gradient(44,131,0xffc775,0x743c72);
    double x=sea?135:144,y=sea?65:87;
    oval(x,y,sea?11:7,sea?11:7,0xfff3be);
    for(int j=0;j<8;j++){
        double a=fmod(37*j+travel*1.45,256)-30,b=73+seed(j+1)*47;
        for(int i=-4;i<=4;i++){
            double r=1+(5-abs(i))*seed(i+12*j);
            oval(a+i*3,b+r*.52,r+4,r,sea?0xffb6a0:0xfffcf0);
        }
    }
    ridge(51,12,sea?0x925978:0x81a5a8,1);
    if(!sea){
        for(int i=0;i<5;i++){
            double a=12+i*47+13*seed(i+1),b=59+seed(i+9)*19;
            for(int pass=0;pass<2;pass++){
                glBegin(GL_TRIANGLE_STRIP);
                for(int k=-36;k<=36;k++){
                    double slope=1-fabs(k/36.);
                    double top=40+(b-40)*slope+1.6*seed(k+i)+1.7*sin(.47*k);
                    double edge=42+(b-42)*.65+2.4*sin(k*.52)+2*seed(k);
                    if(pass==0) colour(k<0?0x60859d:0x8daabb);
                    else colour(k<0?0xc3dde6:0xfff9ec);
                    glVertex2d(a+k*1.4,top);
                    glVertex2d(a+k*1.4,pass==0?39:(edge>top?top:edge));
                }
                glEnd();
            }
        }
        ridge(48,8,0x467d78,2);
    }
    if(scene==1) trail();
    if(scene==2) meadow();
    if(scene==3) ocean();
    glPopMatrix();
}

// Sample gaze positions for the observer overlay only
void gaze(double t,double &x,double &y)
{
    double points[3][8][2]={
        {{96,48},{114,51},{134,58},{95,42},{71,54},{87,36},{99,45},{112,40}},
        {{62,23},{75,29},{91,36},{130,73},{145,82},{131,78},{63,82},{54,87}},
        {{33,69},{38,60},{92,44},{101,40},{132,57},{148,55},{137,38},{96,42}}
    };
    double u=t*1.22;
    int i=(int)floor(u)%8,j=(i+1)%8;
    double f=smooth((u-floor(u)-.68)/.28);
    double (*p)[2]=points[scene-1];
    x=p[i][0]*(1-f)+p[j][0]*f+.35*sin(t*18);
    y=p[i][1]*(1-f)+p[j][1]*f+.35*cos(t*16)-17*relax-18*lift;
    if(y<5)y=5;
}

void trace()
{
    double x,y;
    for(int k=0;k<2;k++){
        glLineWidth(k?1.f:3.f);
        colour(k?0xfff48a:0x263343);
        glBegin(GL_LINE_STRIP);
        for(int i=68;i>=0;i--){
            double t=travel-i*.032;
            if(t<0) continue;
            gaze(t,x,y);
            glVertex2d(x,y);
        }
        glEnd();
    }
    for(int j=0;j<3;j++){
        double t=(floor(1.22*travel)-j)/1.22;
        if(t<0 || travel-t>2.17)continue;
        gaze(t,x,y);
        oval(x,y,1.55,1.55,ink);
        oval(x,y,1,1,0xffe265);
    }
    gaze(travel,x,y);
    oval(x,y,3.5,3.5,ink);
    oval(x,y,2.9,2.9,0xffec70);
    oval(x,y,1.8,1.8,ink);
    oval(x,y,.85,.85,white);
}

void screen()
{
    glViewport(0,0,w,h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,w,0,h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

double beat(double x)
{
    x-=floor(x);
    return .88*exp(-110*(x-.23)*(x-.23))+.29*exp(-70*(x-.52)*(x-.52));
}

void preview()
{
    screen();
    int width=int(w*.425);
    if(width>h*.75) width=int(h*.75);
    int x=int(.75*w)-width/2, y=int(h*.154);
    colour(0xd2dfe9);
    glBegin(GL_LINES);
    glVertex2i(w/2,h/20);
    glVertex2i(w/2,h*19/20);
    glEnd();
    opticsView(x,int(h*.577),width,int(h*.36));
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glViewport(x,y,width,width/2);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,200,0,100);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    landscape();
    trace();
    screen();
    colour(ink);
    glRecti(x,int(h*.038),x+width,y); // glRecti - Pulse strip
    int bpm=int(pulseRate+.5);
    char value[32];
    sprintf(value,"%d BPM",bpm);
    colour(white);
    pulseLabel(x+51,int(h*.098),value);
    colour(0x9eb6c5);
    textAt(x+16,int(h*.063),paused?"PAUSED / SIM":"SIMULATED");
    glColor3f(.24f,.86f,.83f); // glColor3f - Pulse waveform colour
    glLineWidth(2);
    glBegin(GL_LINE_STRIP);
    for(int i=0;i<width-124;i++){
        glVertex2d(x+108+i,h*(.069+.062*beat(phase+(i-width+124)*.012)));
    }
    glEnd();
    glLineWidth(1);
    glEnable(GL_DEPTH_TEST);
}

// Darken the floor close to the base

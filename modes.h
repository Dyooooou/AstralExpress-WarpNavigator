// Mode selection and interactive flights. Classic keeps its own Game and Analysis.
typedef enum { HOME, CLASSIC, AIM, THRUSTER, PLANET_MODE } Mode;
static const Rectangle homeBtn={34,22,143,40}, actionBtn={976,605,264,70};
static const char *modeName[]={"Classic","Drag & Aim","Real-time Thruster","Interactive Planet"};
static const Color accents[]={{255,208,126,255},{90,237,209,255},{186,160,255,255},{255,155,105,255}};
enum { MODE_COUNT=sizeof modeName/sizeof modeName[0] };

static Rectangle option(int i) {
    return (Rectangle){60,207+i*105,534,96};
}

static Mode selectMode(int *focus,Vector2 mouse,bool moved,bool click,int direction,int shortcut,bool enter) {
    *focus=(*focus+direction+MODE_COUNT)%MODE_COUNT;
    for(int i=0;i<MODE_COUNT;i++) {
        if(shortcut==i+1 || ((click || moved) && CheckCollisionPointRec(mouse,option(i)))) {
            *focus=i;
            if(click || shortcut==i+1) return (Mode)(i+1);
        }
    }
    return enter?(Mode)(*focus+1):HOME;
}

static void drawMenu(int focus,float clock) {
    space(clock);
    DrawCircleGradient(1024,338,450,Fade(violet,.21f),BLANK);
    DrawCircleLines(1038,336,288,Fade(violet,.25f));
    DrawCircleLines(1038,336,296,Fade(violet,.15f));
    rlPushMatrix();
    rlTranslatef(1083,287,0);
    rlScalef(1.23f,1.23f,1);
    rlTranslatef(-GATE_X,-GATE_Y,0);
    portal(GATE_X,clock);
    rlPopMatrix();
    for(int i=0;i<18;i++){
        float x=620+fmodf(i*109+clock*165,310),y=554-(x-620)*.43f-(i*39%125);
        DrawLineEx((Vector2){x,y},(Vector2){x+54,y-23},1.5f,Fade(mint,.38f));
    }
    rlPushMatrix();
    rlTranslatef(1009,320+5*sinf(clock*1.8f),0);
    rlRotatef(-23,0,0,1);
    locomotive(0,0,1.32f,1.32f,0);
    rlPopMatrix();
    DrawRectangleGradientH(0,0,740,720,ink,Fade(ink,0));
    star(76,64,14,gold);
    label(mono,"A S T R A L   E X P R E S S",110,54,19,gold);
    label(title,"Warp Navigator",57,82,65,pale);
    label(mono,"SELECT FLIGHT MODE",62,166,18,muted);
    DrawLine(280,176,592,176,grid);
    const char *detail[]={"Compare solvers and study the flight log",
        "Pull the train back and release to fly","Steer in flight with a limited reserve",
        "Move a planet to bend the flight path"};
    for(int i=0;i<MODE_COUNT;i++){
        Rectangle r=option(i);
        Color c=accents[i];
        bool selected=focus==i;
        DrawRectangleRounded(r,.2f,10,selected?c:grid);
        DrawRectangleRounded((Rectangle){r.x+2,r.y+2,r.width-4,r.height-4},.2f,10,panelBg);
        if(selected) DrawRectangleRounded(r,.2f,10,Fade(c,.09f));
        DrawRectangleRounded((Rectangle){82,r.y+25,48,48},.3f,8,Fade(c,.13f));
        center(mono,TextFormat("0%d",i+1),106,r.y+36,22,c);
        label(title,modeName[i],151,r.y+12,29,selected?c:pale);
        label(mono,detail[i],152,r.y+57,16,muted);
        if(selected) {
            DrawLineEx((Vector2){554,r.y+38},(Vector2){565,r.y+49},3,c);
            DrawLineEx((Vector2){565,r.y+49},(Vector2){554,r.y+60},3,c);
        }
    }
    DrawLine(60,638,1220,638,grid);
    label(mono,"1 - 4   Quick start      UP / DOWN   Select      ENTER   Play",62,661,17,muted);
#ifndef PLATFORM_WEB
    label(mono,"ESC   Quit",1108,661,17,pale);
#endif
}

typedef struct {
    Pilot pilot;
    Game ending;
    double accumulator;
    bool dragging, paused;
    Vector2 anchor, pull;
    Thrust active;
} Session;

static Session newSession(Mode mode) {
    Pilot p=mode==PLANET_MODE?planetStart(defaultPlanet):pilotStart(180,mode==AIM?150:145);
    return (Session){.pilot=p,.ending={.planet=true}};
}

static const Rectangle lessGravity={774,21,44,40}, moreGravity={922,21,44,40};

static void planetInput(Session *s,Vector2 mouse,bool press,bool release,int strength,int dx,int dy) {
    if(s->ending.phase!=PLAN) return;
    Planet *q=&s->pilot.planet;
    if(press && CheckCollisionPointCircle(mouse,(Vector2){q->x,q->y},PLANET_RADIUS+6)){
        s->dragging=true;
        s->anchor=(Vector2){q->x-mouse.x,q->y-mouse.y};
    }
    if(s->dragging){
        q->x=round(mouse.x+s->anchor.x);
        q->y=round(mouse.y+s->anchor.y);
        if(release) s->dragging=false;
    }
    q->x=fmax(420,fmin(900,q->x+dx));
    q->y=fmax(165,fmin(460,q->y+dy));
    q->strength=fmax(.25,fmin(2,q->strength+.25*strength));
}

static const Rectangle trainHit={19,START_Y-38,325,76};
static void aimInput(Session *s,Vector2 mouse,bool press,bool release,bool cancel) {
    if(cancel) {
        *s=newSession(AIM);
        return;
    }
    if(press && CheckCollisionPointRec(mouse,trainHit)) {
        s->anchor=mouse;
        s->dragging=true;
    }
    if(!s->dragging) return;
    s->pull=(Vector2){mouse.x-s->anchor.x,mouse.y-s->anchor.y};
    bool ready=hypot(s->pull.x,s->pull.y)>=9;
    if(ready) {
        double vx=fmax(140,fmin(240,120-.6*s->pull.x));
        double lift=fmax(110,fmin(195,100+s->pull.y));
        s->pilot=pilotStart(vx,lift);
    }
    if(release) {
        s->dragging=false;
        if(ready) transition(&s->ending,FLY);
        else *s=newSession(AIM);
    }
}

static void tickSession(Session *s,double dt,Thrust command) {
    if(s->paused) return;
    Game *g=&s->ending;
    if(g->phase!=FLY){
        update(g,dt);
        return;
    }
    Pilot *p=&s->pilot;
    s->accumulator+=dt;
    while(s->accumulator>=1.0/PILOT_HZ) {
        s->accumulator-=1.0/PILOT_HZ;
        s->active=p->reserve>0?command:(Thrust){0};
        pilotStep(p,s->active);
        if(pilotDone(p)){
            g->flight.offset=p->s.y-GATE_Y;
            g->flight.outcome=p->planetHit?IMPACT:p->outside?MISS:classify(p->s.y);
            transition(g,p->outside || p->planetHit?REPORT:g->flight.outcome==CLEAR?ENTER:g->flight.outcome==IMPACT?CRASH:LOST);
            break;
        }
    }
}

static void sessionInput(Session *s,Mode mode,Vector2 mouse,bool click,float dt) {
    bool action=IsKeyPressed(KEY_SPACE) || (click && CheckCollisionPointRec(mouse,actionBtn));
    Phase phase=s->ending.phase;
    if(IsKeyPressed(KEY_R) || (action && phase==REPORT)) {
        Planet previous=s->pilot.planet;
        *s=newSession(mode);
        if(mode==PLANET_MODE && !IsKeyPressed(KEY_R)) s->pilot.planet=previous;
        return;
    }
    if(phase==PLAN){
        if(mode==PLANET_MODE) {
            float wheel=GetMouseWheelMove();
            int up=wheel>0 || IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD) ||
                   (click && CheckCollisionPointRec(mouse,moreGravity));
            int down=wheel<0 || IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT) ||
                     (click && CheckCollisionPointRec(mouse,lessGravity));
            int stride=IsKeyDown(KEY_LEFT_SHIFT)?1:5;
            int dx=(IsKeyPressed(KEY_RIGHT)||IsKeyPressedRepeat(KEY_RIGHT))-
                   (IsKeyPressed(KEY_LEFT)||IsKeyPressedRepeat(KEY_LEFT));
            int dy=(IsKeyPressed(KEY_DOWN)||IsKeyPressedRepeat(KEY_DOWN))-
                   (IsKeyPressed(KEY_UP)||IsKeyPressedRepeat(KEY_UP));
            if(!IsWindowFocused()) s->dragging=false;
            planetInput(s,mouse,click,IsMouseButtonReleased(MOUSE_BUTTON_LEFT),up-down,dx*stride,dy*stride);
        }
        if(mode==AIM) aimInput(s,mouse,click,IsMouseButtonReleased(MOUSE_BUTTON_LEFT),
                               IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || (s->dragging && !IsWindowFocused()));
        if(action && !s->dragging) transition(&s->ending,FLY);
    } else if(phase==FLY && (IsKeyPressed(KEY_P) || action)) s->paused=!s->paused;
    Thrust thrust={0};
    if(mode==THRUSTER) {
        thrust.ax=75*(IsKeyDown(KEY_D)-IsKeyDown(KEY_A));
        thrust.ay=100*(IsKeyDown(KEY_S)-IsKeyDown(KEY_W));
        if(IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) thrust.ax+=155;
    }
    tickSession(s,dt,thrust);
}

// Use exactly the flight step for the dotted path, assuming no further input.
static Pilot forecastPath(Pilot p) {
    Vector2 points[140];
    int n=0;
    while(!pilotDone(&p)) {
        if(n<140) points[n++]=(Vector2){p.s.x,p.s.y};
        for(int i=0;i<8 && !pilotDone(&p);i++) pilotStep(&p,(Thrust){0});
    }
    Color c=!p.outside && !p.planetHit && classify(p.s.y)==CLEAR?mint:hot;
    for(int i=0;i<n;i++) DrawCircleV(points[i],2.6f,c);
    DrawCircleLines(p.s.x,p.s.y,10,c);
    DrawCircleV((Vector2){p.s.x,p.s.y},5,c);
    return p;
}

static void drawSession(const Session *s,Mode mode,float clock,Vector2 mouse) {
    const Pilot *p=&s->pilot;
    State a=p->s;
    bool aim=mode==AIM, plan=s->ending.phase==PLAN, flying=s->ending.phase==FLY;
    bool report=s->ending.phase==REPORT, planet=mode==PLANET_MODE;
    Color accent=accents[mode-1];
    Pilot end=*p;
    if(plan || flying){
        space(clock);
        Planet q=p->planet;
        gravityWell(clock,q);
        portal(GATE_X,clock);
        DrawLine(0,CEILING_Y,1280,CEILING_Y,Fade(muted,.26f));
        DrawLine(0,FLOOR_Y,1280,FLOOR_Y,Fade(muted,.26f));
        if(planet && plan) {
            for(int i=0;i<=40;i++)
                DrawCircle(START_X+VX*i*.1,referenceY(-a.vy,i*.1),2,muted);
            Vector2 pos={q.x,q.y};
            Color handles=s->dragging || CheckCollisionPointCircle(mouse,pos,51)?pale:gold;
            for(int i=0;i<4;i++)
                DrawRing(pos,51,54,i*90-16,i*90+16,12,handles);
            center(mono,s->dragging?"MOVE":"DRAG",q.x,q.y-10,17,pale);
        }
        end=forecastPath(*p);
        if(end.planetHit) {
            Rectangle hull={end.s.x-296,end.s.y-HALF_HEIGHT,296,2*HALF_HEIGHT};
            DrawRectangleRec(hull,Fade(hot,.11f));
            DrawRectangleLinesEx(hull,1.5f,Fade(hot,.85f));
        }
        if(flying && (s->active.ax || s->active.ay)) {
            Vector2 nozzle={a.x-140,a.y};
            Vector2 jet={nozzle.x-s->active.ax*.65,nozzle.y-s->active.ay*.75};
            DrawCircleGradient(jet.x,jet.y,51,Fade(violet,.7f),BLANK);
            DrawLineEx(nozzle,jet,14,violet);
            DrawLineEx(nozzle,jet,6,WHITE);
        }
        locomotive(a.x,a.y,1,1,0);
        if(aim && plan) {
            DrawCircleLines(START_X,START_Y,23+3*sinf(clock*4),mint);
            if(s->dragging){
                DrawLineEx(s->anchor,mouse,3,gold);
                DrawCircleV(s->anchor,5,pale);
                DrawCircleV(mouse,8,gold);
                DrawCircleLines(mouse.x,mouse.y,14,gold);
            } else {
                label(mono,"DRAG TRAIN",77,356,17,mint);
                DrawLine(186,366,228,366,mint);
                DrawLine(228,366,253,395,mint);
            }
        }
    } else scene(&s->ending,clock,p->planet);

    bool safe=!end.outside && !end.planetHit && classify(end.s.y)==CLEAR;
    Color result=safe?mint:hot;
    DrawRectangle(0,0,1280,83,ink);
    chip(homeBtn,"ESC   Menu",muted,mouse,false);
    label(title,modeName[mode-1],202,21,29,accent);
    if(planet) {
        label(mono,TextFormat("X %.0f   Y %.0f",p->planet.x,p->planet.y),515,32,17,muted);
        if(plan) {
            chip(lessGravity,"-",accent,mouse,false);
            chip(moreGravity,"+",accent,mouse,false);
        }
        center(mono,TextFormat("%.2fx",p->planet.strength),870,29,21,gold);
        center(mono,"GRAVITY",870,56,12,muted);
    } else if(aim) {
        label(mono,"CRUISE ENERGY",677,32,17,muted);
        label(mono,TextFormat("%.2f / %.2f kJ",p->cruiseKJ,end.cruiseKJ),843,31,19,pale);
    } else {
        Color fuel=p->reserve<7?hot:mint;
        label(mono,"THRUSTER",608,32,17,muted);
        DrawRectangle(715,36,164,10,grid);
        DrawRectangle(715,36,164*p->reserve/RESERVE_KJ,10,fuel);
        label(mono,TextFormat("%.1f kJ",p->reserve),896,31,19,fuel);
    }
    const char *status=plan?(s->dragging?(planet?"MOVING":"AIMING"):"READY"):s->paused?"PAUSED":report?"REPORT":
                       !aim && p->reserve==0?"COASTING":"IN FLIGHT";
    center(mono,status,1150,31,19,accent);
    if(s->paused) {
        DrawRectangleRounded((Rectangle){455,154,370,57},.3f,8,ink);
        center(mono,"PAUSED    /    P to resume",640,171,19,gold);
    }
    if(report) {
        DrawRectangle(0,83,1280,455,Fade(ink,.75f));
        center(mono,"F L I G H T   R E P O R T",640,177,19,result);
        center(title,p->planetHit?"Planet collision":p->outside?"Left the flight corridor":safe?"Warp successful":
                     classify(a.y)==IMPACT?"Portal collision":"Missed portal",640,221,50,pale);
        center(mono,planet?TextFormat("%.2f s    /    Cruise %.2f kJ    /    Gravity %.2fx",
                    p->time,p->cruiseKJ,p->planet.strength):TextFormat("%.2f s    /    Cruise %.2f kJ    /    Thruster %.2f kJ",
                    p->time,p->cruiseKJ,RESERVE_KJ-p->reserve),640,312,19,accent);
        const char *hint=safe?"Clear passage. Try landing closer to the center.":
            a.y<GATE_Y?(aim?"Pull down less to reduce lift.":"Use S to push the train down."):
                       (aim?"Pull further down to increase lift.":"Tap W early to gain height.");
        if(planet && !safe) hint=p->planetHit?"Leave room for the rear cars or reduce gravity.":
            "Move the planet above the route and adjust its pull.";
        center(mono,hint,640,383,19,pale);
    }
    DrawRectangle(0,538,1280,182,ink);
    DrawLine(0,538,1280,538,grid);
    label(mono,plan || flying?"COAST PATH":"RESULT",38,561,16,muted);
    label(mono,end.planetHit?"PLANET HIT":end.outside?"OUTSIDE":safe?"CLEAR":classify(end.s.y)==IMPACT?"COLLISION":"MISS",156,559,19,result);
    label(mono,"SPEED",334,561,16,muted);
    label(mono,TextFormat("%.1f px/s",hypot(a.vx,a.vy)),409,559,19,pale);
    label(mono,planet?"CRUISE":"ANGLE",630,561,16,muted);
    label(mono,planet?TextFormat("%.2f kJ",end.cruiseKJ):TextFormat("%+.1f deg",atan2(-a.vy,a.vx)*RAD2DEG),718,559,19,pale);
    label(mono,"GATE OFFSET",942,561,16,muted);
    label(mono,end.planetHit || end.outside?"--":TextFormat("%+.1f px",end.s.y-GATE_Y),1079,559,19,result);
    const char *guide=report?"Press Space to plan another flight or Esc to switch modes.":
        planet?(plan?"Drag the orange planet above the route. Wheel or +/- adjusts gravity.":
                     "Planet locked. Watch its gravity bend the route."):
        aim?(plan?"Pull left and down, then release to launch.":"Watch the path to the gate."):
                        "W / S   Up / down       A / D   Brake / accelerate       SHIFT   Boost";
    label(mono,guide,38,613,19,accent);
    label(mono,planet?(plan?"Arrows nudge    /    Grey dots: no planet    /    Red box: projected impact":
                       "Keep the whole train clear of the surface."):
          aim?"Left adds speed. Down adds lift. Right-click cancels the drag.":
          "Tap W early. The dotted path predicts your course with engines off.",38,652,17,pale);
    if(plan || flying || report) {
        DrawRectangleRounded(actionBtn,.2f,10,CheckCollisionPointRec(mouse,actionBtn)?pale:accent);
        center(title,plan?"Launch":report?"Try again":s->paused?"Resume":"Pause",1108,614,24,ink);
        center(mono,flying?"P  /  SPACE":"SPACE",1108,648,14,ink);
    }
    label(mono,"R   Reset      ESC   Menu       RK4   /   120 Hz       Target   -70 < offset < 70 px",38,692,14,muted);
}

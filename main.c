#include "art.h"
#include "flight.h"
#include "energy.h"
#include "pilot.h"
#include "rlgl.h"
#include <string.h>
#ifdef PLATFORM_WEB
#include <emscripten/emscripten.h>
#endif

typedef enum { PLAN, FLY, ENTER, TUNNEL, ARRIVE, CRASH, LOST, REPORT } Phase;
typedef struct {
    Phase phase;
    float time;
    Solver method;
    int stepIndex, boost;
    bool planet, trapezoid;
    EnergyProfile energy;
    Flight flight;
} Game;
static const Rectangle meterButton={615,92,190,32};
static const Rectangle gravityButton={807,21,190,40};
static const Rectangle classicMenu={575,21,166,40};
static const double steps[]={1,.5,.25,.125,.05};
static const Color gold={255,208,126,255}, mint={90,237,209,255},
    muted={161,177,207,255}, ink={11,17,35,255}, hot={255,123,89,255},
    pale={235,241,255,255}, violet={186,160,255,255};
static Font title, mono;
static RenderTexture2D train;
static Texture2D sky;

static Font font(const char *path,int size) {
    if (!FileExists(path)) return GetFontDefault();
    Font f=LoadFontEx(path,size,NULL,91);
    SetTextureFilter(f.texture,TEXTURE_FILTER_BILINEAR);
    return f;
}

static void label(Font f,const char *s,int x,int y,int size,Color color) {
    DrawTextEx(f,s,(Vector2){x,y},size,1,color);
}
static void center(Font f,const char *s,int x,int y,int size,Color color) {
    label(f,s,x-MeasureTextEx(f,s,size,1).x/2,y,size,color);
}
#include "analysis.h"

static void star(float x,float y,float r,Color color) {
    DrawLineEx((Vector2){x-r,y},(Vector2){x+r,y},1.4f,color);
    DrawLineEx((Vector2){x,y-r*1.5f},(Vector2){x,y+r*1.5f},1.4f,color);
    DrawCircleV((Vector2){x,y},r*.35f,color);
}

static void prepareArt(void) {
#ifdef PLATFORM_WEB
    title=font("anonymous_pro_bold.ttf",48);
    mono=font("anonymous_pro_bold.ttf",32);
    // Keep the wider web headings clear of adjacent controls.
    if(title.texture.id!=GetFontDefault().texture.id)
        for(int i=0;i<title.glyphCount;i++) title.glyphs[i].advanceX-=2;
#elif defined(_WIN32)
    title=font("C:/Windows/Fonts/segoeuib.ttf",48);
    mono=font("C:/Windows/Fonts/consola.ttf",32);
#else
    title=font("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",40);
    mono=font("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",32);
#endif
    // Store the v3 train at full resolution for the breakup animation.
    train=LoadRenderTexture(744,168);
    BeginTextureMode(train);
    ClearBackground(BLANK);
    DrawTrain(477,108,1,1,0);
    EndTextureMode();
    SetTextureFilter(train.texture,TEXTURE_FILTER_BILINEAR);
    SetRandomSeed(49);
    Image img=GenImageGradientLinear(SCR_W,SCR_H,0,(Color){6,10,27,255},(Color){31,27,70,255});
    sky=LoadTextureFromImage(img);
    UnloadImage(img);
}

static void space(float t) {
    DrawTexture(sky,0,0,WHITE);
    DrawCircleGradient(915,369,530,(Color){85,49,157,87},BLANK);
    DrawCircleGradient(214,162,330,(Color){49,99,165,66},BLANK);
    // A deterministic field keeps the star positions independent of the FPS.
    for(int i=1;i<=540;i++){
        float x=fmodf(i*7919%1297+1300-fmodf(t*(2+i%8),1300),1300);
        float y=(i*i*13+i*71)%720;
        float a=.48f+.29f*sinf(t*1.8f+i)+.2f*(i%2);
        if(i%33==0) star(x,y,3,Fade(pale,a));
        else DrawCircleV((Vector2){x,y},i%6==0?1.5f:.85f,Fade(pale,a));
    }
    DrawCircleGradient(201,206,117,(Color){98,128,244,80},BLANK);
    DrawPlanet(201,206,49,(Color){57,77,146,255});
    DrawCircleGradient(222,220,63,(Color){9,14,48,240},BLANK);
    DrawCircle(296,156,8,(Color){150,163,220,255});
    DrawCircleGradient(636,720,296,(Color){75,70,157,175},BLANK);
    DrawCircle(636,820,318,(Color){17,19,54,255});
    DrawCircleLines(636,820,319,(Color){123,127,223,160});
}

static void portal(int x,float t) {
    DrawCircleGradient(x,GATE_Y,230,(Color){154,78,244,125},BLANK);
    rlPushMatrix();
    rlTranslatef(x,GATE_Y,0);
    rlScalef(.52f,1,1);
    DrawWarpPortal(0,0,OUTER,64*t,.94f);
    DrawCircle(0,0,INNER,(Color){14,8,47,201});
    DrawRing((Vector2){0},INNER-2,INNER,0,360,120,pale);
    DrawRing((Vector2){0},OUTER-2,OUTER,0,360,120,violet);
    for (int i=0;i<9;i++){
        float angle=t*50+i*40;
        DrawRing((Vector2){0},OUTER+6,OUTER+10,angle,angle+24,16,violet);
        DrawRing((Vector2){0},INNER+7,INNER+11,-angle,-angle+14,12,gold);
    }
    rlPopMatrix();
    star(x,GATE_Y,8,WHITE);
}

static void path(const Game *g) {
    const Flight *f=&g->flight;
    Color c=f->outcome==CLEAR?mint:hot;
    for(int i=0;i<REF_POINTS;i++) {
        if(g->planet && i%2==0)
            DrawCircle(START_X+VX*i*.05,referenceY(g->boost,i*.05),2,muted);
        if(i<f->referenceCount) DrawCircle(f->reference[i].x,f->reference[i].y,1.8f,gold);
    }
    for(int i=0;i<f->count;i++) {
        Vector2 a={f->samples[i].x,f->samples[i].y};
        Vector2 b={f->samples[i+1].x,f->samples[i+1].y};
        DrawLineEx(a,b,2.3f,c);
        if(f->count<=32) {
            DrawCircleV(a,4,c);
            DrawCircleV(a,2,ink);
        }
    }
    int y=GATE_Y+round(f->offset);
    DrawCircle(GATE_X,y,6,c);
    DrawCircleLines(GATE_X,y,11,c);
    DrawLine(GATE_X+14,y,1140,y,c);
    label(mono,TextFormat("%+.1f px",f->offset),1148,y-10,17,c);
    center(mono,"GATE  01",GATE_X,129,17,violet);
}

static void locomotive(float x,float y,float stretch,float scale,float shear) {
    float sx=.4f*stretch,sy=.4f*scale;
    float tail=x-740*sx;
    for(int i=0;i<5;i++){
        float dy=(i-2)*5*scale;
        DrawLineEx((Vector2){tail-65+i*6,y+dy},(Vector2){tail+12,y+dy},2,Fade(mint,.6f));
    }
    DrawTrain(x-265*sx,y+23.5f*sy,sx,sy,shear);
}

static void explosion(float t,float y) {
    // Fragments retain the local train texture until they separate.
    for(int i=0;i<12;i++) {
        int col=i%6,row=i/6;
        float vx=35-26*col+45*sinf(i*31);
        float vy=(row?1:-1)*(30+8*col)+35*cosf(i*49);
        Rectangle dest={GATE_X-297.6f+(col+.5f)*49.6f+vx*t,
                        y+(row-.5f)*33.6f+vy*t+30*t*t,49.6f,33.6f};
        DrawTexturePro(train.texture,(Rectangle){124*col,84*(1-row),124,-84},
                       dest,(Vector2){24.8f,16.8f},t*170*sinf(i*35+1),Fade(WHITE,fmaxf(0,1-t*.42f)));
    }
    float offset=y-GATE_Y;
    float contact=GATE_Y+copysignf(fminf(OUTER,fmaxf(INNER,fabsf(offset))),offset);
    BeginBlendMode(BLEND_ADDITIVE);
    for(int b=0;b<4;b++){
        float age=t-b*.13f;
        if(age<0 || age>1.5f) continue;
        float x=GATE_X-b*75,cy=b==0?contact:y+14*sinf(b*7);
        float a=1-age/1.5f;
        float r=15+97*(1-expf(-7*age));
        DrawCircleGradient(x,cy,r*1.5f,Fade((Color){255,70,17,255},a),BLANK);
        DrawRing((Vector2){x,cy},r+age*70,r+age*70+4*a,0,360,72,Fade(gold,a*a));
        for(int i=0;i<64;i++) {
            float dir=i*2.4f+b,dx=cosf(dir),dy=sinf(dir);
            float d=(55+(i*43)%260)*age;
            Vector2 p={x+dx*d,cy+dy*d+40*age*age};
            if(i%3) DrawLineEx(p,(Vector2){p.x-12*dx,p.y-12*dy},2,Fade(gold,a*a));
            else DrawCircleGradient(p.x,p.y,4+29*a,Fade(i%2?ORANGE:RED,a),BLANK);
        }
        DrawCircleGradient(x,cy,r*.75f,Fade(WHITE,a*a),BLANK);
    }
    EndBlendMode();
}

static void transition(Game *g,Phase next) {
    g->phase=next;
    g->time=0;
}

static void update(Game *g,float dt){
    g->time+=dt;
    switch(g->phase){
        case FLY:
            if(g->time>=g->flight.duration)
                transition(g,g->flight.outcome==CLEAR?ENTER:g->flight.outcome==IMPACT?CRASH:LOST);
            break;
        case ENTER: if(g->time>=.85f) transition(g,TUNNEL); break;
        case TUNNEL: if(g->time>=1.55f) transition(g,ARRIVE); break;
        case ARRIVE: if(g->time>=1.3f) transition(g,REPORT); break;
        case LOST: if(g->time>=2) transition(g,REPORT); break;
        case CRASH: if(g->time>=2.4f) transition(g,REPORT); break;
        default: break;
    }
}

static void gravityWell(float clock,Planet planet) {
    int x=planet.x,y=planet.y;
    float range=115*sqrt(planet.strength);
    DrawCircleGradient(x,y,30+range,Fade(gold,.23f),BLANK);
    for(int i=0;i<3;i++){
        float u=fmodf(clock*.48f+i/3.f,1);
        DrawCircleLines(x,y,PLANET_RADIUS+range*(1-u),Fade(gold,.32f*u));
    }
    DrawPlanet(x,y,PLANET_RADIUS,(Color){181,84,48,255});
    DrawCircleGradient(x+18,y+12,57,(Color){48,15,44,220},BLANK);
    DrawCircleLines(x,y,PLANET_RADIUS,gold);
}

static void scene(const Game *g,float clock,Planet planet) {
    float t=g->time,y=GATE_Y+g->flight.offset;
    if(g->phase==TUNNEL) {
        ClearBackground((Color){22,7,52,255});
        DrawWarpTunnel(t,0);
        DrawRectangle(0,0,SCR_W,SCR_H,Fade(WHITE,fmaxf(0,1-4*t)));
        return;
    }
    float shake=g->phase==CRASH?10*expf(-3*t):0;
    Camera2D camera={.offset={shake*sinf(93*t),shake*cosf(117*t)},.zoom=1};
    BeginMode2D(camera);
    space(clock);
    if(g->phase==ARRIVE) {
        portal(185,clock);
        float u=t/1.3f;
        BeginScissorMode(185,0,SCR_W-185,SCR_H);
        locomotive(185+660*u,GATE_Y,1+.6f*(1-u),.3f+.7f*u,0);
        EndScissorMode();
    } else {
        if(g->planet) gravityWell(clock,planet);
        portal(GATE_X,clock);
        switch(g->phase){
            case PLAN: case FLY: {
                path(g);
                float s=g->phase==PLAN?0:t;
                State p=stateAt(&g->flight,s);
                locomotive(p.x,p.y,1,1,0);
                break;
            }
            case ENTER: {
                float u=t/.85f;
                BeginScissorMode(0,0,GATE_X,SCR_H);
                locomotive(GATE_X+800*u*u,y+(GATE_Y-y)*u,1+1.5f*u,1-.93f*u,.38f*u);
                EndScissorMode();
                DrawCircleGradient(GATE_X,GATE_Y,20+180*u,Fade(WHITE,u),BLANK);
                break;
            }
            case CRASH: explosion(t,y); break;
            case LOST: locomotive(GATE_X+t*300,y,1,1,0); break;
            default: break;
        }
    }
    EndMode2D();
}

static Rectangle button(int i){
    return (Rectangle){36+i*305,607,289,73};
}
static Analysis analysis;

static void input(Game *g,Vector2 mouse,bool click) {
    if(analysis.open) {
        analysisInput(&analysis,mouse,click);
        return;
    }
    if((g->phase==PLAN || g->phase==REPORT) &&
       (IsKeyPressed(KEY_A) || (click && CheckCollisionPointRec(mouse,analysisButton)))) {
        openAnalysis(&analysis,g);
        return;
    }
    if(IsKeyPressed(KEY_R)) transition(g,PLAN);
    if(g->phase!=PLAN && g->phase!=REPORT) return;
    bool hit[4]={0};
    for(int i=0;i<4;i++) hit[i]=click && CheckCollisionPointRec(mouse,button(i));
    if(g->phase==REPORT){
        if(hit[3] || IsKeyPressed(KEY_SPACE)) transition(g,PLAN);
        return;
    }
    if(IsKeyPressed(KEY_T) || (click && CheckCollisionPointRec(mouse,meterButton)))
        g->trapezoid=!g->trapezoid;
    bool toggle=IsKeyPressed(KEY_G) || (click && CheckCollisionPointRec(mouse,gravityButton));
    if(toggle) g->planet=!g->planet;
    bool swap=IsKeyPressed(KEY_TAB) || hit[0];
    if(swap) g->method=g->method==RK4?EULER:RK4;
    int change=IsKeyPressed(KEY_RIGHT)-IsKeyPressed(KEY_LEFT);
    if(hit[1]) change=mouse.x<button(1).x+222?-1:1;
    g->stepIndex=(g->stepIndex+change+5)%5;
    int delta=IsKeyPressed(KEY_UP)-IsKeyPressed(KEY_DOWN);
    if(hit[2]) delta=mouse.x<button(2).x+222?-1:1;
    g->boost+=5*delta;
    int minimum=g->planet?130:100;
    if(g->boost<minimum) g->boost=minimum;
    if(g->boost>180) g->boost=180;
    if(toggle || swap || change || delta) {
        g->flight=simulate(g->method,steps[g->stepIndex],g->boost,g->planet);
        g->energy=energyProfile(&g->flight);
    }
    if(IsKeyPressed(KEY_SPACE) || hit[3]) transition(g,FLY);
}

static void hud(const Game *g,Vector2 mouse) {
    const char *names[]={"PLANNING","IN FLIGHT","GATE ENTRY","WARP TUNNEL","ARRIVAL","COLLISION","OFF COURSE","FLIGHT REPORT"};
    const char *outcomes[]={"Warp successful","Portal collision","Missed portal"};
    const char *forecast[]={"CLEAR","COLLISION","MISS"};
    const Flight *f=&g->flight;
    Color c=f->outcome==CLEAR?mint:hot;
    bool plan=g->phase==PLAN,report=g->phase==REPORT;
    DrawRectangle(0,0,1280,83,Fade(ink,.94f));
    DrawLine(0,82,1280,82,Fade(violet,.35f));
    for(int i=0;i<3;i++) DrawLineEx((Vector2){34+i*4,32+i*7},(Vector2){57,38+i*6},3,gold);
    star(63,41,12,gold);
    label(title,"ASTRAL EXPRESS",91,15,28,pale);
    label(mono,"W A R P   N A V I G A T O R",93,50,13,gold);
    if(plan || report) chip(analysisButton,"A   Analysis",mint,mouse,false);
    chip(classicMenu,"ESC   Menu",muted,mouse,false);
    Color accent=g->planet?gold:muted;
    bool hoverGravity=plan && CheckCollisionPointRec(mouse,gravityButton);
    DrawRectangleRounded(gravityButton,.3f,8,Fade(accent,hoverGravity?.26f:.12f));
    center(mono,g->planet?"G   PLANET ON":"G   PLANET OFF",902,32,16,accent);
    DrawCircle(1043,41,4,plan?gold:c);
    label(mono,names[g->phase],1061,31,18,plan?gold:c);
    double elapsed=plan?0:g->phase==FLY?g->time:f->duration;
    Energy used=energyAt(f,&g->energy,elapsed);
    double spent=g->trapezoid?used.trap:used.simpson;
    double remaining=CAPACITY_KJ-spent;
    Color energyColor=g->trapezoid?gold:mint;
    if(plan || g->phase==FLY){
        if(plan) chip(meterButton,g->trapezoid?"T   Trapezoid":"T   Simpson 1/3",energyColor,mouse,false);
        else label(mono,g->trapezoid?"Trapezoid":"Simpson 1/3",651,100,17,energyColor);
        DrawRectangle(822,104,178,9,grid);
        DrawRectangle(822,104,178*remaining/CAPACITY_KJ,9,energyColor);
        label(mono,TextFormat("%.2f / %d kJ",remaining,CAPACITY_KJ),1016,99,17,pale);
    }
    if(report){
        DrawRectangle(0,83,1280,455,Fade(ink,.66f));
        center(mono,"F L I G H T   R E P O R T",640,194,18,c);
        center(title,outcomes[f->outcome],640,229,54,pale);
        center(mono,TextFormat("Gate offset  %+.2f px     /     Safe range  abs(dy) < 70 px",f->offset),640,313,20,c);
        const char *hint=f->outcome==CLEAR?"Try a different step size and compare the error.":
            f->offset<0?"Too high. Reduce lift or try a smaller step.":"Too low. Increase lift and check the trajectory.";
        center(mono,hint,640,365,18,pale);
        center(mono,TextFormat("%s    /    %.3f kJ used    /    %.3f kJ remaining",
            g->trapezoid?"Trapezoid":"Simpson 1/3",spent,remaining),640,429,19,energyColor);
    }
    if(plan || g->phase==FLY){
        DrawLineEx((Vector2){38,113},(Vector2){66,113},3,c);
        label(mono,"Numerical",76,104,16,pale);
        for(int i=0;i<5;i++) DrawCircle(201+6*i,113,2,gold);
        label(mono,g->planet?"RK4 reference":"Analytical",236,104,16,pale);
        if(g->planet) {
            for(int i=0;i<3;i++) DrawCircle(400+12*i,113,2,muted);
            label(mono,"No planet",436,104,16,pale);
        }
    }
    DrawRectangle(0,538,1280,182,ink);
    DrawLine(0,538,1280,538,Fade(violet,.5f));
    label(mono,"FORECAST",38,561,17,muted);
    label(mono,forecast[f->outcome],143,560,19,c);
    label(mono,"GATE OFFSET",342,561,17,muted);
    label(mono,TextFormat("%+.2f px",f->offset),476,560,19,pale);
    label(mono,"ABS. ERROR",647,561,17,muted);
    label(mono,f->error<.0001?"<0.0001 px":TextFormat("%.4f px",f->error),769,560,19,pale);
    label(mono,"FLIGHT TIME",952,561,17,muted);
    label(mono,TextFormat("%.2f / %.2f s",elapsed,f->duration),1081,560,19,pale);
    const char *captions[]={"TAB    /    SOLVER","LEFT - RIGHT    /    STEP","DOWN - UP    /    LIFT","SPACE"};
    const char *values[]={g->method==RK4?"Runge-Kutta 4":"Euler",TextFormat("%.3g s",f->h),
                         TextFormat("%d px/s",g->boost),report?"Plan again":plan?"Launch":"In progress"};
    for(int i=0;i<4;i++){
        Rectangle r=button(i);
        bool active=i==3 && (report || plan);
        bool hover=(plan || (report && active)) && CheckCollisionPointRec(mouse,r);
        Color bg=active?(hover?pale:gold):(hover?(Color){45,61,101,255}:(Color){26,36,63,255});
        DrawRectangleRounded(r,.17f,8,bg);
        label(mono,captions[i],r.x+17,r.y+10,14,active?ink:muted);
        label(title,values[i],r.x+17,r.y+29,25,active?ink:pale);
        if(plan && (i==1 || i==2)) {
            center(mono,i==1?"<":"-",r.x+195,r.y+32,23,gold);
            center(mono,i==1?">":"+",r.x+250,r.y+32,23,gold);
        }
        if(active) label(mono,">>",r.x+222,r.y+30,25,ink);
    }
    label(mono,"R   Return to planning        ESC   Main menu",38,691,14,muted);
    label(mono,TextFormat("%d solver steps",f->count),1100,691,14,muted);
}

#include "modes.h"

static bool check, failed, finished;
static int frame, screenshots;
static RenderTexture2D screen;
static Game game;
static void runFrame(void);

int main(int argc,char **argv) {
    check=argc>1 && strcmp(argv[1],"--check")==0;
#ifndef PLATFORM_WEB
    SetConfigFlags(FLAG_MSAA_4X_HINT | (check?FLAG_WINDOW_HIDDEN:FLAG_WINDOW_RESIZABLE));
#endif
    InitWindow(SCR_W,SCR_H,"Astral Express | Warp Navigator");
    if(!IsWindowReady()) return 1;
    SetExitKey(KEY_NULL);
#ifndef PLATFORM_WEB
    if(!check) {
        SetWindowMinSize(800,450);
        SetTargetFPS(60);
    }
#endif
    prepareArt();
    screen=LoadRenderTexture(SCR_W,SCR_H);
    SetTextureFilter(screen.texture,TEXTURE_FILTER_BILINEAR);
    game=(Game){.method=EULER,.boost=160,.planet=true};
    game.flight=simulate(game.method,1,160,game.planet);
    game.energy=energyProfile(&game.flight);
#ifdef PLATFORM_WEB
    emscripten_set_main_loop(runFrame,0,1);
#else
    while(!finished && !WindowShouldClose()) runFrame();
    UnloadRenderTexture(screen);
    UnloadRenderTexture(train);
    UnloadTexture(sky);
    if(title.texture.id!=GetFontDefault().texture.id) UnloadFont(title);
    if(mono.texture.id!=GetFontDefault().texture.id) UnloadFont(mono);
    CloseWindow();
#endif
    return check && (failed || screenshots!=25);
}

static void runFrame(void) {
    static Mode mode=HOME;
    static int focus;
    static Session session;
    static float clock;
    if(check && frame==0) mode=CLASSIC;
    float scale=fminf(GetScreenWidth()/1280.f,GetScreenHeight()/720.f);
    if(scale<=0) { WaitTime(.05); return; }
    Rectangle dest={(GetScreenWidth()-1280*scale)/2,(GetScreenHeight()-720*scale)/2,1280*scale,720*scale};
    Vector2 mouse={(GetMouseX()-dest.x)/scale,(GetMouseY()-dest.y)/scale};
    float dt=check?1.f/30:fminf(GetFrameTime(),.08f);
    clock+=dt;
    bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool escape=IsKeyPressed(KEY_ESCAPE);
    if(check && frame<456){
        if(frame==0) {
            input(&game,(Vector2){700,110},true);
            if(!game.trapezoid) failed=true;
            input(&game,(Vector2){700,110},true);
            input(&game,(Vector2){900,41},true);
            if(game.planet || game.flight.duration!=DURATION) failed=true;
            input(&game,(Vector2){900,41},true);
            if(!game.planet || game.flight.duration>=DURATION) failed=true;
            input(&game,(Vector2){593,645},true);
            if(game.flight.outcome!=CLEAR || game.stepIndex!=1) failed=true;
            input(&game,(Vector2){536,645},true);
            input(&game,(Vector2){841,645},true);
            if(game.boost!=155) failed=true;
            input(&game,(Vector2){896,645},true);
        }
        if(frame==1 || frame==201)
            input(&game,(Vector2){1100,635},true);
        if(frame==202) {
            input(&game,(Vector2){100,635},true);
            input(&game,(Vector2){1100,635},true);
        }
        if(frame==450 || frame==454) {
            input(&game,(Vector2){430,40},true);
            if(!analysis.open || analysis.runs[game.method][game.stepIndex].error!=game.flight.error) failed=true;
        }
        if(frame==451 || frame==455) {
            input(&game,(Vector2){955,40},true);
            if(!analysis.energyView) failed=true;
            const Flight *run=&analysis.runs[analysis.method][analysis.index];
            EnergyProfile profile=energyProfile(run);
            Energy applied=energyAt(&game.flight,&game.energy,game.flight.duration);
            if(profile.cumulative[run->count].simpson!=applied.simpson ||
               profile.cumulative[run->count].trap!=applied.trap) failed=true;
        }
        if(frame==452) {
            input(&game,(Vector2){955,40},true);
            if(analysis.energyView) failed=true;
            input(&game,(Vector2){610,350},true);
            input(&game,(Vector2){250,425},true);
            input(&game,(Vector2){1210,420},true);
            if(analysis.method!=EULER || analysis.index!=4 || analysis.page!=1) failed=true;
        }
        if(frame==452) {
            for(int i=0;i<20;i++) input(&game,(Vector2){1210,420},true);
            if(analysis.page!=pageCount(&analysis)-1) failed=true;
        }
        if(frame==453) {
            input(&game,(Vector2){1150,40},true);
            if(analysis.open || game.phase!=REPORT || game.method!=RK4 || game.stepIndex!=0) failed=true;
            input(&game,(Vector2){1100,635},true);
            input(&game,(Vector2){900,41},true);
            input(&game,(Vector2){536,645},true);
            if(game.planet || game.stepIndex!=4) failed=true;
        }
    } else if(check && frame<959) {
        if(frame==456 || frame==706) mode=HOME;
        if(frame==457 || frame==707){
            mouse=(Vector2){243,frame==457?359:460};
            mode=selectMode(&focus,mouse,true,true,0,0,false);
            if(mode!=(frame==457?AIM:THRUSTER)) failed=true;
            session=newSession(mode);
        }
        if(frame>=458 && frame<=460) {
            mouse=frame==458?(Vector2){280,425}:(Vector2){180,485};
            aimInput(&session,mouse,frame==458,frame==460,false);
        }
        if(frame==708) transition(&session.ending,FLY);
        if(frame==717 || frame==723) session.paused=!session.paused;
        if(mode==AIM || mode==THRUSTER)
            tickSession(&session,dt,(Thrust){0,frame>=708 && frame<714?-100:0});
        if(frame==720 && fabs(session.pilot.time-.3)>1e-6) failed=true;
        if((frame==705 || frame==958) &&
           (session.ending.phase!=REPORT || session.ending.flight.outcome!=CLEAR)) failed=true;
    } else if(check) {
        if(frame==959) {
            mode=HOME;
            mouse=(Vector2){255,570};
            if(selectMode(&focus,mouse,true,false,0,0,false)!=HOME || focus!=3) failed=true;
        }
        if(frame==960) {
            mode=selectMode(&focus,(Vector2){255,570},false,true,0,0,false);
            if(mode!=PLANET_MODE) failed=true;
            session=newSession(mode);
        }
        if(frame==961) planetInput(&session,(Vector2){680,435},true,false,0,0,0);
        if(frame==962) planetInput(&session,(Vector2){680,180},false,true,0,0,0);
        if(frame==963) {
            transition(&session.ending,FLY);
            tickSession(&session,4,(Thrust){0});
            if(!session.pilot.planetHit || session.ending.phase!=REPORT) failed=true;
        }
        if(frame==964) {
            sessionInput(&session,mode,(Vector2){1100,635},true,dt);
            planetInput(&session,(Vector2){0},false,false,-2,0,0);
            if(session.pilot.planet.y!=180 || session.pilot.planet.strength!=.5) failed=true;
        }
        if(frame==965) {
            sessionInput(&session,mode,(Vector2){1100,635},true,dt);
            planetInput(&session,(Vector2){0},false,false,1,10,10);
        }
        if(frame>965) tickSession(&session,dt,(Thrust){0});
        if(frame==1210 && (session.ending.phase!=REPORT || session.ending.flight.outcome!=CLEAR ||
           fabs(session.pilot.s.y-345.437489)>1e-5)) failed=true;
    } else if(mode==HOME) {
#ifndef PLATFORM_WEB
        if(escape) { finished=true; return; }
#endif
        Vector2 move=GetMouseDelta();
        mode=selectMode(&focus,mouse,move.x || move.y,click,
                        IsKeyPressed(KEY_DOWN)-IsKeyPressed(KEY_UP),
                        IsKeyPressed(KEY_ONE)?1:IsKeyPressed(KEY_TWO)?2:IsKeyPressed(KEY_THREE)?3:
                        IsKeyPressed(KEY_FOUR)?4:0,
                        IsKeyPressed(KEY_ENTER));
        if(mode>=AIM) session=newSession(mode);
    } else if(escape || (click && !analysis.open && CheckCollisionPointRec(mouse,mode==CLASSIC?classicMenu:homeBtn))) {
        if(mode==CLASSIC && analysis.open) analysis.open=false;
        else mode=HOME;
    } else if(mode==CLASSIC) input(&game,mouse,click);
    else sessionInput(&session,mode,mouse,click,dt);
    if(mode==CLASSIC && !analysis.open) update(&game,dt);
    BeginTextureMode(screen);
    ClearBackground(ink);
    if(mode==HOME) drawMenu(focus,clock);
    else if(mode!=CLASSIC) drawSession(&session,mode,clock,mouse);
    else if(analysis.open) drawAnalysis(&analysis,&game,mouse);
    else {
        scene(&game,clock,defaultPlanet);
        hud(&game,mouse);
    }
    EndTextureMode();
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(screen.texture,(Rectangle){0,0,SCR_W,-SCR_H},dest,(Vector2){0},0,WHITE);
    EndDrawing();
    if(check){
        if ((frame==134 && game.phase!=CRASH) ||
            (frame==200 && (game.phase!=REPORT || game.flight.outcome!=IMPACT)) ||
            (frame==360 && game.phase!=TUNNEL) ||
            (frame==449 && (game.phase!=REPORT || game.flight.outcome!=CLEAR))) failed=true;
        if(frame==0 || frame==262 || frame==134 || frame==200 || frame==360 || frame==449 ||
           frame==450 || frame==451 || frame==452 || frame==454 || frame==455 ||
           frame==456 || frame==459 || frame==705 || frame==707 || frame==713 || frame==720 || frame==958 ||
           frame==959 || frame==960 || frame==962 || frame==963 || frame==964 || frame==1020 || frame==1210){
            Image img=LoadImageFromTexture(screen.texture);
            ImageFlipVertical(&img);
            screenshots+=ExportImage(img,TextFormat("check-%d.png",frame));
            UnloadImage(img);
        }
        if(++frame==1211) finished=true;
    }
}

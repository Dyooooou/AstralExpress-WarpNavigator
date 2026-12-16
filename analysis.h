// Numerical analysis view. Uses the same step choices and drawing helpers as the HUD.
enum { STEP_COUNT=sizeof steps/sizeof steps[0], PAGE_ROWS=6, RUNS=256 };
typedef struct {
    bool open;
    Solver method;
    int index, page;
    Flight runs[2][STEP_COUNT];
    double micros[2][STEP_COUNT];
} Analysis;

static const Rectangle analysisButton={367,21,175,40}, closeButton={1092,22,150,42},
    prevPage={1077,413,40,32}, nextPage={1191,413,40,32},
    eulerTab={229,411,103,34}, rkTab={338,411,88,34};
static const Color panelBg={19,29,51,255}, grid={47,61,86,255};

static void openAnalysis(Analysis *a, const Game *g) {
    a->open=true;
    a->method=g->method;
    a->index=g->stepIndex;
    a->page=0;
    // Measure only on opening. Exclude reference paths and rendering.
    for(int m=0;m<2;m++) {
        for(int i=0;i<STEP_COUNT;i++) {
            a->runs[m][i]=simulate(m,steps[i],g->boost,g->planet);
            volatile double sink=0;
            double start=GetTime();
            for(int r=0;r<RUNS;r++)
                sink=integrateFlight(m,steps[i],g->boost,g->planet).offset;
            a->micros[m][i]=(GetTime()-start)*1e6/RUNS;
            (void)sink;
        }
    }
}

static float plotX(int i) {
    return 114+496*log(steps[0]/steps[i])/log(steps[0]/steps[STEP_COUNT-1]);
}

static int pageCount(const Analysis *a) {
    return 1+a->runs[a->method][a->index].count/PAGE_ROWS;
}

static void analysisInput(Analysis *a, Vector2 mouse, bool click) {
    if(IsKeyPressed(KEY_A) || (click && CheckCollisionPointRec(mouse,closeButton))) {
        a->open=false;
        return;
    }
    int i=a->index;
    Solver method=a->method;
    if(IsKeyPressed(KEY_LEFT)) i=(i+STEP_COUNT-1)%STEP_COUNT;
    if(IsKeyPressed(KEY_RIGHT)) i=(i+1)%STEP_COUNT;
    if(IsKeyPressed(KEY_TAB)) method=method==RK4?EULER:RK4;
    if(click) {
        if(CheckCollisionPointRec(mouse,eulerTab)) method=EULER;
        if(CheckCollisionPointRec(mouse,rkTab)) method=RK4;
        if(CheckCollisionPointRec(mouse,(Rectangle){75,156,565,211}))
            for(int k=0;k<STEP_COUNT;k++)
                if(fabsf(mouse.x-plotX(k))<fabsf(mouse.x-plotX(i))) i=k;
    }
    if(i!=a->index || method!=a->method) {
        a->index=i;
        a->method=method;
        a->page=0;
    }
    float wheel=GetMouseWheelMove();
    if(wheel>0 || IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_PAGE_UP) ||
       (click && CheckCollisionPointRec(mouse,prevPage))) a->page--;
    if(wheel<0 || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_PAGE_DOWN) ||
       (click && CheckCollisionPointRec(mouse,nextPage))) a->page++;
    if(IsKeyPressed(KEY_HOME) || a->page<0) a->page=0;
    if(IsKeyPressed(KEY_END) || a->page>=pageCount(a)) a->page=pageCount(a)-1;
}

static void chip(Rectangle r,const char *text,Color color,Vector2 mouse,bool selected){
    float opacity=CheckCollisionPointRec(mouse,r)?.30f:selected?.2f:.09f;
    DrawRectangleRounded(r,.32f,8,Fade(color,opacity));
    center(mono,text,r.x+r.width/2,r.y+r.height/2-9,17,color);
}

static void convergence(const Analysis *a) {
    DrawRectangleRounded((Rectangle){34,94,624,291},.06f,8,panelBg);
    label(title,"Convergence",55,106,22,pale);
    label(mono,"ERROR (px) / LOG-LOG",233,112,14,muted);
    DrawCircle(463,120,4,gold);
    label(mono,"Euler",474,111,16,gold);
    DrawCircle(562,120,4,mint);
    label(mono,"RK4",573,111,16,mint);
    // Two decades per grid line. The log floor only affects plotting.
    double lower=-8, upper=4;
    for(int m=0;m<2;m++) for(int i=0;i<STEP_COUNT;i++) {
        double exponent=log10(fmax(a->runs[m][i].error,1e-12));
        lower=fmin(lower,2*floor(exponent/2));
        upper=fmax(upper,2*ceil(exponent/2));
    }
    float dy=170/(upper-lower);
    for(int power=(int)upper;power>=lower;power-=2) {
        int y=159+(upper-power)*dy;
        DrawLine(103,y,628,y,grid);
        label(mono,TextFormat("1e%+d",power),49,y-8,15,muted);
    }
    for(int i=0;i<STEP_COUNT;i++) {
        int x=plotX(i);
        Color c=i==a->index?gold:muted;
        if(i==a->index) DrawRectangle(x-14,152,28,185,Fade(gold,.07f));
        DrawLine(x,152,x,337,Fade(c,.29f));
        center(mono,TextFormat("%.3g",steps[i]),x,345,16,c);
    }
    label(mono,"h (s)",46,345,15,muted);
    for(int m=0;m<2;m++){
        Vector2 prev={0};
        Color c=m==EULER?gold:mint;
        for(int i=0;i<STEP_COUNT;i++){
            double e=fmax(a->runs[m][i].error,1e-12);
            Vector2 p={plotX(i),159+(upper-log10(e))*dy};
            if(i) DrawLineEx(prev,p,2.6f,c);
            DrawCircleV(p,5,c);
            if(i==a->index) DrawCircleLines(p.x,p.y,9,c);
            prev=p;
        }
    }
}

static void comparison(const Analysis *a) {
    DrawRectangleRounded((Rectangle){674,94,572,291},.06f,8,panelBg);
    label(title,TextFormat("Step  %.3g s",steps[a->index]),698,106,22,pale);
    const char *rows[]={"Abs. error (px)","Gate Y (px)","Flight time (s)","Steps","Slope evaluations","Mean time (us)"};
    for(int i=0;i<6;i++){
        int y=149+i*32;
        DrawLine(697,y-6,1222,y-6,grid);
        label(mono,rows[i],698,y,17,i==0?pale:muted);
    }
    for(int m=0;m<2;m++){
        int x=985+161*m;
        Color c=m==EULER?gold:mint;
        const Flight *f=&a->runs[m][a->index];
        center(title,m==EULER?"Euler":"RK4",x,106,22,c);
        center(mono,TextFormat("%.6g",f->error),x,148,18,c);
        center(mono,TextFormat("%.5f",f->samples[f->count].y),x,181,17,pale);
        center(mono,TextFormat("%.5f",f->duration),x,213,17,pale);
        center(mono,TextFormat("%d",f->count),x,245,17,pale);
        center(mono,TextFormat("%d",f->evals),x,277,17,pale);
        center(mono,TextFormat("%.3f",a->micros[m][a->index]),x,309,17,pale);
    }
    label(mono,TextFormat("%d runs incl. gate search  /  reference excluded",RUNS),698,350,15,muted);
}

static void iterations(const Analysis *a,Vector2 mouse) {
    const Flight *f=&a->runs[a->method][a->index];
    DrawRectangleRounded((Rectangle){34,399,1212,273},.065f,8,panelBg);
    label(title,"Iteration table",55,413,22,pale);
    chip(eulerTab,"Euler",a->method==EULER?gold:muted,mouse,a->method==EULER);
    chip(rkTab,"RK4",a->method==RK4?mint:muted,mouse,a->method==RK4);
    label(mono,TextFormat("h = %.3g s    /    %d samples",f->h,f->count+1),465,420,16,muted);
    int pages=pageCount(a);
    chip(prevPage,"<",a->page?pale:muted,mouse,false);
    chip(nextPage,">",a->page+1<pages?pale:muted,mouse,false);
    center(mono,TextFormat("%d/%d",a->page+1,pages),1154,420,16,pale);
    const char *names[]={"n","t (s)","dt (s)","x (px)","y (px)","vx (px/s)","vy (px/s)"};
    const int columns[]={82,207,371,553,738,925,1130};
    for(int i=0;i<7;i++) center(mono,names[i],columns[i],456,16,muted);
    for(int r=0;r<PAGE_ROWS;r++) {
        int i=a->page*PAGE_ROWS+r;
        if(i>f->count) break;
        State p=f->samples[i];
        bool last=i==f->count;
        double t=last?f->duration:i*f->h;
        double values[]={t,i?t-(i-1)*f->h:0,p.x,p.y,p.vx,p.vy};
        int y=484+r*30;
        Color c=last?(a->method==EULER?gold:mint):pale;
        if(last || r%2==0) DrawRectangle(47,y-4,1185,27,Fade(c,last?.09f:.035f));
        center(mono,TextFormat("%d",i),columns[0],y,17,c);
        for(int j=0;j<6;j++)
            center(mono,TextFormat("%.5f",values[j]),columns[j+1],y,17,c);
    }
}

static void drawAnalysis(const Analysis *a,const Game *g,Vector2 mouse) {
    label(title,"Numerical Analysis",36,12,30,pale);
    label(mono,TextFormat("LIFT  %d px/s    /    PLANET %s",g->boost,g->planet?"ON":"OFF"),38,54,16,muted);
    const Flight *f=&a->runs[a->method][a->index];
    label(mono,g->planet?"REFERENCE   RK4   h = 0.0025 s":"REFERENCE   ANALYTICAL",543,20,16,muted);
    label(mono,TextFormat("Gate Y   %.7f px",f->reference[f->referenceCount-1].y),543,49,18,pale);
    chip(closeButton,"A   Back",pale,mouse,false);
    convergence(a);
    comparison(a);
    iterations(a,mouse);
    label(mono,"LEFT / RIGHT   Step size      TAB   Solver      UP / DOWN   Page      HOME / END   First / last",38,688,16,muted);
}

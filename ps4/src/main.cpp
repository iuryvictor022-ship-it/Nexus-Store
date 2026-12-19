#include <SDL2/SDL.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include <sys/stat.h>
static bool pinScreen=false,adminMode=false,setupPin=false;
static char pinEntry[5]={0,0,0,0,0}; static int pinLen=0,pinDigit=0;
static uint32_t savedPinHash=0; static SDL_GameController* controller=0;
static const char* pinPath="/data/Nexus-Store/admin.dat";
static uint32_t pinHash(const char*p){uint32_t h=2166136261u^0x4E585553u;for(;*p;p++){h^=(uint8_t)*p;h*=16777619u;}return h;}
static void loadPin(){FILE*f=fopen(pinPath,"rb");if(f){fread(&savedPinHash,sizeof(savedPinHash),1,f);fclose(f);setupPin=savedPinHash==0;}else setupPin=true;}
static bool savePin(){mkdir("/data/Nexus-Store",0777);FILE*f=fopen(pinPath,"wb");if(!f)return false;uint32_t h=pinHash(pinEntry);bool ok=fwrite(&h,sizeof(h),1,f)==1;fclose(f);if(ok)savedPinHash=h;return ok;}
static void beginPin(bool setup){pinScreen=true;setupPin=setup;pinLen=0;pinEntry[0]=0;pinDigit=0;}
static void pinAdd(){if(pinLen<4){pinEntry[pinLen++]=(char)('0'+pinDigit);pinEntry[pinLen]=0;}}
static void pinBackspace(){if(pinLen>0)pinEntry[--pinLen]=0;}
static void pinConfirm(){if(pinLen!=4)return;if(setupPin){if(savePin()){pinScreen=false;adminMode=true;}else{pinLen=0;pinEntry[0]=0;}}else if(pinHash(pinEntry)==savedPinHash){pinScreen=false;adminMode=true;}else{pinLen=0;pinEntry[0]=0;}}


static const int W=1920,H=1080;
static SDL_Window* win=0; static SDL_Renderer* ren=0; static SDL_Joystick* joy=0;
static int selected=0,tab=0; static bool details=false,running=true;
static bool favorite[6]={false,false,false,false,false,false};
struct Glyph{char c;uint8_t r[7];};
static const Glyph font[]={
{'A',{14,17,17,31,17,17,17}},{'B',{30,17,17,30,17,17,30}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},{'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},{'J',{7,2,2,2,18,18,12}},{'K',{17,18,20,24,20,18,17}},{'L',{16,16,16,16,16,16,31}},{'M',{17,27,21,21,17,17,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},{'P',{30,17,17,30,16,16,16}},{'Q',{14,17,17,17,21,18,13}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},{'U',{17,17,17,17,17,17,14}},{'V',{17,17,17,17,17,10,4}},{'W',{17,17,17,21,21,21,10}},{'X',{17,17,10,4,10,17,17}},{'Y',{17,17,10,4,4,4,4}},{'Z',{31,1,2,4,8,16,31}},
{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},{'2',{14,17,1,2,4,8,31}},{'3',{30,1,1,14,1,1,30}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,16,30,1,1,30}},{'6',{14,16,16,30,17,17,14}},{'7',{31,1,2,4,8,8,8}},{'8',{14,17,17,14,17,17,14}},{'9',{14,17,17,15,1,1,14}},
{'-',{0,0,0,31,0,0,0}},{'.',{0,0,0,0,0,12,12}},{':',{0,12,12,0,12,12,0}},{'/',{1,2,2,4,8,8,16}},{'!',{4,4,4,4,4,0,4}},{'?',{14,17,1,2,4,0,4}},{'+',{0,4,4,31,4,4,0}},{' ',{0,0,0,0,0,0,0}}
};
static const uint8_t* glyph(char c){c=(char)std::toupper((unsigned char)c);for(unsigned i=0;i<sizeof(font)/sizeof(font[0]);i++)if(font[i].c==c)return font[i].r;return font[sizeof(font)/sizeof(font[0])-1].r;}
static void color(int r,int g,int b,int a=255){SDL_SetRenderDrawColor(ren,r,g,b,a);}
static void rect(int x,int y,int w,int h,int r,int g,int b){color(r,g,b);SDL_Rect q={x,y,w,h};SDL_RenderFillRect(ren,&q);}
static void line(int x1,int y1,int x2,int y2,int r,int g,int b){color(r,g,b);SDL_RenderDrawLine(ren,x1,y1,x2,y2);}
static void outline(int x,int y,int w,int h,int r,int g,int b){color(r,g,b);SDL_Rect q={x,y,w,h};SDL_RenderDrawRect(ren,&q);}
static void text(const char*s,int x,int y,int scale,int r,int g,int b){color(r,g,b);for(;*s;s++,x+=6*scale){const uint8_t* rows=glyph(*s);for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(rows[yy]&(1<<(4-xx))){SDL_Rect p={x+xx*scale,y+yy*scale,scale,scale};SDL_RenderFillRect(ren,&p);}}}
static void pill(int x,int y,int w,int h,int r,int g,int b){rect(x+10,y,w-20,h,r,g,b);color(r,g,b);for(int yy=0;yy<h;yy++){SDL_Rect a={x+yy/2,y+yy,1,1};SDL_RenderDrawPoint(ren,a.x,a.y);SDL_Rect z={x+w-1-yy/2,y+yy,1,1};SDL_RenderDrawPoint(ren,z.x,z.y);}}
static const char* names[6]={"NEXUS HOME LAB","PIXEL FRONTIER","GREEN CIRCUIT","OPEN ARCADE","ORBITAL TOOLS","INDIE SPARK"};
static const char* tags[6]={"HOMEBREW","OPEN SOURCE","INDIE","CLASSIC","TOOLS","COMMUNITY"};
static const char* desc[6]={"EXPERIMENTS AND COMMUNITY PROJECTS","OPEN SOURCE GAME PROJECT","INDEPENDENT FREE EXPERIENCE","RETRO-STYLE COMMUNITY PROJECT","UTILITIES AND DEVELOPER TOOLS","SMALL CREATIVE GAME PROJECT"};
static void cover(int i,int x,int y,int w,int h){
 int rr[]={14,15,35,29,10,32},gg[]={55,35,22,42,48,24},bb[]={39,69,63,82,73,65};
 rect(x,y,w,h,rr[i],gg[i],bb[i]);
 for(int k=0;k<7;k++)line(x+18+k*38,y+h-15,x+w-15,y+22+k*15,rr[i]+8,gg[i]+17,bb[i]+15);
 color(62,244,143,210);SDL_Rect stripe={x+18,y+18,w-36,3};SDL_RenderFillRect(ren,&stripe);
 if(i%3==0){for(int k=0;k<5;k++){outline(x+70+k*35,y+45+k*12,90,90,35,135,83);}}
 else if(i%3==1){for(int k=0;k<4;k++){color(65,245,145);SDL_Rect q={x+75+k*45,y+55+k*12,22,120-k*18};SDL_RenderFillRect(ren,&q);}}
 else{color(68,239,145);for(int k=0;k<5;k++){SDL_Rect q={x+85+k*38,y+80+(k%2)*32,20,20};SDL_RenderFillRect(ren,&q);} }
 text("N",x+w/2-28,y+h/2-42,12,240,255,245);
}
static void card(int i,int x,int y){
 bool active=selected==i;rect(x,y,390,320,13,19,17);cover(i,x+10,y+10,370,190);
 text(tags[i],x+25,y+28,2,198,255,218);
 text(names[i],x+24,y+220,2,244,249,246);
 text(favorite[i]?"FAVORITE":"VIEW DETAILS",x+24,y+274,2,active?76:128,active?255:156,active?155:139);
 if(active){outline(x,y,390,320,67,255,145);rect(x+18,y+312,354,4,67,255,145);}
}
static void draw(){
 color(6,10,9);SDL_RenderClear(ren);
 rect(0,0,W,5,55,235,130);rect(0,5,330,H-5,9,15,13);
 // Brand mark: geometric interlocking N, not a stock monogram.
 line(54,75,54,30,72,255,153);line(54,30,94,75,72,255,153);line(94,75,94,30,72,255,153);
 text("NEXUS",120,36,4,245,250,247);text("STORE",120,70,2,76,240,145);
 text("GAMING DISCOVERY",40,132,1,128,155,140);
 const char* nav[]={"HOME","DISCOVER","FAVORITES"};
 for(int i=0;i<3;i++){int yy=210+i*76;if(tab==i){pill(25,yy-12,275,48,18,58,37);rect(25,yy-12,4,48,70,245,140);}text(nav[i],55,yy,2,tab==i?91:151,tab==i?255:169,tab==i?163:158);}
 text("YOUR LIBRARY",40,500,1,105,129,116);text("PS4 HOMEBREW",40,530,2,213,228,218);
 text("VERSION 1.1",40,980,1,105,129,116);
 text("NEXUS / STORE",370,42,2,142,164,151);
 text("DISCOVER SOMETHING NEW",370,112,2,83,243,145);
 text("YOUR NEXT FAVORITE PROJECT STARTS HERE",370,157,4,245,248,245);
 text("A CURATED SPACE FOR HOMEBREW, OPEN SOURCE AND AUTHORIZED CONTENT",370,205,1,151,171,159);
 // Hero feature panel
 rect(370,260,1470,220,12,25,19);outline(370,260,1470,220,31,75,51);
 rect(370,260,7,220,68,245,139);
 cover(0,1425,275,390,190);
 text("FEATURED COLLECTION",415,300,2,76,245,145);
 text("THE COMMUNITY EDITION",415,350,4,247,250,246);
 text("EXPLORE PROJECTS MADE FOR PLAYERS",415,397,2,165,184,172);
 pill(415,430,230,34,45,112,72);text("EXPLORE CATALOG",435,440,1,235,255,242);
 text(tab==2?"YOUR FAVORITES":"TRENDING PROJECTS",370,535,2,232,241,235);
 text("01 / 06",1720,535,1,112,142,126);
 int first=tab==2?0:0;for(int i=0;i<4;i++){int idx=(first+i)%6;if(tab==2&&!favorite[idx])continue;card(idx,370+i*370,575);}
 rect(370,930,1470,1,35,60,44);
 text("D-PAD / ANALOG: NAVIGATE",370,960,1,133,155,142);
 text("X: SELECT",720,960,1,76,245,145);text("O: BACK",900,960,1,133,155,142);
 text("CATALOG ITEMS ARE PLACEHOLDERS UNTIL OFFICIAL SOURCES ARE VERIFIED",370,1010,1,96,119,106);
 if(details){rect(0,0,W,H,3,7,5);rect(420,205,1080,670,13,25,19);outline(420,205,1080,670,69,245,143);cover(selected,465,250,390,500);text(tags[selected],900,270,2,76,245,145);text(names[selected],900,325,4,246,250,247);text(desc[selected],900,390,1,174,192,181);text("SOURCE: PENDING OFFICIAL VERIFICATION",900,455,1,132,156,142);text(favorite[selected]?"SAVED TO FAVORITES":"NOT IN FAVORITES",900,530,2,76,245,145);text("X: TOGGLE FAVORITE",900,700,2,245,250,247);text("O: CLOSE",900,755,2,163,181,169);}

 if(pinScreen||adminMode){rect(0,0,W,H,3,7,5);rect(470,245,980,590,13,25,19);outline(470,245,980,590,69,245,143);text("NEXUS SECURITY",540,300,3,76,245,145);if(pinScreen){text(setupPin?"CREATE ADMIN PIN":"ENTER ADMIN PIN",540,375,3,245,250,247);text("4 DIGITS",540,430,2,155,180,164);for(int i=0;i<4;i++){rect(550+i*115,500,72,72,i<pinLen?55:24,i<pinLen?190:42,i<pinLen?110:33);text(i<pinLen?"*":"-",573+i*115,522,3,245,255,247);}char d[2]={(char)('0'+pinDigit),0};text("SELECT DIGIT",550,625,1,150,176,160);text(d,750,610,3,76,245,145);text("DPAD: CHANGE DIGIT   X: ADD",550,690,1,190,208,197);text("O: DELETE   START/ENTER: CONFIRM",550,730,1,190,208,197);text("ESC: CANCEL",550,785,1,125,151,137);}else{text("ADMIN MODE UNLOCKED",540,390,3,245,250,247);text("LOCAL ADMIN ACCESS",540,460,2,76,245,145);text("PIN IS STORED ON THIS CONSOLE",540,520,1,165,190,176);text("O / ESC: EXIT ADMIN MODE",540,700,2,190,208,197);}}

 SDL_RenderPresent(ren);
}
static void move(int d){selected=(selected+d+6)%6;}
static void activate(){if(details)favorite[selected]=!favorite[selected];else details=true;}
static void back(){if(details)details=false;else if(tab)tab=0;else running=false;}
static void input(SDL_Event&e){
 if(e.type==SDL_QUIT)running=false;

 if(e.type==SDL_KEYDOWN&&!e.key.repeat){SDL_Keycode k=e.key.keysym.sym;if(pinScreen){if(k>=SDLK_0&&k<=SDLK_9){pinDigit=(int)(k-SDLK_0);pinAdd();}else if(k==SDLK_BACKSPACE)pinBackspace();else if(k==SDLK_RETURN)pinConfirm();else if(k==SDLK_ESCAPE)pinScreen=false;else if(k==SDLK_UP)pinDigit=(pinDigit+1)%10;else if(k==SDLK_DOWN)pinDigit=(pinDigit+9)%10;return;}if(adminMode){if(k==SDLK_ESCAPE||k==SDLK_BACKSPACE)adminMode=false;return;}if(k==SDLK_F2){beginPin(false);return;}}

 if(e.type==SDL_KEYDOWN&&!e.key.repeat)switch(e.key.keysym.sym){case SDLK_RIGHT:case SDLK_d:move(1);break;case SDLK_LEFT:case SDLK_a:move(-1);break;case SDLK_UP:tab=(tab+2)%3;break;case SDLK_DOWN:tab=(tab+1)%3;break;case SDLK_RETURN:case SDLK_SPACE:activate();break;case SDLK_ESCAPE:case SDLK_BACKSPACE:back();break;}
 if(e.type==SDL_JOYHATMOTION){if(e.jhat.value&SDL_HAT_RIGHT)move(1);if(e.jhat.value&SDL_HAT_LEFT)move(-1);if(e.jhat.value&SDL_HAT_UP)tab=(tab+2)%3;if(e.jhat.value&SDL_HAT_DOWN)tab=(tab+1)%3;}
 if(e.type==SDL_JOYBUTTONDOWN){if(pinScreen){if(e.jbutton.button==0)pinAdd();if(e.jbutton.button==1)pinBackspace();if(e.jbutton.button==6)pinConfirm();if(e.jbutton.button==11)pinDigit=(pinDigit+1)%10;if(e.jbutton.button==12)pinDigit=(pinDigit+9)%10;return;}if(adminMode){if(e.jbutton.button==1)adminMode=false;return;}if(e.jbutton.button==0)activate();if(e.jbutton.button==1)back();if(e.jbutton.button==14)move(1);if(e.jbutton.button==13)move(-1);}
 if(e.type==SDL_CONTROLLERBUTTONDOWN){if(pinScreen){if(e.cbutton.button==SDL_CONTROLLER_BUTTON_A)pinAdd();if(e.cbutton.button==SDL_CONTROLLER_BUTTON_B)pinBackspace();if(e.cbutton.button==SDL_CONTROLLER_BUTTON_START)pinConfirm();if(e.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_UP)pinDigit=(pinDigit+1)%10;if(e.cbutton.button==SDL_CONTROLLER_BUTTON_DPAD_DOWN)pinDigit=(pinDigit+9)%10;return;}if(adminMode){if(e.cbutton.button==SDL_CONTROLLER_BUTTON_B)adminMode=false;return;}if(e.cbutton.button==SDL_CONTROLLER_BUTTON_LEFTSTICK||e.cbutton.button==SDL_CONTROLLER_BUTTON_RIGHTSTICK){beginPin(false);return;}if(e.cbutton.button==SDL_CONTROLLER_BUTTON_A)activate();if(e.cbutton.button==SDL_CONTROLLER_BUTTON_B)back();}
}
int main(int argc,char**argv){(void)argc;(void)argv;if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_GAMECONTROLLER)!=0)return 1;loadPin();if(setupPin)beginPin(true);win=SDL_CreateWindow("Nexus-Store",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,0);if(!win){SDL_Quit();return 2;}SDL_Surface*s=SDL_GetWindowSurface(win);ren=SDL_CreateSoftwareRenderer(s);if(!ren){SDL_DestroyWindow(win);SDL_Quit();return 3;}if(SDL_NumJoysticks()>0){if(SDL_IsGameController(0))controller=SDL_GameControllerOpen(0);else joy=SDL_JoystickOpen(0);}while(running){SDL_Event e;while(SDL_PollEvent(&e))input(e);draw();SDL_UpdateWindowSurface(win);SDL_Delay(16);}if(controller)SDL_GameControllerClose(controller);if(joy)SDL_JoystickClose(joy);SDL_DestroyRenderer(ren);SDL_DestroyWindow(win);SDL_Quit();return 0;}

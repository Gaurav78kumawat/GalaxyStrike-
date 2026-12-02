#include "raylib.h"
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define SCREEN_W 1000
#define SCREEN_H 700
#define MAX_BULLETS 120
#define MAX_ENEMIES 24
#define MAX_PARTICLES 300
#define MAX_STARS 150
#define MAX_POWERUPS 12
typedef enum { SCREEN_MENU, SCREEN_PLAY, SCREEN_PAUSE, SCREEN_GAMEOVER } ScreenState;
typedef enum { POWER_SHIELD, POWER_RAPID, POWER_HEALTH } PowerType;
typedef struct { Vector2 pos, vel; float life, maxLife, radius; Color color; } Particle;
typedef struct { Vector2 pos, vel; bool active; float radius; } Bullet;
typedef struct { Vector2 pos, vel; bool active; int hp, maxHp, type; float shootTimer, radius; } Enemy;
typedef struct { Vector2 pos, vel; bool active; PowerType type; float radius; } PowerUp;
typedef struct { Vector2 pos; float speed, size, alpha; } Star;
static ScreenState screen = SCREEN_MENU;
static Vector2 player;
static float playerSpeed = 430.0f;
static int score = 0, highScore = 0, lives = 3;
static float playerHealth = 100.0f;
static float shootCooldown = 0, enemySpawnTimer = 0, difficultyTimer = 0;
static float rapidTimer = 0, shieldTimer = 0, damageFlash = 0;
static bool bossActive = false;
static float bossHp = 0, bossMaxHp = 0, bossX = 500, bossY = 115, bossDir = 1, bossShootTimer = 0;
static Bullet bullets[MAX_BULLETS], enemyBullets[MAX_BULLETS];
static Enemy enemies[MAX_ENEMIES];
static Particle particles[MAX_PARTICLES];
static PowerUp powerups[MAX_POWERUPS];
static Star stars[MAX_STARS];
static int selectedShip = 0;
static const Color shipColors[] = { {80,220,255,255}, {210,115,255,255}, {255,190,80,255} };
static const char *shipNames[] = { "NOVA", "PHANTOM", "SOLAR" };
static float RandF(float min,float max){return min+((float)GetRandomValue(0,10000)/10000.0f)*(max-min);}
static float ClampFloat(float v,float lo,float hi){if(v<lo)return lo;if(v>hi)return hi;return v;}
static void DrawCentered(const char *t,int y,int s,Color c){DrawText(t,SCREEN_W/2-MeasureText(t,s)/2,y,s,c);}
static void SpawnParticle(Vector2 p,Color c,int count){
 for(int n=0;n<count;n++)for(int i=0;i<MAX_PARTICLES;i++)if(particles[i].life<=0){
 float a=RandF(0,2*PI),s=RandF(45,260);
 particles[i]=(Particle){p,{cosf(a)*s,sinf(a)*s},RandF(.25f,.75f),.75f,RandF(1.5f,4.5f),c};break;}
}
static void ResetGame(void){
 score=0;lives=3;playerHealth=100;player=(Vector2){SCREEN_W/2,SCREEN_H-90};
 shootCooldown=enemySpawnTimer=difficultyTimer=rapidTimer=shieldTimer=damageFlash=0;
 bossActive=false;bossHp=0;
 for(int i=0;i<MAX_BULLETS;i++)bullets[i].active=enemyBullets[i].active=false;
 for(int i=0;i<MAX_ENEMIES;i++)enemies[i].active=false;
 for(int i=0;i<MAX_POWERUPS;i++)powerups[i].active=false;
 for(int i=0;i<MAX_PARTICLES;i++)particles[i].life=0;
}
static void FireBullet(Bullet *a,Vector2 p,Vector2 v,float r){for(int i=0;i<MAX_BULLETS;i++)if(!a[i].active){a[i]=(Bullet){p,v,true,r};return;}}
static void SpawnEnemy(void){
 for(int i=0;i<MAX_ENEMIES;i++)if(!enemies[i].active){
 int t=GetRandomValue(0,2),hp=t==2?3:(t==1?2:1);
 enemies[i]=(Enemy){{RandF(45,SCREEN_W-45),-35},{RandF(-55,55),RandF(95,160)+(difficultyTimer*2)},true,hp,hp,t,RandF(1,2.8f),t==2?25:(t==1?21:17)};return;}
}
static void SpawnPower(Vector2 p){for(int i=0;i<MAX_POWERUPS;i++)if(!powerups[i].active){powerups[i]=(PowerUp){p,{0,115},true,GetRandomValue(0,2),13};return;}}
static void DamagePlayer(void){
 if(shieldTimer>0)return;playerHealth-=22;damageFlash=.18f;SpawnParticle(player,ORANGE,12);
 if(playerHealth<=0){lives--;if(lives>0){playerHealth=100;player=(Vector2){SCREEN_W/2,SCREEN_H-90};shieldTimer=2;}
 else{if(score>highScore)highScore=score;screen=SCREEN_GAMEOVER;}}
}
static void DrawShip(Vector2 p,float z,Color c){
 Vector2 nose={p.x,p.y-27*z},left={p.x-21*z,p.y+20*z},right={p.x+21*z,p.y+20*z};
 Vector2 il={p.x-8*z,p.y+12*z},ir={p.x+8*z,p.y+12*z};
 DrawTriangle(nose,left,right,(Color){c.r,c.g,c.b,220});DrawTriangle((Vector2){p.x,p.y-9*z},il,ir,WHITE);
 DrawTriangle((Vector2){p.x-10*z,p.y+15*z},(Vector2){p.x-19*z,p.y+29*z},(Vector2){p.x-3*z,p.y+24*z},(Color){80,150,255,180});
 DrawTriangle((Vector2){p.x+10*z,p.y+15*z},(Vector2){p.x+19*z,p.y+29*z},(Vector2){p.x+3*z,p.y+24*z},(Color){80,150,255,180});
 DrawCircle(p.x,p.y+27*z,3.5f*z,SKYBLUE);
}
static void DrawBackground(float dt){
 DrawRectangleGradientV(0,0,SCREEN_W,SCREEN_H,(Color){5,8,28,255},(Color){16,8,42,255});
 Vector2 glowCenter1 = {180.0f, 180.0f};
 Vector2 glowCenter2 = {820.0f, 470.0f};
 DrawCircleGradient(glowCenter1, 250.0f, (Color){35,35,105,65}, (Color){5,8,28,0});
 DrawCircleGradient(glowCenter2, 300.0f, (Color){75,20,100,45}, (Color){5,8,28,0});
 for(int i=0;i<MAX_STARS;i++){stars[i].pos.y+=stars[i].speed*dt;if(stars[i].pos.y>SCREEN_H){stars[i].pos.y=0;stars[i].pos.x=RandF(0,SCREEN_W);}DrawCircleV(stars[i].pos,stars[i].size,(Color){180,210,255,(unsigned char)(stars[i].alpha*255)});}
}
static void UpdateParticles(float dt){
 for(int i=0;i<MAX_PARTICLES;i++)if(particles[i].life>0){particles[i].life-=dt;particles[i].pos.x+=particles[i].vel.x*dt;particles[i].pos.y+=particles[i].vel.y*dt;particles[i].vel.x*=.985f;particles[i].vel.y*=.985f;float a=particles[i].life/particles[i].maxLife;DrawCircleV(particles[i].pos,particles[i].radius*a,(Color){particles[i].color.r,particles[i].color.g,particles[i].color.b,(unsigned char)(a*220)});}
}
static void DrawHUD(void){
 DrawRectangle(18,16,SCREEN_W-36,52,(Color){8,14,38,210});DrawRectangleLines(18,16,SCREEN_W-36,52,(Color){70,130,210,100});
 DrawText(TextFormat("SCORE  %06d",score),35,31,20,RAYWHITE);DrawText(TextFormat("LIVES  %d",lives),SCREEN_W-180,31,20,RAYWHITE);
 DrawText("HULL",350,25,12,LIGHTGRAY);DrawRectangle(350,43,150,10,(Color){45,55,80,255});DrawRectangle(350,43,(int)(150*(playerHealth/100.0f)),10,(Color){60,225,170,255});
 if(shieldTimer>0)DrawText(TextFormat("SHIELD %.1f",shieldTimer),530,31,16,SKYBLUE);else if(rapidTimer>0)DrawText(TextFormat("RAPID %.1f",rapidTimer),530,31,16,GOLD);
}
static void UpdateGame(float dt){
 difficultyTimer+=dt;if(damageFlash>0)damageFlash-=dt;if(rapidTimer>0)rapidTimer-=dt;if(shieldTimer>0)shieldTimer-=dt;
 if(IsKeyDown(KEY_A)||IsKeyDown(KEY_LEFT))player.x-=playerSpeed*dt;if(IsKeyDown(KEY_D)||IsKeyDown(KEY_RIGHT))player.x+=playerSpeed*dt;
 if(IsKeyDown(KEY_W)||IsKeyDown(KEY_UP))player.y-=playerSpeed*dt;if(IsKeyDown(KEY_S)||IsKeyDown(KEY_DOWN))player.y+=playerSpeed*dt;
 player.x=ClampFloat(player.x,28,SCREEN_W-28);player.y=ClampFloat(player.y,100,SCREEN_H-35);
 shootCooldown-=dt;if(IsKeyDown(KEY_SPACE)&&shootCooldown<=0){FireBullet(bullets,(Vector2){player.x,player.y-24},(Vector2){0,-650},5);
 if(rapidTimer>0){FireBullet(bullets,(Vector2){player.x-15,player.y-12},(Vector2){-45,-620},4);FireBullet(bullets,(Vector2){player.x+15,player.y-12},(Vector2){45,-620},4);}shootCooldown=rapidTimer>0?.12f:.25f;}
 if(!bossActive){enemySpawnTimer-=dt;if(enemySpawnTimer<=0){SpawnEnemy();enemySpawnTimer=fmaxf(.32f,1.05f-difficultyTimer*.008f);}
 if(score>=120&&score%120<4){bossActive=true;bossMaxHp=180+score*.35f;bossHp=bossMaxHp;bossX=SCREEN_W/2;bossY=125;bossShootTimer=1;}}
 else{bossX+=bossDir*115*dt;if(bossX<120||bossX>SCREEN_W-120)bossDir*=-1;bossShootTimer-=dt;if(bossShootTimer<=0){FireBullet(enemyBullets,(Vector2){bossX,bossY+35},(Vector2){0,250},8);FireBullet(enemyBullets,(Vector2){bossX-48,bossY+25},(Vector2){-90,225},7);FireBullet(enemyBullets,(Vector2){bossX+48,bossY+25},(Vector2){90,225},7);bossShootTimer=.9f;}}
 for(int i=0;i<MAX_BULLETS;i++){
 if(bullets[i].active){bullets[i].pos.x+=bullets[i].vel.x*dt;bullets[i].pos.y+=bullets[i].vel.y*dt;if(bullets[i].pos.y<-20)bullets[i].active=false;}
 if(enemyBullets[i].active){enemyBullets[i].pos.x+=enemyBullets[i].vel.x*dt;enemyBullets[i].pos.y+=enemyBullets[i].vel.y*dt;if(enemyBullets[i].pos.y>SCREEN_H+20)enemyBullets[i].active=false;if(CheckCollisionCircles(enemyBullets[i].pos,enemyBullets[i].radius,player,17)){enemyBullets[i].active=false;DamagePlayer();}}}
 for(int i=0;i<MAX_ENEMIES;i++)if(enemies[i].active){Enemy *e=&enemies[i];e->pos.x+=e->vel.x*dt;e->pos.y+=e->vel.y*dt;if(e->pos.x<25||e->pos.x>SCREEN_W-25)e->vel.x*=-1;e->shootTimer-=dt;
 if(e->shootTimer<=0&&e->pos.y>20){Vector2 v={(player.x-e->pos.x)*.30f,230};FireBullet(enemyBullets,(Vector2){e->pos.x,e->pos.y+18},v,5);e->shootTimer=RandF(2,3.7f);}
 if(e->pos.y>SCREEN_H+30){e->active=false;continue;}if(CheckCollisionCircles(e->pos,e->radius,player,17)){e->active=false;DamagePlayer();}
 for(int b=0;b<MAX_BULLETS;b++)if(bullets[b].active&&e->active&&CheckCollisionCircles(e->pos,e->radius,bullets[b].pos,bullets[b].radius)){bullets[b].active=false;e->hp--;if(e->hp<=0){e->active=false;score+=e->type==2?30:(e->type==1?20:10);SpawnParticle(e->pos,e->type==2?PURPLE:ORANGE,22);if(GetRandomValue(0,100)<13)SpawnPower(e->pos);}}}
 if(bossActive){for(int b=0;b<MAX_BULLETS;b++)if(bullets[b].active&&CheckCollisionCircleRec(bullets[b].pos,bullets[b].radius,(Rectangle){bossX-75,bossY-35,150,70})){bullets[b].active=false;bossHp-=4;}
 if(bossHp<=0){bossActive=false;score+=250;SpawnParticle((Vector2){bossX,bossY},VIOLET,100);}if(CheckCollisionCircleRec(player,17,(Rectangle){bossX-75,bossY-35,150,70}))DamagePlayer();}
 for(int i=0;i<MAX_POWERUPS;i++)if(powerups[i].active){powerups[i].pos.y+=powerups[i].vel.y*dt;if(powerups[i].pos.y>SCREEN_H+20)powerups[i].active=false;if(CheckCollisionCircles(powerups[i].pos,powerups[i].radius,player,19)){if(powerups[i].type==POWER_SHIELD)shieldTimer=7;else if(powerups[i].type==POWER_RAPID)rapidTimer=8;else playerHealth=fminf(100,playerHealth+35);powerups[i].active=false;}}
}
static void DrawGame(void){
 for(int i=0;i<MAX_BULLETS;i++){if(bullets[i].active){DrawCircleV(bullets[i].pos,8,(Color){70,210,255,45});DrawRectangle((int)bullets[i].pos.x-2,(int)bullets[i].pos.y-11,4,20,SKYBLUE);}if(enemyBullets[i].active){DrawCircleV(enemyBullets[i].pos,enemyBullets[i].radius+4,(Color){255,70,120,50});DrawCircleV(enemyBullets[i].pos,enemyBullets[i].radius,(Color){255,80,130,255});}}
 for(int i=0;i<MAX_ENEMIES;i++)if(enemies[i].active){Color c=enemies[i].type==2?PURPLE:(enemies[i].type==1?ORANGE:RED);DrawTriangle((Vector2){enemies[i].pos.x,enemies[i].pos.y+23},(Vector2){enemies[i].pos.x-23,enemies[i].pos.y-15},(Vector2){enemies[i].pos.x+23,enemies[i].pos.y-15},c);DrawCircleV(enemies[i].pos,7,(Color){255,220,230,230});}
 for(int i=0;i<MAX_POWERUPS;i++)if(powerups[i].active){Color c=powerups[i].type==POWER_SHIELD?SKYBLUE:(powerups[i].type==POWER_RAPID?GOLD:LIME);DrawCircleV(powerups[i].pos,16,(Color){c.r,c.g,c.b,45});DrawCircleLines((int)powerups[i].pos.x,(int)powerups[i].pos.y,12,c);DrawText(powerups[i].type==POWER_SHIELD?"S":(powerups[i].type==POWER_RAPID?"R":"+"),(int)powerups[i].pos.x-5,(int)powerups[i].pos.y-9,18,c);}
 if(bossActive){DrawRectangleRounded((Rectangle){bossX-78,bossY-34,156,68},.25f,8,(Color){105,40,155,255});DrawRectangleRounded((Rectangle){bossX-46,bossY-18,92,36},.3f,8,(Color){220,90,255,255});DrawCircle(bossX,bossY,10,WHITE);DrawText("OVERLORD",bossX-45,bossY-55,15,WHITE);DrawRectangle(350,83,300,9,(Color){45,35,70,255});DrawRectangle(350,83,(int)(300*(bossHp/bossMaxHp)),9,VIOLET);}
 DrawShip(player,1,shipColors[selectedShip]);if(shieldTimer>0)DrawCircleLines((int)player.x,(int)player.y,31,Fade(SKYBLUE,.85f));if(damageFlash>0)DrawCircleLines((int)player.x,(int)player.y,27,ORANGE);
}
int main(void){
 SetConfigFlags(FLAG_VSYNC_HINT|FLAG_MSAA_4X_HINT);InitWindow(SCREEN_W,SCREEN_H,"GALAXY STRIKE | C + Raylib");SetTargetFPS(60);SetRandomSeed((unsigned int)time(NULL));
 for(int i=0;i<MAX_STARS;i++)stars[i]=(Star){{RandF(0,SCREEN_W),RandF(0,SCREEN_H)},RandF(18,105),RandF(1,2.5f),RandF(.25f,.9f)};ResetGame();
 while(!WindowShouldClose()){float dt=GetFrameTime();if(dt>.033f)dt=.033f;
 if(screen==SCREEN_MENU){if(IsKeyPressed(KEY_LEFT)||IsKeyPressed(KEY_RIGHT))selectedShip=(selectedShip+1)%3;if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)){ResetGame();screen=SCREEN_PLAY;}}
 else if(screen==SCREEN_PLAY){if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_P))screen=SCREEN_PAUSE;else UpdateGame(dt);}
 else if(screen==SCREEN_PAUSE){if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_P))screen=SCREEN_PLAY;if(IsKeyPressed(KEY_ENTER)){ResetGame();screen=SCREEN_PLAY;}}
 else{if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE)){ResetGame();screen=SCREEN_PLAY;}if(IsKeyPressed(KEY_ESCAPE))screen=SCREEN_MENU;}
 BeginDrawing();DrawBackground(dt);
 if(screen==SCREEN_MENU){DrawCentered("GALAXY STRIKE",145,58,(Color){105,220,255,255});DrawCentered("DEFEND THE LAST FRONTIER",215,18,LIGHTGRAY);DrawShip((Vector2){SCREEN_W/2,360},1.65f,shipColors[selectedShip]);DrawCentered(TextFormat("SHIP: %s   <  /  >",shipNames[selectedShip]),440,20,shipColors[selectedShip]);DrawCentered("PRESS ENTER TO START",525,23,WHITE);DrawCentered("ARROW KEYS / WASD  MOVE     SPACE  FIRE     P  PAUSE",580,15,GRAY);DrawCentered(TextFormat("BEST SCORE  %06d",highScore),625,17,GOLD);}
 else if(screen==SCREEN_PLAY){DrawGame();DrawHUD();}
 else if(screen==SCREEN_PAUSE){DrawGame();DrawHUD();DrawRectangle(0,0,SCREEN_W,SCREEN_H,(Color){2,4,18,190});DrawCentered("PAUSED",260,48,SKYBLUE);DrawCentered("P / ESC  RESUME",340,20,WHITE);DrawCentered("ENTER  RESTART",380,18,LIGHTGRAY);}
 else{DrawCentered("SHIP DESTROYED",240,48,RED);DrawCentered(TextFormat("FINAL SCORE  %d",score),320,27,WHITE);DrawCentered(TextFormat("BEST SCORE   %d",highScore),365,20,GOLD);DrawCentered("ENTER  PLAY AGAIN",450,21,SKYBLUE);DrawCentered("ESC  MAIN MENU",490,18,LIGHTGRAY);}
 if(screen==SCREEN_PLAY||screen==SCREEN_PAUSE)UpdateParticles(dt);else UpdateParticles(dt*.35f);DrawText("GALAXY STRIKE  //  RAYLIB",22,SCREEN_H-25,12,(Color){140,160,205,130});EndDrawing();}
 CloseWindow();return 0;
}
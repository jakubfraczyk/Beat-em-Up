/*  
    =======================================================================
                                Beat'em Up
    =======================================================================
    FILE: main1.cpp
    -----------------------------------------------------------------------
    AUTHOR: Jakub Frączyk
    Group: 2A
    -----------------------------------------------------------------------
    Gdansk University of Technology
    Faculty of Electronics, Telecommunications and Informatics
    Data Engineering 
    -----------------------------------------------------------------------
    CONTROLS:
        W - Move Up
        S - Move Down
        A - Move Left
        D - Move Right
        SPACE - Atttack

    COMPILATION:
    g++ -O2 -I./SDL2-2.0.10/include -L. -o main main1.cpp -lm -lSDL2 -lpthread -ldl -lrt

    =======================================================================
*/

// Includes

#define _USE_MATH_DEFINES
#include<math.h>
#include<stdio.h>
#include<string.h>
#include<stdlib.h>

extern "C" {
#include"./SDL2-2.0.10/include/SDL.h"
#include"./SDL2-2.0.10/include/SDL_main.h"
}

// ================================
//    CONFIGURATION & CONSTANTS
// ================================

// Window settings
#define SCREEN_WIDTH        1280
#define SCREEN_HEIGHT       720
#define STAGE_WIDTH         5000 
#define FLOOR_Y_MIN         500 
#define FLOOR_Y_MAX         680

// Game menu defines
#define STATE_MENU          0
#define STATE_GAME          1
#define STATE_GAMEOVER      2
#define STATE_SCORES        3 
#define STATE_NEXT_STAGE    4 
#define STATE_INFO          5 

// Player Stats
#define PLAYER_START_X      200.0
#define PLAYER_START_Y      600.0
#define PLAYER_WIDTH        40
#define PLAYER_HEIGHT       80
#define PLAYER_SPEED        400.0
#define PLAYER_HP_MAX       200
#define ATTACK_DURATION     0.3
#define ATTACK_COOLDOWN     0.6
#define IFRAME_DURATION     1.5
#define PLAYER_DMG          35

// Enemy Stats
#define MAX_ENEMIES         6
#define ENEMY_WALKER        0 
#define ENEMY_CHARGER       1 
#define ENEMY_WIDTH         40
#define ENEMY_HEIGHT        80
#define ENEMY_HP            100
#define ENEMY_DMG           10
#define WAKE_DISTANCE       600.0
#define KNOCKBACK_SPEED     200.0
#define STUN_TIME           0.5

// Score info
#define SCORE_HIT           10
#define SCORE_KILL          100
#define SCORE_BONUS         500
#define MAX_HIGHSCORES      5

// ==============================
//    DATA STRUCTURES 
// ==============================

typedef struct{
    double x, y, speed;
    int width, height;
    int direction, isMoving;
    int hp, maxHp;
    double attackTimer, cooldownTimer, hitTimer;      
    int score;
} Player;

typedef struct{
    double x, y;
    int width, height;
    int active, hp, maxHp;
    int type;           
    double hitTimer, stateTimer;  
    int state;          
} Enemy;

typedef struct{
    double x, y;
} Camera;

typedef struct{
    char name[20];
    int score;
} HighScore;

typedef struct{
    Player player;
    Camera camera;
    Enemy enemies[MAX_ENEMIES];
    double worldTime;
    int quit, state;
    int menuOption;      
    char inputText[20];  
    int inputLength;     
    int currentStage;   
    int scoreSaved;      
} Game;

void DrawString(SDL_Surface *screen, int x, int y, const char *text, SDL_Surface *charset){
    int px, py, c;
    SDL_Rect src, dest;
    src.w = 8; src.h = 8; dest.w = 8; dest.h = 8;
    while(*text) {
        c = *text & 255;
        px = (c % 16) * 8; py = (c / 16) * 8;
        src.x = px; src.y = py; dest.x = x; dest.y = y;
        SDL_BlitSurface(charset, &src, screen, &dest);
        x += 8; text++;
    };
};

void DrawPixel(SDL_Surface *surface, int x, int y, Uint32 color){
    if(x >= 0 && x < surface->w && y >= 0 && y < surface->h) {
        int bpp = surface->format->BytesPerPixel;
        Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;
        *(Uint32 *)p = color;
    }
};

void DrawLine(SDL_Surface *screen, int x, int y, int l, int dx, int dy, Uint32 color){
    for(int i = 0; i < l; i++) {
        DrawPixel(screen, x, y, color);
        x += dx; y += dy;
    };
};

void DrawRectangle(SDL_Surface *screen, int x, int y, int l, int k, Uint32 outlineColor, Uint32 fillColor){
    int i;
    DrawLine(screen, x, y, k, 0, 1, outlineColor);
    DrawLine(screen, x + l - 1, y, k, 0, 1, outlineColor);
    DrawLine(screen, x, y, l, 1, 0, outlineColor);
    DrawLine(screen, x, y + k - 1, l, 1, 0, outlineColor);
    for(i = y + 1; i < y + k - 1; i++)
        DrawLine(screen, x + 1, i, l - 2, 1, 0, fillColor);
};

// Classic check if box from the player hit box of enemy

int CheckCollision(double x1, double y1, int w1, int h1, double x2, double y2, int w2, int h2){
    if (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2) {
        return 1;
    }
    return 0;
}

// Enemy logic

void UpdateWalkerBehavior(Enemy *enemy, Player *player, double delta){
    double speed = 140.0; // Enemy walks 140 px for second
    if (enemy->x < player->x) {
        enemy->x += speed * delta;  // If enemy X is on the left side of player he needs to walk to the right side
    }   else {
        enemy->x -= speed * delta; // If inverse situation he walk to the left side
    }
    if (enemy->y < player->y){
         enemy->y += speed * delta; // Same with y position of player and enemy
    }   else {
        enemy->y -= speed * delta;
    }
}

void UpdateChargerBehavior(Enemy *enemy, Player *player, double delta){
    if (enemy->state == 0) { // Aiming
        if (enemy->y < player->y - 10) { // Check if enemy is higher 
            enemy->y += 180.0 * delta; // Goes to the player with speed 180 px for second 
        }
        else if (enemy->y > player->y + 10){ // Chekc if enemy is lower than player
            enemy->y -= 180.0 * delta;
        }  else{
            enemy->state = 1; // If enemy is close to the player he change his state
            enemy->stateTimer = 1.0; // 1 second
        } // Start charge
        if (fabs(enemy->x - player->x) > 300) { // If enemy is away more than 300 px he walks slowly into player 
             if (enemy->x < player->x) { // If player is on the left side enemy needs to add his x coordinate
            enemy->x += 100 * delta; // Only 100 px for 1 second
            }  else{
                enemy->x -= 100 * delta; // Otherwise he need to go to the left 
            }
        }
    } else if (enemy->state == 1) { // Change state to charging
        if (enemy->x < player->x){ // If one the left, he charges to the right
            enemy->x += 500.0 * delta; // He needs high speed to be faster than player (500 px for second)
         } else {
        enemy->x -= 500.0 * delta; // Same but he charge to the left 
         }
        if (enemy->stateTimer <= 0){ // If timer goes to the 0, enemy change his state to resting
        enemy->state = 2; // Resting state
        enemy->stateTimer = 1.5; // 1.5 second
    }
    } else if (enemy->state == 2) { // Charger needs to rest before his next attack
        if (enemy->stateTimer <= 0){ // If time goes down
            enemy->state = 0; // Repeat 
        } 
    }
}

void UpdateSingleEnemy(Enemy *enemy, Player *player, double delta){
    if (enemy->hitTimer > 0) {
        enemy->hitTimer -= delta; // Reduce timer of getting hit by player
    }
    if (enemy->stateTimer > 0) {
        enemy->stateTimer -= delta; // Reduce timer of every state of enemy
    }
    if (enemy->hitTimer > 0.2) { // Apply knockback on enemy
         if (enemy->x < player->x){ // Check side
            enemy->x -= KNOCKBACK_SPEED * delta; // Change enemy x by knockback speed
         } else{
            enemy->x += KNOCKBACK_SPEED * delta;
    }} else { // For last 0.2 second, enemy dont hit but he doesnt move than we update enemies behavior
        if (enemy->type == ENEMY_WALKER){
            UpdateWalkerBehavior(enemy, player, delta);
        } else if (enemy->type == ENEMY_CHARGER){
            UpdateChargerBehavior(enemy, player, delta);
        }
    }
}


void HandleEnemyAttack(Game *game, int enemyIndex){
    if (game->player.hitTimer > 0) return; // Player need to be immortal for a while because if isnt he will be isntantly killed

    // In next step we check colision, player x need to be deacrese by width/2 because x is the center of player
    // same with y but y is the foot of the player so we need to minus his height
    if (CheckCollision(game->player.x - game->player.width/2, game->player.y - game->player.height, 
                       game->player.width, game->player.height,
                       game->enemies[enemyIndex].x, game->enemies[enemyIndex].y - game->enemies[enemyIndex].height, 
                       game->enemies[enemyIndex].width, game->enemies[enemyIndex].height)) {
        
        // If player is not attacking, take damage
        if (game->player.attackTimer <= 0) {
            game->player.hp -= ENEMY_DMG; 
            game->player.hitTimer = IFRAME_DURATION; 
            if (game->player.hp < 0) {
                game->player.hp = 0;
            }
        }
    }
}

void HandlePlayerAttack(Game *game, int enemyIndex){
    if (game->player.attackTimer <= 0 || game->enemies[enemyIndex].hitTimer > 0){ // If player dont attack or enemy was attackem we leave function
        return;
    }
    // Same cheking colision like in function above 
    if (CheckCollision(game->player.x - game->player.width/2, game->player.y - game->player.height, 
                       game->player.width, game->player.height,
                       game->enemies[enemyIndex].x, game->enemies[enemyIndex].y - game->enemies[enemyIndex].height, 
                       game->enemies[enemyIndex].width, game->enemies[enemyIndex].height)) {
        game->enemies[enemyIndex].hp -= PLAYER_DMG; 
        game->enemies[enemyIndex].hitTimer = STUN_TIME;
        game->player.score += SCORE_HIT; 
        if (game->enemies[enemyIndex].type == ENEMY_CHARGER) { // If enemy is charger, we can stop his attack by hitting him
            game->enemies[enemyIndex].state = 2; // Interrupt charge
            game->enemies[enemyIndex].stateTimer = 1.0;
        }
        
        if (game->enemies[enemyIndex].hp <= 0) { // If enemy hp goes below 0, he will be deactivated
            game->enemies[enemyIndex].active = 0;
            game->player.score += SCORE_KILL; 
        }
    }
}

void UpdateEnemies(Game *game, double delta){
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!game->enemies[i].active) continue; // If not active we go to the next enemy
        
        // Only update if near player
        if (fabs(game->enemies[i].x - game->player.x) > WAKE_DISTANCE) continue; // If enemy is far away he sleeping
        // If active and close to player, enemy doing his things
        UpdateSingleEnemy(&game->enemies[i], &game->player, delta);
        HandleEnemyAttack(game, i);
        HandlePlayerAttack(game, i);
    }
}

// Timers
void UpdatePlayerTimers(Player *player, double delta){
    if (player->attackTimer > 0) {
        player->attackTimer -= delta;
    }
    if (player->cooldownTimer > 0){
        player->cooldownTimer -= delta;
    }
    if (player->hitTimer > 0){
        player->hitTimer -= delta;
    }
}


void HandlePlayerMovement(Player *player, double delta){
    const Uint8 *state = SDL_GetKeyboardState(NULL); // Get input 
    if (state[SDL_SCANCODE_LEFT] || state[SDL_SCANCODE_A]) player->x -= player->speed * delta;
    if (state[SDL_SCANCODE_RIGHT] || state[SDL_SCANCODE_D]) player->x += player->speed * delta;
    if (state[SDL_SCANCODE_UP] || state[SDL_SCANCODE_W]) player->y -= player->speed * delta;
    if (state[SDL_SCANCODE_DOWN] || state[SDL_SCANCODE_S]) player->y += player->speed * delta;
    // Attack input
    if (state[SDL_SCANCODE_SPACE] && player->cooldownTimer <= 0) { 
        player->attackTimer = ATTACK_DURATION;
        player->cooldownTimer = ATTACK_COOLDOWN;
    }
}

// Check if playuer is in the map 
void ConstrainPlayerPosition(Game *game){
    if (game->player.x < game->player.width/2){
        game->player.x = game->player.width/2;
    }
    if (game->player.x > STAGE_WIDTH - game->player.width/2) {
        game->state = STATE_NEXT_STAGE; 
    }
    if (game->player.y < FLOOR_Y_MIN){
        game->player.y = FLOOR_Y_MIN;
    }
    if (game->player.y > FLOOR_Y_MAX){
        game->player.y = FLOOR_Y_MAX;
    }
}

void UpdatePlayer(Game *game, double delta){
    if (game->player.hp <= 0) { // If player hp is below 0, he is dead 
        game->state = STATE_GAMEOVER;
        return;
    }
    // Update player mechanics
    UpdatePlayerTimers(&game->player, delta);
    HandlePlayerMovement(&game->player, delta);
    ConstrainPlayerPosition(game);
}

void UpdateCamera(Game *game){
    game->camera.x = game->player.x - SCREEN_WIDTH / 2; // If player x = 2000 we need to minus half of screen width to center player
    if (game->camera.x < 0){ // If camera want to left the map, camera is on 0 
        game->camera.x = 0;
    }
    if (game->camera.x > STAGE_WIDTH - SCREEN_WIDTH){ // Same but with the back of the lvl
        game->camera.x = STAGE_WIDTH - SCREEN_WIDTH;
    }
}

void InitEnemies(Game *game){
    for(int i=0; i<MAX_ENEMIES; i++) {
        game->enemies[i].active = 1;
        game->enemies[i].hp = ENEMY_HP;
        game->enemies[i].maxHp = ENEMY_HP;
        game->enemies[i].hitTimer = 0;
        game->enemies[i].width = ENEMY_WIDTH;
        game->enemies[i].height = ENEMY_HEIGHT;
        // In next stages, enemies will stay away from the previous lvl
        int diff = (game->currentStage - 1) * 200; 
        game->enemies[i].x = 900 + (i * 700) + diff; // Every next enemy stood further than previous by 700 px
        game->enemies[i].y = 600; // Y is constants and is 600
        if (i % 3 == 0) { // We draw which enemy will spawn
            game->enemies[i].type = ENEMY_CHARGER; 
            game->enemies[i].state = 0;
        } else {
             game->enemies[i].type = ENEMY_WALKER;
        }
    }
}

void InitNewGame(Game *game){
    game->worldTime = 0; 
    game->currentStage = 1; 
    game->scoreSaved = 0;
    game->player.x = PLAYER_START_X; 
    game->player.y = PLAYER_START_Y;
    game->player.width = PLAYER_WIDTH; 
    game->player.height = PLAYER_HEIGHT;
    game->player.speed = PLAYER_SPEED; 
    game->player.maxHp = PLAYER_HP_MAX; 
    game->player.hp = PLAYER_HP_MAX;
    game->player.attackTimer = 0; 
    game->player.cooldownTimer = 0;
    game->player.hitTimer = 0; 
    game->player.score = 0; 
    game->inputLength = 0; 
    game->inputText[0] = '\0'; // Empty name
    InitEnemies(game);
    game->camera.x = 0; 
    game->camera.y = 0;
    game->quit = 0; 
    game->state = STATE_GAME;
}

void SaveScore(const char* name, int score){
    HighScore scores[MAX_HIGHSCORES + 1]; // We need +1, becuase we want to hold one more score
    int count = 0;
    FILE* file = fopen("ranking.txt", "r");
    if(file){ // Check if file exist
        while(count < MAX_HIGHSCORES && fscanf(file, "%19s %d", scores[count].name, &scores[count].score) == 2){  // Read until we get all scores
            count++;
        }
        fclose(file);
    }
    // Get name and score
    strcpy(scores[count].name, name);
    scores[count].score = score;
    count++;
    // Bubble sort
    for (int i=0; i<count-1; i++) {
        for (int j=0; j<count-i-1; j++) {
            if(scores[j].score < scores[j+1].score){
                HighScore temp=scores[j]; scores[j]=scores[j+1];
                scores[j+1]=temp;
            }
        }
    }
    if(count > MAX_HIGHSCORES){
        count = MAX_HIGHSCORES;
    }
    // Write to the ranking file, best scores
    file = fopen("ranking.txt", "w");
    if(file){
        for(int i=0; i<count; i++){
            fprintf(file, "%s %d\n", scores[i].name, scores[i].score); fclose(file); 
        }
    }
}

void RenderBackground(SDL_Surface *screen, Game *game){
    // Define colors 
    int pillarColor = SDL_MapRGB(screen->format, 0, 128, 0);
    int floorColor = SDL_MapRGB(screen->format, 64, 64, 64);
    // Iterate through the entire map width (0 to 5000)
    // Place a pillar every 400 pixels in the game world
    for (int worldX = 0; worldX < STAGE_WIDTH; worldX += 400){
        // Calculate position on screen: World Position - Camera Position
        int screenX = worldX - (int)game->camera.x;
        // Only draw if the pillar is currently visible on screen
        if (screenX > -50 && screenX < SCREEN_WIDTH){
            DrawRectangle(screen, screenX, 300, 30, 200, pillarColor, pillarColor);
        }
    }
    // The floor is one giant rectangle that spans the whole stage
    int floorX = 0 - (int)game->camera.x;
    DrawRectangle(screen, floorX, FLOOR_Y_MIN, STAGE_WIDTH, FLOOR_Y_MAX - FLOOR_Y_MIN, floorColor, floorColor);
}


void RenderPlayer(SDL_Surface *screen, Game *game){
    int color = SDL_MapRGB(screen->format, 17, 17, 204); // Player color(blue)
    if(game->player.attackTimer > 0){ // If attacking
        color = SDL_MapRGB(screen->format, 0, 255, 0); // Change color(green)
    }
    // Blink if hit
    if(game->player.hitTimer > 0 && (int)(game->player.hitTimer * 10) % 2 == 0){ // Half of the frames function doesnt show player
        return;
    }
    int white = SDL_MapRGB(screen->format, 255, 255, 255);
    // Draw Player
    DrawRectangle(screen, (int)(game->player.x - game->camera.x) - game->player.width/2, 
                  (int)game->player.y - game->player.height, game->player.width, game->player.height, white, color);
}

void RenderEnemies(SDL_Surface *screen, Game *game){
    int white = SDL_MapRGB(screen->format, 255, 255, 255);
    int red = SDL_MapRGB(screen->format, 255, 0, 0);
    int orange = SDL_MapRGB(screen->format, 255, 128, 0);
    for(int i=0; i<MAX_ENEMIES; i++){ // We check every enemy
        if(!game->enemies[i].active){ // If enemy is dead or inactive we dont draw him
            continue;
        }
        int color;
        if(game->enemies[i].type == ENEMY_CHARGER){
            color = orange;
        } else{
            color = red;
        }
        if (game->enemies[i].hitTimer > 0){ // If enemy got hit he is white
            color = white;
        }
        // Draw a enemy
        DrawRectangle(screen, (int)(game->enemies[i].x - game->camera.x), 
            (int)game->enemies[i].y - game->enemies[i].height, 
            game->enemies[i].width, game->enemies[i].height, white, color);
    }
}

void RenderUI(SDL_Surface *screen, Game *game, SDL_Surface *charset){
    int bg = SDL_MapRGB(screen->format, 20, 20, 20);
    int hp = SDL_MapRGB(screen->format, 0, 255, 0);
    int cd = SDL_MapRGB(screen->format, 255, 255, 0);
    DrawRectangle(screen, 10, 10, 204, 40, bg, bg); // We draw a rectangle in left corner
    
    if(game->player.hp > 0){
        int w = (int)((double)game->player.hp / game->player.maxHp * 200.0); // We need to check how many pixels will must be shown
        DrawRectangle(screen, 12, 12, w, 15, hp, hp); // Draw hp bar
    }
    if(game->player.cooldownTimer > 0){ 
        int w = (int)((game->player.cooldownTimer / ATTACK_COOLDOWN) * 200.0); // Same with cooldown bar, we divide timer by cooldown and our fraction multiply by 200 beacuse of px
        DrawRectangle(screen, 12, 36, w, 6, cd, cd); // Draw cooldown bar
    } else{ // If player dont attack cooldown bar is empty
        DrawRectangle(screen, 12, 36, 10, 6, 0xFFFFFF, 0xFFFFFF);
    }
    char txt[64]; 
    sprintf(txt, "HP: %d | SCR: %d | STG: %d | TIME: %.1f", game->player.hp, game->player.score, game->currentStage, game->worldTime); // Draw status bar
    DrawString(screen, 10, 60, txt, charset);
}

void RenderMenu(SDL_Surface *screen, Game *game, SDL_Surface *charset){
    char text[64]; 
    sprintf(text, "PROJECT BEAT'EM UP");
    DrawString(screen, SCREEN_WIDTH/2 - strlen(text)*4, 200, text, charset); // We need to minus half of our text to center text(*4 beacuse font have 8 pixel size and we need a half)
    const char* options[] = { "New Game", "Select Stage", "High Scores", "Exit"};
    for (int i=0; i<4; i++){ // For every option
        if (i == game->menuOption){ // We check which position is actually player choose
            sprintf(text, "> %s <", options[i]); // If it is this, we add arrows
        } else{
            sprintf(text, "%s", options[i]);
        }
        DrawString(screen, SCREEN_WIDTH/2 - strlen(text)*4, 300 + (i*40), text, charset); // We calculate position of every option by adding 40 px
    }
    DrawString(screen, SCREEN_WIDTH/2 - 120, 500, "Arrows / ENTER", charset); // Instruction how to use menu
}

void RenderHighscores(SDL_Surface *screen, SDL_Surface *charset) {
    char text[128]; 
    FILE* file = fopen("ranking.txt", "r"); // Open ranking file
    DrawString(screen, SCREEN_WIDTH/2 - 60, 150, "HIGH SCORES", charset);
    if (!file){ // If file doesnt exist
        DrawString(screen, SCREEN_WIDTH/2 - 80, 250, "(No records)", charset);
    } else{
        char name[20]; 
        int score, y = 250, count = 1;
        while (fscanf(file, "%19s %d", name, &score) == 2 && count <= MAX_HIGHSCORES){
            sprintf(text, "%d. %s ... %d", count++, name, score);
            DrawString(screen, SCREEN_WIDTH/2 - strlen(text)*4, y, text, charset); 
            y += 40;
        }
        fclose(file);
    }
    DrawString(screen, SCREEN_WIDTH/2 - 60, 550, "ESC - Back", charset);
}

void RenderGameState(SDL_Surface *screen, Game *game, SDL_Surface *charset){
    if (game->state == STATE_MENU){ // If game is in menu, render menu
        RenderMenu(screen, game, charset);
    }
    else if (game->state == STATE_GAME){ // If game is in game, render game
        RenderBackground(screen, game);
        RenderEnemies(screen, game);
        RenderPlayer(screen, game);
        RenderUI(screen, game, charset);
    }
    else if (game->state == STATE_GAMEOVER){ // If player dead, render game over menu
        char text[64];
        sprintf(text, "GAME OVER. SCORE: %d", game->player.score);
        DrawString(screen, SCREEN_WIDTH/2 - strlen(text)*4, 200, text, charset);
        if (!game->scoreSaved){ // Check if player already write his name
            sprintf(text, "Name: %s_", game->inputText);
            DrawString(screen, SCREEN_WIDTH/2 - strlen(text)*4, 300, text, charset);
            DrawString(screen, 500, 350, "ENTER - Save", charset);
        } else{
        DrawString(screen, 500, 300, "SCORE SAVED!", charset);
        DrawString(screen, 450, 500, "T - Restart | ESC - Menu", charset);
        }
    }
    else if (game->state == STATE_SCORES){ // If in score menu, show highscores
        RenderHighscores(screen, charset);
    }
    else if (game->state == STATE_INFO){ // If in info menu, show not available
        DrawString(screen, 500, 300, "NOT AVAILABLE (ESC)", charset);
    }
    else if (game->state == STATE_NEXT_STAGE){ 
        DrawString(screen, 500, 300, "STAGE CLEAR (ENTER)", charset);
    }
}

void HandleMenuInput(Game *game, SDL_Event *event){
    // We goue throught menu options
    if(event->key.keysym.sym == SDLK_UP){
        game->menuOption--;
    }
    if(game->menuOption < 0){
        game->menuOption = 3; 
    }
    if(event->key.keysym.sym == SDLK_DOWN){
        game->menuOption++;
    }
    if(game->menuOption > 3){
        game->menuOption = 0;
    }
    if(event->key.keysym.sym == SDLK_RETURN){
        if(game->menuOption == 0){
            InitNewGame(game);
        } else if(game->menuOption == 1){
            game->state = STATE_INFO;
        } else if(game->menuOption == 2){
            game->state = STATE_SCORES;
        } else if (game->menuOption == 3){
            game->quit = 1;
        }
    }
}

void HandleGameOverInput(Game *game, SDL_Event *event){
    if (!game->scoreSaved){ // If score still doesnt saved, we need to write our name
        if(event->key.keysym.sym == SDLK_BACKSPACE && game->inputLength > 0){ // We can delete letters from our name
            game->inputText[--game->inputLength] = '\0'; // We -- lenght before and add \0 char
        }
        else if (event->key.keysym.sym >= SDLK_a && event->key.keysym.sym <= SDLK_z && game->inputLength < 18){
            game->inputText[game->inputLength++] = (char)event->key.keysym.sym; // Write letter in free space
            game->inputText[game->inputLength] = '\0'; // add \0 to an end
        }
        if (event->key.keysym.sym == SDLK_RETURN && game->inputLength > 0){
            SaveScore(game->inputText, game->player.score); // Save our score
            game->scoreSaved = 1; // Change state of score saved
        }
    }
    if(event->key.keysym.sym == SDLK_t){ // New game
        InitNewGame(game);
    }
    if(event->key.keysym.sym == SDLK_ESCAPE){ // Return to menu
        game->state = STATE_MENU;
    }
}

void HandleEvents(Game *game){
    SDL_Event event;
    while(SDL_PollEvent(&event)){ // Get our events to the queue
        if(event.type == SDL_QUIT){ // If quit, game quited
            game->quit = 1;
        }
        if(event.type == SDL_KEYDOWN){ // Get our key clicked, check if it is a key
            if(game->state == STATE_MENU){
                HandleMenuInput(game, &event);
            } else if (game->state == STATE_GAMEOVER){
                HandleGameOverInput(game, &event);
            } else if(game->state == STATE_GAME){
                if(event.key.keysym.sym == SDLK_ESCAPE){
                    game->state = STATE_MENU;
                }
                if(event.key.keysym.sym == SDLK_n){
                    InitNewGame(game);
                }
            } else if(game->state == STATE_INFO || game->state == STATE_SCORES){
                if(event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_ESCAPE){
                    game->state = STATE_MENU;
                }
            } else if(game->state == STATE_NEXT_STAGE && event.key.keysym.sym == SDLK_RETURN){ // If next stage
                game->currentStage++;
                game->player.score += SCORE_BONUS;
                game->player.x = PLAYER_START_X;
                InitEnemies(game);
                game->state = STATE_GAME;
            }
        }
    }
}

void cleanup(SDL_Surface* charset, SDL_Window * window, SDL_Renderer* renderer, SDL_Texture *scrtex, SDL_Surface *screen){
    SDL_FreeSurface(charset);
    SDL_FreeSurface(screen);
    SDL_DestroyTexture(scrtex);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}


#ifdef __cplusplus
extern "C"
#endif
int main(int argc, char **argv) {
    int t1, t2, rc;
    double delta;
    SDL_Surface *screen, *charset; SDL_Texture *scrtex;
    SDL_Window *window; SDL_Renderer *renderer;
    if(SDL_Init(SDL_INIT_EVERYTHING) != 0){
        return 1;
    }
    rc = SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer);
    if(rc != 0){
        return 1;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
    SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_SetWindowTitle(window, "Beat'em Up Project");
    SDL_ShowCursor(SDL_DISABLE);
    screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    scrtex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, SCREEN_WIDTH, SCREEN_HEIGHT);
    charset = SDL_LoadBMP("./cs8x8.bmp");
    if(charset == NULL){
        return 1;
    }
    SDL_SetColorKey(charset, true, 0x000000);
    Game game; 
    game.quit = 0;
    game.state = STATE_MENU;
    game.menuOption = 0;
    game.inputLength = 0;
    game.inputText[0] = '\0';
    game.scoreSaved = 0;
    t1 = SDL_GetTicks();
    while(!game.quit) {
        t2 = SDL_GetTicks();
        delta = (t2 - t1) * 0.001;
        t1 = t2;
        if(delta > 0.05){
            delta = 0.05;
        }
        if (game.state == STATE_GAME){ // Update game
            game.worldTime += delta;
            UpdatePlayer(&game, delta);
            UpdateEnemies(&game, delta);
            UpdateCamera(&game);
        }
        SDL_FillRect(screen, NULL, 0x000000); 
        RenderGameState(screen, &game, charset); // Draw what happen on screen
        SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
        SDL_RenderCopy(renderer, scrtex, NULL, NULL);
        SDL_RenderPresent(renderer);
        HandleEvents(&game); // Handle events
    }
    cleanup(charset, window, renderer, scrtex, screen);
    return 0;
}
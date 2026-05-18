#include "raylib.h"
#include <vector>
#include <string>

inline Vector2 operator+(Vector2 a, Vector2 b) { return { a.x + b.x, a.y + b.y }; }
inline Vector2 operator-(Vector2 a, Vector2 b) { return { a.x - b.x, a.y - b.y }; }
inline Vector2 operator*(Vector2 a, float b) { return { a.x * b, a.y * b }; }
inline Vector2 operator/(Vector2 a, float b) { return { a.x / b, a.y / b }; }

class Bullet {
public:
    Vector2 position;
    Vector2 direction;
    float speed;
    float radius;
    bool active;

    Bullet() {
        position = { 0, 0 };
        direction = { 0, 0 };
        speed = 400.0f;
        radius = 4.0f;
        active = false;
    }

    void Spawn(Vector2 startPos, Vector2 dir) {
        position = startPos;
        direction = dir;
        active = true;
    }

    void Update(float deltaTime) {
        if (!active) return;
        
        position = position + direction * speed * deltaTime;

        if (position.x < 0 || position.x > GetScreenWidth() || 
            position.y < 0 || position.y > GetScreenHeight()) {
            active = false;
        }
    }

    void Draw() {
        if (active) {
            DrawCircleV(position, radius, WHITE);
        }
    }

    Rectangle GetRect() {
        return { position.x - radius, position.y - radius, radius * 2, radius * 2 };
    }
};

class Tank {
public:
    Vector2 position;
    Vector2 previousPosition;
    Vector2 direction;
    Vector2 tankSize;
    Vector2 turretSize;
    Color color;
    float speed;

    KeyboardKey upKey, downKey, leftKey, rightKey, shootKey;

    double lastShootTime;
    float shootInterval;

    Tank(Vector2 startPos, Color tankColor, 
         KeyboardKey up, KeyboardKey down, KeyboardKey left, KeyboardKey right, KeyboardKey shoot) {
        position = startPos;
        previousPosition = startPos;
        direction = { 0, -1 };
        tankSize = { 40.0f, 40.0f };
        turretSize = { 10.0f, 25.0f };
        color = tankColor;
        speed = 200.0f;

        upKey = up;
        downKey = down;
        leftKey = left;
        rightKey = right;
        shootKey = shoot;

        lastShootTime = 0.0;
        shootInterval = 0.6f;
    }

    void Update(float deltaTime, std::vector<Bullet>& bullets) {
        previousPosition = position;
        Vector2 movement = { 0, 0 };

        if (IsKeyDown(upKey)) {
            movement.y = -1;
            direction = { 0, -1 };
        }
        else if (IsKeyDown(downKey)) {
            movement.y = 1;
            direction = { 0, 1 };
        }
        else if (IsKeyDown(leftKey)) {
            movement.x = -1;
            direction = { -1, 0 };
        }
        else if (IsKeyDown(rightKey)) {
            movement.x = 1;
            direction = { 1, 0 };
        }

        position = position + movement * speed * deltaTime;

        float halfW = tankSize.x / 2.0f;
        float halfH = tankSize.y / 2.0f;
        if (position.x - halfW < 0) position.x = halfW;
        if (position.x + halfW > GetScreenWidth()) position.x = GetScreenWidth() - halfW;
        if (position.y - halfH < 0) position.y = halfH;
        if (position.y + halfH > GetScreenHeight()) position.y = GetScreenHeight() - halfH;

        if (IsKeyPressed(shootKey)) {
            if (GetTime() - lastShootTime > shootInterval) {
                for (auto& bullet : bullets) {
                    if (!bullet.active) {
                        Vector2 spawnPos = position + direction * (tankSize.x / 2.0f);
                        bullet.Spawn(spawnPos, direction);
                        lastShootTime = GetTime();
                        break;
                    }
                }
            }
        }
    }

    void UndoMove() {
        position = previousPosition;
    }

    void Draw() {
        Vector2 topLeft = position - tankSize / 2.0f;
        DrawRectangleV(topLeft, tankSize, color);

        Vector2 turretPos = position + direction * (tankSize.x / 2.0f + turretSize.x / 2.0f);
        
        Vector2 currentTurretSize = turretSize;
        if (direction.x != 0) {
            currentTurretSize = { turretSize.y, turretSize.x };
        }

        Vector2 turretTopLeft = turretPos - currentTurretSize / 2.0f;
        DrawRectangleV(turretTopLeft, currentTurretSize, BLACK);
    }

    Rectangle GetRect() {
        return { position.x - tankSize.x / 2.0f, position.y - tankSize.y / 2.0f, tankSize.x, tankSize.y };
    }
};

class Wall {
public:
    Rectangle rect;
    Color color;

    Wall(float x, float y, float width, float height) {
        rect = { x, y, width, height };
        color = GRAY;
    }

    void Draw() {
        DrawRectangleRec(rect, color);
        DrawRectangleLinesEx(rect, 2, DARKGRAY);
    }
};

// --- PELILUOKKA (Game) ---
class Game {
private:
    bool gameRunning;
    
    Tank* player1;
    Tank* player2;
    
    std::vector<Bullet> bullets;
    std::vector<Wall> walls;

    int p1Score;
    int p2Score;

    const int screenWidth = 800;
    const int screenHeight = 600;

public:
    Game() {
        gameRunning = false;
        player1 = nullptr;
        player2 = nullptr;
        p1Score = 0;
        p2Score = 0;
    }

    ~Game() {
        delete player1;
        delete player2;
    }

    void Run() {
        Init();
        GameLoop();
    }

private:
    void Init() {
        InitWindow(screenWidth, screenHeight, "Battle City C++ Raylib Edition");
        SetTargetFPS(60);

        player1 = new Tank({ 100, 300 }, BLUE, KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE);
        player2 = new Tank({ 700, 300 }, RED, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_ENTER);

        bullets.resize(6);

        walls.push_back(Wall(200, 150, 50, 300));
        walls.push_back(Wall(550, 150, 50, 300));
        walls.push_back(Wall(350, 275, 100, 50));

        gameRunning = true;
    }

    void ResetRound() {
        player1->position = { 100, 300 };
        player1->direction = { 0, -1 };
        
        player2->position = { 700, 300 };
        player2->direction = { 0, -1 };

        for (auto& bullet : bullets) {
            bullet.active = false;
        }
    }

    void GameLoop() {
        while (!WindowShouldClose() && gameRunning) {
            UpdateGame();
            DrawGame();
        }
        CloseWindow();
    }

    void UpdateGame() {
        float deltaTime = GetFrameTime();

        player1->Update(deltaTime, bullets);
        player2->Update(deltaTime, bullets);

        for (auto& bullet : bullets) {
            bullet.Update(deltaTime);
        }

        for (auto& wall : walls) {
            if (CheckCollisionRecs(player1->GetRect(), wall.rect)) {
                player1->UndoMove();
            }
            if (CheckCollisionRecs(player2->GetRect(), wall.rect)) {
                player2->UndoMove();
            }
        }

        if (CheckCollisionRecs(player1->GetRect(), player2->GetRect())) {
            player1->UndoMove();
            player2->UndoMove();
        }

        for (auto& bullet : bullets) {
            if (!bullet.active) continue;

            for (auto& wall : walls) {
                if (CheckCollisionRecs(bullet.GetRect(), wall.rect)) {
                    bullet.active = false;
                    break;
                }
            }

            if (!bullet.active) continue;

            if (CheckCollisionRecs(bullet.GetRect(), player1->GetRect())) {
                bullet.active = false;
                p2Score++;
                ResetRound();
                break;
            }

            if (CheckCollisionRecs(bullet.GetRect(), player2->GetRect())) {
                bullet.active = false;
                p1Score++;
                ResetRound();
                break;
            }
        }
    }

    void DrawGame() {
        BeginDrawing();
        ClearBackground(DARKGRAY);

        DrawRectangle(0, 0, screenWidth, screenHeight, BLACK);

        for (auto& wall : walls) {
            wall.Draw();
        }

        for (auto& bullet : bullets) {
            bullet.Draw();
        }

        player1->Draw();
        player2->Draw();

        std::string p1ScoreText = "P1: " + std::to_string(p1Score);
        std::string p2ScoreText = "P2: " + std::to_string(p2Score);

        DrawText(p1ScoreText.c_str(), 150, 20, 30, BLUE);
        DrawText(p2ScoreText.c_str(), 550, 20, 30, RED);

        EndDrawing();
    }
};

// --- MAIN FUNKTIO ---
int main() {
    Game game;
    game.Run();
    return 0;
}

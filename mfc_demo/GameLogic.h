#pragma once
#include <windows.h>
#include <vector>
#include <map>

#define WM_GAME_TIMER WM_USER + 100
#define WM_MOLE_TIMER WM_USER + 101

enum MoleState
{
    MOLE_HIDDEN = 0,
    MOLE_APPEARING,
    MOLE_VISIBLE,
    MOLE_HIDING,
    MOLE_HIT
};

enum AnimDirection
{
    ANIM_UP = 0,
    ANIM_DOWN
};

struct MoleHole
{
    int x;
    int y;
    int width;
    int height;
    MoleState state;
    int moleId;
    int animFrame;
    int animDirection;
    UINT_PTR hitTimerId;
    POINT holePos;
};

struct HitEffect
{
    int x;
    int y;
    int frame;
    bool isActive;
};

struct GameConfig
{
    COLORREF bgColor;
    int holeCount;
    int totalMoles;
    int frequencySeconds;
    wchar_t bgColorName[32];
};

class GameLogic
{
public:
    GameLogic();
    ~GameLogic();

    void SetHWnd(HWND hWnd);
    
    void InitGame();
    void StartGame();
    void PauseGame();
    void StopGame();
    void ResetGame();

    void SetConfig(const GameConfig& config);
    GameConfig GetConfig() const;

    void OnPaint(HDC hdc);
    bool OnMouseClick(int x, int y);
    void OnGameTimer();
    void OnMoleTimer(int moleId);
    void OnHitEffectTimer();

    int GetScore() const;
    int GetHits() const;
    int GetMisses() const;
    int GetRemainingMoles() const;
    bool IsGameRunning() const;
    bool IsGameOver() const;

    void ShowGameOverDialog();

private:
    void InitHoles();
    void SpawnMole();
    void HideMole(int holeIndex);
    void HitMole(int holeIndex);
    void UpdateAnimations();
    void DrawBackground(HDC hdc);
    void DrawHole(HDC hdc, int holeIndex);
    void DrawMole(HDC hdc, int holeIndex);
    void DrawHitEffect(HDC hdc, int effectIndex);
    void DrawScore(HDC hdc);
    bool IsPointInHole(int x, int y, int holeIndex);

    HWND m_hWnd;
    GameConfig m_config;
    std::vector<MoleHole> m_holes;
    std::vector<HitEffect> m_hitEffects;

    int m_score;
    int m_hits;
    int m_misses;
    int m_remainingMoles;
    int m_currentMoleId;

    bool m_isRunning;
    bool m_isGameOver;

    HBITMAP m_memBitmap;
    HDC m_memDC;
    int m_memWidth;
    int m_memHeight;

    RECT m_clientRect;
    int m_holeWidth;
    int m_holeHeight;

    static const int HOLE_ROWS;
    static const int HOLE_COLS;
    static const int MOLE_ANIM_FRAMES;
    static const int HIT_EFFECT_FRAMES;
    static const int GAME_TIMER_ELAPSE;
    static const int MOLE_HIDE_TIME;
};

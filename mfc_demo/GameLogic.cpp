#include "framework.h"
#include "GameLogic.h"
#include <commctrl.h>
#include <math.h>

#pragma comment(lib, "comctl32.lib")

const int GameLogic::HOLE_ROWS = 3;
const int GameLogic::HOLE_COLS = 3;
const int GameLogic::MOLE_ANIM_FRAMES = 10;
const int GameLogic::HIT_EFFECT_FRAMES = 15;
const int GameLogic::GAME_TIMER_ELAPSE = 50;
const int GameLogic::MOLE_HIDE_TIME = 2000;

GameLogic::GameLogic()
    : m_hWnd(NULL)
    , m_score(0)
    , m_hits(0)
    , m_misses(0)
    , m_remainingMoles(0)
    , m_currentMoleId(0)
    , m_isRunning(false)
    , m_isGameOver(false)
    , m_memBitmap(NULL)
    , m_memDC(NULL)
    , m_memWidth(0)
    , m_memHeight(0)
    , m_holeWidth(0)
    , m_holeHeight(0)
{
    m_config.bgColor = RGB(0, 128, 0);
    wcscpy_s(m_config.bgColorName, L"绿色");
    m_config.holeCount = 9;
    m_config.totalMoles = 20;
    m_config.frequencySeconds = 2;
}

GameLogic::~GameLogic()
{
    if (m_memDC)
    {
        DeleteDC(m_memDC);
    }
    if (m_memBitmap)
    {
        DeleteObject(m_memBitmap);
    }
}

void GameLogic::SetHWnd(HWND hWnd)
{
    m_hWnd = hWnd;
}

void GameLogic::SetConfig(const GameConfig& config)
{
    m_config = config;
}

GameConfig GameLogic::GetConfig() const
{
    return m_config;
}

void GameLogic::InitGame()
{
    RECT clientRect;
    GetClientRect(m_hWnd, &clientRect);
    m_clientRect = clientRect;

    int margin = 50;
    int innerWidth = clientRect.right - clientRect.left - margin * 2;
    int innerHeight = clientRect.bottom - clientRect.top - margin * 2 - 50;

    int colCount = min(HOLE_COLS, (int)sqrt(m_config.holeCount));
    int rowCount = (m_config.holeCount + colCount - 1) / colCount;

    m_holeWidth = min(100, innerWidth / colCount);
    m_holeHeight = min(100, innerHeight / rowCount);

    if (m_holeWidth < 60) m_holeWidth = 60;
    if (m_holeHeight < 60) m_holeHeight = 60;

    m_holes.clear();
    m_holes.reserve(m_config.holeCount);

    int totalHoleWidth = colCount * m_holeWidth + (colCount - 1) * 30;
    int totalHoleHeight = rowCount * m_holeHeight + (rowCount - 1) * 30;
    
    int startX = margin + (innerWidth - totalHoleWidth) / 2;
    int startY = margin + 50 + (innerHeight - totalHoleHeight) / 2;

    for (int i = 0; i < m_config.holeCount; i++)
    {
        int row = i / colCount;
        int col = i % colCount;

        MoleHole hole;
        hole.x = startX + col * (m_holeWidth + 30);
        hole.y = startY + row * (m_holeHeight + 30);
        hole.width = m_holeWidth;
        hole.height = m_holeHeight;
        hole.state = MOLE_HIDDEN;
        hole.moleId = -1;
        hole.animFrame = 0;
        hole.animDirection = ANIM_UP;
        hole.hitTimerId = 0;
        hole.holePos.x = hole.x;
        hole.holePos.y = hole.y;

        m_holes.push_back(hole);
    }

    m_hitEffects.clear();
    for (int i = 0; i < 10; i++)
    {
        HitEffect effect;
        effect.x = 0;
        effect.y = 0;
        effect.frame = 0;
        effect.isActive = false;
        m_hitEffects.push_back(effect);
    }
}

void GameLogic::StartGame()
{
    if (m_isRunning) return;

    ResetGame();
    InitGame();

    m_isRunning = true;
    m_isGameOver = false;
    m_remainingMoles = m_config.totalMoles;

    SetTimer(m_hWnd, WM_GAME_TIMER, GAME_TIMER_ELAPSE, NULL);

    Invalidatergn(m_hWnd, NULL, TRUE);
}

void GameLogic::PauseGame()
{
    if (m_isRunning)
    {
        KillTimer(m_hWnd, WM_GAME_TIMER);
        m_isRunning = false;
    }
}

void GameLogic::StopGame()
{
    KillTimer(m_hWnd, WM_GAME_TIMER);
    
    for (size_t i = 0; i < m_holes.size(); i++)
    {
        if (m_holes[i].hitTimerId != 0)
        {
            KillTimer(m_hWnd, m_holes[i].hitTimerId);
            m_holes[i].hitTimerId = 0;
        }
    }
    
    m_isRunning = false;
    m_isGameOver = true;
}

void GameLogic::ResetGame()
{
    m_score = 0;
    m_hits = 0;
    m_misses = 0;
    m_remainingMoles = 0;
    m_currentMoleId = 0;
    m_isRunning = false;
    m_isGameOver = false;
}

int GameLogic::GetScore() const
{
    return m_score;
}

int GameLogic::GetHits() const
{
    return m_hits;
}

int GameLogic::GetMisses() const
{
    return m_misses;
}

int GameLogic::GetRemainingMoles() const
{
    return m_remainingMoles;
}

bool GameLogic::IsGameRunning() const
{
    return m_isRunning;
}

bool GameLogic::IsGameOver() const
{
    return m_isGameOver;
}

void GameLogic::OnPaint(HDC hdc)
{
    RECT clientRect;
    GetClientRect(m_hWnd, &clientRect);
    
    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    if (m_memDC == NULL || m_memWidth != width || m_memHeight != height)
    {
        if (m_memDC)
        {
            DeleteDC(m_memDC);
        }
        if (m_memBitmap)
        {
            DeleteObject(m_memBitmap);
        }

        m_memDC = CreateCompatibleDC(hdc);
        m_memBitmap = CreateCompatibleBitmap(hdc, width, height);
        SelectObject(m_memDC, m_memBitmap);
        m_memWidth = width;
        m_memHeight = height;
    }

    HBRUSH hBgBrush = CreateSolidBrush(m_config.bgColor);
    RECT rect = { 0, 0, width, height };
    FillRect(m_memDC, &rect, hBgBrush);
    DeleteObject(hBgBrush);

    DrawScore(m_memDC);
    DrawBackground(m_memDC);

    for (size_t i = 0; i < m_holes.size(); i++)
    {
        DrawHole(m_memDC, (int)i);
        if (m_holes[i].state != MOLE_HIDDEN)
        {
            DrawMole(m_memDC, (int)i);
        }
    }

    for (size_t i = 0; i < m_hitEffects.size(); i++)
    {
        if (m_hitEffects[i].isActive)
        {
            DrawHitEffect(m_memDC, (int)i);
        }
    }

    BitBlt(hdc, 0, 0, width, height, m_memDC, 0, 0, SRCCOPY);
}

bool GameLogic::OnMouseClick(int x, int y)
{
    if (!m_isRunning) return false;

    for (size_t i = 0; i < m_holes.size(); i++)
    {
        if (IsPointInHole(x, y, (int)i))
        {
            if (m_holes[i].state == MOLE_VISIBLE || m_holes[i].state == MOLE_APPEARING)
            {
                HitMole((int)i);
                return true;
            }
            else if (m_holes[i].state == MOLE_HIDING)
            {
                m_misses++;
                m_score -= 5;
                if (m_score < 0) m_score = 0;
                InvalidateRect(m_hWnd, NULL, FALSE);
                return true;
            }
        }
    }

    return false;
}

void GameLogic::OnGameTimer()
{
    static int spawnTimer = 0;
    spawnTimer += GAME_TIMER_ELAPSE;

    int spawnInterval = m_config.frequencySeconds * 1000;
    
    if (spawnTimer >= spawnInterval && m_remainingMoles > 0)
    {
        SpawnMole();
        spawnTimer = 0;
    }

    UpdateAnimations();
    InvalidateRect(m_hWnd, NULL, FALSE);
}

void GameLogic::OnMoleTimer(int moleId)
{
    for (size_t i = 0; i < m_holes.size(); i++)
    {
        if (m_holes[i].moleId == moleId && m_holes[i].state == MOLE_VISIBLE)
        {
            HideMole((int)i);
            m_misses++;
        }
    }
}

void GameLogic::InitHoles()
{
    for (size_t i = 0; i < m_holes.size(); i++)
    {
        m_holes[i].state = MOLE_HIDDEN;
        m_holes[i].moleId = -1;
        m_holes[i].animFrame = 0;
    }
}

void GameLogic::SpawnMole()
{
    std::vector<int> availableHoles;
    for (size_t i = 0; i < m_holes.size(); i++)
    {
        if (m_holes[i].state == MOLE_HIDDEN)
        {
            availableHoles.push_back((int)i);
        }
    }

    if (availableHoles.empty()) return;

    int randomIndex = rand() % availableHoles.size();
    int holeIndex = availableHoles[randomIndex];

    m_holes[holeIndex].state = MOLE_APPEARING;
    m_holes[holeIndex].moleId = m_currentMoleId++;
    m_holes[holeIndex].animFrame = 0;
    m_holes[holeIndex].animDirection = ANIM_UP;
    m_holes[holeIndex].hitTimerId = (UINT_PTR)m_holes[holeIndex].moleId + 1000;

    SetTimer(m_hWnd, m_holes[holeIndex].hitTimerId, MOLE_HIDE_TIME, NULL);

    m_remainingMoles--;
}

void GameLogic::HideMole(int holeIndex)
{
    if (m_holes[holeIndex].state == MOLE_VISIBLE)
    {
        m_holes[holeIndex].state = MOLE_HIDING;
        m_holes[holeIndex].animFrame = MOLE_ANIM_FRAMES;
        m_holes[holeIndex].animDirection = ANIM_DOWN;
    }
}

void GameLogic::HitMole(int holeIndex)
{
    if (m_holes[holeIndex].hitTimerId != 0)
    {
        KillTimer(m_hWnd, m_holes[holeIndex].hitTimerId);
        m_holes[holeIndex].hitTimerId = 0;
    }

    m_holes[holeIndex].state = MOLE_HIT;
    m_holes[holeIndex].animFrame = 0;

    int baseScore = 100;
    int bonus = (m_holes[holeIndex].state == MOLE_APPEARING) ? 50 : 0;
    m_score += baseScore + bonus;
    m_hits++;

    for (size_t i = 0; i < m_hitEffects.size(); i++)
    {
        if (!m_hitEffects[i].isActive)
        {
            m_hitEffects[i].x = m_holes[holeIndex].x + m_holes[holeIndex].width / 2;
            m_hitEffects[i].y = m_holes[holeIndex].y + m_holes[holeIndex].height / 2;
            m_hitEffects[i].frame = 0;
            m_hitEffects[i].isActive = true;
            break;
        }
    }

    InvalidateRect(m_hWnd, NULL, FALSE);
}

void GameLogic::UpdateAnimations()
{
    for (size_t i = 0; i < m_holes.size(); i++)
    {
        MoleHole& hole = m_holes[i];
        
        switch (hole.state)
        {
        case MOLE_APPEARING:
            hole.animFrame++;
            if (hole.animFrame >= MOLE_ANIM_FRAMES)
            {
                hole.state = MOLE_VISIBLE;
                hole.animFrame = MOLE_ANIM_FRAMES;
            }
            break;

        case MOLE_HIDING:
            hole.animFrame--;
            if (hole.animFrame <= 0)
            {
                hole.state = MOLE_HIDDEN;
                hole.animFrame = 0;
                hole.moleId = -1;
            }
            break;

        case MOLE_HIT:
            hole.animFrame++;
            if (hole.animFrame >= HIT_EFFECT_FRAMES)
            {
                hole.state = MOLE_HIDDEN;
                hole.animFrame = 0;
                hole.moleId = -1;
            }
            break;
        }
    }

    for (size_t i = 0; i < m_hitEffects.size(); i++)
    {
        if (m_hitEffects[i].isActive)
        {
            m_hitEffects[i].frame++;
            if (m_hitEffects[i].frame >= HIT_EFFECT_FRAMES)
            {
                m_hitEffects[i].isActive = false;
            }
        }
    }

    if (m_isRunning && m_remainingMoles == 0)
    {
        bool anyVisible = false;
        for (size_t i = 0; i < m_holes.size(); i++)
        {
            if (m_holes[i].state != MOLE_HIDDEN)
            {
                anyVisible = true;
                break;
            }
        }

        if (!anyVisible)
        {
            StopGame();
            ShowGameOverDialog();
        }
    }
}

void GameLogic::DrawBackground(HDC hdc)
{
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(139, 69, 19));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);

    for (size_t i = 0; i < m_holes.size(); i++)
    {
        MoleHole& hole = m_holes[i];
        
        HBRUSH hBrush = CreateSolidBrush(RGB(101, 67, 33));
        RECT holeRect = { hole.x, hole.y, hole.x + hole.width, hole.y + hole.height };
        FillRect(hdc, &holeRect, hBrush);
        DeleteObject(hBrush);

        Arc(hdc, hole.x - 5, hole.y - 5, hole.x + hole.width + 5, hole.y + 20,
            hole.x + hole.width, hole.y, hole.x, hole.y);

        int shadowX = hole.x + 5;
        int shadowY = hole.y + 5;
        int shadowWidth = hole.width - 10;
        int shadowHeight = 15;

        HBRUSH hShadowBrush = CreateSolidBrush(RGB(60, 40, 20));
        RECT shadowRect = { shadowX, shadowY, shadowX + shadowWidth, shadowY + shadowHeight };
        FillRect(hdc, &shadowRect, hShadowBrush);
        DeleteObject(hShadowBrush);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

void GameLogic::DrawHole(HDC hdc, int holeIndex)
{
}

void GameLogic::DrawMole(HDC hdc, int holeIndex)
{
    MoleHole& hole = m_holes[holeIndex];
    
    int animProgress = hole.animFrame;
    int maxFrame = MOLE_ANIM_FRAMES;

    int moleHeight = hole.height * 80 / 100;
    int visibleHeight = moleHeight * animProgress / maxFrame;
    
    if (hole.state == MOLE_HIT)
    {
        visibleHeight = moleHeight;
    }

    int moleX = hole.x + hole.width / 2;
    int moleY = hole.y + visibleHeight / 2;
    int moleWidth = min(hole.width * 80 / 100, 80);
    int moleDrawHeight = visibleHeight;

    if (hole.state == MOLE_HIT)
    {
        int shakeOffset = (hole.animFrame % 2 == 0) ? -3 : 3;
        
        HBRUSH hBrush = CreateSolidBrush(RGB(160, 82, 45));
        SelectObject(hdc, GetStockObject(NULL_PEN));
        
        int starSize = 30 + hole.animFrame * 2;
        POINT starPoints[5];
        for (int i = 0; i < 5; i++)
        {
            double angle = (i * 72 - 90) * 3.14159 / 180;
            starPoints[i].x = moleX + shakeOffset + (LONG)(cos(angle) * starSize);
            starPoints[i].y = moleY + (LONG)(sin(angle) * starSize);
        }
        
        for (int i = 0; i < 5; i++)
        {
            int next = (i + 1) % 5;
            int mid = (i + 3) % 5;
            MoveToEx(hdc, starPoints[i].x, starPoints[i].y, NULL);
            LineTo(hdc, starPoints[next].x, starPoints[next].y);
            MoveToEx(hdc, starPoints[i].x, starPoints[i].y, NULL);
            LineTo(hdc, starPoints[mid].x, starPoints[mid].y);
        }

        SetPixel(hdc, moleX + shakeOffset, moleY, RGB(255, 215, 0));
        
        DeleteObject(hBrush);
        return;
    }

    int bodyLeft = moleX - moleWidth / 2;
    int bodyTop = hole.y + visibleHeight - moleDrawHeight;
    int bodyRight = moleX + moleWidth / 2;
    int bodyBottom = hole.y + visibleHeight;

    int clipLeft = bodyLeft;
    int clipTop = hole.y;
    int clipRight = bodyRight;
    int clipBottom = hole.y + visibleHeight;

    HRGN hClipRgn = CreateRectRgn(clipLeft, clipTop, clipRight, clipBottom);
    SelectClipRgn(hdc, hClipRgn);

    HBRUSH hBodyBrush = CreateSolidBrush(RGB(160, 82, 45));
    SelectObject(hdc, GetStockObject(NULL_PEN));

    Ellipse(hdc, bodyLeft, bodyTop, bodyRight, bodyBottom);

    int earWidth = moleWidth * 25 / 100;
    int earHeight = moleDrawHeight * 30 / 100;
    int earY = bodyTop + moleDrawHeight * 10 / 100;

    Ellipse(hdc, bodyLeft - earWidth / 2, earY, bodyLeft + earWidth / 2, earY + earHeight);
    Ellipse(hdc, bodyRight - earWidth / 2, earY, bodyRight + earWidth / 2, earY + earHeight);

    HBRUSH hPinkBrush = CreateSolidBrush(RGB(255, 192, 203));
    SelectObject(hdc, hPinkBrush);
    Ellipse(hdc, bodyLeft - earWidth / 4, earY + earHeight / 4, bodyLeft + earWidth / 4, earY + earHeight * 3 / 4);
    Ellipse(hdc, bodyRight - earWidth / 4, earY + earHeight / 4, bodyRight + earWidth / 4, earY + earHeight * 3 / 4);

    int eyeY = bodyTop + moleDrawHeight * 35 / 100;
    int eyeSize = moleWidth * 12 / 100;
    int eyeSpacing = moleWidth * 30 / 100;

    HBRUSH hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
    SelectObject(hdc, hWhiteBrush);
    Ellipse(hdc, moleX - eyeSpacing - eyeSize, eyeY - eyeSize, moleX - eyeSpacing + eyeSize, eyeY + eyeSize);
    Ellipse(hdc, moleX + eyeSpacing - eyeSize, eyeY - eyeSize, moleX + eyeSpacing + eyeSize, eyeY + eyeSize);

    HBRUSH hBlackBrush = CreateSolidBrush(RGB(0, 0, 0));
    SelectObject(hdc, hBlackBrush);
    Ellipse(hdc, moleX - eyeSpacing - eyeSize / 2, eyeY - eyeSize / 2, moleX - eyeSpacing + eyeSize / 2, eyeY + eyeSize / 2);
    Ellipse(hdc, moleX + eyeSpacing - eyeSize / 2, eyeY - eyeSize / 2, moleX + eyeSpacing + eyeSize / 2, eyeY + eyeSize / 2);

    int noseY = bodyTop + moleDrawHeight * 55 / 100;
    int noseWidth = moleWidth * 20 / 100;
    int noseHeight = moleDrawHeight * 15 / 100;

    HBRUSH hNoseBrush = CreateSolidBrush(RGB(255, 182, 193));
    SelectObject(hdc, hNoseBrush);
    Ellipse(hdc, moleX - noseWidth / 2, noseY - noseHeight / 2, moleX + noseWidth / 2, noseY + noseHeight / 2);

    HPEN hWhiskerPen = CreatePen(PS_SOLID, 1, RGB(50, 50, 50));
    SelectObject(hdc, hWhiskerPen);
    
    int whiskerY1 = noseY - noseHeight / 2;
    int whiskerY2 = noseY;
    int whiskerY3 = noseY + noseHeight / 2;
    int whiskerLength = moleWidth * 40 / 100;

    MoveToEx(hdc, moleX - noseWidth / 2, whiskerY1, NULL);
    LineTo(hdc, moleX - noseWidth / 2 - whiskerLength, whiskerY1 - 5);
    MoveToEx(hdc, moleX - noseWidth / 2, whiskerY2, NULL);
    LineTo(hdc, moleX - noseWidth / 2 - whiskerLength, whiskerY2);
    MoveToEx(hdc, moleX - noseWidth / 2, whiskerY3, NULL);
    LineTo(hdc, moleX - noseWidth / 2 - whiskerLength, whiskerY3 + 5);

    MoveToEx(hdc, moleX + noseWidth / 2, whiskerY1, NULL);
    LineTo(hdc, moleX + noseWidth / 2 + whiskerLength, whiskerY1 - 5);
    MoveToEx(hdc, moleX + noseWidth / 2, whiskerY2, NULL);
    LineTo(hdc, moleX + noseWidth / 2 + whiskerLength, whiskerY2);
    MoveToEx(hdc, moleX + noseWidth / 2, whiskerY3, NULL);
    LineTo(hdc, moleX + noseWidth / 2 + whiskerLength, whiskerY3 + 5);

    DeleteObject(hBodyBrush);
    DeleteObject(hPinkBrush);
    DeleteObject(hWhiteBrush);
    DeleteObject(hBlackBrush);
    DeleteObject(hNoseBrush);
    DeleteObject(hWhiskerPen);

    SelectClipRgn(hdc, NULL);
    DeleteObject(hClipRgn);
}

void GameLogic::DrawHitEffect(HDC hdc, int effectIndex)
{
    HitEffect& effect = m_hitEffects[effectIndex];
    
    int alpha = 255 - (effect.frame * 255 / HIT_EFFECT_FRAMES);
    int size = 20 + effect.frame * 3;

    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 215, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    SelectObject(hdc, GetStockObject(NULL_BRUSH));

    for (int i = 0; i < 8; i++)
    {
        double angle = (i * 45) * 3.14159 / 180;
        int x1 = effect.x + (int)(cos(angle) * size * 0.5);
        int y1 = effect.y + (int)(sin(angle) * size * 0.5);
        int x2 = effect.x + (int)(cos(angle) * size);
        int y2 = effect.y + (int)(sin(angle) * size);
        
        MoveToEx(hdc, x1, y1, NULL);
        LineTo(hdc, x2, y2);
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

void GameLogic::DrawScore(HDC hdc)
{
    wchar_t buffer[256];
    swprintf_s(buffer, L"分数: %d  |  命中: %d  |  未命中: %d  |  剩余地鼠: %d", 
        m_score, m_hits, m_misses, m_remainingMoles);

    RECT textRect;
    textRect.left = 20;
    textRect.top = 10;
    textRect.right = m_clientRect.right - m_clientRect.left - 20;
    textRect.bottom = 50;

    HFONT hFont = CreateFont(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"微软雅黑");

    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    SetTextColor(hdc, RGB(255, 255, 255));
    SetBkMode(hdc, TRANSPARENT);

    DrawText(hdc, buffer, -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

bool GameLogic::IsPointInHole(int x, int y, int holeIndex)
{
    MoleHole& hole = m_holes[holeIndex];
    return (x >= hole.x && x <= hole.x + hole.width &&
            y >= hole.y && y <= hole.y + hole.height);
}

void GameLogic::ShowGameOverDialog()
{
    wchar_t buffer[512];
    int accuracy = 0;
    if (m_hits + m_misses > 0)
    {
        accuracy = m_hits * 100 / (m_hits + m_misses);
    }
    
    swprintf_s(buffer, 
        L"游戏结束！\n\n"
        L"最终分数: %d\n"
        L"命中次数: %d\n"
        L"未命中次数: %d\n"
        L"命中率: %d%%\n",
        m_score, m_hits, m_misses, accuracy);

    MessageBox(m_hWnd, buffer, L"打地鼠游戏", MB_OK | MB_ICONINFORMATION);
}

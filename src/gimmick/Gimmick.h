#pragma once
#include <chrono>
#include <optional>
#include <random>
#include <string>

#include "../common/GameTypes.h"
#include "../sound/SoundManager.h"

// HUD 오른쪽에 기믹이 보여줄 한 줄 ("속도 3단계", "! 반장 순찰 중 12초")
struct HudLine
{
    std::string text;
    Color color = Color::Gray;
};

// 기믹이 게임에 영향을 줄 때 쓰는 창구. PlayScene이 구현해서 넘겨준다.
// 기믹은 PlayScene 전체(게임판, 점수, 화면)를 알 필요 없이 여기 있는 몇 가지만 할 수 있다.
// → 기믹 클래스가 PlayScene에 묶이지 않고, 테스트할 때는 가짜 창구를 만들어 넘길 수 있다.
class GimmickHost
{
public:
    virtual ~GimmickHost() = default;

    virtual void notify(const std::string& text, Color color) = 0;   // 알림 영역에 한 줄
    virtual void playSound(Sfx sfx) = 0;
    virtual std::chrono::milliseconds dropInterval() const = 0;      // 지금 낙하 간격 (컨베이어 속도)
    virtual void setDropInterval(std::chrono::milliseconds interval) = 0;
    virtual std::mt19937& random() = 0;
};

// 스테이지에 붙는 방해·변화 요소의 공통 인터페이스 (컨베이어 가속, 반장 순찰 ...).
// PlayScene은 기믹 목록을 이 인터페이스로만 돌린다 → 새 기믹은 클래스 추가 + 스테이지 데이터 한 줄.
class Gimmick
{
public:
    virtual ~Gimmick() = default;

    // 게임 시간이 흐를 때만 불린다 (일시정지·대사·줄 삭제 연출 중에는 안 불림)
    virtual void update(std::chrono::milliseconds dt, GimmickHost& host) = 0;

    // 줄이 지워진 직후. lines = 이번에 동시에 지운 단 수
    virtual void onLinesCleared(int /*lines*/, GimmickHost& /*host*/) {}

    // 줄 삭제 점수·파손 감점에 곱할 배율. 대부분 1
    virtual int scoreMultiplier() const { return 1; }

    // HUD에 보여줄 상태 한 줄. 보여줄 게 없으면 nullopt
    virtual std::optional<HudLine> hudLine() const { return std::nullopt; }
};

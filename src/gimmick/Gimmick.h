#pragma once
#include <memory>
#include <string>

#include "../common/GameTypes.h"

// HUD 오른쪽에 보여 줄 한 줄 (text가 비면 없음)
struct HudLine
{
    std::string text;
    Color color = Color::Gray;
};

// 기믹이 게임에 영향을 줄 때 쓰는 창구. PlayScene이 구현한다
class GimmickHost
{
public:
    virtual ~GimmickHost() = default;

    virtual void notify(const std::string& text, Color color) = 0;   // 알림 영역에 한 줄
    virtual void playSound(Sfx sfx) = 0;
    virtual int dropIntervalMs() const = 0;                          // 지금 낙하 간격
    virtual void setDropIntervalMs(int intervalMs) = 0;
};

// 방해 요소(컨베이어 가속, 반장 순찰)의 공통 인터페이스
class Gimmick
{
public:
    virtual ~Gimmick() = default;

    // 같은 설정의 처음 상태 기믹을 새로 만든다 (판마다 새로 받는다)
    virtual std::unique_ptr<Gimmick> clone() const = 0;

    // 근무 안내에 보여 줄 이름과 한 줄 규칙
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;

    // 게임 시간이 흐를 때만 불린다
    virtual void update(int dtMs, GimmickHost& host) = 0;

    // 줄이 지워진 직후 (lines = 동시에 지운 단 수)
    virtual void onLinesCleared(int /*lines*/, GimmickHost& /*host*/) {}

    // 시연 키: 지금 바로 일으킨다
    virtual void triggerNow(GimmickHost& /*host*/) {}

    // 수당, 감점에 곱할 배율
    virtual int payMultiplier() const { return 1; }

    // HUD에 보여 줄 상태 한 줄
    virtual HudLine hudLine() const { return HudLine(); }
};

#pragma once
#include <memory>
#include <string>

#include "../common/GameTypes.h"   // Color, Sfx

// HUD 오른쪽에 기믹이 보여 줄 한 줄 ("컨베이어 속도 3단계", "! 반장 순찰 중 12초").
// text가 비어 있으면 보여 줄 것이 없다는 뜻이다.
struct HudLine
{
    std::string text;
    Color color = Color::Gray;
};

// 기믹이 게임에 영향을 줄 때 쓰는 창구 (추상 클래스). PlayScene이 상속해서 구현한다.
// 기믹은 PlayScene 전체(게임판, 수당, 화면)를 몰라도 여기 있는 몇 가지만 할 수 있다.
// → 기믹 클래스가 PlayScene에 묶이지 않고, 시험할 때는 가짜 창구를 넘길 수 있다 (tests의 FakeHost).
class GimmickHost
{
public:
    virtual ~GimmickHost() = default;

    virtual void notify(const std::string& text, Color color) = 0;   // 알림 영역에 한 줄
    virtual void playSound(Sfx sfx) = 0;
    virtual int dropIntervalMs() const = 0;                          // 지금 낙하 간격 (컨베이어 속도)
    virtual void setDropIntervalMs(int intervalMs) = 0;
};

// 스테이지에 붙는 방해·변화 요소의 공통 인터페이스 (컨베이어 가속, 반장 순찰).
// PlayScene은 기믹 목록을 이 인터페이스로만 돌린다 → 새 기믹은 클래스 추가 + 스테이지 데이터 한 줄.
class Gimmick
{
public:
    virtual ~Gimmick() = default;

    // 같은 설정으로 "처음 상태"의 기믹을 새로 만든다 (견본 복제).
    // Stage는 기믹 견본을 하나씩 들고 있다가, 판을 시작할 때마다 clone()으로 새 기믹을 받는다
    // → 재도전하면 가속 단계·순찰 타이머가 처음부터 다시 시작한다.
    virtual std::unique_ptr<Gimmick> clone() const = 0;

    // 근무 안내 화면에 보여 줄 이름과 한 줄 규칙. 안내 화면은 어떤 기믹인지 몰라도 이 두 함수로 그린다
    virtual std::string name() const = 0;          // "컨베이어 가속"
    virtual std::string description() const = 0;   // "30초마다 박스가 더 빨리 내려온다"

    // 게임 시간이 흐를 때만 불린다 (일시정지·대사·줄 삭제 연출 중에는 안 불림)
    virtual void update(int dtMs, GimmickHost& host) = 0;

    // 줄이 지워진 직후. lines = 이번에 동시에 지운 단 수. 기본은 아무 일 없음
    virtual void onLinesCleared(int /*lines*/, GimmickHost& /*host*/) {}

    // 시연 모드의 숫자 키: 기다리지 않고 지금 일어나게 한다 (가속 한 단계, 순찰 예고). 기본은 아무 일 없음
    virtual void triggerNow(GimmickHost& /*host*/) {}

    // 출고 수당·파손 감점에 곱할 배율. 대부분 1
    virtual int payMultiplier() const { return 1; }

    // HUD에 보여 줄 상태 한 줄. 보여 줄 게 없으면 text가 빈 HudLine
    virtual HudLine hudLine() const { return HudLine(); }
};

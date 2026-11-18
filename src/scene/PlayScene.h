#pragma once
#include <chrono>
#include <cstddef>
#include <memory>
#include <vector>

#include "Scene.h"
#include "../board/Board.h"
#include "../box/Box.h"
#include "../box/BoxFactory.h"
#include "../stage/Stage.h"
#include "../common/GameTypes.h"

// 실제 상하차(테트리스) 한 판을 진행하는 장면.
// 원본 main()의 안쪽 for 루프(입력 → 낙하 → 줄 삭제 → 게임오버 판정)가 여기로 온다.
// 충돌·줄 삭제 같은 규칙 자체는 Board(A)에 맡기고,
// PlayScene은 "언제 누구에게 무엇을 시킬지"만 조율한다. (각 부품을 연결하는 통합 지점)
class PlayScene : public Scene
{
public:
    // startStage: 몇 번 스테이지(0부터)에서 시작할지. 없는 번호면 std::out_of_range
    // explicit: PlayScene p = 3; 같은 의도치 않은 암시적 변환을 막는다.
    explicit PlayScene(int startStage);

    void onEnter(Renderer &renderer) override;        // 테두리, 점수판 글자 등 고정 화면 (원본 show_total_block 일부)
    SceneResult update(InputHandler &input) override; // 입력 처리 + 자동 낙하 + 판정. 게임오버면 GameOver 반환
    void render(Renderer &renderer) override;     // 바뀐 부분만 다시 그림

private:
    // ---- update()를 쪼갠 도우미 (원본 함수와 대응) ----
    void spawnBox();           // make_new_block + block_start: next를 current로 올리고 새 next 생성
    bool tryMove(Point delta); // 좌/우/아래 이동. 막히면 움직이지 않고 false (원본: 이동 → strike_check → 되돌리기)
    bool tryRotate();          // 회전. 막히면 false (원본 KEY_UP 처리)
    void hardDrop();           // 스페이스바: 막힐 때까지 내린 뒤 고정
    void lockBox();            // 바닥 도착: 보드에 고정 → 줄 삭제 → 점수·레벨 갱신 → 다음 박스
    bool isDropTime() const;   // 자동 낙하할 시간이 됐는가 (원본의 프레임 카운터 대신 실제 경과 시간)

    // ---- 게임 상태 (원본 전역변수 → 멤버변수) ----
    Board m_board;                     // total_block[21][14]
    std::unique_ptr<BoxFactory> m_factory;   // make_new_block의 랜덤 생성 담당 (다음 단계에서 PlayScene 전체를 다시 씀)
    std::unique_ptr<Box> m_currentBox; // block_shape. 회전 상태(block_angle)는 Box가 가질지 A와 확정
    std::unique_ptr<Box> m_nextBox;    // next_block_shape
    Point m_boxPos;

    std::vector<Stage> m_stages; // stage_data[10]
    std::size_t m_level = 0;     // level (m_stages의 인덱스)
    int m_clearedLines = 0;      // lines
    int m_score = 0;             // score : 원본은 init()에서 초기화를 빠뜨려 재시작 시 누적됨 → 여기선 항상 0에서 시작

    bool m_isGameOver = false;
    bool m_needsRedraw = true;                            // update에서 상태가 바뀌면 true, render가 그린 뒤 false (불필요한 출력·깜빡임 방지)
    std::chrono::steady_clock::time_point m_lastDropTime; // 마지막 자동 낙하 시각
};

#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "Scene.h"

// 화자
enum class Speaker
{
	Narration,   // 지문 또는 독백
	Me,          // 나
	Senior,      // 오 선배
	Supervisor   // 박 반장
};

// 대사 한 줄
struct DialogueLine
{
	Speaker speaker;	// 화자
	std::string text;	// 대사
};

// 대사 묶음 id
enum class ScriptId
{
	Day1Start, Day1Clear, Day1Fail,
	Day2Start, Day2Clear, Day2Fail,
	Day3Start, Day3Clear, Day3Fail,
	Day4Start, Day4Clear, Day4Fail,
	EndingA, EndingB, EndingC
};

class StoryScene : public Scene
{

public:
	// 대사 데이터 오류(대사 묶음이 등록되지 않은 Id, 빈 묶음, 묶음 내 빈 대사 존재) 발생 시 main에서 try/catch로 처리 필요
	explicit StoryScene(ScriptId scriptId);		// 생성자
	// Scene.h에 virtual ~Scene() 필요

	// --- 장면 공통 동작 ---
	// Scene.h의 함수와 일치시키고 virtual 선언 시 override 추가해야 함

	//void update(int elapsedMs);    // 대사 출력 시 타자기 효과, 출력 후 ▼ 깜빡임
	SceneResult update(InputHandler&) override; // 추가(수정)
	// update 안에서 input.poll()로 입력 처리(수정)
	//void render();                 // 화면 출력(바뀐 부분만 다시 그림)
	void render(Renderer&) override;
	//끝났으면 SceneResult::Finished을 반환하도록(수정)

private:
	// --- 대사 진행 ---
	const DialogueLine& currentLine() const;	// 현재 대사를 꺼냄
	bool isFullyShown() const;   // 현재 대사의 글자가 전부 나왔는지
	void showFullLine();             // 현재 대사 한번에 보이게 함
	void advanceLine();              // 다음 대사로 이동, 마지막 대사면 묶음 종료 처리

	// --- 그리기 ---
	void drawFrame() const;          // 대사 창 테두리
	void clearInside() const;        // 대사 창 안쪽(이전 대사) 지우기
	void drawSpeakerName() const;    // 화자 이름 출력	
	void drawText() const;           // 현재 대사 출력
	void drawCursor() const;         // ▼ 켜기/끄기

	// --- 대사 진행 상태 ---
	std::vector<DialogueLine> lines_;   // 장면에 해당하는 대사 묶음
	std::size_t lineIndex_;             // 현재 대사 인덱스
	bool finished_;                     // 묶음 전체가 끝났는지 여부

	// --- 타자기 효과, ▼ 상태 ---
	std::size_t visibleBytes_;          // 현재 대사에서 화면에 나온 바이트 수
	int typeTimerMs_;                   // 다음 글자까지 누적된 시간
	int blinkTimerMs_;                  // ▼ 깜빡임까지 누적된 시간
	bool cursorVisible_;                // ▼ 켜짐 여부

	// --- 다시 그리기 필요 여부 ---
	bool frameDrawn_;                   // 테두리 이미 그렸는지
	bool lineChanged_;                    // 다음 대사로 넘어갔을 때	
	bool textChanged_;                    // 글자 늘었을 때	
	bool cursorChanged_;                  // ▼ 상태 변경 여부

};

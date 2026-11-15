#include "StoryScene.h"
#include <fstream>
#include <stdexcept>
#include <string>

// --- 생성자 ---

StoryScene::StoryScene(ScriptId scriptId)
	: lines_()
	, lineIndex_(0)
	, finished_(false)
	, visibleBytes_(0)
	, typeTimerMs_(0)
	, blinkTimerMs_(0)
	, cursorVisible_(false)
	, frameDrawn_(false)
	, lineChanged_(true)
	, textChanged_(false)
	, cursorChanged_(false)
{
	// scriptId에 해당하는 대사 묶음을 lines_에 채움
	// 대사 데이터 오류(대사 묶음이 등록되지 않은 Id, 빈 묶음, 묶음 내 빈 대사 존재) 시 에러 처리
	(void)scriptId;
}

// --- 장면 공통 동작 ---

void StoryScene::handleInput(int key)
{
	// Enter면 다음 대사로, 글자가 나오는 중이면 먼저 전체 표시
	(void)key;
}

void StoryScene::update(int elapsedMs)
{
	// 타자기 효과, ▼ 깜빡임 상태
	(void)elapsedMs;
}

void StoryScene::render()
{
	// 대사가 변경된 경우 안쪽 지우고 현재 대사 출력
	// 테두리, 화자 이름, ▼, 바뀐 부분만 새로 그림
}

bool StoryScene::isFinished() const
{
	return finished_;
}

// --- 대사 진행 ---

const DialogueLine& StoryScene::currentLine() const
{
	// 현재 대사 반환
	return lines_[lineIndex_];
}

bool StoryScene::isFullyShown() const
{
	// 현재 대사의 글자가 모두 나왔는지
	return true;	// 임시값
}

void StoryScene::showFullLine()
{
	// 현재 대사를 한번에 전부 보이게 하고 ▼ 켬
}

void StoryScene::advanceLine()
{
	// 다음 대사로 이동, 마지막 대사인 경우 finished_ = true
}

// --- 그리기 ---

void StoryScene::drawFrame() const
{
	// 대사 창 테두리 그림
}

void StoryScene::clearInside() const
{
	// 대사 창 안쪽(이전 대사) 지움
}

void StoryScene::drawSpeakerName() const
{
	// 화자 이름 출력 (나: 흰색 / 오 선배: 초록 / 박 반장: 노랑, 지문: 이름 없음)
}

void StoryScene::drawText() const
{
	// 현재 대사 출력
	// 지문은 회색으로 출력
}

void StoryScene::drawCursor() const
{
	// ▼ 켜기/끄기
}
#include "PlayScene.h"

#include <stdexcept>

PlayScene::PlayScene(int startStage)
    : m_stages(createOriginalStages())
{
    // 없는 스테이지 번호로 시작하면 나중에 m_stages[m_level]이 배열 밖을 읽게 된다.
    // 생성 시점에 막아 두면 이후 코드는 m_level이 항상 올바른 번호라고 믿고 쓸 수 있다.
    if (startStage < 0 || startStage >= static_cast<int>(m_stages.size()))
    {
        throw std::out_of_range("PlayScene: 없는 스테이지 번호");
    }
    m_level = static_cast<std::size_t>(startStage);
}

void PlayScene::onEnter(Renderer & /*renderer*/)
{
    // TODO(B): Renderer 인터페이스가 확정되면 테두리·점수판 글자를 그린다
}

SceneResult PlayScene::update(InputHandler & /*input*/)
{
    // TODO(A, B): Board·Box·InputHandler가 확정되면 원본 main의 for 루프를 옮긴다
    //   박스가 꼭대기까지 차면 → return SceneResult::GameOver;
    return SceneResult::Ongoing;
}

void PlayScene::render(Renderer & /*renderer*/)
{
    // TODO(B): Renderer 인터페이스가 확정되면 바뀐 부분을 그린다
}

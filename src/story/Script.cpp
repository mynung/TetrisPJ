#include "Script.h"

#include <array>
#include <stdexcept>
#include <string>

#include "../render/TextUtil.h"

namespace
{
    using S = Speaker;
    using Lines = std::vector<DialogueLine>;

    struct DayScripts
    {
        Lines start;
        Lines clear;
        Lines fail;
    };

    // 기획안 "대사 스크립트" 그대로. 한 줄은 한글 36자(화면 72열) 이내.
    const std::array<DayScripts, 4>& dayScripts()
    {
        static const std::array<DayScripts, 4> kDays{{
            // ---------------- 1일차 · 첫 출근 ----------------
            {
                {
                    {S::Narration, "(밤 10시. 그린조아물류 한빛허브 9번 도크 앞.)"},
                    {S::Me, "여기가 맞나… 문자에는 '9번 도크'라고만 왔는데."},
                    {S::Senior, "어, 신입? 맞아, 여기야! 난 오 선배. 여기 3년 차."},
                    {S::Senior, "어렵지 않아. 내려오는 박스를 트럭에 빈틈없이 쌓으면 돼."},
                    {S::Senior, "한 단을 꽉 채우면 그 단은 바로 출고. 자리가 다시 생겨."},
                    {S::Senior, "대신 천장까지 차 버리면… 그날은 적재 실패야."},
                    {S::Supervisor, "신입, 오늘 목표는 5단. 무리하지 말고."},
                },
                {
                    {S::Supervisor, "…첫날치고 나쁘지 않네."},
                    {S::Senior, "와, 반장님이 칭찬하는 거 처음 들었다. 내일도 나와!"},
                    {S::Narration, "(온몸이 쑤시는데, 이상하게 뿌듯하다.)"},
                },
                {
                    {S::Senior, "괜찮아, 처음엔 다 그래. 한 번만 더 해 보자."},
                },
            },
            // ---------------- 2일차 · 적응기 ----------------
            {
                {
                    {S::Narration, "(출근 2주째. 이제 도크 번호를 안 보고도 찾아간다.)"},
                    {S::Senior, "오늘부터 특수 박스도 들어와. ▣ 보이지? 파손주의야."},
                    {S::Senior, "그건 Space로 내리꽂으면 깨져. 꼭 살살 내려."},
                    {S::Senior, "▤는 냉동. 한 단에 냉동끼리 모아서 내보내면 보너스야."},
                    {S::Supervisor, "목표 12단. 깨진 박스는 다 기록에 남는다."},
                    {S::Senior, "(작게) 겁주시는 거야. 반은 진심이지만."},
                },
                {
                    {S::Supervisor, "손이 붙었네. 이제 좀 일하는 사람 같다."},
                    {S::Narration, "(박스 모양만 봐도 어디로 갈지 보이기 시작했다.)"},
                },
                {
                    {S::Supervisor, "급할수록 천천히. 다시."},
                },
            },
            // ---------------- 3일차 · 추석 대목 ----------------
            {
                {
                    {S::Narration, "(추석 일주일 전. 허브 안이 박스로 가득하다.)"},
                    {S::Senior, "대목 시즌 시작이다… 오늘은 컨베이어가 점점 빨라져."},
                    {S::Senior, "반장님 순찰 도실 때 잘하면 실적이 두 배로 잡혀."},
                    {S::Senior, "반대로 그때 박스 깨면… 감점도 두 배."},
                    {S::Supervisor, "물량 15단. 오늘은 다 같이 버틴다."},
                },
                {
                    {S::Senior, "대목 첫날을 버텼다고? 너 진짜 많이 늘었다."},
                    {S::Supervisor, "…신입. 마지막 날 트럭 하나, 맡아 볼래?"},
                    {S::Narration, "(내가? …해 보고 싶다.)"},
                },
                {
                    {S::Senior, "물량이 사람 잡네. 숨 한번 쉬고 다시 가자."},
                },
            },
            // ---------------- 4일차 · 마지막 트럭 ----------------
            {
                {
                    {S::Narration, "(대목 마지막 날, 새벽 4시 30분.)"},
                    {S::Supervisor, "이 트럭은 5시 정각에 나간다. 기사님은 못 기다려."},
                    {S::Supervisor, "3분 안에 10단. 할 수 있겠나."},
                    {S::Senior, "옆 라인은 내가 맡을게. 넌 네 트럭만 봐!"},
                    {S::Me, "…네. 해 보겠습니다."},
                },
                {
                    {S::Narration, "(트럭 문이 닫히고, 엔진 소리가 멀어진다.)"},
                    {S::Supervisor, "…수고했다. 진짜로."},
                },
                {
                    {S::Narration, "(트럭이 반쯤 빈 채로 출발했다.)"},
                    {S::Supervisor, "괜찮다. 남은 건 다음 차로 보내면 된다."},
                    {S::Senior, "다들 처음엔 마지막 트럭 놓쳐. 진짜야."},
                },
            },
        }};
        return kDays;
    }

    const Lines& endingA()
    {
        static const Lines kLines{
            {S::Narration, "(해가 뜬다. 정산서를 받아 든 손이 아직 떨린다.)"},
            {S::Supervisor, "신입. …아니, 이제 신입이라고 부르면 안 되겠네."},
            {S::Supervisor, "대목 끝나면 정규직 자리 하나 난단다. 네 이름 올려도 되나?"},
            {S::Narration, "(한 달 전엔 박스 하나 드는 것도 버거웠는데.)"},
            {S::Me, "…네. 잘 부탁드립니다."},
        };
        return kLines;
    }

    const Lines& endingB()
    {
        static const Lines kLines{
            {S::Narration, "(해가 뜬다. 허브 앞 편의점에서 오 선배가 컵라면을 내민다.)"},
            {S::Senior, "대목 끝! 이번 달 일당으로 뭐 할 거야?"},
            {S::Me, "일단… 자고요."},
            {S::Senior, "하하, 정답이다."},
        };
        return kLines;
    }

    const Lines& endingC()
    {
        static const Lines kLines{
            {S::Narration, "(첫차를 기다리는 정류장. 손바닥에 물집이 잡혔다.)"},
            {S::Narration, "(오늘은 끝까지 못 했지만…)"},
            {S::Narration, "(내일은 조금 더 잘 쌓을 수 있을 것 같다.)"},
        };
        return kLines;
    }

    void checkLines(const Lines& lines, const std::string& name)
    {
        if (lines.empty())
        {
            throw std::runtime_error("대사 데이터 오류: " + name + " 대사가 비어 있습니다");
        }
        for (const DialogueLine& line : lines)
        {
            if (line.text.empty())
            {
                throw std::runtime_error("대사 데이터 오류: " + name + "에 빈 줄이 있습니다");
            }
            if (text::displayWidth(line.text) > script::kMaxLineWidth)
            {
                throw std::runtime_error("대사 데이터 오류: " + name + "에 대사 창보다 긴 줄이 있습니다");
            }
        }
    }
}

namespace script
{
    const std::vector<DialogueLine>& forDay(int day, StoryMoment moment)
    {
        const auto& days = dayScripts();
        if (day < 1 || day > static_cast<int>(days.size()))
        {
            throw std::out_of_range("script::forDay: 대사가 없는 근무일");
        }
        const DayScripts& scripts = days[static_cast<std::size_t>(day - 1)];
        switch (moment)
        {
        case StoryMoment::Start:
            return scripts.start;
        case StoryMoment::Clear:
            return scripts.clear;
        case StoryMoment::Fail:
            return scripts.fail;
        }
        return scripts.start;
    }

    const std::vector<DialogueLine>& forEnding(Ending ending)
    {
        switch (ending)
        {
        case Ending::A:
            return endingA();
        case Ending::B:
            return endingB();
        case Ending::C:
            return endingC();
        }
        return endingC();
    }

    std::string_view speakerName(Speaker speaker)
    {
        switch (speaker)
        {
        case Speaker::Me:
            return "나";
        case Speaker::Senior:
            return "오 선배";
        case Speaker::Supervisor:
            return "박 반장";
        case Speaker::Narration:
            break;
        }
        return "";
    }

    Color speakerColor(Speaker speaker)
    {
        switch (speaker)
        {
        case Speaker::Me:
            return Color::White;
        case Speaker::Senior:
            return Color::Green;
        case Speaker::Supervisor:
            return Color::Yellow;
        case Speaker::Narration:
            break;
        }
        return Color::Gray;
    }

    std::string_view endingTitle(Ending ending)
    {
        switch (ending)
        {
        case Ending::A:
            return "그린조아물류의 새 얼굴";
        case Ending::B:
            return "무사히 퇴근";
        case Ending::C:
            return "내일 또 오자";
        }
        return "";
    }

    void validate(int dayCount)
    {
        if (dayCount > static_cast<int>(dayScripts().size()))
        {
            throw std::runtime_error("대사 데이터 오류: 스테이지 수보다 근무일 대사가 적습니다");
        }
        for (int day = 1; day <= dayCount; ++day)
        {
            const std::string name = std::to_string(day) + "일차";
            checkLines(forDay(day, StoryMoment::Start), name + " 시작");
            checkLines(forDay(day, StoryMoment::Clear), name + " 클리어");
            checkLines(forDay(day, StoryMoment::Fail), name + " 실패");
        }
        checkLines(endingA(), "엔딩 A");
        checkLines(endingB(), "엔딩 B");
        checkLines(endingC(), "엔딩 C");
    }
}

#include "Script.h"

#include <array>
#include <stdexcept>

#include "../render/TextUtil.h"

using S = Speaker;                       // 표가 길어서 짧은 별명을 쓴다
using Lines = std::vector<DialogueLine>;

// 근무일 하루의 대사 세 묶음
struct DayScripts
{
    Lines start;
    Lines clear;
    Lines fail;
};

// 근무일 대사. 한 줄은 대사 창 안쪽 폭(kMaxLineWidth열)을 넘지 않는다 (validate가 시작할 때 검사한다).
// 함수 안 static 변수: 처음 부를 때 한 번만 만들어지고 프로그램이 끝날 때까지 남는다
static const std::array<DayScripts, 4>& dayScripts()   // [12주] std::array: 개수가 타입에 들어 있는 배열
{
    static const std::array<DayScripts, 4> kDays = {{
        // ---------------- 1일차 · 첫 출근 ----------------
        {
            {
                {S::Narration, "(밤 10시. 그린조아물류 한빛허브 9번 도크 앞.)"},
                {S::Me, "여기가 맞나? 문자에는 '9번 도크'라고만 왔는데."},
                {S::Senior, "어, 신입? 맞아, 여기야! 난 오 선배. 여기 3년 차."},
                {S::Senior, "상차는 어렵지 않아. 내려오는 박스를 트럭에 빈틈없이 쌓으면 돼."},
                {S::Senior, "한 단을 꽉 채우면 그 단은 바로 출고. 자리가 다시 생겨."},
                {S::Senior, "대신 천장까지 차 버리면 그날은 적재 실패야."},
                {S::Supervisor, "신입, 오늘 목표는 5단. 무리하지 말고."},
                {S::Supervisor, "일당은 기본급에 출고한 만큼 붙고, 빨리 끝내면 더 쳐 준다."},
            },
            {
                {S::Supervisor, "첫날치고 나쁘지 않네."},
                {S::Senior, "와, 반장님이 칭찬하는 거 처음 들었다. 내일도 나와!"},
                {S::Narration, "(장갑을 벗으니 손이 얼얼하다. 그래도 5단은 해냈다.)"},
            },
            {
                {S::Senior, "괜찮아, 처음엔 다 그래. 한 번만 더 해 보자."},
            },
        },
        // ---------------- 2일차 · 적응기 ----------------
        {
            {
                {S::Narration, "(출근 2주째. 이제 도크 번호를 안 보고도 찾아간다.)"},
                {S::Senior, "오늘은 냉동 탑차 상차야. 특수 박스도 같이 들어와."},
                {S::Senior, "▣ 보이지? 파손주의. Space로 내리꽂으면 깨지니까 살살 내려."},
                {S::Senior, "▤는 냉동. 한 단에 냉동끼리 모아서 내보내면 보너스야."},
                {S::Senior, "대신 오래 두면 녹아서 못 쓰게 돼. 쌓았으면 얼른 출고해!"},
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
                {S::Senior, "대목 시작이다. 오늘은 컨베이어가 점점 빨라져."},
                {S::Senior, "추석이라 과일 상자랑 선물 세트가 많아. 무거운 건 ▩ 중량 박스야."},
                {S::Senior, "▩는 안 돌아가고, 내리꽂으면 옆 박스가 찌그러져."},
                {S::Senior, "반장님 순찰 도실 때 잘하면 실적이 두 배로 잡혀."},
                {S::Senior, "반대로 그때 박스 깨면 감점도 두 배야."},
                {S::Supervisor, "선물 세트 깨지면 클레임이다. 너무 많이 깨면 오늘은 끝이야."},
                {S::Supervisor, "물량 15단. 오늘은 다 같이 버틴다."},
            },
            {
                {S::Senior, "대목 첫날을 버텼네? 너 많이 늘었다."},
                {S::Supervisor, "신입. 마지막 날 트럭 하나, 맡아 볼래?"},
                {S::Narration, "(내가? …해 보고 싶다.)"},
            },
            {
                {S::Senior, "물량이 사람 잡네. 숨 한번 쉬고 다시 가자."},
            },
        },
        // ---------------- 4일차 · 마지막 트럭 ----------------
        {
            {
                {S::Narration, "(대목 마지막 날, 새벽 4시 57분.)"},
                {S::Supervisor, "이 트럭은 5시 정각에 나간다. 기사님은 못 기다려."},
                {S::Supervisor, "3분 안에 10단. 할 수 있겠나."},
                {S::Senior, "옆 라인은 내가 맡을게. 넌 네 트럭만 봐!"},
                {S::Me, "네. 해 보겠습니다."},
            },
            {
                {S::Narration, "(트럭 문이 닫히고, 엔진 소리가 멀어진다.)"},
                {S::Supervisor, "수고했다. 진짜로."},
            },
            {
                {S::Narration, "(트럭은 결국 덜 실린 채로 떠났다.)"},
                {S::Supervisor, "괜찮다. 남은 건 다음 차로 보내면 된다."},
                {S::Senior, "마지막 트럭은 다들 한 번씩 놓쳐. 다시 가 보자."},
            },
        },
    }};
    return kDays;
}

static const Lines& endingA()
{
    static const Lines kLines{
        {S::Narration, "(아침 6시. 정산서를 받아 든 손이 아직 떨린다.)"},
        {S::Supervisor, "신입. …아니, 이제 신입이라고 부르면 안 되겠네."},
        {S::Supervisor, "대목 끝나면 정규직 자리 하나 난단다. 네 이름 올려도 되나?"},
        {S::Narration, "(첫날엔 박스 두 개만 들어도 허리가 끊어질 것 같았는데.)"},
        {S::Me, "네! 잘 부탁드립니다."},
    };
    return kLines;
}

static const Lines& endingB()
{
    static const Lines kLines{
        {S::Narration, "(해가 뜬다. 허브 앞 편의점에서 오 선배가 컵라면을 내민다.)"},
        {S::Senior, "대목 끝! 이번 달 일당으로 뭐 할 거야?"},
        {S::Me, "일단… 자고요."},
        {S::Senior, "하하, 정답이다."},
    };
    return kLines;
}

static const Lines& endingC()
{
    static const Lines kLines{
        {S::Narration, "(첫차를 기다리는 정류장. 손바닥에 물집이 잡혔다.)"},
        {S::Narration, "(오늘은 끝까지 못 했지만,)"},
        {S::Narration, "(내일은 조금 더 잘 쌓을 수 있을 것 같다.)"},
    };
    return kLines;
}

const std::vector<std::string>& Script::hintsForDay(int day)
{
    // 날마다 1~2줄. 막힌 사람에게 오 선배가 "다음엔 이렇게 해 봐"를 알려 준다
    static const std::array<std::vector<std::string>, 4> kHints = {{
        {
            "줄에 구멍 하나만 있어도 출고가 안 돼. 빈칸부터 메워.",
            "막대는 세워서 깊은 틈에 꽂아. 한 번에 여러 단 나가.",
        },
        {
            "▣는 ↓로 살살 놔. Space로 꽂으면 바로 깨진다?",
            "▤ 있는 줄부터 채워. 녹기 전에 내보내야 보너스도 받아.",
        },
        {
            "▩는 못 돌려. 놓을 자리를 미리 비워 두고 ↓로 놔.",
            "순찰 중엔 여러 단을 한 번에. 대신 깨면 감점 두 배야.",
        },
        {
            "시간 없어. 막대 세워 꽂아서 여러 단 한 번에 빼.",
            "일반 박스는 Space로 팍팍. ▣ ▩만 ↓로 놔.",
        },
    }};
    if (day < 1 || day > kDayCount)
    {
        throw std::out_of_range("Script::hintsForDay: 공략이 없는 근무일");
    }
    return kHints[static_cast<std::size_t>(day - 1)];
}

void Script::checkLines(const Lines& lines, const std::string& name)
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
        if (TextUtil::displayWidth(line.text) > kMaxLineWidth)
        {
            throw std::runtime_error("대사 데이터 오류: " + name + "에 대사 창보다 긴 줄이 있습니다");
        }
    }
}

const std::vector<DialogueLine>& Script::forDay(int day, StoryMoment moment)
{
    if (day < 1 || day > kDayCount)
    {
        throw std::out_of_range("Script::forDay: 대사가 없는 근무일");
    }
    const DayScripts& scripts = dayScripts()[static_cast<std::size_t>(day - 1)];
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

const std::vector<DialogueLine>& Script::forEnding(Ending ending)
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

std::string Script::speakerName(Speaker speaker)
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

Color Script::speakerColor(Speaker speaker)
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

std::string Script::endingTitle(Ending ending)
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

void Script::validate(int dayCount)
{
    if (dayCount > kDayCount)
    {
        throw std::runtime_error("대사 데이터 오류: 스테이지 수보다 근무일 대사가 적습니다");
    }
    for (int day = 1; day <= dayCount; ++day)
    {
        const std::string name = std::to_string(day) + "일차";
        checkLines(forDay(day, StoryMoment::Start), name + " 시작");
        checkLines(forDay(day, StoryMoment::Clear), name + " 클리어");
        checkLines(forDay(day, StoryMoment::Fail), name + " 실패");

        const std::vector<std::string>& hints = hintsForDay(day);
        if (hints.empty())
        {
            throw std::runtime_error("대사 데이터 오류: " + name + " 공략이 비어 있습니다");
        }
        for (const std::string& hint : hints)
        {
            if (hint.empty() || TextUtil::displayWidth(hint) > kMaxHintWidth)
            {
                throw std::runtime_error("대사 데이터 오류: " + name + " 공략에 빈 줄이나 너무 긴 줄이 있습니다");
            }
        }
    }
    checkLines(endingA(), "엔딩 A");
    checkLines(endingB(), "엔딩 B");
    checkLines(endingC(), "엔딩 C");
}

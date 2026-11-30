#pragma once

// 메뉴에서 지금 고른 항목 번호.
// 위·아래(또는 왼쪽·오른쪽)로 움직이고, 끝에서 한 번 더 누르면 반대쪽 끝으로 돈다.
// 타이틀·근무일 선택·일시정지·실패·설정 메뉴가 같은 규칙을 쓰므로 한 클래스로 모았다.
// 항목 수는 메뉴 배열의 크기(size())에서 받는다 → 항목을 늘려도 배열 밖을 읽지 않는다.
class MenuCursor
{
public:
    // count: 항목 수(1 이상), start: 처음 고른 항목 (0부터). 범위 밖이면 std::invalid_argument
    explicit MenuCursor(int count, int start = 0);

    void moveUp();            // 앞 항목으로 (맨 앞이면 맨 뒤로)
    void moveDown();          // 다음 항목으로 (맨 뒤면 맨 앞으로)
    void select(int index);   // 바로 그 항목으로. 범위 밖이면 std::out_of_range

    int index() const { return m_index; }
    int count() const { return m_count; }
    bool isLast() const { return m_index == m_count - 1; }

private:
    int m_count;
    int m_index;
};

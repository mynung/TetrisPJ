#pragma once

// 메뉴 커서. 끝에서 한 번 더 누르면 반대쪽 끝으로 돈다
class MenuCursor
{
public:
    // count: 항목 수, start: 처음 항목
    explicit MenuCursor(int count, int start = 0);

    void moveUp();
    void moveDown();
    void select(int index);

    int index() const { return m_index; }
    int count() const { return m_count; }
    bool isLast() const { return m_index == m_count - 1; }

private:
    int m_count;
    int m_index;
};

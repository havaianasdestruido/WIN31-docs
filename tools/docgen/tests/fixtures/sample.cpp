// Fixture for the C++ parser tests: namespaces, classes, constructors,
// destructors, an operator and a template function.
#include "local.h"

namespace win31 {

class Widget {
public:
    Widget();
    explicit Widget(int width);
    ~Widget();

    int Width() const;
    Widget& operator=(const Widget& other);

private:
    int m_width;
};

Widget::Widget() : m_width(0) {}

Widget::Widget(int width) : m_width(width) {}

Widget::~Widget() {}

int Widget::Width() const {
    return m_width;
}

Widget& Widget::operator=(const Widget& other) {
    m_width = other.m_width;
    return *this;
}

template <typename T>
T Clamp(T value, T low, T high) {
    if (value < low)
        return low;
    if (value > high)
        return high;
    return value;
}

void PaintAll(Widget* widgets, int count) {
    for (int i = 0; i < count; ++i) {
        widgets[i].Width();
    }
}

}  // namespace win31

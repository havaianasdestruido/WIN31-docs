// C++ fixture: class, methods, constructor, destructor, operator, template, lambda.
namespace demo {

class Widget {
public:
    Widget();
    ~Widget();
    int value() const;
    Widget &operator=(const Widget &other);
private:
    int m_value;
};

Widget::Widget() : m_value(0) {}

Widget::~Widget() { m_value = 0; }

int Widget::value() const
{
    return m_value;
}

Widget &Widget::operator=(const Widget &other)
{
    m_value = other.m_value;
    return *this;
}

template <typename T>
T Twice(T v)
{
    return v + v;
}

int Apply(int (*fn)(int), int arg)
{
    return fn(arg);
}

int UseLambda(int seed)
{
    auto f = [seed](int x) { return x + seed; };
    return f(1);
}

}  // namespace demo

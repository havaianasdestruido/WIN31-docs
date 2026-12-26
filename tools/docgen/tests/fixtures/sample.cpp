namespace demo {
class Widget {
public:
    Widget();
    ~Widget();
    int method(int value);
};

Widget::Widget() {}
Widget::~Widget() {}
int Widget::method(int value) { return value; }

template <typename T>
T identity(T value) { return value; }

int apply(int value) {
    auto lambda = [](int item) { return item; };
    return lambda(value);
}
}

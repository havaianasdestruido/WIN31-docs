// sample.cpp - C++ fixture.
class Widget {
public:
    // Set the widget width.
    void SetWidth(int w) { width_ = w; }
    int GetWidth() const { return width_; }
    void SetWidth(double w);

private:
    int width_ = 0;
};

// Free function overloads.
int Scale(int v) { return v * 2; }
double Scale(double v) { return v * 2.0; }

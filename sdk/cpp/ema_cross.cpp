// Two moving averages. The same class is tested on history and trades live.
// MSVC:   cl /std:c++17 /O2 /EHsc ema_cross.cpp
// MinGW:  g++ -std=c++17 -O2 ema_cross.cpp -o ema_cross.exe -lws2_32
// Linux, macOS:  c++ -std=c++17 -O2 -pthread ema_cross.cpp -o ema_cross
#include "quantstate.hpp"

struct EmaCross : qs::Strategy {
    double fast = param("fast", 9, 2, 200), slow = param("slow", 21, 3, 400), risk = param("risk", 1.5, 0.2, 20);
    qs::Ema f{(int)fast}, s{(int)slow}; qs::Atr atr{14};

    void on_bar(const qs::Bar& b) override {
        f.add(b.close);
        s.add(b.close);
        double a = atr.add(b);
        qs::Entry e;
        if (f.crossed_over(s)) {
            e.sl = b.close - risk * a;
            e.tp = b.close + 2 * risk * a;
            buy(e);
        } else if (f.crossed_under(s)) {
            e.sl = b.close + risk * a;
            e.tp = b.close - 2 * risk * a;
            sell(e);
        }
        plot("fast", f.value);
        plot("slow", s.value);
    }
};

int main() { return qs::run<EmaCross>("BTC", "M15", {}, {}, "EmaCross"); }

#ifndef FRIENDS_HPP
#define FRIENDS_HPP
class X;
class Y {
public:
    void g(X* x);
};
class Z {
public:
    void f(X* x);
};
class X {
public:
    explicit X(int initial) : i(initial) {}
    int getI() const { return i; }
private:
    int i;
    friend void Y::g(X* x);
    friend class Z;
    friend void h(X* x);
};
inline void Y::g(X* x) { x->i += 1; }
inline void Z::f(X* x) { x->i += 5; }
inline void h(X* x) { x->i += 10; }
#endif

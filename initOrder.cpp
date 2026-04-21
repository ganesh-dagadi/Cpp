#include <iostream>

using namespace std;

// Base -> member -> derived
// D const
// A const
// B const
// C const
// C desctrc
// B desctrc
// A desctrc
// D desctrc

class A {
    public:
    A() {
        cout << "A const" << endl;
    }

    ~A() {
        cout << "A desctrc" << endl;
    }
};

class B:A {
    public:
    B() {
        cout << "B const" << endl;
    }

    ~B() {
        cout << "B desctrc" << endl;
    }
};

class D {
    public:
    D() {
        cout << "D const" << endl;
    }

    ~D() {
        cout << "D desctrc" << endl;
    }
};

class C:D {
    public:
    B b;
    C() {
        cout << "C const" << endl;
    }

    ~C() {
        cout << "C desctrc" << endl;
    }
};

int main() {
    C c;
    return 0;
}
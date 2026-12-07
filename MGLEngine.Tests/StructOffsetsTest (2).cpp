#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/glm.hpp>
#include <utility>
#include <stddef.h>



struct SubStruct {
    glm::vec4 test1;
    glm::vec4 test2;
};

struct MainStruct {
    int size;
    SubStruct array[];
};

struct St1 {
    int size1, size2;
};

void f1(St1&&t)
{}

template<typename T>
void functor(std::function<void(T*)>&& f)
{
    f(nullptr);
}

void functor2(void(*ptr)(int* p)) {
    ptr(nullptr);
}

template<typename T>
void functor3(void(*ptr)(T* p)) {
    ptr(nullptr);
}



TEST_CASE("Conversion between references & vs &&")
{
    functor2([](int* p) {
        *p = 0;
    });

    functor3<int>([](int* p) {
        *p = 0;
    });

}
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <glm/glm.hpp>
#include <stddef.h>



struct SubStruct {
    glm::vec4 test1;
    glm::vec4 test2;
};

struct MainStruct {
    int size;
    SubStruct array[];
};



TEST_CASE("Test structs offsets")
{
    REQUIRE(offsetof(MainStruct,array) == 4);
    int i = 1;
    REQUIRE(offsetof(MainStruct, array[i])==sizeof(SubStruct)+4);
    REQUIRE(sizeof(MainStruct) == offsetof(MainStruct, array));
    REQUIRE(sizeof(MainStruct) == 4);


}